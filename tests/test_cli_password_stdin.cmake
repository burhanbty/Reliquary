if(NOT DEFINED CLI OR NOT DEFINED TEST_ROOT)
    message(FATAL_ERROR "CLI and TEST_ROOT are required")
endif()

# --password-stdin keeps the password out of the command line. Piped input
# (not a console) is read as the first line of standard input.
file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
file(WRITE "${TEST_ROOT}/input.bin" "password-stdin roundtrip payload")
# Trailing CRLF and a non-ASCII letter must survive the pipe as UTF-8.
file(WRITE "${TEST_ROOT}/password.txt" "gizli-şifre\r\n")
file(WRITE "${TEST_ROOT}/wrong.txt" "baska-sifre\n")
file(WRITE "${TEST_ROOT}/empty.txt" "\n")

execute_process(
    COMMAND "${CLI}" encode
            --input "${TEST_ROOT}/input.bin"
            --output "${TEST_ROOT}/encrypted.mkv"
            --encrypt --password-stdin --no-probe
    INPUT_FILE "${TEST_ROOT}/password.txt"
    RESULT_VARIABLE encode_status
    OUTPUT_VARIABLE encode_output
    ERROR_VARIABLE encode_error)
if(NOT encode_status EQUAL 0)
    message(FATAL_ERROR "encode with --password-stdin failed: ${encode_error}")
endif()

execute_process(
    COMMAND "${CLI}" decode
            --input "${TEST_ROOT}/encrypted.mkv"
            --output "${TEST_ROOT}/wrong.bin"
            --password-stdin
    INPUT_FILE "${TEST_ROOT}/wrong.txt"
    RESULT_VARIABLE wrong_status
    OUTPUT_QUIET ERROR_QUIET)
if(wrong_status EQUAL 0 OR EXISTS "${TEST_ROOT}/wrong.bin")
    message(FATAL_ERROR "decode accepted a wrong password from standard input")
endif()

# The same password given on the command line must open what stdin encrypted.
execute_process(
    COMMAND "${CLI}" decode
            --input "${TEST_ROOT}/encrypted.mkv"
            --output "${TEST_ROOT}/argv.bin"
            --password "gizli-şifre"
    RESULT_VARIABLE argv_status
    OUTPUT_QUIET ERROR_QUIET)
execute_process(
    COMMAND "${CLI}" decode
            --input "${TEST_ROOT}/encrypted.mkv"
            --output "${TEST_ROOT}/stdin.bin"
            --password-stdin
    INPUT_FILE "${TEST_ROOT}/password.txt"
    RESULT_VARIABLE stdin_status
    OUTPUT_QUIET ERROR_QUIET)
if(NOT argv_status EQUAL 0 OR NOT stdin_status EQUAL 0)
    message(FATAL_ERROR "decode with the right password failed (argv ${argv_status}, stdin ${stdin_status})")
endif()
file(SHA256 "${TEST_ROOT}/input.bin" expected)
file(SHA256 "${TEST_ROOT}/argv.bin" from_argv)
file(SHA256 "${TEST_ROOT}/stdin.bin" from_stdin)
if(NOT from_argv STREQUAL expected OR NOT from_stdin STREQUAL expected)
    message(FATAL_ERROR "--password-stdin roundtrip did not restore the input")
endif()

execute_process(
    COMMAND "${CLI}" encode
            --input "${TEST_ROOT}/input.bin"
            --output "${TEST_ROOT}/empty.mkv"
            --encrypt --password-stdin --no-probe
    INPUT_FILE "${TEST_ROOT}/empty.txt"
    RESULT_VARIABLE empty_status
    OUTPUT_QUIET ERROR_QUIET)
if(empty_status EQUAL 0 OR EXISTS "${TEST_ROOT}/empty.mkv")
    message(FATAL_ERROR "an empty password from standard input was accepted")
endif()

execute_process(
    COMMAND "${CLI}" decode
            --input "${TEST_ROOT}/encrypted.mkv"
            --output "${TEST_ROOT}/both.bin"
            --password "x" --password-stdin
    INPUT_FILE "${TEST_ROOT}/password.txt"
    RESULT_VARIABLE both_status
    OUTPUT_QUIET ERROR_QUIET)
if(both_status EQUAL 0)
    message(FATAL_ERROR "--password together with --password-stdin was accepted")
endif()
