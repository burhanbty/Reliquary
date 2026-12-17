# Fuzzing

Every parser that reads untrusted bytes has a target in `fuzz_targets.h`:
packets and headers from downloaded videos, Video Set envelopes and
manifests, the JSONL progress protocol between the GUI and the CLI, OAuth
callbacks and token responses, and Fast Local headers. A target may reject
input by throwing a `std::exception`; anything else (a crash, another
exception type, a hang, unbounded memory) is a bug.

## In the normal test suite

`FuzzSmoke.*` in `tests/test_fuzz_smoke.cpp` runs each target on valid seeds
plus thousands of deterministic random and mutated inputs. It runs with
`ctest` and in CI and needs no special toolchain. It found the duplicate
symbol crash in `ChunkDecoder` on its first run.

## In CI

`.github/workflows/sanitizers.yml` runs weekly and on demand: the unit and
CLI tests under AddressSanitizer, and every libFuzzer target for five
minutes (configurable). Crashing inputs are uploaded as artifacts.

## Coverage-guided (libFuzzer)

Use a separate build directory; the sanitizer flags apply to the whole core
library, so the GUI, CLI and tests are not meant to be built there.

```powershell
cmake -S . -B build-fuzz -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DVCPKG_TARGET_TRIPLET=x64-windows `
  -DBUILD_GUI=OFF -DRELIQUARY_BUILD_FUZZERS=ON
cmake --build build-fuzz --config RelWithDebInfo --target fuzz_packet_decoder
mkdir corpus\packet_decoder
build-fuzz\fuzz\RelWithDebInfo\fuzz_packet_decoder.exe corpus\packet_decoder -max_total_time=600
```

At run time the ASan DLL (`clang_rt.asan_dynamic-x86_64.dll`) must be found:
put `VC\Tools\MSVC\<version>\bin\Hostx64\x64` and the vcpkg `bin` folder
of `build-fuzz` on `PATH`. A first run of 3 minutes on `packet_decoder`
(578k inputs) and 1 minute on `video_set_envelope` (534k) found no crash.

MSVC needs the "C++ AddressSanitizer" component of Visual Studio; with
clang/clang-cl the same CMake option uses `-fsanitize=address,fuzzer`. Save
any crashing input next to the target's seeds and add it to the matching
`FuzzSmoke` test so it stays covered.
