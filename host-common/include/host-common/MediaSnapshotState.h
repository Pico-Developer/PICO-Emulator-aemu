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
#include <list>
#include <utility>
#include <vector>

#include "aemu/base/files/Stream.h"

namespace android {
namespace emulation {

class MediaSnapshotHelper;

class MediaSnapshotState {
   public:
    struct ColorAspects {
        unsigned int primaries = 0;
        unsigned int range = 0;
        unsigned int transfer = 0;
        unsigned int space = 0;
    };

    struct PacketInfo {
        std::vector<uint8_t> data;
        uint64_t pts = 0;
    };

    struct FrameInfo {
        std::vector<uint8_t> data;
        std::vector<uint64_t> texture;
        int width = 0;
        int height = 0;
        uint64_t pts = 0;
        ColorAspects color{};
        int view_id = -1;
    };

    // Legacy codecs keep the historical adjacent-same-PTS dedup behavior.
    bool savePacket(std::vector<uint8_t> data, uint64_t pts = 0);
    // MV-HEVC may legitimately emit multiple access units with the same PTS, so
    // callers that need exact packet replay should bypass the legacy dedup.
    bool savePacketAllowDuplicatePts(std::vector<uint8_t> data, uint64_t pts = 0);
    void saveSps(std::vector<uint8_t> xsps) { sps = std::move(xsps); }
    void savePps(std::vector<uint8_t> xpps) { pps = std::move(xpps); }

    void saveDecodedFrame(std::vector<uint8_t> data, int width = 0, int height = 0,
                          uint64_t pts = 0, ColorAspects xcolor = {0, 0, 0, 0}, int view_id = -1);

    void saveDecodedFrame(std::vector<uint64_t> texture, int width = 0, int height = 0,
                          uint64_t pts = 0, ColorAspects xcolor = {0, 0, 0, 0}, int view_id = -1);

    void saveDecodedFrame(FrameInfo frame) { savedFrames.push_back(std::move(frame)); }

    void save(base::Stream* stream, bool saveViewId = false) const;
    void load(base::Stream* stream, bool loadViewId = false);
    bool loadSucceeded() const { return !mLoadFailed; }

    FrameInfo* frontFrame() {
        if (savedFrames.empty()) {
            return nullptr;
        }
        return &(savedFrames.front());
    }

    bool containsFrame(uint64_t pts, int viewId) const {
        for (const FrameInfo& frame : savedFrames) {
            if (frame.pts == pts && frame.view_id == viewId) {
                return true;
            }
        }
        return false;
    }

    void discardFrontFrame() {
        if (!savedFrames.empty()) {
            savedFrames.pop_front();
        }
    }

    friend MediaSnapshotHelper;

   private:
    std::vector<uint8_t> sps;  // sps NALU
    std::vector<uint8_t> pps;  // pps NALU
    std::vector<PacketInfo> savedPackets;
    // Legacy single-frame slot kept for older codec paths that still restore
    // one decoded output directly instead of walking |savedFrames|.
    FrameInfo savedDecodedFrame;
    // Guest-visible decoded outputs stay queued here in presentation order.
    std::list<FrameInfo> savedFrames;

    bool savePacket(const uint8_t* frame, size_t size, uint64_t pts = 0);
    bool savePacketAllowDuplicatePts(const uint8_t* frame, size_t size, uint64_t pts = 0);

    void saveFrameInfo(base::Stream* stream, const FrameInfo& frame, bool saveViewId) const;

    void savePacketInfo(base::Stream* stream, const PacketInfo& pkt) const;
    void saveColor(base::Stream* stream, const ColorAspects& color) const;

    bool loadFrameInfo(base::Stream* stream, FrameInfo& frame, bool loadViewId);

    bool loadPacketInfo(base::Stream* stream, PacketInfo& pkt);

    bool loadColor(base::Stream* stream, ColorAspects& color) const;

    bool mLoadFailed = false;
};

}  // namespace emulation
}  // namespace android
