/*
 * Copyright 2019 Google
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "aemu/base/AlignedBuf.h"
#include "aemu/base/Allocator.h"

#include <cinttypes>
#include <vector>

namespace android {
namespace base {

// Class to make it easier to set up memory regions where it is fast
// to allocate buffers AND we don't care about freeing individual pieces,
// BUT it's necessary to preserve previous pointer values in between the first
// alloc() after a freeAll(), and the freeAll() itself, allowing some sloppy use of
// malloc in the first pass while we find out how much data was needed.
class BumpPool : public Allocator {
    static constexpr size_t kDefaultSize = 4096LL;

public:
    /**
      * mStorage will be resized to startingBytes / sizeof(uint64_t)
      * when it is actually used. This avoid the wasted 4KB for unuused BumpPool
      */
    BumpPool(size_t startingBytes = kDefaultSize)
        : mStartSize(startingBytes), mStorage(0) {}

    // All memory allocated by this pool
    // is automatically deleted when the pool
    // is deconstructed.
    ~BumpPool() {
        freeAll();
    }

    void* alloc(size_t wantedSize) override {
        if (mStorage.size() == 0) {
            // this hits once in the lifetime of this BumpPool
            mStorage.resize(mStartSize / sizeof(std::uint64_t));
        }
        size_t wantedSizeRoundedUp =
                sizeof(uint64_t) * (ceiledNumItems(wantedSize));

        mTotalWantedThisGeneration += wantedSizeRoundedUp;
        if (mAllocPos + wantedSizeRoundedUp > mStorage.size() * sizeof(uint64_t)) {
            void* fallbackPtr = malloc(wantedSizeRoundedUp);
            mFallbackPtrs.push_back(fallbackPtr);
            return fallbackPtr;
        }
        void* allocPtr = (void*)(((unsigned char*)mStorage.data()) + mAllocPos);
        mAllocPos += wantedSizeRoundedUp;
        return allocPtr;
    }

    void freeAll() {
        if (mTotalWantedThisGeneration == 0) {
            return;
        }
        mAllocPos = 0;
        for (auto ptr : mFallbackPtrs) {
            free(ptr);
        }
        mFallbackPtrs.clear();
        size_t current_buffer_size = mStorage.size() * sizeof(uint64_t);
        size_t desired_buffer_size = current_buffer_size;
        if (mTotalWantedThisGeneration * 2 > current_buffer_size ||
            mTotalWantedThisGeneration * 4 < current_buffer_size) {
            desired_buffer_size = mTotalWantedThisGeneration * 2;
            desired_buffer_size =
                    std::max<size_t>(desired_buffer_size, mStartSize);
        }
        if (desired_buffer_size != current_buffer_size) {
            mStorage.resize(ceiledNumItems(desired_buffer_size));
        }
        mTotalWantedThisGeneration = 0;
    }

private:
    static size_t ceiledNumItems(size_t in_bytes) {
        return (in_bytes + sizeof(uint64_t) - 1) / sizeof(uint64_t);
    }
    size_t mStartSize;
    AlignedBuf<uint64_t, 8> mStorage;
    std::vector<void*> mFallbackPtrs;
    size_t mAllocPos = 0;
    size_t mTotalWantedThisGeneration = 0;
};

} // namespace base
} // namespace android
