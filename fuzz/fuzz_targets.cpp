#include "fuzz_targets.h"

#include "configuration.h"
#include "decoder.h"
#include "fast_local_format.h"
#include "integrity.h"
#include "json.h"
#include "video_set.h"
#include "video_set_workflow.h"
#include "youtube_auth.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace reliquary_fuzz {
namespace {

std::string as_text(const Input data) {
    return {reinterpret_cast<const char *>(data.data()), data.size()};
}

void write_u16(std::span<std::byte> out, const std::size_t offset, const uint16_t value) {
    std::memcpy(out.data() + offset, &value, sizeof(value));
}

void write_u32(std::span<std::byte> out, const std::size_t offset, const uint32_t value) {
    std::memcpy(out.data() + offset, &value, sizeof(value));
}

uint32_t read_u32(std::span<const std::byte> in, const std::size_t offset) {
    uint32_t value = 0;
    std::memcpy(&value, in.data() + offset, sizeof(value));
    return value;
}

// Turns arbitrary bytes into a packet that passes the cheap structural checks
// (magic, version, checksum) so the fuzzer explores what lies behind them.
// The first byte of each record selects how much more is repaired.
std::array<std::byte, PACKET_SIZE> repaired_packet(const Input record) {
    std::array<std::byte, PACKET_SIZE> packet{};
    std::memcpy(packet.data(), record.data(), (std::min)(record.size(), packet.size()));
    const auto mode = std::to_integer<unsigned>(record.empty() ? std::byte{0} : record[0]);
    const std::span<std::byte> bytes(packet);
    write_u32(bytes, MAGIC_OFF, MAGIC_ID);
    bytes[VERSION_OFF] = std::byte{VERSION_ID_V2};
    if (mode & 1u) write_u16(bytes, SYMBOL_SIZE_OFF, static_cast<uint16_t>(SYMBOL_SIZE_BYTES));
    if (mode & 2u) {
        // Consistent geometry: chunk size within the format limit, k derived
        // from it, original size not above the chunk size.
        uint32_t chunk_size = read_u32(bytes, CHUNK_SIZE_OFF) % CHUNK_SIZE_BYTES;
        chunk_size = (std::max)(chunk_size, static_cast<uint32_t>(SYMBOL_SIZE_BYTES + 1));
        write_u32(bytes, CHUNK_SIZE_OFF, chunk_size);
        write_u32(bytes, K_OFF, (chunk_size + SYMBOL_SIZE_BYTES - 1) / SYMBOL_SIZE_BYTES);
        write_u32(bytes, ORIGINAL_SIZE_OFF, read_u32(bytes, ORIGINAL_SIZE_OFF) % (chunk_size + 1));
        // Keep chunk indices small so several records hit the same chunk.
        write_u32(bytes, CHUNK_INDEX_OFF, read_u32(bytes, CHUNK_INDEX_OFF) % 4u);
    }
    if (mode & 4u) {
        // Same file id for every record, as in a real single-file video.
        std::memset(packet.data() + FILE_ID_OFF, 0x5a, FILE_ID_SIZE);
    }
    const auto flags = std::to_integer<uint8_t>(bytes[FLAGS_OFF]);
    const HashAlgorithm algo = (flags & UseXXHash) ? HashAlgorithm::XXHash32 : HashAlgorithm::CRC32;
    write_u32(bytes, CRC_OFF_V2, 0);
    uint16_t symbol_size = 0;
    std::memcpy(&symbol_size, packet.data() + SYMBOL_SIZE_OFF, sizeof(symbol_size));
    const std::size_t payload = (std::min)(static_cast<std::size_t>(symbol_size),
                                           packet.size() - HEADER_SIZE_V2);
    const uint32_t crc = packet_checksum(
        std::span<const std::byte>(packet.data(), HEADER_SIZE_V2),
        std::span<const std::byte>(packet.data() + HEADER_SIZE_V2, payload),
        CRC_OFF_V2, algo, CRC_SIZE);
    write_u32(bytes, CRC_OFF_V2, crc);
    return packet;
}

std::filesystem::path scratch_manifest_path() {
    static const std::filesystem::path path = [] {
        std::random_device random;
        return std::filesystem::temp_directory_path() /
            ("reliquary-fuzz-" + std::to_string(random()) + "-set_manifest.json");
    }();
    return path;
}

} // namespace

void packet_decoder(const Input data) {
    Decoder decoder;
    // Raw stream first: the parser must reject or accept any bytes.
    (void) Decoder::parse_packet(data);
    (void) decoder.process_packet(data, false);
    for (std::size_t offset = 0; offset < data.size(); offset += PACKET_SIZE) {
        const auto record = data.subspan(offset, (std::min)(PACKET_SIZE, data.size() - offset));
        const auto packet = repaired_packet(record);
        try {
            (void) decoder.process_packet(std::span<const std::byte>(packet), true);
        } catch (const std::exception &) {
            // Invalid FEC symbols are reported by throwing; ms_decode catches.
        }
    }
    if (const auto count = decoder.expected_chunk_count()) {
        if (decoder.is_encrypted()) {
            const std::array<std::byte, 32> key{};
            decoder.set_decrypt_key(key);
        }
        (void) decoder.assemble_file(*count);
    }
}

void video_set_envelope(const Input data) {
    const auto parsed = video_set::parse_envelope(data);
    if (parsed.kind == video_set::ParseKind::Valid) {
        // A valid envelope must survive a serialize/parse round trip.
        const auto bytes = video_set::serialize_envelope(parsed.envelope);
        const auto again = video_set::parse_envelope(bytes);
        if (again.kind != video_set::ParseKind::Valid ||
            again.envelope.part_count != parsed.envelope.part_count ||
            again.envelope.chunk_sha256 != parsed.envelope.chunk_sha256)
            throw std::logic_error("Video Set envelope round trip changed the envelope");
    }
}

void video_set_manifest(const Input data) {
    const auto path = scratch_manifest_path();
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char *>(data.data()),
                  static_cast<std::streamsize>(data.size()));
    }
    try {
        (void) video_set::read_manifest(path);
    } catch (const std::exception &) {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
        throw;
    }
    std::error_code ignored;
    std::filesystem::remove(path, ignored);
}

void progress_jsonl(const Input data) {
    (void) video_set_workflow::parse_progress_jsonl(as_text(data));
}

void oauth_callback(const Input data) {
    const auto text = as_text(data);
    (void) youtube_sync::parse_oauth_callback(text, "expected-state");
    (void) youtube_sync::parse_oauth_callback("/?" + text, "expected-state");
}

void token_record(const Input data) {
    (void) youtube_sync::parse_token_record(as_text(data));
}

void fast_local_headers(const Input data) {
    try {
        (void) deserialize_fast_local_file_header(
            data.first((std::min)(data.size(), FAST_LOCAL_FILE_HEADER_SIZE)));
    } catch (const std::exception &) {
    }
    (void) deserialize_fast_local_frame_header(
        data.first((std::min)(data.size(), FAST_LOCAL_FRAME_HEADER_SIZE)));
}

namespace {
void visit_json(const json::Value &value, const std::size_t depth) {
    if (depth > 200) throw std::logic_error("JSON depth limit not enforced");
    if (value.is_string()) {
        if (json::parse(json::quote(value.string())).string() != value.string())
            throw std::logic_error("JSON string did not survive quote/parse");
    } else if (value.is_number()) {
        try { (void) value.number(); } catch (const json::Error &) {}
        try { (void) value.u64(); } catch (const json::Error &) {}
    } else if (value.is_array()) {
        for (const auto &item : value.array()) visit_json(item, depth + 1);
    } else if (value.is_object()) {
        for (const auto &[key, item] : value.object()) {
            (void) json::quote(key);
            visit_json(item, depth + 1);
        }
    }
}
} // namespace

void json_document(const Input data) {
    visit_json(json::parse(as_text(data)), 0);
}

std::span<const Target> targets() {
    static constexpr Target all[] = {
        {"packet_decoder", &packet_decoder},
        {"video_set_envelope", &video_set_envelope},
        {"video_set_manifest", &video_set_manifest},
        {"progress_jsonl", &progress_jsonl},
        {"oauth_callback", &oauth_callback},
        {"token_record", &token_record},
        {"fast_local_headers", &fast_local_headers},
        {"json_document", &json_document},
    };
    return all;
}

} // namespace reliquary_fuzz
