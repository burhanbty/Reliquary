# Isolate successive GUI runs from stale handles on an earlier staging tree.
get_filename_component(TEST_PARENT "${TEST_ROOT}" DIRECTORY)
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef RUN_ID)
set(TEST_ROOT "${TEST_PARENT}/assistant-${RUN_ID}")
if(EXISTS "${TEST_ROOT}")
    message(FATAL_ERROR "Assistant fixture directory collision: ${TEST_ROOT}")
endif()
message(STATUS "Video Set Assistant synthetic run: ${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
string(REPEAT "V" 1048576 SOURCE_PAYLOAD)
file(WRITE "${TEST_ROOT}/source.bin" "${SOURCE_PAYLOAD}")
unset(SOURCE_PAYLOAD)

set(PASSWORD_ENV)
if (DEFINED PASSWORD AND NOT PASSWORD STREQUAL "")
    set(PASSWORD_ENV "VIDSTOREX_SMOKE_VIDEO_SET_PASSWORD=${PASSWORD}")
endif ()
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "QT_SCALE_FACTOR=1.0" ${PASSWORD_ENV}
            "${GUI}" --video-set-assistant-smoke-root "${TEST_ROOT}"
            --video-set-assistant-fake-ytdlp "${FAKE_YTDLP}"
    RESULT_VARIABLE GUI_RESULT
    OUTPUT_VARIABLE GUI_OUTPUT
    ERROR_VARIABLE GUI_ERROR
    TIMEOUT 210)
if (NOT GUI_RESULT EQUAL 0)
    message(FATAL_ERROR
        "Video Set Assistant E2E smoke failed: ${GUI_RESULT}\n${GUI_OUTPUT}\n${GUI_ERROR}")
endif ()

if (NOT EXISTS "${TEST_ROOT}/recovered/source.bin")
    message(FATAL_ERROR "Video Set Assistant did not publish recovered source.bin")
endif ()
file(SHA256 "${TEST_ROOT}/source.bin" SOURCE_SHA)
file(SHA256 "${TEST_ROOT}/recovered/source.bin" RECOVERED_SHA)
if (NOT SOURCE_SHA STREQUAL RECOVERED_SHA)
    message(FATAL_ERROR
        "Video Set Assistant final SHA mismatch: ${SOURCE_SHA} != ${RECOVERED_SHA}")
endif ()

if (DEFINED PASSWORD AND NOT PASSWORD STREQUAL "")
    # The set must really be encrypted, and the password must not leak into
    # the manifest or the GUI's own output.
    file(GLOB_RECURSE ENCRYPTED_MANIFESTS "${TEST_ROOT}/*set_manifest.json")
    if (NOT ENCRYPTED_MANIFESTS)
        message(FATAL_ERROR "Encrypted assistant run left no Video Set manifest")
    endif ()
    list(GET ENCRYPTED_MANIFESTS 0 ENCRYPTED_MANIFEST)
    file(READ "${ENCRYPTED_MANIFEST}" ENCRYPTED_JSON)
    string(JSON ENCRYPTION_MODE GET "${ENCRYPTED_JSON}" encryption mode)
    if (NOT ENCRYPTION_MODE STREQUAL "password")
        message(FATAL_ERROR "GUI-created Video Set is not encrypted: ${ENCRYPTION_MODE}")
    endif ()
    string(FIND "${ENCRYPTED_JSON}${GUI_OUTPUT}${GUI_ERROR}" "${PASSWORD}" LEAK)
    if (NOT LEAK EQUAL -1)
        message(FATAL_ERROR "The Video Set password leaked into the manifest or GUI output")
    endif ()
    message(STATUS "Encrypted Video Set Assistant roundtrip passed")
    return()
endif ()

foreach(SCALE IN ITEMS 1.25 1.5)
    string(REPLACE "." "_" SCALE_DIR "${SCALE}")
    set(RUN_ROOT "${TEST_ROOT}/layout_${SCALE_DIR}")
    file(MAKE_DIRECTORY "${RUN_ROOT}")
    string(REPEAT "V" 1048576 SOURCE_PAYLOAD)
    file(WRITE "${RUN_ROOT}/source.bin" "${SOURCE_PAYLOAD}")
    unset(SOURCE_PAYLOAD)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env
                "QT_SCALE_FACTOR=${SCALE}"
                "VIDSTOREX_WORKFLOW_LAYOUT_ONLY=1"
                "${GUI}" --video-set-assistant-smoke-root "${RUN_ROOT}"
                --video-set-assistant-fake-ytdlp "${FAKE_YTDLP}"
        RESULT_VARIABLE LAYOUT_RESULT
        OUTPUT_VARIABLE LAYOUT_OUTPUT
        ERROR_VARIABLE LAYOUT_ERROR
        TIMEOUT 210)
    if (NOT LAYOUT_RESULT EQUAL 0)
        message(FATAL_ERROR
            "Workflow layout qwindows audit failed at ${SCALE}: ${LAYOUT_RESULT}\n${LAYOUT_OUTPUT}\n${LAYOUT_ERROR}")
    endif ()
    foreach(SCREENSHOT IN ITEMS
            e2e-create-step1-1280x720.png
            e2e-create-step2-1366x768.png
            e2e-create-step3-1280x720.png
            e2e-create-step3-1366x768.png
            e2e-recover-initial-1280x720.png
            e2e-recover-initial-1366x768.png)
        if (NOT EXISTS "${RUN_ROOT}/${SCREENSHOT}")
            message(FATAL_ERROR
                "Workflow screenshot missing at ${SCALE}: ${SCREENSHOT}")
        endif ()
    endforeach()
endforeach()

message(STATUS "VIDEO_SET_ASSISTANT_SOURCE_SHA=${SOURCE_SHA}")
message(STATUS "VIDEO_SET_ASSISTANT_RECOVERED_SHA=${RECOVERED_SHA}")
message(STATUS "Workflow qwindows layout passed at 100%, 125%, and 150% DPI")
