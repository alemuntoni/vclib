# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(NFDE_VERSION v1.4.1-dbus-dlopen)

if(VCLIB_ALLOW_DOWNLOAD_NFDE)
    message(STATUS "- NFDe - using downloaded source")

    set(NFD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(NFD_BUILD_SDL2_TESTS OFF CACHE BOOL "" FORCE)
    set(NFD_BUILD_SDL3_TESTS OFF CACHE BOOL "" FORCE)
    set(NFD_BUILD_GLFW3_TESTS OFF CACHE BOOL "" FORCE)
    set(NFD_INSTALL OFF CACHE BOOL "" FORCE)

    if(LINUX)
        # Use xdg-desktop-portal with runtime dlopen of libdbus-1 and disable
        # direct Wayland client linking so Linux builds and wheels do not pick
        # up hard DT_NEEDED dependencies on desktop IPC/display libraries.
        set(NFD_PORTAL ON CACHE BOOL "" FORCE)
        set(NFD_DBUS_DLOPEN ON CACHE BOOL "" FORCE)
        set(NFD_WAYLAND OFF CACHE BOOL "" FORCE)
        set(NFD_APPEND_EXTENSION ON CACHE BOOL "" FORCE)
    endif()

    set(NFDE_EXCLUDE_FROM_ALL_OPTION "")
    if(NOT VCLIB_ALLOW_INSTALL_NFDE)
        set(NFDE_EXCLUDE_FROM_ALL_OPTION EXCLUDE_FROM_ALL)
    endif()

    FetchContent_Declare(
        nfde
        GIT_REPOSITORY https://github.com/alemuntoni/nativefiledialog-extended.git
        GIT_TAG ${NFDE_VERSION}
        GIT_SUBMODULES ""
        ${NFDE_EXCLUDE_FROM_ALL_OPTION}
    )
    vclib_make_available_3rdparty(nfde)

    vclib_disable_target_warnings(nfd)
    # Prevent CMake dev warning in 3rdparty/CMakeLists.txt install(TARGETS ...),
    # since nfd headers are internal to vclib-render and not installed publicly.
    set_target_properties(nfd PROPERTIES PUBLIC_HEADER "")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-nfde
        MODULE RENDER
        LINK_LIBRARIES nfd
        COMPILE_DEFINITIONS VCLIB_WITH_NFDE
    )
else()
    vclib_3rdparty_not_found("NFDe")
endif()
