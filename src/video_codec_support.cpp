#include "video_codec_support.h"

#include <cctype>
#include <utility>

namespace video_codec_support {

namespace {

std::string unsupported_message(const std::string &codec_name) {
    return "the video uses " + codec_name +
        ", which this Reliquary build cannot decode; download the H.264 "
        "(avc1) version of the video instead";
}

} // namespace

UnsupportedVideoCodecError::UnsupportedVideoCodecError(std::string codec_name)
    : std::runtime_error(unsupported_message(codec_name)),
      codec_name_(std::move(codec_name)) {}

std::string codec_display_name(const AVCodecID codec_id) {
    const char *name = avcodec_get_name(codec_id);
    if (codec_id == AV_CODEC_ID_NONE || !name || !*name)
        return "an unknown codec";
    std::string display(name);
    for (char &c : display)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return display;
}

const AVCodec *find_software_decoder(const AVCodecID codec_id) noexcept {
    if (codec_id == AV_CODEC_ID_AV1) {
        // Never fall back to the built-in "av1" decoder: it needs hwaccel.
        for (const char *name : {"libdav1d", "libaom-av1"}) {
            if (const AVCodec *codec = avcodec_find_decoder_by_name(name))
                return codec;
        }
        return nullptr;
    }
    return avcodec_find_decoder(codec_id);
}

const AVCodec *require_software_decoder(const AVCodecID codec_id) {
    if (const AVCodec *codec = find_software_decoder(codec_id)) return codec;
    throw UnsupportedVideoCodecError(codec_display_name(codec_id));
}

} // namespace video_codec_support
