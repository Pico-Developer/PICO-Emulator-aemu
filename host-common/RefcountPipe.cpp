// Copyright 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "RefcountPipe.h"

#include "aemu/base/memory/LazyInstance.h"
#include "host-common/logging.h"
#include "refcount-pipe.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

using android::base::LazyInstance;

namespace android {
namespace emulation {

static LazyInstance<OnLastColorBufferRef> sOnLastColorBufferRef =
        LAZY_INSTANCE_INIT;

namespace {

constexpr size_t kHandleSize = sizeof(uint32_t);
constexpr uint32_t kSnapshotMagic = 0x52434650;  // "RCFP"
constexpr uint32_t kSnapshotVersion = 1;
constexpr uint32_t kMaxHandleCount = 2;

bool readBe32(base::Stream* stream, uint32_t* value) {
    uint8_t bytes[sizeof(uint32_t)];
    if (stream->read(bytes, sizeof(bytes)) != sizeof(bytes)) {
        return false;
    }
    base::Stream::fromBe32(bytes);
    std::memcpy(value, bytes, sizeof(*value));
    return true;
}

bool appendSavedHandles(base::Stream* stream,
                        uint32_t count,
                        std::set<uint32_t>* handles) {
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t handle = 0;
        if (!readBe32(stream, &handle) || handle == 0) {
            return false;
        }
        handles->insert(handle);
    }
    return true;
}

bool loadHandles(base::Stream* stream,
                 std::set<uint32_t>* handles,
                 uint32_t* pendingHandleWord,
                 size_t* pendingHandleBytesUsed) {
    *pendingHandleWord = 0;
    *pendingHandleBytesUsed = 0;

    uint32_t value = 0;
    if (!readBe32(stream, &value) || value != kSnapshotMagic ||
        !readBe32(stream, &value) || value != kSnapshotVersion ||
        !readBe32(stream, &value) || value > kMaxHandleCount) {
        return false;
    }

    if (!appendSavedHandles(stream, value, handles) ||
        !readBe32(stream, &value) || value >= kHandleSize) {
        return false;
    }
    *pendingHandleBytesUsed = value;

    uint32_t pendingWord = 0;
    if (!readBe32(stream, &pendingWord) ||
        (value == 0 && pendingWord != 0)) {
        return false;
    }
    *pendingHandleWord = pendingWord;
    return true;
}

int appendHandlesFromBuffers(const AndroidPipeBuffer* buffers,
                             int numBuffers,
                             std::set<uint32_t>* handles,
                             uint32_t* pendingHandleWord,
                             size_t* pendingHandleBytesUsed) {
    int result = 0;
    uint8_t* pendingHandleBytes =
        reinterpret_cast<uint8_t*>(pendingHandleWord);

    for (int i = 0; i < numBuffers; ++i) {
        const uint8_t* data = buffers[i].data;
        size_t remaining = buffers[i].size;

        while (remaining > 0) {
            const size_t copySize =
                std::min(kHandleSize - *pendingHandleBytesUsed, remaining);
            memcpy(pendingHandleBytes + *pendingHandleBytesUsed, data, copySize);
            *pendingHandleBytesUsed += copySize;
            data += copySize;
            remaining -= copySize;
            result += static_cast<int>(copySize);

            if (*pendingHandleBytesUsed == kHandleSize) {
                handles->insert(*pendingHandleWord);
                *pendingHandleWord = 0;
                *pendingHandleBytesUsed = 0;
            }
        }
    }

    return result;
}

}  // namespace

RefcountPipe::RefcountPipe(void* hwPipe, Service* svc, base::Stream* loadStream)
    : AndroidPipe(hwPipe, svc) {
    if (loadStream) {
        mLoadValid = loadHandles(loadStream, &mHandles, &mPendingHandleWord,
                                 &mPendingHandleBytesUsed);
    }
}

RefcountPipe::~RefcountPipe() {
    OnLastColorBufferRef func = sOnLastColorBufferRef.get();
    if (func != nullptr) {
        for (uint32_t handle : mHandles) {
            func(handle);
        }
    } else if (!mHandles.empty()) {
        WARN("refcount callback missing for %zu color buffers",
             mHandles.size());
    }
}

void RefcountPipe::onGuestClose(PipeCloseReason /*reason*/) {
    delete this;
}

unsigned RefcountPipe::onGuestPoll() const {
    // Guest can always write
    return PIPE_POLL_OUT;
}

int RefcountPipe::onGuestRecv(AndroidPipeBuffer* buffers, int numBuffers) {
    // Guest is not supposed to read
    return PIPE_ERROR_IO;
}

int RefcountPipe::onGuestSend(const AndroidPipeBuffer* buffers,
                              int numBuffers,
                              void** newPipePtr) {
    const int result = appendHandlesFromBuffers(
            buffers, numBuffers, &mHandles, &mPendingHandleWord,
            &mPendingHandleBytesUsed);
    return result;
}

void RefcountPipe::onSave(base::Stream* stream) {
    stream->putBe32(kSnapshotMagic);
    stream->putBe32(kSnapshotVersion);
    stream->putBe32(static_cast<uint32_t>(mHandles.size()));
    for (uint32_t handle : mHandles) {
        stream->putBe32(handle);
    }
    stream->putBe32(static_cast<uint32_t>(mPendingHandleBytesUsed));
    stream->putBe32(mPendingHandleWord);
}

void registerRefcountPipeService() {
    AndroidPipe::Service::add(std::make_unique<RefcountPipe::Service>());
}

////////////////////////////////////////////////////////////////////////////////

RefcountPipe::Service::Service() : AndroidPipe::Service("refcount") {}

AndroidPipe* RefcountPipe::Service::create(void* hwPipe, const char* args,
                                           enum AndroidPipeFlags flags) {
    return new RefcountPipe(hwPipe, this);
}

AndroidPipe* RefcountPipe::Service::load(void* hwPipe,
                                         const char* args,
                                         android::base::Stream* stream) {
    auto* pipe = new RefcountPipe(hwPipe, this, stream);
    if (!pipe->loadValid()) {
        delete pipe;
        return nullptr;
    }
    return pipe;
}

bool RefcountPipe::Service::canLoad() const {
    return true;
}

void registerOnLastRefCallback(OnLastColorBufferRef func) {
    *sOnLastColorBufferRef = func;
}

}  // namespace emulation
}  // namespace android

void android_init_refcount_pipe(void) {
    android::emulation::registerRefcountPipeService();
}
