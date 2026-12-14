#pragma once

// Choosing a decoder Reliquary can actually run for a downloaded video.
//
// FFmpeg's built-in "av1" decoder only drives hardware decoders through a
// hwaccel device, which Reliquary never sets up. It opens without error and
// then fails on the first frame, so an AV1 download used to surface as a
// generic "decoding failed" and Video Set scans counted it as corrupt.
// These helpers pick a software decoder (libdav1d or libaom-av1 when the
// FFmpeg build links one) or report the codec as unsupported up front.

#include <stdexcept>
#include <string>

extern "C" {
#include <libavcodec/avcodec.h>
}

namespace video_codec_support {

// Thrown when a video uses a codec this build cannot decode in software.
// what() is a complete sentence a user can act on.
class UnsupportedVideoCodecError : public std::runtime_error {
public:
    explicit UnsupportedVideoCodecError(std::string codec_name);
    [[nodiscard]] const std::string &codec_name() const noexcept {
        return codec_name_;
    }

private:
    std::string codec_name_;
};

// Display name used in messages, e.g. "AV1" or "H264".
[[nodiscard]] std::string codec_display_name(AVCodecID codec_id);

// A decoder that works without hardware acceleration, or nullptr.
[[nodiscard]] const AVCodec *find_software_decoder(AVCodecID codec_id) noexcept;

// As find_software_decoder, but throws UnsupportedVideoCodecError instead of
// returning nullptr.
[[nodiscard]] const AVCodec *require_software_decoder(AVCodecID codec_id);

} // namespace video_codec_support
