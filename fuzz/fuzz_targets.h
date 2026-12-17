#pragma once

// Fuzz targets for every parser that reads untrusted bytes: packets and
// headers from downloaded videos, Video Set envelopes and manifests, the
// GUI/CLI progress protocol, OAuth callbacks and token responses.
//
// Contract: a target may reject its input by throwing a std::exception
// subclass (that is how these parsers report invalid data), but it must not
// crash, hang, leak an unrelated exception type or allocate without bound.
// The same functions run in two harnesses:
//   * tests/test_fuzz_smoke.cpp: deterministic random and mutated inputs in
//     the normal test suite, so every CI run exercises them;
//   * fuzz/libfuzzer_main.cpp: coverage-guided libFuzzer executables
//     (RELIQUARY_BUILD_FUZZERS, see fuzz/README.md).

#include <cstddef>
#include <span>
#include <string_view>

namespace reliquary_fuzz {

using Input = std::span<const std::byte>;

// Packet stream into the core decoder. Inputs are cut into packet-sized
// records whose magic, version and checksum are repaired first, so mutations
// reach the header validation, FEC and assembly code instead of stopping at
// the CRC.
void packet_decoder(Input data);

// Video Set envelope parser; must never throw.
void video_set_envelope(Input data);

// Video Set manifest reader (the file written next to an encoded set).
void video_set_manifest(Input data);

// JSONL progress events the GUI reads from the CLI; must never throw.
void progress_jsonl(Input data);

// OAuth loopback callback target and token response parsers.
void oauth_callback(Input data);
void token_record(Input data);

// Fast Local file and frame headers.
void fast_local_headers(Input data);

// The shared JSON reader (manifests, state files); a parsed document must
// survive re-quoting of its strings.
void json_document(Input data);

struct Target {
    std::string_view name;
    void (*run)(Input);
};

// All targets, for harnesses that iterate over them.
[[nodiscard]] std::span<const Target> targets();

} // namespace reliquary_fuzz
