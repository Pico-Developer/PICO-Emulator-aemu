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

#include "host-common/MediaSnapshotState.h"
#include "host-common/MediaVideoHelper.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

extern "C" {
struct AVCodec;
struct AVCodecContext;
struct AVFrame;
struct SwsContext;
}

namespace android {
namespace emulation {

class MediaFfmpegVideoHelper final : public MediaVideoHelper {
public:
    MediaFfmpegVideoHelper(int codecType, int threadCount);
    ~MediaFfmpegVideoHelper() override;

    MediaFfmpegVideoHelper(const MediaFfmpegVideoHelper&) = delete;
    MediaFfmpegVideoHelper& operator=(const MediaFfmpegVideoHelper&) = delete;

    // All methods must be called serially by the owner.
    // Initializes the decoder and returns whether setup succeeded.
    bool init() override;
    void decode(const uint8_t* frame,
                size_t szBytes,
                uint64_t inputPts) override;
    void flush() override;
    void deInit() override;

    // Returns the FFmpeg reorder depth used by VideoToolbox.
    int frameReorderBufferSize() const;

    void setViewIds(const std::string& viewIds);

private:
    int mCodecType = 0;
    int mThreadCount = 1;
    bool mInitialized = false;

    // FFmpeg decoder state.
    AVCodecContext* mCodecCtx = nullptr;
    AVFrame* mFrame = nullptr;
    SwsContext* mSwsContext = nullptr;
    int mSwsWidth = 0;
    int mSwsHeight = 0;
    int mSwsSourceFormat = -1;
    int mOutputSize = 0;

    std::string mViewIds;

    bool convertFrameToI420(std::vector<uint8_t>* output);
    bool copyFrame(MediaSnapshotState::FrameInfo* frameInfo);
    bool fetchAllFrames();
};  // MediaFfmpegVideoHelper

}  // namespace emulation
}  // namespace android
