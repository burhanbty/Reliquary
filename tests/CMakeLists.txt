# This file is part of yt-media-storage, a tool for encoding media.
# Copyright (C) 2026 Brandon Li <https://brandonli.me/>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

add_executable(media_storage_tests
        test_integrity.cpp
        test_chunker.cpp
        test_codec.cpp
        test_crypto.cpp
        test_roundtrip.cpp
        test_recovery_output_safety.cpp
        test_stream.cpp
        test_dct.cpp
        test_api.cpp
        test_performance_profiler.cpp
        test_encoding_reliability.cpp
        test_encoding_preflight.cpp
        test_gui_preflight_model.cpp
        test_fast_local.cpp
        test_youtube_test_lab.cpp
        test_youtube_capacity_lab.cpp
        test_video_set.cpp
        test_video_set_workflow.cpp
        test_instant_recovery.cpp
        test_youtube_sync.cpp
        test_random_file_id.cpp
        test_video_codec_support.cpp
        test_password_input.cpp
        test_fuzz_smoke.cpp
        test_json.cpp
        "${CMAKE_SOURCE_DIR}/fuzz/fuzz_targets.cpp"
        "${CMAKE_SOURCE_DIR}/src/video_set_cli.cpp"
)
reliquary_use_utf8_code_page(media_storage_tests)

target_link_libraries(media_storage_tests PRIVATE
        media_storage_core
        media_storage_lib
        GTest::gtest
        GTest::gtest_main
)

target_include_directories(media_storage_tests PRIVATE
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/fuzz"
)
target_compile_definitions(media_storage_tests PRIVATE
        VIDSTOREX_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

if (WIN32)
    add_custom_command(TARGET media_storage_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:media_storage_tests>
            $<TARGET_FILE_DIR:media_storage_tests>
            COMMAND_EXPAND_LISTS
    )
endif ()

include(GoogleTest)
gtest_discover_tests(media_storage_tests)

set(_legacy_recovery_cases success_plain success_encrypted wrong_password_existing
    wrong_password_new same relative hardlink)
if(WIN32)
    list(APPEND _legacy_recovery_cases junction)
endif()
foreach(_case IN LISTS _legacy_recovery_cases)
    add_test(NAME CLI.LegacyRecoverySafety.${_case}
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/legacy_recovery/${_case}"
        "-DCASE=${_case}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_legacy_recovery_output.cmake")
    set_tests_properties(CLI.LegacyRecoverySafety.${_case} PROPERTIES TIMEOUT 90)
endforeach()

if (TARGET media_storage_gui)
    add_executable(media_storage_youtube_network_tests
            test_youtube_network.cpp
            test_youtube_network_main.cpp
            "${CMAKE_SOURCE_DIR}/src/youtube_network_service.cpp"
            "${CMAKE_SOURCE_DIR}/src/youtube_network_service.h"
    )
    reliquary_use_utf8_code_page(media_storage_youtube_network_tests)
    set_target_properties(media_storage_youtube_network_tests
            PROPERTIES AUTOMOC ON)
    target_include_directories(media_storage_youtube_network_tests PRIVATE
            "${CMAKE_SOURCE_DIR}/src")
    target_link_libraries(media_storage_youtube_network_tests PRIVATE
            media_storage_core
            Qt6::Core
            Qt6::Gui
            Qt6::Network
            GTest::gtest)
    gtest_discover_tests(media_storage_youtube_network_tests
            DISCOVERY_MODE PRE_TEST)

    add_executable(media_storage_ui_language_tests
            test_ui_language.cpp
            "${CMAKE_SOURCE_DIR}/src/interface_language.cpp"
            "${CMAKE_SOURCE_DIR}/src/interface_language.h"
    )
    reliquary_use_utf8_code_page(media_storage_ui_language_tests)
    target_include_directories(media_storage_ui_language_tests PRIVATE
            "${CMAKE_SOURCE_DIR}/src")
    target_compile_definitions(media_storage_ui_language_tests PRIVATE
            VIDSTOREX_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_link_libraries(media_storage_ui_language_tests PRIVATE
            Qt6::Core
            GTest::gtest
            GTest::gtest_main)
    gtest_discover_tests(media_storage_ui_language_tests)

    add_executable(media_storage_ui_visual_identity_tests
            test_ui_visual_identity.cpp
            test_ui_visual_identity_main.cpp
            "${CMAKE_SOURCE_DIR}/src/ui_theme.cpp"
            "${CMAKE_SOURCE_DIR}/src/ui_theme.h"
            "${CMAKE_SOURCE_DIR}/src/visual_components.cpp"
            "${CMAKE_SOURCE_DIR}/src/visual_components.h"
            "${CMAKE_SOURCE_DIR}/src/app_branding.cpp"
            "${CMAKE_SOURCE_DIR}/src/app_branding.h"
            "${CMAKE_SOURCE_DIR}/src/brand_intro.cpp"
            "${CMAKE_SOURCE_DIR}/src/brand_intro.h"
    )
    reliquary_use_utf8_code_page(media_storage_ui_visual_identity_tests)
    target_include_directories(media_storage_ui_visual_identity_tests PRIVATE
            "${CMAKE_SOURCE_DIR}/src")
    target_compile_definitions(media_storage_ui_visual_identity_tests PRIVATE
            VIDSTOREX_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_link_libraries(media_storage_ui_visual_identity_tests PRIVATE
            Qt6::Core
            Qt6::Widgets
            GTest::gtest)
    if (WIN32 AND TARGET Qt6::QWindowsIntegrationPlugin)
        gtest_discover_tests(media_storage_ui_visual_identity_tests
                DISCOVERY_MODE PRE_TEST
                PROPERTIES ENVIRONMENT
                "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::QWindowsIntegrationPlugin>")
    else ()
    gtest_discover_tests(media_storage_ui_visual_identity_tests
                DISCOVERY_MODE PRE_TEST)
    endif ()

    add_executable(media_storage_result_card_tests
            test_result_card.cpp
            test_ui_visual_identity_main.cpp
            "${CMAKE_SOURCE_DIR}/src/result_card.cpp"
            "${CMAKE_SOURCE_DIR}/src/result_card.h"
    )
    reliquary_use_utf8_code_page(media_storage_result_card_tests)
    target_include_directories(media_storage_result_card_tests PRIVATE
            "${CMAKE_SOURCE_DIR}/src")
    target_compile_definitions(media_storage_result_card_tests PRIVATE
            VIDSTOREX_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_link_libraries(media_storage_result_card_tests PRIVATE
            Qt6::Core
            Qt6::Widgets
            GTest::gtest)
    qt_add_translations(media_storage_result_card_tests
            TS_FILES "${CMAKE_SOURCE_DIR}/translations/vidstorex_tr.ts"
            RESOURCE_PREFIX "/i18n")
    if (WIN32 AND TARGET Qt6::QWindowsIntegrationPlugin)
        gtest_discover_tests(media_storage_result_card_tests
                DISCOVERY_MODE PRE_TEST
                PROPERTIES ENVIRONMENT
                "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::QWindowsIntegrationPlugin>")
    else ()
        gtest_discover_tests(media_storage_result_card_tests
                DISCOVERY_MODE PRE_TEST)
    endif ()
endif ()

add_test(
        NAME CLI.PreflightIntegration
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_preflight_integration"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_preflight.cmake"
)

add_executable(fake_ytdlp fake_ytdlp.cpp)
reliquary_use_utf8_code_page(fake_ytdlp)
set_target_properties(fake_ytdlp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if (TARGET media_storage_gui)
    add_test(
            NAME GUI.InstantPlaylistRecoveryE2E
            COMMAND ${CMAKE_COMMAND}
                    "-DGUI=$<TARGET_FILE:media_storage_gui>"
                    "-DCLI=$<TARGET_FILE:media_storage>"
                    "-DFAKE_YTDLP=$<TARGET_FILE:fake_ytdlp>"
                    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/gui_instant_recovery"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_gui_instant_recovery.cmake"
    )
    set_tests_properties(GUI.InstantPlaylistRecoveryE2E PROPERTIES TIMEOUT 180)
    if (WIN32 AND TARGET Qt6::QWindowsIntegrationPlugin)
        set_tests_properties(GUI.InstantPlaylistRecoveryE2E PROPERTIES ENVIRONMENT
            "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::QWindowsIntegrationPlugin>")
    endif ()
    add_test(
            NAME GUI.InstantPlaylistRecoveryUnsupportedCodec
            COMMAND ${CMAKE_COMMAND}
                    "-DGUI=$<TARGET_FILE:media_storage_gui>"
                    "-DFAKE_YTDLP=$<TARGET_FILE:fake_ytdlp>"
                    "-DAV1_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/av1-64x64.webm"
                    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/gui_unsupported_codec"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_gui_unsupported_codec.cmake"
    )
    set_tests_properties(GUI.InstantPlaylistRecoveryUnsupportedCodec
        PROPERTIES TIMEOUT 180)
    if (WIN32 AND TARGET Qt6::QWindowsIntegrationPlugin)
        set_tests_properties(GUI.InstantPlaylistRecoveryUnsupportedCodec
            PROPERTIES ENVIRONMENT
            "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::QWindowsIntegrationPlugin>;VIDSTOREX_TEST_DISABLE_SOFTWARE_AV1=1")
    else ()
        set_tests_properties(GUI.InstantPlaylistRecoveryUnsupportedCodec
            PROPERTIES ENVIRONMENT "VIDSTOREX_TEST_DISABLE_SOFTWARE_AV1=1")
    endif ()
    add_test(
            NAME GUI.YouTubeSyncE2E
            COMMAND ${CMAKE_COMMAND}
                    "-DGUI=$<TARGET_FILE:media_storage_gui>"
                    "-DCLI=$<TARGET_FILE:media_storage>"
                    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/gui_youtube_sync"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_gui_youtube_sync.cmake"
    )
    set_tests_properties(GUI.YouTubeSyncE2E PROPERTIES TIMEOUT 180)
    if (WIN32 AND TARGET Qt6::QWindowsIntegrationPlugin)
        set_tests_properties(GUI.YouTubeSyncE2E PROPERTIES ENVIRONMENT
            "QT_QPA_PLATFORM=windows;QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::QWindowsIntegrationPlugin>")
    endif ()
endif ()

add_test(
        NAME CLI.FastLocalIntegration
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_fast_local_integration"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_fast_local.cmake"
)

add_test(
        NAME CLI.PasswordStdin
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_password_stdin"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_password_stdin.cmake"
)
set_tests_properties(CLI.PasswordStdin PROPERTIES TIMEOUT 120)

add_test(
        NAME CLI.VideoSetResumeKeepsPassword
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_video_set_resume_password"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_video_set_resume_password.cmake"
)
set_tests_properties(CLI.VideoSetResumeKeepsPassword PROPERTIES TIMEOUT 600)

add_test(
        NAME CLI.YouTubeTestLabIntegration
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_testlab_integration"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_testlab.cmake"
)

add_test(
        NAME CLI.YouTubeCapacityLabIntegration
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_capacitylab_integration"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_capacitylab.cmake"
)

add_test(
        NAME CLI.VideoSetIntegration
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_video_set_integration"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_video_set.cmake"
)

add_test(
        NAME CLI.UnsupportedVideoCodec
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DAV1_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/av1-64x64.webm"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_unsupported_codec"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_unsupported_codec.cmake"
)
# The release links dav1d; these tests cover builds and codecs without a
# software decoder, so they switch AV1 off through a test hook.
set_tests_properties(CLI.UnsupportedVideoCodec PROPERTIES
        ENVIRONMENT "VIDSTOREX_TEST_DISABLE_SOFTWARE_AV1=1")
add_test(
        NAME CLI.Av1DownloadIsDecodable
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DAV1_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/av1-64x64.webm"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_av1_decodable"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_av1_decodable.cmake"
)

# Turkish letters, spaces and an emoji in every folder and file name; this
# failed before the executables opted into the UTF-8 active code page.
add_test(
        NAME CLI.UnicodePaths
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cli_unicode"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_cli_unicode_paths.cmake"
)
set_tests_properties(CLI.UnicodePaths PROPERTIES TIMEOUT 180)

set(_resume_security_cases normal_resume encrypted_resume completed_resume partial_resume
    traversal traversal_overwrite absolute rooted drive unc ads subdirectory
    backslash device trailing_dot existing corrupt_completed existing_overwrite
    backup_hardlink)
if(WIN32)
    list(APPEND _resume_security_cases videos_junction staging_junction reports_junction)
endif()
foreach(_case IN LISTS _resume_security_cases)
    add_test(NAME CLI.VideoSetResumeSecurity.${_case}
        COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:media_storage>"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/resume_security/${_case}"
        "-DCASE=${_case}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_video_set_resume_security.cmake")
    set_tests_properties(CLI.VideoSetResumeSecurity.${_case} PROPERTIES TIMEOUT 90)
endforeach()

if (TARGET media_storage_gui)
    add_test(
            NAME GUI.LaunchSmoke
            COMMAND $<TARGET_FILE:media_storage_gui>
                    --smoke-test
    )
    set_tests_properties(GUI.LaunchSmoke PROPERTIES TIMEOUT 15)

    add_test(NAME GUI.RecentColdStartLayout
            COMMAND $<TARGET_FILE:media_storage_gui> --recent-layout-smoke-test)
    set_tests_properties(GUI.RecentColdStartLayout PROPERTIES TIMEOUT 15)

    add_test(
            NAME GUI.CloseDuringEstimate
            COMMAND $<TARGET_FILE:media_storage_gui>
                    --preflight-smoke-input
                    "${CMAKE_SOURCE_DIR}/README.md"
                    --preflight-smoke-output
                    "${CMAKE_CURRENT_BINARY_DIR}/close-during-estimate.mkv"
                    --close-during-estimate
    )
    set_tests_properties(
            GUI.CloseDuringEstimate PROPERTIES TIMEOUT 15)
    add_test(
            NAME GUI.VideoSetAssistantE2E
            COMMAND ${CMAKE_COMMAND}
                    "-DGUI=$<TARGET_FILE:media_storage_gui>"
                    "-DFAKE_YTDLP=$<TARGET_FILE:fake_ytdlp>"
                    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/gui_video_set_assistant"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_gui_video_set_assistant.cmake"
    )
    set_tests_properties(
            GUI.VideoSetAssistantE2E PROPERTIES TIMEOUT 390)
    add_test(
            NAME GUI.VideoSetAssistantEncryptedE2E
            COMMAND ${CMAKE_COMMAND}
                    "-DGUI=$<TARGET_FILE:media_storage_gui>"
                    "-DFAKE_YTDLP=$<TARGET_FILE:fake_ytdlp>"
                    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/gui_video_set_assistant_encrypted"
                    "-DPASSWORD=gizli-parola-2026"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_gui_video_set_assistant.cmake"
    )
    set_tests_properties(
            GUI.VideoSetAssistantEncryptedE2E PROPERTIES TIMEOUT 390)
    add_test(
            NAME GUI.FirstRunOnboardingE2E
            COMMAND ${CMAKE_COMMAND}
                    "-DGUI=$<TARGET_FILE:media_storage_gui>"
                    "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/gui_first_run_onboarding"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/test_gui_onboarding.cmake"
    )
    set_tests_properties(
            GUI.FirstRunOnboardingE2E PROPERTIES TIMEOUT 90)
    add_test(
            NAME GUI.SettingsMigrationE2E
            COMMAND $<TARGET_FILE:media_storage_gui>
                    --settings-migration-smoke-root
                    "${CMAKE_CURRENT_BINARY_DIR}/gui_settings_migration"
    )
    set_tests_properties(
            GUI.SettingsMigrationE2E PROPERTIES TIMEOUT 20)
    if (WIN32 AND TARGET Qt6::QWindowsIntegrationPlugin)
        set_tests_properties(
                GUI.LaunchSmoke
                GUI.RecentColdStartLayout
                GUI.CloseDuringEstimate
                GUI.VideoSetAssistantE2E
                GUI.VideoSetAssistantEncryptedE2E
                GUI.FirstRunOnboardingE2E
                GUI.SettingsMigrationE2E
                PROPERTIES ENVIRONMENT
                "QT_QPA_PLATFORM_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::QWindowsIntegrationPlugin>")
    endif ()
endif ()
