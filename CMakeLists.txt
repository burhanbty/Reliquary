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

cmake_minimum_required(VERSION 3.22)
project(media_storage VERSION 1.5.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTS "Build test suite" OFF)
option(MEDIA_STORAGE_STATIC_BINARIES "Build fully static executables" OFF)
option(BUILD_GUI "Build the Qt GUI executable" ON)

# On Windows every Reliquary executable (CLI, GUI and test programs) runs with
# the UTF-8 active code page, so argv, narrow CRT/Win32 file APIs,
# std::filesystem narrow conversions, Qt's local 8-bit codec and FFmpeg's
# char* paths all use the same encoding. Without it, a folder such as
# "Yedekler_Önemli" reached FFmpeg as ANSI bytes and the encode failed.
set(RELIQUARY_UTF8_MANIFEST
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/utf8.manifest")
function(reliquary_use_utf8_code_page target)
    if (NOT WIN32)
        return()
    endif ()
    if (MSVC)
        # The linker merges .manifest sources into its generated manifest.
        target_sources(${target} PRIVATE "${RELIQUARY_UTF8_MANIFEST}")
    else ()
        message(WARNING
                "${target}: the UTF-8 active code page manifest is only "
                "embedded with MSVC; non-ASCII paths may fail with this toolchain")
    endif ()
endfunction()

find_package(PkgConfig REQUIRED)
find_package(OpenMP REQUIRED)
if (BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network LinguistTools)
endif ()

# Enable Qt MOC, UIC, and RCC for GUI only
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

pkg_check_modules(AVCODEC REQUIRED IMPORTED_TARGET libavcodec)
pkg_check_modules(AVFORMAT REQUIRED IMPORTED_TARGET libavformat)
pkg_check_modules(AVUTIL REQUIRED IMPORTED_TARGET libavutil)
pkg_check_modules(SWSCALE REQUIRED IMPORTED_TARGET libswscale)
pkg_check_modules(SWRESAMPLE REQUIRED IMPORTED_TARGET libswresample)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)

set(CORE_LINK_LIBS
        PkgConfig::AVCODEC
        PkgConfig::AVFORMAT
        PkgConfig::AVUTIL
        PkgConfig::SWSCALE
        PkgConfig::SWRESAMPLE
        PkgConfig::SODIUM
        OpenMP::OpenMP_CXX
)

add_library(media_storage_core STATIC)
target_compile_definitions(media_storage_core PUBLIC
        RELIQUARY_VERSION="${PROJECT_VERSION}")
set_target_properties(media_storage_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if (MEDIA_STORAGE_STATIC_BINARIES)
    add_library(media_storage_lib STATIC)
else ()
    add_library(media_storage_lib SHARED)
    target_compile_definitions(media_storage_lib PRIVATE MEDIA_STORAGE_BUILD_SHARED)
endif ()

add_executable(media_storage)
reliquary_use_utf8_code_page(media_storage)
if (BUILD_GUI)
    add_executable(media_storage_gui)
    reliquary_use_utf8_code_page(media_storage_gui)
    if (WIN32)
        enable_language(RC)
        set(RELIQUARY_WINDOWS_ICON "" CACHE FILEPATH "Approved Reliquary Windows icon")
        set(RELIQUARY_ICON_RESOURCE "")
        if (RELIQUARY_WINDOWS_ICON)
            if (NOT EXISTS "${RELIQUARY_WINDOWS_ICON}")
                message(FATAL_ERROR "Approved Reliquary icon does not exist: ${RELIQUARY_WINDOWS_ICON}")
            endif ()
            file(TO_CMAKE_PATH "${RELIQUARY_WINDOWS_ICON}" _reliquary_icon)
            set(RELIQUARY_ICON_RESOURCE "IDI_ICON1 ICON \"${_reliquary_icon}\"")
            set_source_files_properties("${_reliquary_icon}" PROPERTIES
                    QT_RESOURCE_ALIAS "reliquary.ico")
            qt_add_resources(media_storage_gui "reliquary_windows_icon"
                    PREFIX "/branding" FILES "${_reliquary_icon}")
        endif ()
        configure_file(packaging/windows/Reliquary.rc.in
                "${CMAKE_CURRENT_BINARY_DIR}/Reliquary.rc" @ONLY)
        target_sources(media_storage_gui PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Reliquary.rc")
    endif ()
endif ()
add_subdirectory(src)

target_link_libraries(media_storage_core PUBLIC ${CORE_LINK_LIBS})

target_link_libraries(media_storage_lib PRIVATE $<BUILD_INTERFACE:media_storage_core>)
target_include_directories(media_storage_lib PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
set_target_properties(media_storage_lib PROPERTIES
        OUTPUT_NAME media_storage
        VERSION ${PROJECT_VERSION}
        SOVERSION 3
)

target_link_libraries(media_storage PRIVATE media_storage_lib media_storage_core)
if (BUILD_GUI)
    # Video Set workflows launch the companion CLI from the GUI's directory.
    # Building the GUI must not leave an older CLI with a different progress schema.
    add_dependencies(media_storage_gui media_storage)
    target_link_libraries(media_storage_gui PRIVATE
            media_storage_lib
            media_storage_core
            Qt6::Core
            Qt6::Widgets
            Qt6::Network
    )
    qt_add_translations(media_storage_gui
            TS_FILES
            "${CMAKE_SOURCE_DIR}/translations/vidstorex_tr.ts"
            RESOURCE_PREFIX "/i18n"
    )
endif ()

if (WIN32)
    target_link_libraries(media_storage_core PRIVATE Crypt32)
    if (BUILD_GUI)
        target_link_libraries(media_storage_gui PRIVATE Dwmapi)
    endif ()
endif ()

if (MEDIA_STORAGE_STATIC_BINARIES)
    if (NOT MSVC AND NOT APPLE)
        target_link_options(media_storage PRIVATE -static-libgcc -static-libstdc++)
        if (BUILD_GUI)
            target_link_options(media_storage_gui PRIVATE -static-libgcc -static-libstdc++)
        endif ()
    endif ()
    if (MSVC)
        set(_msvc_static_targets media_storage_core media_storage_lib media_storage)
        if (BUILD_GUI)
            list(APPEND _msvc_static_targets media_storage_gui)
        endif ()
        set_property(TARGET ${_msvc_static_targets}
                PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif ()
    if (BUILD_GUI AND COMMAND qt_finalize_executable)
        qt_finalize_executable(media_storage_gui)
    endif ()
endif ()

if (BUILD_GUI)
    set_target_properties(media_storage_gui PROPERTIES AUTOMOC ON AUTOUIC OFF)
endif ()
# Distributed binaries must start on any CPU of their architecture.
# Wirehair's GF(256) kernels pick SSSE3/AVX2 at run time (CPUID), so the
# baseline build keeps its fast paths. MEDIA_STORAGE_NATIVE_ARCH opts back
# into host-specific code generation for local builds that never leave the
# machine: /arch:AVX2 on MSVC x86/x64, -march=native elsewhere.
option(MEDIA_STORAGE_NATIVE_ARCH
        "Tune for the build machine's CPU (output is not portable)" OFF)

set(_is_x86 FALSE)
if (CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64|X86|x86|i[3-6]86")
    set(_is_x86 TRUE)
endif ()

set(_arch_targets media_storage_core)
if (BUILD_GUI)
    list(APPEND _arch_targets media_storage_gui)
endif ()

if (MSVC)
    set(_msvc_arch_flags "")
    if (MEDIA_STORAGE_NATIVE_ARCH AND _is_x86)
        set(_msvc_arch_flags "/arch:AVX2")
    endif ()
    foreach (_target IN LISTS _arch_targets)
        target_compile_options(${_target} PRIVATE
                $<$<CONFIG:Release>:/O2>
                ${_msvc_arch_flags}
        )
    endforeach ()
else ()
    if (MEDIA_STORAGE_NATIVE_ARCH)
        foreach (_target IN LISTS _arch_targets)
            target_compile_options(${_target} PRIVATE -march=native)
        endforeach ()
    elseif (_is_x86)
        # GCC/Clang only accept SSSE3 intrinsics with the matching target
        # flag. Limit it to the GF(256) unit, which checks CPUID before use.
        set_source_files_properties(
                "${CMAKE_SOURCE_DIR}/src/libs/wirehair/gf256.cpp"
                TARGET_DIRECTORY media_storage_core
                PROPERTIES COMPILE_OPTIONS "-mssse3")
    endif ()
    if (BUILD_GUI)
        target_compile_options(media_storage_gui PRIVATE -O2)
    endif ()
endif ()

if (MEDIA_STORAGE_NATIVE_ARCH)
    message(STATUS "Reliquary: native CPU tuning enabled; binaries are not portable")
endif ()

if (BUILD_TESTS)
    target_compile_definitions(
            media_storage_core PRIVATE VIDSTOREX_ENABLE_TEST_HOOKS)
    if (BUILD_GUI)
        target_compile_definitions(
                media_storage_gui PRIVATE VIDSTOREX_ENABLE_TEST_HOOKS)
    endif ()
    enable_testing()
    find_package(GTest QUIET)
    if (NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
                googletest
                GIT_REPOSITORY https://github.com/google/googletest.git
                GIT_TAG v1.15.2
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif ()
    add_subdirectory(tests)
endif ()

include(GNUInstallDirs)

install(TARGETS media_storage_lib
        EXPORT media_storage_targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES include/media_storage.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT media_storage_targets
        FILE media_storage-config.cmake
        NAMESPACE media_storage::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/media_storage
)
