cmake_minimum_required(VERSION 3.22)

# A resumed Video Set must keep the encryption of the parts already written.
# Before this check, resuming with another password (or none) "succeeded"
# and produced a set that no single password could recover.
if(NOT DEFINED CLI OR NOT DEFINED TEST_ROOT)
    message(FATAL_ERROR "CLI and TEST_ROOT are required")
endif()
file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
string(RANDOM LENGTH 4096 ALPHABET "0123456789abcdef" PAYLOAD)
string(REPEAT "${PAYLOAD}" 192 PAYLOAD)
file(WRITE "${TEST_ROOT}/source.bin" "${PAYLOAD}")
unset(PAYLOAD)
file(WRITE "${TEST_ROOT}/alpha.txt" "alpha-original\n")
set(ARGS --reliability-profile high-capacity --target-duration-seconds 1 --max-video-size-mib 0)

execute_process(COMMAND "${CLI}" set-encode "${TEST_ROOT}/source.bin" "${TEST_ROOT}/sets"
    ${ARGS} --plan-only
    RESULT_VARIABLE RESULT OUTPUT_VARIABLE OUT ERROR_VARIABLE ERR)
if(NOT RESULT EQUAL 0)
    message(FATAL_ERROR "Cannot prepare staging: ${OUT}\n${ERR}")
endif()
file(GLOB MANIFESTS "${TEST_ROOT}/sets/.*.vsx-staging/set_manifest.json")
list(GET MANIFESTS 0 MANIFEST)
get_filename_component(STAGING "${MANIFEST}" DIRECTORY)

execute_process(COMMAND "${CLI}" set-encode "${TEST_ROOT}/source.bin" "${TEST_ROOT}/sets"
    ${ARGS} --resume --password-stdin
    INPUT_FILE "${TEST_ROOT}/alpha.txt"
    RESULT_VARIABLE RESULT OUTPUT_VARIABLE OUT ERROR_VARIABLE ERR)
if(NOT RESULT EQUAL 0)
    message(FATAL_ERROR "Initial encrypted encode failed: ${OUT}\n${ERR}")
endif()
file(GLOB FINAL_MANIFESTS "${TEST_ROOT}/sets/source_*/set_manifest.json")
list(GET FINAL_MANIFESTS 0 FINAL_MANIFEST)
get_filename_component(FINAL "${FINAL_MANIFEST}" DIRECTORY)
file(READ "${FINAL_MANIFEST}" JSON)
string(JSON MODE GET "${JSON}" encryption mode)
if(NOT MODE STREQUAL "password")
    message(FATAL_ERROR "Manifest does not record the encryption mode: ${MODE}")
endif()

# Turn the finished set back into an interrupted one: the last part is gone.
file(RENAME "${FINAL}" "${STAGING}")
file(READ "${MANIFEST}" JSON)
string(JSON COUNT LENGTH "${JSON}" parts)
if(COUNT LESS 2)
    message(FATAL_ERROR "The fixture needs at least two parts")
endif()
math(EXPR LAST "${COUNT} - 1")
string(JSON LAST_NAME GET "${JSON}" parts ${LAST} expected_video_filename)
file(REMOVE "${STAGING}/videos/${LAST_NAME}")
string(JSON JSON SET "${JSON}" parts ${LAST} local_decode_verification_state "\"Pending\"")
file(WRITE "${MANIFEST}" "${JSON}")

function(expect_rejected label)
    file(SHA256 "${MANIFEST}" BEFORE)
    execute_process(COMMAND "${CLI}" set-encode "${TEST_ROOT}/source.bin" "${TEST_ROOT}/sets"
        ${ARGS} --resume ${ARGN}
        RESULT_VARIABLE RESULT OUTPUT_VARIABLE OUT ERROR_VARIABLE ERR)
    file(SHA256 "${MANIFEST}" AFTER)
    if(RESULT EQUAL 0 OR NOT ERR MATCHES "password")
        message(FATAL_ERROR "Resume ${label} was not rejected: ${RESULT}\n${OUT}\n${ERR}")
    endif()
    if(NOT BEFORE STREQUAL AFTER OR EXISTS "${STAGING}/videos/${LAST_NAME}")
        message(FATAL_ERROR "Rejected resume ${label} modified the set")
    endif()
endfunction()

expect_rejected("with another password" --password beta-different)
expect_rejected("without a password")

# Manifests written before the policy was recorded: the CLI decodes one
# completed part to check the password instead.
string(JSON LEGACY REMOVE "${JSON}" encryption)
file(WRITE "${MANIFEST}" "${LEGACY}")
expect_rejected("of a legacy manifest with another password" --password beta-different)
expect_rejected("of a legacy manifest without a password")

execute_process(COMMAND "${CLI}" set-encode "${TEST_ROOT}/source.bin" "${TEST_ROOT}/sets"
    ${ARGS} --resume --password-stdin
    INPUT_FILE "${TEST_ROOT}/alpha.txt"
    RESULT_VARIABLE RESULT OUTPUT_VARIABLE OUT ERROR_VARIABLE ERR)
if(NOT RESULT EQUAL 0 OR NOT OUT MATCHES "already complete")
    message(FATAL_ERROR "Resume with the original password failed: ${OUT}\n${ERR}")
endif()

execute_process(COMMAND "${CLI}" set-recover "${FINAL}/videos" "${TEST_ROOT}/recovered"
    --password-stdin
    INPUT_FILE "${TEST_ROOT}/alpha.txt"
    RESULT_VARIABLE RESULT OUTPUT_VARIABLE OUT ERROR_VARIABLE ERR)
if(NOT RESULT EQUAL 0)
    message(FATAL_ERROR "Resumed encrypted set could not be recovered: ${OUT}\n${ERR}")
endif()
set(RECOVERED_FILE "${TEST_ROOT}/recovered/source.bin")
file(SHA256 "${TEST_ROOT}/source.bin" EXPECTED)
file(SHA256 "${RECOVERED_FILE}" ACTUAL)
if(NOT EXPECTED STREQUAL ACTUAL)
    message(FATAL_ERROR "Recovered file differs from the source")
endif()
