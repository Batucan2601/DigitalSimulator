cmake_minimum_required(VERSION 3.16)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

project(Digikrom VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(CompilerWarnings)

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/raylib/CMakeLists.txt")
    message(FATAL_ERROR
        "Submodules are missing. Run: git submodule update --init --recursive")
endif()

# Third-party dependencies (git submodules)
add_subdirectory(external)

# Project modules (libraries) and applications
add_subdirectory(modules/Core)
add_subdirectory(apps/Digikrom)

# Packaging (used by .github/workflows/package.yml): `cpack -G DEB|RPM|TGZ|NSIS|DragNDrop`.
# Only the "Digikrom" install component is packaged, so third-party install rules
# (raylib headers / static libs) do not end up in the packages.
set(CPACK_PACKAGE_NAME "Digikrom")
set(CPACK_PACKAGE_VENDOR "Digikrom")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Digital logic circuit simulator")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Digikrom")
set(CPACK_COMPONENTS_ALL Digikrom)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_RPM_COMPONENT_INSTALL ON)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Digikrom developers")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
include(CPack)
