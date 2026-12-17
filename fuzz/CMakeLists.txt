# Coverage-guided fuzzers (libFuzzer). Configure a separate build directory:
#   cmake -S . -B build-fuzz -DRELIQUARY_BUILD_FUZZERS=ON -DBUILD_GUI=OFF ...
# See fuzz/README.md. The same targets also run as FuzzSmoke.* unit tests.

set(RELIQUARY_FUZZ_TARGETS
        packet_decoder
        video_set_envelope
        video_set_manifest
        progress_jsonl
        oauth_callback
        token_record
        fast_local_headers
        json_document)

if (MSVC)
    set(_fuzz_compile_flags /fsanitize=address /fsanitize=fuzzer)
    set(_fuzz_link_flags "")
else ()
    set(_fuzz_compile_flags -fsanitize=address,fuzzer -g)
    set(_fuzz_link_flags -fsanitize=address,fuzzer)
endif ()

# Instrument the code under test, not only the harness, so libFuzzer gets
# coverage feedback from the parsers themselves.
target_compile_options(media_storage_core PRIVATE ${_fuzz_compile_flags})

foreach (_target IN LISTS RELIQUARY_FUZZ_TARGETS)
    add_executable(fuzz_${_target}
            "${CMAKE_CURRENT_SOURCE_DIR}/libfuzzer_main.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/fuzz_targets.cpp")
    target_compile_definitions(fuzz_${_target} PRIVATE
            RELIQUARY_FUZZ_TARGET=${_target})
    target_include_directories(fuzz_${_target} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_SOURCE_DIR}/src")
    target_compile_options(fuzz_${_target} PRIVATE ${_fuzz_compile_flags})
    target_link_options(fuzz_${_target} PRIVATE ${_fuzz_link_flags})
    target_link_libraries(fuzz_${_target} PRIVATE media_storage_core)
endforeach ()
