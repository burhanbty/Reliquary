// This file is part of yt-media-storage, a tool for encoding media.
// Copyright (C) 2026 Brandon Li <https://brandonli.me/>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <gtest/gtest.h>

#include "../include/media_storage.h"
#include "configuration.h"
#include "crypto.h"
#include "decoder.h"
#include "encoder.h"
#include "fast_local_format.h"
#include "integrity.h"
#include "test_temp_path.h"
#include "video_decoder.h"
#include "video_encoder.h"
#include "video_set.h"
#include "video_set_cli.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace {

Encoder::FileId legacy_constant_file_id() {
    Encoder::FileId id{};
    for (std::size_t i = 0; i < id.size(); ++i) {
        id[i] = static_cast<std::byte>(i);
    }
    return id;
}

class ScopedTempDir {
public:
    explicit ScopedTempDir(const std::string_view stem)
        : path_(test_temp::unique_path(stem, "")) {
        std::filesystem::create_directories(path_);
    }

    ~ScopedTempDir() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    [[nodiscard]] const std::filesystem::path &path() const { return path_; }

    [[nodiscard]] std::filesystem::path file(const std::string &name) const {
        return path_ / name;
    }

    ScopedTempDir(const ScopedTempDir &) = delete;
    ScopedTempDir &operator=(const ScopedTempDir &) = delete;

private:
    std::filesystem::path path_;
};

std::vector<std::byte> make_pattern(const std::size_t size,
                                    const uint8_t mul,
                                    const uint8_t add) {
    std::vector<std::byte> bytes(size);
    for (std::size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<std::byte>((i * mul + add) & 0xFFu);
    }
    return bytes;
}

void write_bytes(const std::filesystem::path &path,
                 const std::vector<std::byte> &bytes) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(out.is_open()) << path.string();
    out.write(reinterpret_cast<const char *>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    ASSERT_TRUE(out.good()) << path.string();
}

std::vector<std::byte> read_bytes(const std::filesystem::path &path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    EXPECT_TRUE(in.is_open()) << path.string();
    if (!in.is_open()) return {};
    const auto size = in.tellg();
    in.seekg(0);
    std::vector<std::byte> bytes(static_cast<std::size_t>(size));
    in.read(reinterpret_cast<char *>(bytes.data()), size);
    EXPECT_TRUE(in.good() || in.eof()) << path.string();
    return bytes;
}

ms_status_t encode_file_api(const std::filesystem::path &input,
                            const std::filesystem::path &output,
                            const bool encrypted,
                            const std::string &password,
                            const ms_encoding_mode_t mode = MS_ENCODING_MODE_RESILIENT) {
    const std::string input_str = input.string();
    const std::string output_str = output.string();
    ms_encode_options_t opts{};
    opts.input_path = input_str.c_str();
    opts.output_path = output_str.c_str();
    opts.encrypt = encrypted ? 1 : 0;
    opts.password = encrypted ? password.c_str() : nullptr;
    opts.password_len = encrypted ? password.size() : 0;
    opts.encoding_mode = mode;
    ms_encoding_estimate_t estimate{};
    const ms_status_t est_status = ms_estimate_encode(&opts, 0, &estimate);
    if (est_status != MS_OK) return est_status;
    opts.preflight_estimate = &estimate;
    return ms_encode(&opts, nullptr);
}

ms_status_t decode_file_api(const std::filesystem::path &video,
                            const std::filesystem::path &output,
                            const std::string &password = {}) {
    const std::string video_str = video.string();
    const std::string output_str = output.string();
    ms_decode_options_t opts{};
    opts.input_path = video_str.c_str();
    opts.output_path = output_str.c_str();
    opts.password = password.empty() ? nullptr : password.c_str();
    opts.password_len = password.size();
    return ms_decode(&opts, nullptr);
}

struct ExtractedRawVideo {
    Decoder::FileId file_id{};
    bool has_file_id = false;
    bool encrypted = false;
    std::vector<std::byte> chunk0;
    std::vector<std::vector<std::byte>> all_packets;
};

ExtractedRawVideo extract_raw_video(const std::filesystem::path &video_path) {
    ExtractedRawVideo info;
    VideoDecoder vdec(video_path.string());
    Decoder decoder;
    while (!vdec.is_eof()) {
        auto frame_packets = vdec.decode_next_frame();
        for (auto &pkt : frame_packets) {
            info.all_packets.push_back(pkt);
            (void) decoder.process_packet(
                std::span<const std::byte>(pkt.data(), pkt.size()), false);
        }
    }
    if (const auto id = decoder.file_id()) {
        info.file_id = *id;
        info.has_file_id = true;
    }
    info.encrypted = decoder.is_encrypted();
    if (const auto chunk = decoder.get_chunk_data(0)) {
        info.chunk0 = *chunk;
    }
    return info;
}

int run_video_set_cli(std::vector<std::string> args) {
    std::vector<char *> argv;
    argv.reserve(args.size());
    for (auto &arg : args) {
        argv.push_back(arg.data());
    }
    return video_set_cli::run(static_cast<int>(argv.size()), argv.data());
}

} // namespace

TEST(RandomFileId, MakeEncodingFileIdGeneratesDistinctNonLegacyIds) {
    const auto legacy = legacy_constant_file_id();
    const Encoder::FileId all_zero{};
    std::set<Encoder::FileId> seen;
    constexpr std::size_t kSamples = 16;
    for (std::size_t i = 0; i < kSamples; ++i) {
        const auto id = make_encoding_file_id();
        EXPECT_NE(id, legacy);
        EXPECT_NE(id, all_zero);
        seen.insert(id);
    }
    EXPECT_EQ(seen.size(), kSamples);
}

TEST(RandomFileId, SameInputSamePasswordProducesDistinctIdsAndCiphertext) {
    const ScopedTempDir dir("vsx-fid-same");
    const auto input = dir.file("input.bin");
    const auto video_a = dir.file("a.mkv");
    const auto video_b = dir.file("b.mkv");
    const auto restored_a = dir.file("restored_a.bin");
    const auto restored_b = dir.file("restored_b.bin");

    const auto plain = make_pattern(30000, 131, 17);
    write_bytes(input, plain);
    const std::string password = "same-password-test";

    ASSERT_EQ(encode_file_api(input, video_a, true, password), MS_OK)
        << ms_last_error_detail();
    ASSERT_EQ(encode_file_api(input, video_b, true, password), MS_OK)
        << ms_last_error_detail();

    const auto raw_a = extract_raw_video(video_a);
    const auto raw_b = extract_raw_video(video_b);
    ASSERT_TRUE(raw_a.has_file_id);
    ASSERT_TRUE(raw_b.has_file_id);
    ASSERT_TRUE(raw_a.encrypted);
    ASSERT_TRUE(raw_b.encrypted);

    EXPECT_NE(raw_a.file_id, legacy_constant_file_id());
    EXPECT_NE(raw_b.file_id, legacy_constant_file_id());
    EXPECT_NE(raw_a.file_id, raw_b.file_id);

    const std::size_t expected_chunk_len =
        CRYPTO_PLAIN_SIZE_HEADER + plain.size() + CRYPTO_AEAD_TAG_BYTES;
    ASSERT_EQ(raw_a.chunk0.size(), expected_chunk_len);
    ASSERT_EQ(raw_b.chunk0.size(), expected_chunk_len);

    const std::vector<std::byte> cipher_a(
        raw_a.chunk0.begin() + CRYPTO_PLAIN_SIZE_HEADER, raw_a.chunk0.end());
    const std::vector<std::byte> cipher_b(
        raw_b.chunk0.begin() + CRYPTO_PLAIN_SIZE_HEADER, raw_b.chunk0.end());
    EXPECT_NE(cipher_a, cipher_b);

    ASSERT_EQ(decode_file_api(video_a, restored_a, password), MS_OK)
        << ms_last_error_detail();
    ASSERT_EQ(decode_file_api(video_b, restored_b, password), MS_OK)
        << ms_last_error_detail();
    EXPECT_EQ(read_bytes(restored_a), plain);
    EXPECT_EQ(read_bytes(restored_b), plain);
}

TEST(RandomFileId, DifferentInputsSamePasswordDoNotReuseKeystream) {
    const ScopedTempDir dir("vsx-fid-xor");
    const auto input_a = dir.file("a.bin");
    const auto input_b = dir.file("b.bin");
    const auto video_a = dir.file("a.mkv");
    const auto video_b = dir.file("b.mkv");

    constexpr std::size_t kSize = 30000;
    const auto plain_a = make_pattern(kSize, 131, 17);
    const auto plain_b = make_pattern(kSize, 73, 91);
    ASSERT_NE(plain_a, plain_b);
    write_bytes(input_a, plain_a);
    write_bytes(input_b, plain_b);

    const std::string password = "shared-keystream-probe-password";
    ASSERT_EQ(encode_file_api(input_a, video_a, true, password), MS_OK)
        << ms_last_error_detail();
    ASSERT_EQ(encode_file_api(input_b, video_b, true, password), MS_OK)
        << ms_last_error_detail();

    const auto raw_a = extract_raw_video(video_a);
    const auto raw_b = extract_raw_video(video_b);
    ASSERT_TRUE(raw_a.has_file_id);
    ASSERT_TRUE(raw_b.has_file_id);
    EXPECT_NE(raw_a.file_id, raw_b.file_id);

    const std::size_t expected_chunk_len =
        CRYPTO_PLAIN_SIZE_HEADER + kSize + CRYPTO_AEAD_TAG_BYTES;
    ASSERT_EQ(raw_a.chunk0.size(), expected_chunk_len);
    ASSERT_EQ(raw_b.chunk0.size(), expected_chunk_len);

    std::vector<std::byte> cipher_xor(kSize);
    std::vector<std::byte> plain_xor(kSize);
    std::size_t matching_bytes = 0;
    for (std::size_t i = 0; i < kSize; ++i) {
        const std::byte ca = raw_a.chunk0[CRYPTO_PLAIN_SIZE_HEADER + i];
        const std::byte cb = raw_b.chunk0[CRYPTO_PLAIN_SIZE_HEADER + i];
        cipher_xor[i] = ca ^ cb;
        plain_xor[i] = plain_a[i] ^ plain_b[i];
        if (cipher_xor[i] == plain_xor[i]) {
            ++matching_bytes;
        }
    }

    EXPECT_NE(cipher_xor, plain_xor);
    // Independent random streams agree at ~1/256 (~117/30000) positions;
    // keystream reuse agrees at all 30000/30000 positions.
    EXPECT_LT(matching_bytes, 1000u);
}

TEST(RandomFileId, EncryptedStreamEncodeProducesDistinctIdsAndCiphertext) {
    const ScopedTempDir dir("vsx-fid-stream");
    const auto input = dir.file("input.bin");
    const auto stream_a = dir.file("a.flv");
    const auto stream_b = dir.file("b.flv");

    const auto plain = make_pattern(16384, 53, 7);
    write_bytes(input, plain);
    const std::string password = "stream-password";

    const auto run_stream = [&](const std::filesystem::path &flv) {
        const std::string in_str = input.string();
        const std::string url_str = flv.string();
        ms_stream_encode_options_t opts{};
        opts.input_path = in_str.c_str();
        opts.stream_url = url_str.c_str();
        opts.encrypt = 1;
        opts.password = password.c_str();
        opts.password_len = password.size();
        opts.bitrate_kbps = 8000;
        opts.width = 1920;
        opts.height = 1080;
        opts.fps = 30;
        return ms_stream_encode(&opts, nullptr);
    };

    ASSERT_EQ(run_stream(stream_a), MS_OK);
    ASSERT_EQ(run_stream(stream_b), MS_OK);

    const auto raw_a = extract_raw_video(stream_a);
    const auto raw_b = extract_raw_video(stream_b);
    ASSERT_TRUE(raw_a.has_file_id);
    ASSERT_TRUE(raw_b.has_file_id);
    EXPECT_NE(raw_a.file_id, legacy_constant_file_id());
    EXPECT_NE(raw_b.file_id, legacy_constant_file_id());
    EXPECT_NE(raw_a.file_id, raw_b.file_id);
    ASSERT_FALSE(raw_a.chunk0.empty());
    ASSERT_FALSE(raw_b.chunk0.empty());
    EXPECT_NE(raw_a.chunk0, raw_b.chunk0);
}

TEST(RandomFileId, EncryptedMultiPartVideoSetHasDistinctFileIdsAndRecoversExact) {
    const ScopedTempDir dir("vsx-fid-vset");
    const auto source = dir.file("source.bin");
    const auto sets_root = dir.file("sets");
    const auto recovered_dir = dir.file("recovered");
    std::filesystem::create_directories(sets_root);

    // 1 MiB with high-capacity and 1s target duration yields 3+ Video Set parts.
    const auto plain = make_pattern(1024 * 1024, 97, 29);
    write_bytes(source, plain);
    const auto source_sha = video_set::sha256_file(source);
    const std::string password = "video-set-password";

    const int encode_rc = run_video_set_cli({
        "media_storage", "set-encode",
        source.string(), sets_root.string(),
        "--reliability-profile", "high-capacity",
        "--target-duration-seconds", "1",
        "--max-video-size-mib", "0",
        "--password", password
    });
    ASSERT_EQ(encode_rc, 0);

    std::filesystem::path set_dir;
    for (const auto &entry : std::filesystem::directory_iterator(sets_root)) {
        if (entry.is_directory() &&
            std::filesystem::exists(entry.path() / "set_manifest.json")) {
            set_dir = entry.path();
            break;
        }
    }
    ASSERT_FALSE(set_dir.empty());

    std::vector<std::filesystem::path> part_videos;
    for (const auto &entry :
         std::filesystem::directory_iterator(set_dir / "videos")) {
        if (entry.is_regular_file() && entry.path().extension() == ".mkv") {
            part_videos.push_back(entry.path());
        }
    }
    std::sort(part_videos.begin(), part_videos.end());
    ASSERT_GE(part_videos.size(), 2u);

    std::set<Decoder::FileId> unique_ids;
    for (const auto &part_video : part_videos) {
        const auto raw = extract_raw_video(part_video);
        ASSERT_TRUE(raw.has_file_id) << part_video.string();
        ASSERT_TRUE(raw.encrypted) << part_video.string();
        EXPECT_NE(raw.file_id, legacy_constant_file_id()) << part_video.string();
        unique_ids.insert(raw.file_id);
    }
    EXPECT_EQ(unique_ids.size(), part_videos.size());

    const int recover_rc = run_video_set_cli({
        "media_storage", "set-recover",
        (set_dir / "videos").string(), recovered_dir.string(),
        "--password", password
    });
    ASSERT_EQ(recover_rc, 0);

    const auto recovered = recovered_dir / "source.bin";
    ASSERT_TRUE(std::filesystem::exists(recovered));
    EXPECT_EQ(video_set::sha256_file(recovered), source_sha);
    EXPECT_EQ(read_bytes(recovered), plain);
}

TEST(RandomFileId, FastLocalEncryptedGetsRandomIdAndRoundTrips) {
    const ScopedTempDir dir("vsx-fid-fl");
    const auto input_a = dir.file("a.bin");
    const auto input_b = dir.file("b.bin");
    const auto video_a1 = dir.file("a1.mkv");
    const auto video_a2 = dir.file("a2.mkv");
    const auto video_b = dir.file("b.mkv");
    const auto restored = dir.file("restored.bin");

    constexpr std::size_t kSize = 65536;
    const auto plain_a = make_pattern(kSize, 131, 17);
    const auto plain_b = make_pattern(kSize, 59, 103);
    write_bytes(input_a, plain_a);
    write_bytes(input_b, plain_b);
    const std::string password = "fast-local-password";

    ASSERT_EQ(encode_file_api(input_a, video_a1, true, password,
                              MS_ENCODING_MODE_FAST_LOCAL),
              MS_OK) << ms_last_error_detail();
    ASSERT_EQ(encode_file_api(input_a, video_a2, true, password,
                              MS_ENCODING_MODE_FAST_LOCAL),
              MS_OK) << ms_last_error_detail();
    ASSERT_EQ(encode_file_api(input_b, video_b, true, password,
                              MS_ENCODING_MODE_FAST_LOCAL),
              MS_OK) << ms_last_error_detail();

    auto read_fast_local_frame0 = [](const std::filesystem::path &mkv) {
        VideoDecoder vdec(mkv.string());
        std::vector<std::byte> frame;
        EXPECT_TRUE(vdec.decode_next_gray8_frame(frame));
        EXPECT_EQ(frame.size(), FAST_LOCAL_FRAME_BYTES);
        return frame;
    };

    const auto frame_a1 = read_fast_local_frame0(video_a1);
    const auto frame_a2 = read_fast_local_frame0(video_a2);
    const auto frame_b = read_fast_local_frame0(video_b);

    const auto hdr_a1 = deserialize_fast_local_file_header(frame_a1);
    const auto hdr_a2 = deserialize_fast_local_file_header(frame_a2);
    const auto hdr_b = deserialize_fast_local_file_header(frame_b);

    const std::array<std::byte, 16> all_zero{};
    EXPECT_NE(hdr_a1.file_id, legacy_constant_file_id());
    EXPECT_NE(hdr_a2.file_id, legacy_constant_file_id());
    EXPECT_NE(hdr_b.file_id, legacy_constant_file_id());
    EXPECT_NE(hdr_a1.file_id, all_zero);
    EXPECT_NE(hdr_a2.file_id, all_zero);
    EXPECT_NE(hdr_a1.file_id, hdr_a2.file_id);
    EXPECT_NE(hdr_a1.file_id, hdr_b.file_id);

    const auto fhdr_a1 = deserialize_fast_local_frame_header(
        std::span<const std::byte>(frame_a1).subspan(
            FAST_LOCAL_FILE_HEADER_SIZE, FAST_LOCAL_FRAME_HEADER_SIZE));
    const auto fhdr_a2 = deserialize_fast_local_frame_header(
        std::span<const std::byte>(frame_a2).subspan(
            FAST_LOCAL_FILE_HEADER_SIZE, FAST_LOCAL_FRAME_HEADER_SIZE));
    const auto fhdr_b = deserialize_fast_local_frame_header(
        std::span<const std::byte>(frame_b).subspan(
            FAST_LOCAL_FILE_HEADER_SIZE, FAST_LOCAL_FRAME_HEADER_SIZE));

    const std::size_t expected_payload_len =
        CRYPTO_PLAIN_SIZE_HEADER + kSize + CRYPTO_AEAD_TAG_BYTES;
    ASSERT_EQ(fhdr_a1.payload_length, expected_payload_len);
    ASSERT_EQ(fhdr_a2.payload_length, expected_payload_len);
    ASSERT_EQ(fhdr_b.payload_length, expected_payload_len);

    const auto payload_a1 = std::span<const std::byte>(frame_a1).subspan(
        FAST_LOCAL_RESERVED_PREFIX + CRYPTO_PLAIN_SIZE_HEADER, kSize);
    const auto payload_a2 = std::span<const std::byte>(frame_a2).subspan(
        FAST_LOCAL_RESERVED_PREFIX + CRYPTO_PLAIN_SIZE_HEADER, kSize);
    const auto payload_b = std::span<const std::byte>(frame_b).subspan(
        FAST_LOCAL_RESERVED_PREFIX + CRYPTO_PLAIN_SIZE_HEADER, kSize);
    EXPECT_FALSE(std::equal(payload_a1.begin(), payload_a1.end(), payload_a2.begin()));

    std::size_t xor_matches = 0;
    for (std::size_t i = 0; i < kSize; ++i) {
        if ((payload_a1[i] ^ payload_b[i]) == (plain_a[i] ^ plain_b[i])) {
            ++xor_matches;
        }
    }
    EXPECT_LT(xor_matches, 2000u);

    EXPECT_EQ(decode_file_api(video_a1, restored, "wrong-password"), MS_ERR_CRYPTO);
    ASSERT_EQ(decode_file_api(video_a1, restored, password), MS_OK)
        << ms_last_error_detail();
    EXPECT_EQ(read_bytes(restored), plain_a);
}

TEST(RandomFileId, BackwardCompatibilityLegacyConstantFileIdDecodes) {
    const ScopedTempDir dir("vsx-fid-compat");
    const auto legacy_id = legacy_constant_file_id();
    const auto plain = make_pattern(16384, 37, 11);
    const std::string password = "legacy-compat-password";
    const std::span<const std::byte> pw_span(
        reinterpret_cast<const std::byte *>(password.data()), password.size());

    // 1. Legacy constant-id unencrypted Resilient video.
    {
        const auto video = dir.file("legacy_plain.mkv");
        const auto restored = dir.file("legacy_plain.bin");
        const Encoder encoder(legacy_id);
        auto [packets, manifest] = encoder.encode_chunk(0, plain, true, false);
        {
            VideoEncoder venc(video.string());
            venc.encode_packets(packets);
            venc.finalize();
        }
        const auto raw = extract_raw_video(video);
        ASSERT_TRUE(raw.has_file_id);
        EXPECT_EQ(raw.file_id, legacy_id);
        EXPECT_FALSE(raw.encrypted);

        ASSERT_EQ(decode_file_api(video, restored), MS_OK)
            << ms_last_error_detail();
        EXPECT_EQ(read_bytes(restored), plain);
    }

    // 2. Legacy constant-id encrypted Resilient video.
    {
        const auto video = dir.file("legacy_enc.mkv");
        const auto restored = dir.file("legacy_enc.bin");
        auto key = derive_key(pw_span, legacy_id);
        const auto encrypted = encrypt_chunk(plain, key, legacy_id, 0);
        secure_zero(key);

        const Encoder encoder(legacy_id);
        auto [packets, manifest] = encoder.encode_chunk(0, encrypted, true, true);
        {
            VideoEncoder venc(video.string());
            venc.encode_packets(packets);
            venc.finalize();
        }
        const auto raw = extract_raw_video(video);
        ASSERT_TRUE(raw.has_file_id);
        EXPECT_EQ(raw.file_id, legacy_id);
        EXPECT_TRUE(raw.encrypted);

        ASSERT_EQ(decode_file_api(video, restored, password), MS_OK)
            << ms_last_error_detail();
        EXPECT_EQ(read_bytes(restored), plain);
    }

    // 3. Legacy constant-id encrypted Fast Local video.
    {
        const auto video = dir.file("legacy_fl_enc.mkv");
        const auto restored = dir.file("legacy_fl_enc.bin");
        auto key = derive_key(pw_span, legacy_id);
        const auto encrypted = encrypt_chunk(plain, key, legacy_id, 0);
        secure_zero(key);

        FastLocalFileHeader file_header;
        file_header.flags = FastLocalEncrypted;
        file_header.original_size = plain.size();
        file_header.total_frames = 1;
        file_header.plain_frame_capacity = fast_local_plain_capacity(true);
        file_header.file_id = legacy_id;
        file_header.original_sha256 = sha256(plain);

        FastLocalFrameHeader frame_header;
        frame_header.flags = FastLocalEncrypted;
        frame_header.frame_index = 0;
        frame_header.total_frames = 1;
        frame_header.payload_length = static_cast<uint32_t>(encrypted.size());
        frame_header.plain_length = static_cast<uint32_t>(plain.size());
        frame_header.payload_checksum = crc32c(encrypted);

        const auto ser_file = serialize_fast_local_file_header(file_header);
        const auto ser_frame = serialize_fast_local_frame_header(frame_header);
        std::vector<std::byte> frame(FAST_LOCAL_FRAME_BYTES, std::byte{0});
        std::copy(ser_file.begin(), ser_file.end(), frame.begin());
        std::copy(ser_frame.begin(), ser_frame.end(),
                  frame.begin() + FAST_LOCAL_FILE_HEADER_SIZE);
        std::copy(encrypted.begin(), encrypted.end(),
                  frame.begin() + FAST_LOCAL_RESERVED_PREFIX);
        {
            VideoEncoder venc(video.string());
            venc.encode_gray8_frame(frame);
            venc.finalize();
        }

        ASSERT_EQ(decode_file_api(video, restored, password), MS_OK)
            << ms_last_error_detail();
        EXPECT_EQ(read_bytes(restored), plain);
    }
}

TEST(RandomFileId, DecoderRejectsMixedPacketsFromTwoRealEncodes) {
    const ScopedTempDir dir("vsx-fid-mix");
    const auto input_a = dir.file("a.bin");
    const auto input_b = dir.file("b.bin");
    const auto video_a = dir.file("a.mkv");
    const auto video_b = dir.file("b.mkv");

    // Two-chunk inputs so mixing chunk 0 from file A with chunk 1 from file B
    // would splice a corrupted 2-chunk output if file_ids collided.
    constexpr std::size_t kSize = CHUNK_SIZE_BYTES + 4096;
    write_bytes(input_a, make_pattern(kSize, 131, 17));
    write_bytes(input_b, make_pattern(kSize, 73, 91));

    ASSERT_EQ(encode_file_api(input_a, video_a, false, {},
                              MS_ENCODING_MODE_HIGH_CAPACITY),
              MS_OK) << ms_last_error_detail();
    ASSERT_EQ(encode_file_api(input_b, video_b, false, {},
                              MS_ENCODING_MODE_HIGH_CAPACITY),
              MS_OK) << ms_last_error_detail();

    auto collect_chunk_packets = [](const std::filesystem::path &mkv,
                                    const uint32_t wanted_chunk) {
        VideoDecoder vdec(mkv.string());
        std::vector<std::vector<std::byte>> matching;
        while (!vdec.is_eof()) {
            for (auto &pkt : vdec.decode_next_frame()) {
                if (pkt.size() < HEADER_SIZE_V2) continue;
                uint32_t chunk_index = 0;
                std::memcpy(&chunk_index, pkt.data() + CHUNK_INDEX_OFF,
                            sizeof(chunk_index));
                if (chunk_index == wanted_chunk) {
                    matching.push_back(std::move(pkt));
                }
            }
        }
        return matching;
    };

    const auto a_chunk0 = collect_chunk_packets(video_a, 0);
    const auto b_chunk1 = collect_chunk_packets(video_b, 1);
    ASSERT_FALSE(a_chunk0.empty());
    ASSERT_FALSE(b_chunk1.empty());

    Decoder decoder;
    for (const auto &pkt : a_chunk0) {
        (void) decoder.process_packet(
            std::span<const std::byte>(pkt.data(), pkt.size()), false);
    }
    ASSERT_TRUE(decoder.is_chunk_complete(0));
    ASSERT_EQ(decoder.rejected_packets(), 0u);

    for (const auto &pkt : b_chunk1) {
        EXPECT_FALSE(decoder.process_packet(
            std::span<const std::byte>(pkt.data(), pkt.size()), false).has_value());
    }

    EXPECT_EQ(decoder.rejected_packets(), b_chunk1.size());
    EXPECT_FALSE(decoder.is_chunk_complete(1));
    EXPECT_FALSE(decoder.expected_chunk_count().has_value());
    EXPECT_FALSE(decoder.assemble_file(2).has_value());
}
