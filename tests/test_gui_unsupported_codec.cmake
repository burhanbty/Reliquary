# Instant playlist recovery where the "downloaded" video is AV1. The GUI must
# say the codec is unsupported and what to download instead, rather than
# "corrupt parts, download them again", and must not report success.

# Fresh sibling per run, as in test_gui_instant_recovery.cmake.
get_filename_component(TEST_PARENT "${TEST_ROOT}" DIRECTORY)
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef RUN_ID)
set(TEST_ROOT "${TEST_PARENT}/av1-${RUN_ID}")
if (EXISTS "${TEST_ROOT}")
    message(FATAL_ERROR "Unsupported codec fixture directory collision: ${TEST_ROOT}")
endif ()
message(STATUS "Unsupported codec GUI run: ${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}/playlist")
# fake_ytdlp serves every .mkv in the folder; FFmpeg probes the content.
file(COPY_FILE "${AV1_FIXTURE}" "${TEST_ROOT}/playlist/part-1.mkv")

execute_process(
    COMMAND "${GUI}"
            --instant-recovery-smoke-root "${TEST_ROOT}"
            --instant-recovery-fake-ytdlp "${FAKE_YTDLP}"
            --instant-recovery-fixture-videos "${TEST_ROOT}/playlist"
            --instant-recovery-expect-unsupported-codec
    RESULT_VARIABLE GUI_RESULT
    OUTPUT_VARIABLE GUI_OUTPUT
    ERROR_VARIABLE GUI_ERROR
    TIMEOUT 150)
if (NOT GUI_RESULT EQUAL 0)
    message(FATAL_ERROR "Unsupported codec GUI E2E failed: ${GUI_RESULT}\n${GUI_OUTPUT}\n${GUI_ERROR}")
endif ()
if (NOT EXISTS "${TEST_ROOT}/instant-unsupported-codec.png")
    message(FATAL_ERROR "Unsupported codec GUI screenshot is missing")
endif ()
file(GLOB RECOVERED "${TEST_ROOT}/recovered-instant/*")
if (RECOVERED)
    message(FATAL_ERROR "AV1 playlist produced recovery output: ${RECOVERED}")
endif ()
