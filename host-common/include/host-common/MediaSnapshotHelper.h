// Copyright (C) 2019 The Android Open Source Project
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

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <optional>
#include <utility>
#include <vector>

#include "aemu/base/files/Stream.h"
#include "host-common/MediaSnapshotState.h"

namespace android {
namespace emulation {

class MediaSnapshotHelper {
   public:
    enum class CodecType {
        H264 = 1,
        VP8 = 2,
        VP9 = 3,
        HEVC = 4,
        MVHEVC = 5,
    };

    explicit MediaSnapshotHelper(CodecType type) : mType(type) {}
    ~MediaSnapshotHelper() = default;

    void savePacket(const uint8_t* compressedFrame, size_t len, uint64_t pts);
    // Returns the appended packet index. Unlike savePacket(), the MV-HEVC path
    // preserves same-PTS access units because replay/fallback depends on exact
    // access-unit ordering.
    std::optional<size_t> saveMvHevcPacketAndGetIndex(const uint8_t* compressedFrame, size_t len,
                                                      uint64_t pts);

    void save(base::Stream* stream) const;

    void saveDecodedFrame(std::vector<uint8_t> data, int width = 0, int height = 0,
                          uint64_t pts = 0, MediaSnapshotState::ColorAspects xcolor = {0, 0, 0, 0},
                          int view_id = -1) {
        mSnapshotState.saveDecodedFrame(std::move(data), width, height, pts, xcolor, view_id);
    }

    void saveDecodedFrame(MediaSnapshotState::FrameInfo frame) {
        mSnapshotState.saveDecodedFrame(std::move(frame));
    }

    void saveDecodedFrame(std::vector<uint64_t> texture, int width = 0, int height = 0,
                          uint64_t pts = 0, MediaSnapshotState::ColorAspects xcolor = {0, 0, 0, 0},
                          int view_id = -1) {
        mSnapshotState.saveDecodedFrame(std::move(texture), width, height, pts, xcolor, view_id);
    }

    MediaSnapshotState::FrameInfo* frontFrame() { return mSnapshotState.frontFrame(); }

    const MediaSnapshotState::FrameInfo* peekFrame(size_t index) const {
        if (index >= mSnapshotState.savedFrames.size()) {
            return nullptr;
        }
        auto iter = mSnapshotState.savedFrames.begin();
        std::advance(iter, index);
        return &(*iter);
    }

    std::optional<MediaSnapshotState::FrameInfo> takeFrame(size_t index) {
        if (index >= mSnapshotState.savedFrames.size()) {
            return std::nullopt;
        }
        auto iter = mSnapshotState.savedFrames.begin();
        std::advance(iter, index);
        MediaSnapshotState::FrameInfo frame = std::move(*iter);
        mSnapshotState.savedFrames.erase(iter);
        return frame;
    }

    size_t frameCount() const { return mSnapshotState.savedFrames.size(); }

    size_t packetCount() const { return mSnapshotState.savedPackets.size(); }

    bool containsFrame(uint64_t pts, int viewId) const {
        return mSnapshotState.containsFrame(pts, viewId);
    }

    void discardFrontFrame() { mSnapshotState.discardFrontFrame(); }

    void clearDecodedFrames() {
        mSnapshotState.savedFrames.clear();
        mSnapshotState.savedDecodedFrame = {};
    }

    void replay(std::function<void(uint8_t* data, size_t len, uint64_t pts)> oneShotDecode);

    void replayMvHevc(
        std::function<bool(uint8_t* data, size_t len, uint64_t pts, size_t packetIndex)>
            oneShotDecode);

    void replayMvHevcBefore(
        size_t packetIndex,
        std::function<void(uint8_t* data, size_t len, uint64_t pts, size_t packetIndex)>
            oneShotDecode);

    void load(base::Stream* stream,
              std::function<void(uint8_t* data, size_t len, uint64_t pts)> oneShotDecode);

    bool loadMvHevc(base::Stream* stream,
                    std::function<bool(uint8_t*, size_t, uint64_t, size_t)> oneShotDecode,
                    bool replayPackets = true);

   private:
    CodecType mType = CodecType::H264;
    MediaSnapshotState mSnapshotState;

    void saveVPXPacket(const uint8_t* compressedFrame, size_t len, uint64_t pts);
    void saveH264Packet(const uint8_t* compressedFrame, size_t len, uint64_t pts);
    void saveHEVCPacket(const uint8_t* compressedFrame, size_t len, uint64_t pts);

};  // MediaSnapshotHelper

}  // namespace emulation
}  // namespace android
