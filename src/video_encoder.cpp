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

#include "video_encoder.h"
#include "configuration.h"
#include "dct_common.h"
#include "performance_profiler.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
    // Name the path in open failures: "encoding failed" alone gave users no
    // hint that, e.g., a folder name could not be opened.
    std::string path_error(const char *what, const std::string &path,
                           const int code) {
        char reason[AV_ERROR_MAX_STRING_SIZE] = {};
        av_strerror(code, reason, sizeof(reason));
        return std::string(what) + ": " + path + " (" + reason + ")";
    }
}

FrameLayout compute_frame_layout() {
    return compute_frame_layout(FRAME_WIDTH, FRAME_HEIGHT);
}

FrameLayout compute_frame_layout(const int width, const int height) {
    return compute_frame_layout(width, height, 8, BITS_PER_BLOCK);
}

FrameLayout compute_frame_layout(const int width, const int height,
                                 const int block_size,
                                 const int bits_per_symbol) {
    FrameLayout layout{};
    layout.frame_width = width;
    layout.frame_height = height;
    layout.blocks_per_row = width / block_size;
    layout.blocks_per_col = height / block_size;
    layout.total_blocks = layout.blocks_per_row * layout.blocks_per_col;
    layout.bits_per_frame = layout.total_blocks * bits_per_symbol;
    layout.bytes_per_frame = layout.bits_per_frame / 8;
    return layout;
}

ResilientVideoConfig resilient_video_config_for_mode(
    const EncodingMode mode) {
    ResilientVideoConfig config;
    if (mode == EncodingMode::HighCapacity) {
        config.width = 1920;
        config.height = 1080;
        config.block_size = 4;
        config.bits_per_symbol = 1;
        config.signal_strength = COEFFICIENT_STRENGTH;
    }
    return config;
}

namespace {
    using DynamicPatterns = std::array<std::vector<uint8_t>, 2>;

    const DynamicPatterns &four_by_four_patterns(
        const double signal_strength) {
        static const DynamicPatterns production = [] {
            DynamicPatterns result;
            constexpr int n = 4;
            constexpr double pi = 3.14159265358979323846;
            for (int symbol = 0; symbol < 2; ++symbol) {
                auto &pixels = result[static_cast<std::size_t>(symbol)];
                pixels.resize(n * n);
                const double coefficient =
                    symbol == 0 ? -COEFFICIENT_STRENGTH
                                : COEFFICIENT_STRENGTH;
                for (int y = 0; y < n; ++y) {
                    for (int x = 0; x < n; ++x) {
                        const double value = 128.0 +
                            (2.0 / n) * std::sqrt(0.5) * coefficient *
                            std::cos((2.0 * x + 1.0) * pi / (2.0 * n));
                        pixels[static_cast<std::size_t>(y * n + x)] =
                            static_cast<uint8_t>(
                                std::clamp(value, 0.0, 255.0));
                    }
                }
            }
            return result;
        }();
        if (std::abs(signal_strength - COEFFICIENT_STRENGTH) > 0.0001)
            throw std::invalid_argument(
                "unsupported High Capacity signal strength");
        return production;
    }
}

std::size_t max_packet_bytes_per_frame() {
    return static_cast<std::size_t>(compute_frame_layout().bytes_per_frame);
}

VideoEncoder::VideoEncoder(const std::string &output_path,
                           PerformanceProfiler *profiler)
    : VideoEncoder(output_path, ResilientVideoConfig{}, profiler) {
}

VideoEncoder::VideoEncoder(const std::string &output_path,
                           const ResilientVideoConfig &config,
                           PerformanceProfiler *profiler)
    : profiler_(profiler), config_(config) {
    if (!config_.valid()) {
        throw std::invalid_argument("Invalid resilient video configuration");
    }
    try {
        init_encoder(output_path);
    } catch (...) {
        cleanup();
        throw;
    }
}

VideoEncoder::~VideoEncoder() {
    if (!finalized) {
        try { finalize(); } catch (...) {
        }
    }
    cleanup();
}

void VideoEncoder::cleanup() noexcept {
    if (av_packet) av_packet_free(&av_packet);
    if (frame) av_frame_free(&frame);
    if (codec_ctx) avcodec_free_context(&codec_ctx);
    if (format_ctx) {
        if (format_ctx->pb) avio_closep(&format_ctx->pb);
        avformat_free_context(format_ctx);
        format_ctx = nullptr;
    }
}

void VideoEncoder::init_encoder(const std::string &output_path) {
    int ret = 0;
    {
        ScopedTimer timer(profiler_, PerformanceStage::MuxDiskWrite);
        ret = avformat_alloc_output_context2(&format_ctx, nullptr, nullptr, output_path.c_str());
    }
    if (ret < 0 || !format_ctx) {
        throw std::runtime_error(path_error(
            "could not create output video", output_path,
            ret < 0 ? ret : AVERROR(ENOMEM)));
    }

    const AVCodec *codec =
        avcodec_find_encoder_by_name(config_.codec.c_str());
    if (!codec) {
        throw std::runtime_error(
            "Failed to find encoder: " + config_.codec);
    }

    stream = avformat_new_stream(format_ctx, nullptr);
    if (!stream) {
        throw std::runtime_error("Failed to create stream");
    }

    codec_ctx = avcodec_alloc_context3(codec);
    if (!codec_ctx) {
        throw std::runtime_error("Failed to allocate codec context");
    }

    codec_ctx->width = config_.width;
    codec_ctx->height = config_.height;
    codec_ctx->time_base = {1, config_.fps};
    codec_ctx->framerate = {config_.fps, 1};
    codec_ctx->gop_size = config_.fps;
    codec_ctx->max_b_frames = 0;
    codec_ctx->pix_fmt = AV_PIX_FMT_GRAY8;
    codec_ctx->thread_count = 0;
    codec_ctx->thread_type = FF_THREAD_SLICE;

    if (format_ctx->oformat->flags & AVFMT_GLOBALHEADER) {
        codec_ctx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    {
        ScopedTimer timer(profiler_, PerformanceStage::FfmpegEncode);
        ret = avcodec_open2(codec_ctx, codec, nullptr);
    }
    if (ret < 0) {
        char error_buffer[256];
        av_strerror(ret, error_buffer, sizeof(error_buffer));
        throw std::runtime_error(std::string("Failed to open codec: ") + error_buffer);
    }

    ret = avcodec_parameters_from_context(stream->codecpar, codec_ctx);
    if (ret < 0) {
        throw std::runtime_error("Failed to copy codec parameters");
    }

    stream->time_base = codec_ctx->time_base;

    frame = av_frame_alloc();
    if (!frame) {
        throw std::runtime_error("Failed to allocate frame");
    }

    frame->format = codec_ctx->pix_fmt;
    frame->width = codec_ctx->width;
    frame->height = codec_ctx->height;

    ret = av_frame_get_buffer(frame, 0);
    if (ret < 0) {
        throw std::runtime_error("Failed to allocate frame buffer");
    }

    av_packet = av_packet_alloc();
    if (!av_packet) {
        throw std::runtime_error("Failed to allocate packet");
    }

    layout_ = compute_frame_layout(
        config_.width, config_.height, config_.block_size,
        config_.bits_per_symbol);
    frame_data_buffer.reserve(layout_.bytes_per_frame);

    {
        ScopedTimer timer(profiler_, PerformanceStage::MuxDiskWrite);
        ret = avio_open(&format_ctx->pb, output_path.c_str(), AVIO_FLAG_WRITE);
    }
    if (ret < 0) {
        throw std::runtime_error(path_error(
            "could not open output video for writing", output_path, ret));
    }

    {
        ScopedTimer timer(profiler_, PerformanceStage::MuxDiskWrite);
        ret = avformat_write_header(format_ctx, nullptr);
    }
    if (ret < 0) {
        throw std::runtime_error("Failed to write header");
    }
    if (const int64_t position = avio_tell(format_ctx->pb); position >= 0) {
        statistics_.container_header_bytes =
            static_cast<uint64_t>(position);
    }
}

int VideoEncoder::packets_per_frame() {
    return packets_per_frame(ResilientVideoConfig{});
}

int VideoEncoder::packets_per_frame(
    const ResilientVideoConfig &config) {
    if (!config.valid()) return 0;
    const auto layout =
        compute_frame_layout(config.width, config.height,
                             config.block_size,
                             config.bits_per_symbol);
    constexpr std::size_t packet_size = HEADER_SIZE_V2 + SYMBOL_SIZE_BYTES;
    return static_cast<int>(layout.bytes_per_frame / packet_size);
}

void VideoEncoder::embed_data_in_frame(const std::vector<std::byte> &data) const {
#if defined(__APPLE__) && defined(_OPENMP)
    const auto &blocks = get_precomputed_blocks(); // avoid structured bindings on Apple OpenMP
    const auto &patterns = blocks.patterns;
#else
    const auto &patterns = get_precomputed_blocks().patterns;
#endif
    const auto *dynamic_patterns = config_.block_size == 4
        ? &four_by_four_patterns(config_.signal_strength)
        : nullptr;

    av_frame_make_writable(frame);

    const std::size_t total_bits = data.size() * 8;
    const int total_blocks = layout_.blocks_per_row * layout_.blocks_per_col;
    const int active_blocks = static_cast<int>(
        std::min(static_cast<std::size_t>(total_blocks),
                 (total_bits + config_.bits_per_symbol - 1) /
                     config_.bits_per_symbol));
    const auto *src = reinterpret_cast<const uint8_t *>(data.data());
    const int blocks_per_row = layout_.blocks_per_row;

    uint8_t *dst_base = frame->data[0];
    const int dst_stride = frame->linesize[0];
    for (int y = 0; y < config_.height; ++y)
        std::memset(
            dst_base + y * dst_stride, 128,
            static_cast<std::size_t>(config_.width));

#pragma omp parallel for schedule(static)
    for (int block_idx = 0; block_idx < active_blocks; ++block_idx) {
        const int block_row = block_idx / blocks_per_row;
        const int block_col = block_idx % blocks_per_row;
        const int base_x = block_col * config_.block_size;
        const int base_y = block_row * config_.block_size;

        const std::size_t bit_start =
            static_cast<std::size_t>(block_idx) *
            config_.bits_per_symbol;
        const std::size_t bit_end = std::min(
            bit_start + config_.bits_per_symbol, total_bits);

        int pattern = 0;
        for (std::size_t bit_index = bit_start; bit_index < bit_end; ++bit_index) {
            const std::size_t byte_idx = bit_index / 8;
            const int bit_pos = 7 - static_cast<int>(bit_index % 8);
            const int bit = (src[byte_idx] >> bit_pos) & 1;
            pattern = (pattern << 1) | bit;
        }

        const int bits_extracted = static_cast<int>(bit_end - bit_start);
        pattern <<= (config_.bits_per_symbol - bits_extracted);

        for (int y = 0; y < config_.block_size; ++y) {
            if (dynamic_patterns) {
                const auto &block = (*dynamic_patterns)[pattern];
                std::memcpy(
                    dst_base + (base_y + y) * dst_stride + base_x,
                    block.data() +
                        static_cast<std::size_t>(y) * config_.block_size,
                    static_cast<std::size_t>(config_.block_size));
            } else {
                const auto &block = patterns[pattern];
                std::memcpy(
                    dst_base + (base_y + y) * dst_stride + base_x,
                    block[y], 8);
            }
        }
    }
}

void VideoEncoder::encode_frame() {
    int ret = 0;
    {
        ScopedTimer timer(profiler_, PerformanceStage::FfmpegEncode);
        ret = av_frame_make_writable(frame);
    }
    if (ret < 0) {
        throw std::runtime_error("Frame not writable");
    }

    frame->pts = frame_index++;

    {
        ScopedTimer timer(profiler_, PerformanceStage::FfmpegEncode);
        ret = avcodec_send_frame(codec_ctx, frame);
    }
    if (ret < 0) {
        throw std::runtime_error("Error sending frame");
    }

    while (true) {
        {
            ScopedTimer timer(profiler_, PerformanceStage::FfmpegEncode);
            ret = avcodec_receive_packet(codec_ctx, av_packet);
        }
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            break;
        }
        if (ret < 0) {
            throw std::runtime_error("Error receiving packet");
        }

        write_encoded_packet();
    }
}

void VideoEncoder::add_packet(const Packet &packet) {
    if (finalized) {
        throw std::runtime_error("Encoder already finalized");
    }

    if (const auto max_bytes = static_cast<std::size_t>(layout_.bytes_per_frame);
        frame_data_buffer.size() + packet.bytes.size() > max_bytes) {
        flush_frame_buffer();
    }

    {
        ScopedTimer timer(profiler_, PerformanceStage::PacketToFrame);
        frame_data_buffer.insert(frame_data_buffer.end(),
                                 packet.bytes.begin(),
                                 packet.bytes.end());
    }
}

void VideoEncoder::encode_packets(const std::vector<Packet> &packets) {
    for (const auto &pkt: packets) {
        add_packet(pkt);
    }
}

void VideoEncoder::flush_frame_buffer() {
    if (frame_data_buffer.empty()) return;

    {
        ScopedTimer timer(profiler_, PerformanceStage::PacketToFrame);
        embed_data_in_frame(frame_data_buffer);
    }
    encode_frame();
    frame_data_buffer.clear();
}

void VideoEncoder::write_encoded_packet() {
    if (av_packet->size < 0) {
        throw std::runtime_error("Encoder returned an invalid packet size");
    }
    statistics_.encoded_packet_bytes.push_back(
        static_cast<uint64_t>(av_packet->size));
    if (config_.explicit_frame_duration &&
        av_packet->duration <= 0)
        av_packet->duration = 1;
    av_packet_rescale_ts(
        av_packet, codec_ctx->time_base, stream->time_base);
    av_packet->stream_index = stream->index;

    int ret = 0;
    {
        ScopedTimer timer(profiler_, PerformanceStage::MuxDiskWrite);
        ret = av_interleaved_write_frame(format_ctx, av_packet);
    }
    av_packet_unref(av_packet);
    if (ret < 0) {
        throw std::runtime_error("Error writing frame");
    }
}

void VideoEncoder::encode_gray8_frame(
    const std::span<const std::byte> pixels) {
    if (finalized) {
        throw std::runtime_error("Encoder already finalized");
    }
    if (!frame_data_buffer.empty()) {
        throw std::runtime_error(
            "cannot mix resilient packets and raw Fast Local frames");
    }
    if (pixels.size() != gray8_frame_bytes()) {
        throw std::invalid_argument("invalid GRAY8 frame byte count");
    }
    {
        ScopedTimer timer(profiler_, PerformanceStage::PacketToFrame);
        if (av_frame_make_writable(frame) < 0) {
            throw std::runtime_error("Frame not writable");
        }
        const auto *source =
            reinterpret_cast<const uint8_t *>(pixels.data());
        for (int y = 0; y < config_.height; ++y) {
            std::memcpy(frame->data[0] + y * frame->linesize[0],
                        source + static_cast<std::size_t>(y) * config_.width,
                        static_cast<std::size_t>(config_.width));
        }
    }
    encode_frame();
}

void VideoEncoder::flush_encoder() {
    int ret = 0;
    {
        ScopedTimer timer(profiler_, PerformanceStage::FfmpegEncode);
        ret = avcodec_send_frame(codec_ctx, nullptr);
    }

    while (ret >= 0) {
        {
            ScopedTimer timer(profiler_, PerformanceStage::FfmpegEncode);
            ret = avcodec_receive_packet(codec_ctx, av_packet);
        }
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            break;
        }
        if (ret < 0) {
            throw std::runtime_error("Error flushing encoder");
        }

        write_encoded_packet();
    }
}

void VideoEncoder::finalize() {
    if (finalized) return;
    finalized = true;
    flush_frame_buffer();
    flush_encoder();
    {
        ScopedTimer timer(profiler_, PerformanceStage::MuxDiskWrite);
        const int64_t before_trailer = avio_tell(format_ctx->pb);
        if (av_write_trailer(format_ctx) < 0) {
            throw std::runtime_error("Failed to write trailer");
        }
        const int64_t after_trailer = avio_tell(format_ctx->pb);
        if (before_trailer >= 0 && after_trailer >= before_trailer) {
            statistics_.container_trailer_bytes =
                static_cast<uint64_t>(after_trailer - before_trailer);
        }
        if (after_trailer >= 0) {
            statistics_.output_bytes = static_cast<uint64_t>(after_trailer);
        }
    }
}
