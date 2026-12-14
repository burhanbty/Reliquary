# AV1 downloads: the release FFmpeg has no software AV1 decoder, so an AV1
# copy of a Video Set part must be reported as an unsupported codec (exit 6),
# not as a corrupt part whose remedy, "download it again", fetches AV1 again.
# Unrelated AV1 files next to a complete set must not block recovery.
# If a software AV1 decoder (libdav1d/libaom) is ever linked, revisit this test.

file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
if (NOT EXISTS "${AV1_FIXTURE}")
    message(FATAL_ERROR "AV1 fixture is missing: ${AV1_FIXTURE}")
endif ()

# Single-file decode names the codec and the remedy.
execute_process(
    COMMAND "${CLI}" decode "${AV1_FIXTURE}" "${TEST_ROOT}/av1-decode.bin"
    RESULT_VARIABLE DECODE_RESULT
    OUTPUT_VARIABLE DECODE_OUTPUT
    ERROR_VARIABLE DECODE_ERROR)
if (DECODE_RESULT EQUAL 0 OR
    NOT DECODE_ERROR MATCHES "unsupported video codec" OR
    NOT DECODE_ERROR MATCHES "AV1" OR
    NOT DECODE_ERROR MATCHES "H\\.264 \\(avc1\\)" OR
    EXISTS "${TEST_ROOT}/av1-decode.bin")
    message(FATAL_ERROR "AV1 decode was not reported as an unsupported codec: "
        "${DECODE_RESULT}\n${DECODE_OUTPUT}\n${DECODE_ERROR}")
endif ()

# A folder holding only an AV1 download.
file(MAKE_DIRECTORY "${TEST_ROOT}/only-av1")
file(COPY_FILE "${AV1_FIXTURE}" "${TEST_ROOT}/only-av1/Part 1 [abc123].webm")
execute_process(
    COMMAND "${CLI}" set-inspect "${TEST_ROOT}/only-av1"
    RESULT_VARIABLE ONLY_INSPECT_RESULT
    OUTPUT_VARIABLE ONLY_INSPECT_OUTPUT
    ERROR_VARIABLE ONLY_INSPECT_ERROR)
if (NOT ONLY_INSPECT_RESULT EQUAL 6 OR
    NOT ONLY_INSPECT_OUTPUT MATCHES "Unsupported codec videos: 1" OR
    NOT ONLY_INSPECT_ERROR MATCHES "1 downloaded video uses a video codec Reliquary cannot decode" OR
    NOT ONLY_INSPECT_ERROR MATCHES "Part 1 \\[abc123\\]\\.webm" OR
    NOT ONLY_INSPECT_ERROR MATCHES "AV1")
    message(FATAL_ERROR "AV1-only scan did not exit 6 with a codec message: "
        "${ONLY_INSPECT_RESULT}\n${ONLY_INSPECT_OUTPUT}\n${ONLY_INSPECT_ERROR}")
endif ()
execute_process(
    COMMAND "${CLI}" set-inspect "${TEST_ROOT}/only-av1"
        --progress-format jsonl --operation-id 91
    RESULT_VARIABLE JSON_INSPECT_RESULT
    OUTPUT_VARIABLE JSON_INSPECT_OUTPUT
    ERROR_VARIABLE JSON_INSPECT_PROGRESS)
if (NOT JSON_INSPECT_RESULT EQUAL 6 OR
    NOT JSON_INSPECT_PROGRESS MATCHES
        "\"type\":\"error\".*\"phase\":\"failed\"" OR
    NOT JSON_INSPECT_PROGRESS MATCHES
        "Download the H\\.264 \\(avc1\\) versions of the videos, then scan again\\." OR
    NOT JSON_INSPECT_PROGRESS MATCHES "\"exit_code\":6")
    message(FATAL_ERROR "AV1 scan progress omitted the structured codec error: "
        "${JSON_INSPECT_RESULT}\n${JSON_INSPECT_PROGRESS}")
endif ()
execute_process(
    COMMAND "${CLI}" set-recover "${TEST_ROOT}/only-av1" "${TEST_ROOT}/only-av1-out"
    RESULT_VARIABLE ONLY_RECOVER_RESULT
    OUTPUT_VARIABLE ONLY_RECOVER_OUTPUT
    ERROR_VARIABLE ONLY_RECOVER_ERROR)
if (NOT ONLY_RECOVER_RESULT EQUAL 6 OR NOT ONLY_RECOVER_ERROR MATCHES "AV1")
    message(FATAL_ERROR "AV1-only recovery did not exit 6: "
        "${ONLY_RECOVER_RESULT}\n${ONLY_RECOVER_OUTPUT}\n${ONLY_RECOVER_ERROR}")
endif ()
file(GLOB_RECURSE ONLY_LEFTOVERS "${TEST_ROOT}/only-av1-out/.vsx-scan-*")
if (ONLY_LEFTOVERS)
    message(FATAL_ERROR "AV1-only recovery left scan files: ${ONLY_LEFTOVERS}")
endif ()

# A real set to mix with the AV1 file.
string(REPEAT "A" 1048576 PAYLOAD)
file(WRITE "${TEST_ROOT}/source.bin" "${PAYLOAD}")
unset(PAYLOAD)
execute_process(
    COMMAND "${CLI}" set-encode "${TEST_ROOT}/source.bin" "${TEST_ROOT}/sets"
        --reliability-profile high-capacity
        --target-duration-seconds 1
        --max-video-size-mib 0
    RESULT_VARIABLE ENCODE_RESULT
    OUTPUT_VARIABLE ENCODE_OUTPUT
    ERROR_VARIABLE ENCODE_ERROR)
if (NOT ENCODE_RESULT EQUAL 0)
    message(FATAL_ERROR "Fixture set encode failed: ${ENCODE_RESULT}\n${ENCODE_OUTPUT}\n${ENCODE_ERROR}")
endif ()
file(GLOB VIDEOS "${TEST_ROOT}/sets/*/videos/*.mkv")
list(LENGTH VIDEOS VIDEO_COUNT)
if (VIDEO_COUNT LESS 2)
    message(FATAL_ERROR "Expected at least two parts, got ${VIDEO_COUNT}")
endif ()

# Complete set plus an unrelated AV1 file: noted, recovery still exact.
file(MAKE_DIRECTORY "${TEST_ROOT}/complete-plus-av1")
foreach (VIDEO IN LISTS VIDEOS)
    file(COPY "${VIDEO}" DESTINATION "${TEST_ROOT}/complete-plus-av1")
endforeach ()
file(COPY_FILE "${AV1_FIXTURE}" "${TEST_ROOT}/complete-plus-av1/unrelated clip.webm")
execute_process(
    COMMAND "${CLI}" set-inspect "${TEST_ROOT}/complete-plus-av1"
    RESULT_VARIABLE COMPLETE_INSPECT_RESULT
    OUTPUT_VARIABLE COMPLETE_INSPECT_OUTPUT
    ERROR_VARIABLE COMPLETE_INSPECT_ERROR)
if (NOT COMPLETE_INSPECT_RESULT EQUAL 0 OR
    NOT COMPLETE_INSPECT_OUTPUT MATCHES "available ${VIDEO_COUNT}/${VIDEO_COUNT} parts" OR
    NOT COMPLETE_INSPECT_OUTPUT MATCHES "Unsupported codec videos: 1")
    message(FATAL_ERROR "Unrelated AV1 file blocked a complete scan: "
        "${COMPLETE_INSPECT_RESULT}\n${COMPLETE_INSPECT_OUTPUT}\n${COMPLETE_INSPECT_ERROR}")
endif ()
execute_process(
    COMMAND "${CLI}" set-recover "${TEST_ROOT}/complete-plus-av1" "${TEST_ROOT}/complete-out"
    RESULT_VARIABLE COMPLETE_RECOVER_RESULT
    OUTPUT_VARIABLE COMPLETE_RECOVER_OUTPUT
    ERROR_VARIABLE COMPLETE_RECOVER_ERROR)
if (NOT COMPLETE_RECOVER_RESULT EQUAL 0 OR
    NOT COMPLETE_RECOVER_OUTPUT MATCHES "Recovered exact")
    message(FATAL_ERROR "Unrelated AV1 file blocked recovery: "
        "${COMPLETE_RECOVER_RESULT}\n${COMPLETE_RECOVER_OUTPUT}\n${COMPLETE_RECOVER_ERROR}")
endif ()
file(SHA256 "${TEST_ROOT}/source.bin" SOURCE_SHA)
file(SHA256 "${TEST_ROOT}/complete-out/source.bin" RECOVERED_SHA)
if (NOT SOURCE_SHA STREQUAL RECOVERED_SHA)
    message(FATAL_ERROR "Recovered file next to an AV1 file does not match")
endif ()

# One part arrived as AV1 instead: codec message, not "corrupt", no output.
file(MAKE_DIRECTORY "${TEST_ROOT}/part-as-av1")
list(SUBLIST VIDEOS 1 -1 KEPT_VIDEOS)
foreach (VIDEO IN LISTS KEPT_VIDEOS)
    file(COPY "${VIDEO}" DESTINATION "${TEST_ROOT}/part-as-av1")
endforeach ()
file(COPY_FILE "${AV1_FIXTURE}" "${TEST_ROOT}/part-as-av1/Part 1 [av1copy].webm")
execute_process(
    COMMAND "${CLI}" set-inspect "${TEST_ROOT}/part-as-av1"
    RESULT_VARIABLE PART_INSPECT_RESULT
    OUTPUT_VARIABLE PART_INSPECT_OUTPUT
    ERROR_VARIABLE PART_INSPECT_ERROR)
if (NOT PART_INSPECT_RESULT EQUAL 6 OR
    NOT PART_INSPECT_OUTPUT MATCHES "missing 1" OR
    NOT PART_INSPECT_ERROR MATCHES "Part 1 \\[av1copy\\]\\.webm")
    message(FATAL_ERROR "AV1 part in an incomplete set was not named: "
        "${PART_INSPECT_RESULT}\n${PART_INSPECT_OUTPUT}\n${PART_INSPECT_ERROR}")
endif ()
execute_process(
    COMMAND "${CLI}" set-recover "${TEST_ROOT}/part-as-av1" "${TEST_ROOT}/part-out"
    RESULT_VARIABLE PART_RECOVER_RESULT
    OUTPUT_VARIABLE PART_RECOVER_OUTPUT
    ERROR_VARIABLE PART_RECOVER_ERROR)
if (NOT PART_RECOVER_RESULT EQUAL 6 OR
    NOT PART_RECOVER_ERROR MATCHES "AV1" OR
    EXISTS "${TEST_ROOT}/part-out/source.bin")
    message(FATAL_ERROR "AV1 part in an incomplete set did not stop recovery with exit 6: "
        "${PART_RECOVER_RESULT}\n${PART_RECOVER_OUTPUT}\n${PART_RECOVER_ERROR}")
endif ()
file(GLOB_RECURSE PART_LEFTOVERS "${TEST_ROOT}/part-out/.vsx-scan-*")
if (PART_LEFTOVERS)
    message(FATAL_ERROR "AV1 part recovery left scan files: ${PART_LEFTOVERS}")
endif ()
