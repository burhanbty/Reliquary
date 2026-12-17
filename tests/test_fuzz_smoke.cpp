// Deterministic smoke fuzzing of every untrusted-input parser. It is no
// substitute for coverage-guided fuzzing (fuzz/README.md), but it runs in
// every CI build and catches crashes, unexpected exception types and
// unbounded allocations on random and mutated inputs.

#include "fuzz_targets.h"

#include "encoder.h"
#include "fast_local_format.h"
#include "test_temp_path.h"
#include "video_set.h"

#include <gtest/gtest.h>

#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace {

using Bytes = std::vector<std::byte>;

Bytes bytes_of(const std::string &text) {
    Bytes out(text.size());
    std::memcpy(out.data(), text.data(), text.size());
    return out;
}

Bytes mutate(Bytes input, std::mt19937 &random) {
    std::uniform_int_distribution<int> operation(0, 5);
    const int steps = 1 + static_cast<int>(random() % 8);
    for (int step = 0; step < steps; ++step) {
        const auto pick = [&](std::size_t limit) {
            return limit == 0 ? std::size_t{0} : static_cast<std::size_t>(random() % limit);
        };
        switch (operation(random)) {
            case 0:  // flip a bit
                if (!input.empty())
                    input[pick(input.size())] ^= static_cast<std::byte>(1u << (random() % 8));
                break;
            case 1:  // overwrite a byte, often with an edge value
                if (!input.empty()) {
                    static constexpr unsigned edges[] = {0x00, 0x01, 0x7f, 0x80, 0xff, '"', '\\', '%', '{', '}'};
                    input[pick(input.size())] = static_cast<std::byte>(
                        random() % 2 ? edges[random() % std::size(edges)] : random() % 256);
                }
                break;
            case 2:  // insert random bytes
                input.insert(input.begin() + static_cast<std::ptrdiff_t>(pick(input.size() + 1)),
                             static_cast<std::byte>(random() % 256));
                break;
            case 3:  // erase a range
                if (!input.empty()) {
                    const auto at = pick(input.size());
                    const auto count = (std::min)(input.size() - at, pick(16) + 1);
                    input.erase(input.begin() + static_cast<std::ptrdiff_t>(at),
                                input.begin() + static_cast<std::ptrdiff_t>(at + count));
                }
                break;
            case 4:  // truncate
                input.resize(pick(input.size() + 1));
                break;
            default:  // overwrite a 32-bit field with an extreme value
                if (input.size() >= 4) {
                    const uint32_t extremes[] = {0u, 1u, 0x7fffffffu, 0x80000000u, 0xffffffffu};
                    const auto value = extremes[random() % std::size(extremes)];
                    std::memcpy(input.data() + pick(input.size() - 3), &value, 4);
                }
                break;
        }
    }
    return input;
}

Bytes random_bytes(std::mt19937 &random, const std::size_t maximum) {
    Bytes out(random() % (maximum + 1));
    for (auto &value : out) value = static_cast<std::byte>(random() % 256);
    return out;
}

// Runs one input; only std::exception subclasses count as a rejection.
void run(const reliquary_fuzz::Target &target, const Bytes &input) {
    try {
        target.run(input);
    } catch (const std::exception &) {
    } catch (...) {
        ADD_FAILURE() << target.name << " threw a non-std exception";
    }
}

void exercise(const std::string_view name, const std::vector<Bytes> &seeds,
              const int iterations, const std::size_t random_size) {
    const reliquary_fuzz::Target *target = nullptr;
    for (const auto &candidate : reliquary_fuzz::targets())
        if (candidate.name == name) target = &candidate;
    ASSERT_NE(target, nullptr) << name;
    std::mt19937 random(0x5eed1234u);
    for (const auto &seed : seeds) run(*target, seed);
    for (int i = 0; i < iterations; ++i) {
        if (i % 4 == 0 || seeds.empty())
            run(*target, random_bytes(random, random_size));
        else
            run(*target, mutate(seeds[static_cast<std::size_t>(i) % seeds.size()], random));
        if (::testing::Test::HasFailure()) return;
    }
}

class FuzzSmoke : public ::testing::Test {
protected:
    void SetUp() override {
        root = test_temp::unique_path("vsx-fuzz-smoke", "");
        std::filesystem::create_directories(root);
        const auto source = root / "source.bin";
        {
            std::ofstream out(source, std::ios::binary);
            for (int i = 0; i < 3000; ++i) out.put(static_cast<char>(i * 7));
        }
        video_set::PlanOptions options;
        options.maximum_actual_video_size_bytes = 0;
        options.forced_chunk_payload_bytes = 1024;
        plan = video_set::plan_file(source, options);
        video_set::populate_chunk_hashes(source, plan);
    }
    void TearDown() override {
        std::error_code ignored;
        std::filesystem::remove_all(root, ignored);
    }
    std::filesystem::path root;
    video_set::SetPlan plan;
};

} // namespace

// The first seed (a valid packet stream that the harness feeds once raw and
// once record by record, so the first symbol arrives twice) crashed Wirehair
// before ChunkDecoder ignored repeated symbol IDs.
TEST_F(FuzzSmoke, PacketDecoder) {
    Bytes data(700);
    for (std::size_t i = 0; i < data.size(); ++i) data[i] = static_cast<std::byte>(i * 31);
    const Encoder encoder(make_encoding_file_id());
    auto [packets, manifest] = encoder.encode_chunk(0, data, true);
    Bytes stream;
    for (const auto &packet : packets)
        stream.insert(stream.end(), packet.bytes.begin(), packet.bytes.end());
    exercise("packet_decoder", {stream, Bytes(stream.begin(), stream.begin() + PACKET_SIZE)},
             6000, 4 * PACKET_SIZE);
}

TEST_F(FuzzSmoke, VideoSetEnvelope) {
    std::vector<Bytes> seeds;
    for (const auto &part : plan.parts)
        seeds.push_back(video_set::serialize_envelope(video_set::envelope_for_part(plan, part)));
    exercise("video_set_envelope", seeds, 4000, 600);
}

TEST_F(FuzzSmoke, VideoSetManifest) {
    exercise("video_set_manifest", {bytes_of(video_set::manifest_json(plan))}, 500, 400);
}

TEST_F(FuzzSmoke, ProgressJsonl) {
    exercise("progress_jsonl", {
        bytes_of(R"({"type":"progress","operation_id":7,"operation":"encode","phase":"encoding_video","message":"Encoding","current":1,"total":4})"),
        bytes_of(R"({"type":"result","operation_id":9,"operation":"recover","exit_code":0,"message":"done \"ok\" ç"})")},
        6000, 300);
}

TEST_F(FuzzSmoke, OAuthCallbackAndTokenRecord) {
    exercise("oauth_callback", {bytes_of("/?code=4%2Fabc&state=expected-state&scope=x"),
                                bytes_of("/?error=access_denied&state=expected-state")},
             6000, 200);
    exercise("token_record", {bytes_of(
        R"({"access_token":"ya29.a","refresh_token":"1//r","expires_in":3599,"token_type":"Bearer","scope":"s"})")},
             6000, 300);
}

TEST_F(FuzzSmoke, FastLocalHeaders) {
    FastLocalFileHeader header{};
    const auto bytes = serialize_fast_local_file_header(header);
    exercise("fast_local_headers", {Bytes(bytes.begin(), bytes.end())}, 4000,
             FAST_LOCAL_FILE_HEADER_SIZE + 8);
}

TEST_F(FuzzSmoke, JsonDocument) {
    exercise("json_document", {
        bytes_of(R"({"a":[1,2.5e3,-0,true,null,{"b":"\u00e7\ud83d\ude00"}],"c":18446744073709551615})"),
        bytes_of(video_set::manifest_json(plan))}, 6000, 300);
}
