# With dav1d linked, an AV1 download is read like any other video: the AV1
# fixture is not a Reliquary video, so decoding fails as "no packets", never
# as an unsupported codec, and a scan treats it as an unrelated video.
file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}/folder")
file(COPY_FILE "${AV1_FIXTURE}" "${TEST_ROOT}/folder/Part 1 [abc123].webm")

execute_process(
    COMMAND "${CLI}" decode --input "${AV1_FIXTURE}" --output "${TEST_ROOT}/av1.bin"
    RESULT_VARIABLE DECODE_RESULT
    OUTPUT_VARIABLE DECODE_OUTPUT
    ERROR_VARIABLE DECODE_ERROR)
if (DECODE_RESULT EQUAL 0 OR DECODE_ERROR MATCHES "unsupported video codec" OR
    EXISTS "${TEST_ROOT}/av1.bin")
    message(FATAL_ERROR "AV1 was not decoded by the linked software decoder: "
        "${DECODE_RESULT}\n${DECODE_OUTPUT}\n${DECODE_ERROR}")
endif ()

execute_process(
    COMMAND "${CLI}" set-inspect "${TEST_ROOT}/folder"
    RESULT_VARIABLE INSPECT_RESULT
    OUTPUT_VARIABLE INSPECT_OUTPUT
    ERROR_VARIABLE INSPECT_ERROR)
if (INSPECT_RESULT EQUAL 6 OR INSPECT_OUTPUT MATCHES "Unsupported codec videos")
    message(FATAL_ERROR "AV1 download was still reported as unsupported: "
        "${INSPECT_RESULT}\n${INSPECT_OUTPUT}\n${INSPECT_ERROR}")
endif ()
