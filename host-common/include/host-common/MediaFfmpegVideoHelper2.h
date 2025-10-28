#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "host-common/MediaSnapshotState.h"
#include "host-common/MediaVideoHelper.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avassert.h>
#include <libavutil/imgutils.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>

#ifdef __cplusplus
}
#endif

namespace android {
namespace emulation {

class MediaFfmpegVideoHelper2 : public MediaVideoHelper {
public:
    MediaFfmpegVideoHelper2(int type, int inWidth, int inHeight, int outWidth, int outHeight);
    ~MediaFfmpegVideoHelper2() override;

    bool init() override;
    void decode(const uint8_t* data, size_t szBytes, uint64_t inputPts) override;
    void flush() override;
    void deInit() override;
    int error() const override { return 0; }
    bool good() const override { return mIsGood; }
    AVPixelFormat getPixFmt() const { return mHwPixelFormat; }

private:
    struct ImageMeta {
        unsigned int width;
        unsigned int height;
        AVPixelFormat format;
    };

    static const std::string kUnsupported;
    using CodecPair = std::pair<int, std::string>;
    using CodecMap = std::unordered_map<int, CodecPair>;
    CodecPair getCodecInfo(int dataType, const AVHWDeviceType type);

    void listSupportedDecoders(bool isprint = false);
    bool aviableHwDevice(AVHWDeviceType& type, AVBufferRef** hwctx);
    bool checkHwConfig(const AVCodec* codec, const AVHWDeviceType type,
                       AVPixelFormat& pixFmt) const;
    bool initHwDecoder(AVCodecContext* ctx, AVBufferRef* hwDevCtx, const AVHWDeviceType type) const;
    bool initSwxContext(SwsContext** swsCtx, const ImageMeta& src, const ImageMeta& dst) const;
    int initVideoFrameExtBuf(AVFrame* dst, uint8_t* src, const ImageMeta& info) const;
    int initVideoFrame(AVFrame* dst, const ImageMeta& info) const;
    void decodeDataPacket();

private:
    int mDataType = 0;
    unsigned int mSrcWidth = 0;
    unsigned int mSrcHeight = 0;
    unsigned int mDstWidth = 0;
    unsigned int mDstHeight = 0;

    bool mIsGood = true;
    int mYuvFrameSize = 0;
    std::vector<uint8_t> mYuvFrameData;

    AVPixelFormat mHwPixelFormat = AV_PIX_FMT_NONE;
    AVHWDeviceType mHwDeviceType = AV_HWDEVICE_TYPE_NONE;
    AVBufferRef* mHwDeviceCtx = nullptr;
    const AVCodec* mCodec = nullptr;
    AVCodecContext* mCodecCtx = nullptr;
    SwsContext* mSwsCtx = nullptr;
    AVFrame* mNv12Frame = nullptr;
    AVFrame* mYuvFrame = nullptr;
    AVFrame* mHwFrame = nullptr;
    AVPacket* mDecodingPacket = nullptr;
};

}  // namespace emulation
}  // namespace android
