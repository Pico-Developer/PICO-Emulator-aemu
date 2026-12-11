// Copyright (C) 2026 ByteDance Ltd.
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

#include "host-common/MediaCodec.h"

#include <cstdint>
#include <stddef.h>

namespace android {
namespace emulation {

class MediaMvHevcDecoder : public MediaCodec {
public:
    // Creates the platform-specific MV-HEVC decoder implementation.
    static MediaMvHevcDecoder* create();
    virtual ~MediaMvHevcDecoder() = default;

    enum class PixelFormat : uint8_t {
        YUV420P = 0,
        UYVY422 = 1,
        BGRA8888 = 2,
    };

    enum class Err : int {
        NoErr = 0,
        NoDecodedFrame = -1,
        InitContextFailed = -2,
        // The decoder restarted after receiving a new VPS/SPS/PPS set.
        DecoderRestarted = -3,
        // Picture data arrived before the required VPS/SPS/PPS NALUs.
        NALUIgnored = -4,
    };

    void save(base::Stream* stream) const override = 0;
    bool load(base::Stream* stream) override = 0;

protected:
    MediaMvHevcDecoder() = default;
};

}  // namespace emulation
}  // namespace android
