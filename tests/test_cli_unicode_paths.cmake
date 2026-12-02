# Regression for review finding B5: on Windows, folders and files named with
# Turkish letters (ş ğ ı İ ö ü ç), spaces or emoji failed because argv, the
# CRT and FFmpeg disagreed about the narrow path encoding. Every executable
# now runs with the UTF-8 active code page; this test drives the real CLI
# through encode -> decode and set-encode -> set-recover with such paths and
# demands byte-exact (SHA-256) recovery. CMake hands the arguments to the
# CLI as UTF-16, so an ANSI-only build cannot pass (the emoji has no ANSI
# form). This file is UTF-8. Names stay short: Video Set staging nests
# temporary names and must remain under MAX_PATH in deep build trees.

file(REMOVE_RECURSE "${TEST_ROOT}")
set(ROOT "${TEST_ROOT}/Şü ğı 📦")
file(MAKE_DIRECTORY "${ROOT}")

function(run_cli name)
    execute_process(
        COMMAND "${CLI}" ${ARGN}
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
        ENCODING UTF8)
    set(${name}_RESULT "${result}" PARENT_SCOPE)
    set(${name}_OUTPUT "${output}" PARENT_SCOPE)
    set(${name}_ERROR "${error}" PARENT_SCOPE)
endfunction()

function(expect_same_sha256 expected actual what)
    if (NOT EXISTS "${actual}")
        message(FATAL_ERROR "${what}: missing ${actual}")
    endif ()
    file(SHA256 "${expected}" expected_sha)
    file(SHA256 "${actual}" actual_sha)
    if (NOT expected_sha STREQUAL actual_sha)
        message(FATAL_ERROR
            "${what}: SHA-256 mismatch\n${expected_sha} ${expected}\n${actual_sha} ${actual}")
    endif ()
endfunction()

# About 1 MiB, itself containing UTF-8 text, so Video Set splits it into
# several parts with the high-capacity one-second target below.
set(SOURCE "${ROOT}/ç İö ş 📄.bin")
string(REPEAT "Arşiv içeriği 0123456789 " 37500 SOURCE_TEXT)
file(WRITE "${SOURCE}" "${SOURCE_TEXT}")
unset(SOURCE_TEXT)

# 1. encode -> decode.
set(VIDEO_DIR "${ROOT}/Çıktı klasörü")
set(VIDEO "${VIDEO_DIR}/arşiv 🎞 ş.mkv")
file(MAKE_DIRECTORY "${VIDEO_DIR}")
run_cli(ENCODE encode "${SOURCE}" "${VIDEO}")
if (NOT ENCODE_RESULT EQUAL 0 OR NOT ENCODE_OUTPUT MATCHES "Encode complete" OR
    NOT EXISTS "${VIDEO}")
    message(FATAL_ERROR "Unicode-path encode failed: ${ENCODE_RESULT}\n${ENCODE_OUTPUT}\n${ENCODE_ERROR}")
endif ()

set(RESTORE_DIR "${ROOT}/Geri yüklenen İçerik")
set(RESTORED "${RESTORE_DIR}/çözülmüş ğ ı 🧾.bin")
file(MAKE_DIRECTORY "${RESTORE_DIR}")
run_cli(DECODE decode "${VIDEO}" "${RESTORED}")
if (NOT DECODE_RESULT EQUAL 0 OR NOT DECODE_OUTPUT MATCHES "Decode complete")
    message(FATAL_ERROR "Unicode-path decode failed: ${DECODE_RESULT}\n${DECODE_OUTPUT}\n${DECODE_ERROR}")
endif ()
expect_same_sha256("${SOURCE}" "${RESTORED}" "encode/decode")

# 2. set-encode -> set-recover, the originally reported failure
#    ("Video Set error: part encode failed: encoding failed").
set(SETS "${ROOT}/Yedekler_Önemli")
run_cli(SET_ENCODE set-encode "${SOURCE}" "${SETS}"
    --reliability-profile high-capacity
    --target-duration-seconds 1
    --max-video-size-mib 0)
if (NOT SET_ENCODE_RESULT EQUAL 0 OR NOT SET_ENCODE_OUTPUT MATCHES "locally verified")
    message(FATAL_ERROR "Unicode-path set-encode failed: ${SET_ENCODE_RESULT}\n${SET_ENCODE_OUTPUT}\n${SET_ENCODE_ERROR}")
endif ()
file(GLOB SET_MANIFESTS "${SETS}/*/set_manifest.json")
list(LENGTH SET_MANIFESTS MANIFEST_COUNT)
if (NOT MANIFEST_COUNT EQUAL 1)
    message(FATAL_ERROR "Expected one published Video Set under ${SETS}, got ${MANIFEST_COUNT}")
endif ()
list(GET SET_MANIFESTS 0 SET_MANIFEST)
get_filename_component(SET_ROOT "${SET_MANIFEST}" DIRECTORY)
file(GLOB VIDEOS "${SET_ROOT}/videos/*.mkv")
list(LENGTH VIDEOS VIDEO_COUNT)
if (VIDEO_COUNT LESS 2)
    message(FATAL_ERROR "Expected a multi-part Video Set, got ${VIDEO_COUNT} videos")
endif ()

# Returned from YouTube under new Turkish/emoji names.
set(RETURNED "${ROOT}/İndirilen videolar 🎬")
file(MAKE_DIRECTORY "${RETURNED}")
set(INDEX 0)
foreach (PART_VIDEO IN LISTS VIDEOS)
    math(EXPR INDEX "${INDEX} + 1")
    file(COPY_FILE "${PART_VIDEO}" "${RETURNED}/Bölüm ${INDEX} — ğüş 🎥.mkv")
endforeach ()
set(RECOVERED_DIR "${ROOT}/Kurtarılan İçerik ş")
run_cli(SET_RECOVER set-recover "${RETURNED}" "${RECOVERED_DIR}")
if (NOT SET_RECOVER_RESULT EQUAL 0 OR NOT SET_RECOVER_OUTPUT MATCHES "Recovered exact")
    message(FATAL_ERROR "Unicode-path set-recover failed: ${SET_RECOVER_RESULT}\n${SET_RECOVER_OUTPUT}\n${SET_RECOVER_ERROR}")
endif ()
# The original Unicode file name travels inside the videos.
expect_same_sha256("${SOURCE}" "${RECOVERED_DIR}/ç İö ş 📄.bin" "set-encode/set-recover")

# 3. Failures name the path, not a bare "encoding failed"/"decoding failed".
set(NOT_A_VIDEO "${ROOT}/boş video ı.mkv")
file(WRITE "${NOT_A_VIDEO}" "")
run_cli(BAD_DECODE decode "${NOT_A_VIDEO}" "${RESTORE_DIR}/olmaz.bin")
string(FIND "${BAD_DECODE_ERROR}" "${NOT_A_VIDEO}" BAD_DECODE_PATH_AT)
if (BAD_DECODE_RESULT EQUAL 0 OR BAD_DECODE_PATH_AT EQUAL -1)
    message(FATAL_ERROR "Failed decode did not name the input path: ${BAD_DECODE_RESULT}\n${BAD_DECODE_ERROR}")
endif ()

set(MISSING_INPUT "${ROOT}/olmayan dosya ğ.bin")
run_cli(MISSING encode "${MISSING_INPUT}" "${VIDEO_DIR}/yeni.mkv")
string(FIND "${MISSING_ERROR}" "${MISSING_INPUT}" MISSING_PATH_AT)
if (MISSING_RESULT EQUAL 0 OR MISSING_PATH_AT EQUAL -1)
    message(FATAL_ERROR "Missing input was not named: ${MISSING_RESULT}\n${MISSING_ERROR}")
endif ()
