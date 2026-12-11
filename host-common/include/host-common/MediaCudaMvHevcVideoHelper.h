// Copyright (C) 2026 ByteDance Ltd.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <vector>

#include "android/emulation/MvHevcNaluParser.h"
#include "host-common/MediaVideoHelper.h"
#include "host-common/YuvConverter.h"

extern "C" {
#include "host-common/dynlink_cuda.h"
#include "host-common/dynlink_nvcuvid.h"
}

namespace android {
namespace emulation {

class MediaCudaMvHevcVideoHelper final : public MediaVideoHelper {
   public:
    enum class OutputTreatmentMode {
        IGNORE_RESULT = 1,
        SAVE_RESULT = 2,
    };

    explicit MediaCudaMvHevcVideoHelper(OutputTreatmentMode outputMode);
    ~MediaCudaMvHevcVideoHelper() override;
    MediaCudaMvHevcVideoHelper(const MediaCudaMvHevcVideoHelper&) = delete;
    MediaCudaMvHevcVideoHelper& operator=(const MediaCudaMvHevcVideoHelper&) = delete;
    MediaCudaMvHevcVideoHelper(MediaCudaMvHevcVideoHelper&&) = delete;
    MediaCudaMvHevcVideoHelper& operator=(MediaCudaMvHevcVideoHelper&&) = delete;

    // The owner must call these methods serially. NVDEC callbacks can run
    // synchronously while decode() or flush() submits parser data.
    bool init() override;
    void decode(const uint8_t* frame, size_t size, uint64_t inputPts) override;
    // Flushes the current stream. A new stream requires deInit() and init().
    void flush() override;
    void deInit() override;

    // The owner parses the VPS across access units and supplies the stable
    // layer-to-view mapping before submitting the first decode packet.
    bool setLayerViewMapping(const std::array<MvHevcNaluParser::MvHevcLayerView, 2>& mapping) {
        if (mapping[0].layerId == mapping[1].layerId || mapping[0].viewId == mapping[1].viewId) {
            return false;
        }
        mLayerViewMapping = mapping;
        mViewMappingReady = true;
        return true;
    }

    int error() const override { return mErrorCode; }
    bool good() const override { return mIsGood; }

   private:
    // Metadata is queued by decode-surface index because NVDEC reports only
    // that index from the display callback.
    struct PictureMetadata {
        int viewId = -1;
    };

    static int CUDAAPI handleVideoSequenceProc(void* userData, CUVIDEOFORMAT* format);
    static int CUDAAPI handlePictureDecodeProc(void* userData, CUVIDPICPARAMS* params);
    static int CUDAAPI handlePictureDisplayProc(void* userData, CUVIDPARSERDISPINFO* info);

    int handleVideoSequence(CUVIDEOFORMAT* format);
    int handlePictureDecode(CUVIDPICPARAMS* params);
    int handlePictureDisplay(CUVIDPARSERDISPINFO* info);

    static CUresult copyMappedNv12ToHost(CUdeviceptr devicePointer, unsigned int pitch,
                                         unsigned int surfaceHeight, unsigned int width,
                                         unsigned int height, std::vector<uint8_t>& frame);
    int viewIdForLayer(uint8_t layerId) const;
    void updateColorAspects(const CUVIDEOFORMAT* format);

    bool initializeCudaResources();
    bool createVideoParser();
    bool releaseResources();
    void setError(int errorCode);
    void clearDecodedState();

    static constexpr size_t kDefaultDecodeSurfaces = 20;

    bool mIsGood = true;
    int mErrorCode = 0;
    bool mInitialized = false;
    bool mEndOfStream = false;

    CUcontext mCudaContext = nullptr;
    CUvideoctxlock mContextLock = nullptr;
    CUvideoparser mParser = nullptr;
    CUvideodecoder mDecoder = nullptr;

    unsigned int mOutputWidth = 0;
    unsigned int mOutputHeight = 0;
    unsigned int mCodedWidth = 0;
    unsigned int mCodedHeight = 0;
    int mDisplayLeft = 0;
    int mDisplayTop = 0;
    int mDisplayRight = 0;
    int mDisplayBottom = 0;
    bool mProgressiveSequence = true;
    unsigned int mMappedSurfaceHeight = 0;
    unsigned int mColorPrimaries = 2;
    unsigned int mColorRange = 0;
    unsigned int mColorTransfer = 2;
    unsigned int mColorSpace = 2;
    unsigned int mNumDecodeSurfaces = 0;
    std::unique_ptr<YuvConverter<uint8_t>> mYuvConverter;

    std::array<std::deque<PictureMetadata>, kDefaultDecodeSurfaces> mMetadataBySurfaceIndex;

    // Fixed two-layer VPS mapping, ordered by VPS layer index.
    std::array<MvHevcNaluParser::MvHevcLayerView, 2> mLayerViewMapping{};
    bool mViewMappingReady = false;
};

}  // namespace emulation
}  // namespace android
