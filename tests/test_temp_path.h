#pragma once

// Collision-free scratch file names for tests.
//
// gtest_discover_tests registers every test case as its own ctest entry, so
// `ctest -j N` runs test cases of the same binary in separate, concurrent
// processes. A per-process counter or a fixed file name therefore collides
// across processes: one test truncates, maps or deletes another test's file
// mid-run. Every name produced here carries the process id, a per-process
// random nonce and a per-process counter, so concurrent test processes (and
// separate build trees sharing the same temp directory) never share a path.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace test_temp {

inline std::uint64_t process_id() {
#ifdef _WIN32
    return static_cast<std::uint64_t>(_getpid());
#else
    return static_cast<std::uint64_t>(getpid());
#endif
}

inline const std::string &process_tag() {
    static const std::string tag = [] {
        std::random_device device;
        const std::uint64_t nonce =
            (static_cast<std::uint64_t>(device()) << 32) | device();
        constexpr char hex[] = "0123456789abcdef";
        std::string text = std::to_string(process_id()) + '-';
        for (int shift = 60; shift >= 0; shift -= 4) {
            text += hex[(nonce >> shift) & 0xF];
        }
        return text;
    }();
    return tag;
}

// Returns <temp>/<stem>-<pid>-<nonce>-<n><extension>; nothing is created.
inline std::filesystem::path unique_path(const std::string_view stem,
                                         const std::string_view extension) {
    static std::atomic<std::uint64_t> counter{0};
    std::string name(stem);
    name += '-';
    name += process_tag();
    name += '-';
    name += std::to_string(counter.fetch_add(1));
    name += extension;
    return std::filesystem::temp_directory_path() / name;
}

} // namespace test_temp
