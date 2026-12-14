// AV1 downloads must be reported as an unsupported codec, never as corrupt
// data. tests/fixtures/av1-64x64.webm is a 2-frame 64x64 AV1 clip (libaom).

#include <gtest/gtest.h>

#include "../include/media_storage.h"
#include "test_temp_path.h"
#include "video_codec_support.h"

#include <filesystem>
#include <string>

namespace {

std::filesystem::path av1_fixture() {
    return std::filesystem::path(VIDSTOREX_SOURCE_DIR) / "tests" / "fixtures" /
        "av1-64x64.webm";
}

bool has_software_av1_decoder() {
    return video_codec_support::find_software_decoder(AV_CODEC_ID_AV1) !=
        nullptr;
}

} // namespace

TEST(VideoCodecSupport, H264AndVp9HaveSoftwareDecoders) {
    EXPECT_NE(video_codec_support::find_software_decoder(AV_CODEC_ID_H264),
              nullptr);
    EXPECT_NE(video_codec_support::find_software_decoder(AV_CODEC_ID_VP9),
              nullptr);
}

TEST(VideoCodecSupport, Av1NeverUsesTheHardwareOnlyBuiltInDecoder) {
    // FFmpeg's own "av1" decoder needs a hwaccel device Reliquary never sets
    // up; it opens and then fails on every frame.
    if (const AVCodec *codec =
            video_codec_support::find_software_decoder(AV_CODEC_ID_AV1)) {
        EXPECT_STRNE(codec->name, "av1");
    } else {
        EXPECT_THROW(
            (void) video_codec_support::require_software_decoder(
                AV_CODEC_ID_AV1),
            video_codec_support::UnsupportedVideoCodecError);
    }
}

TEST(VideoCodecSupport, UnsupportedCodecMessageNamesCodecAndRemedy) {
    const video_codec_support::UnsupportedVideoCodecError error("AV1");
    EXPECT_EQ(error.codec_name(), "AV1");
    const std::string message = error.what();
    EXPECT_NE(message.find("AV1"), std::string::npos) << message;
    EXPECT_NE(message.find("H.264 (avc1)"), std::string::npos) << message;
    EXPECT_EQ(video_codec_support::codec_display_name(AV_CODEC_ID_AV1), "AV1");
    EXPECT_EQ(video_codec_support::codec_display_name(AV_CODEC_ID_NONE),
              "an unknown codec");
}

TEST(VideoCodecSupport, StatusStringNamesUnsupportedCodec) {
    EXPECT_STREQ(ms_status_string(MS_ERR_UNSUPPORTED_CODEC),
                 "unsupported video codec");
}

TEST(VideoCodecSupport, DecodeReportsAv1AsUnsupportedCodecNotCorruption) {
    ASSERT_TRUE(std::filesystem::exists(av1_fixture()));
    const auto output = test_temp::unique_path("av1-decode", ".bin");
    const std::string input_text = av1_fixture().string();
    const std::string output_text = output.string();
    ms_decode_options_t options{};
    options.input_path = input_text.c_str();
    options.output_path = output_text.c_str();

    const ms_status_t status = ms_decode(&options, nullptr);
    if (has_software_av1_decoder()) {
        // A software decoder reads the frames; the clip is simply not a
        // Reliquary video, which is a different failure.
        EXPECT_NE(status, MS_ERR_UNSUPPORTED_CODEC);
    } else {
        ASSERT_EQ(status, MS_ERR_UNSUPPORTED_CODEC)
            << ms_status_string(status);
        const char *detail = ms_last_error_detail();
        ASSERT_NE(detail, nullptr);
        const std::string text(detail);
        EXPECT_NE(text.find("AV1"), std::string::npos) << text;
        EXPECT_NE(text.find("H.264 (avc1)"), std::string::npos) << text;
    }
    EXPECT_FALSE(std::filesystem::exists(output));
    std::error_code ignored;
    std::filesystem::remove(output, ignored);
}
