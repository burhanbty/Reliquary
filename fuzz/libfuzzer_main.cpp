// libFuzzer entry point. Each fuzzer executable is this file compiled with
// RELIQUARY_FUZZ_TARGET set to one function from fuzz_targets.h.

#include "fuzz_targets.h"

#include <cstddef>
#include <cstdint>
#include <exception>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, const size_t size) {
    try {
        reliquary_fuzz::RELIQUARY_FUZZ_TARGET(
            reliquary_fuzz::Input(reinterpret_cast<const std::byte *>(data), size));
    } catch (const std::exception &) {
        // Rejecting invalid input by throwing is the parsers' contract.
    }
    return 0;
}
