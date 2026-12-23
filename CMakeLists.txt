# SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
# SPDX-License-Identifier: MPL-2.0
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at http://mozilla.org/MPL/2.0/.

cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0135 NEW)

project(Tourmaline VERSION 1 DESCRIPTION "A Hobbyist C++23 game engine." HOMEPAGE_URL "https://docs.tourmalineengine.dev/")

include(GNUInstallDirs)
include(FetchContent)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_INSTALL_LIBDIR "${CMAKE_INSTALL_LIBDIR}/Tourmaline")
set(CMAKE_INSTALL_INCLUDEDIR "${CMAKE_INSTALL_INCLUDEDIR}/TourmalineExternal")

# Arguments
option(TOURMALINE_WITH_TESTS "" OFF)
option(TOURMALINE_WITH_BENCHMARKS "" ON)
option(TOURMALINE_TESTS_AUTORUN "" ON)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0 -fsanitize=address -coverage")
  set(CORRADE_CPU_USE_IFUNC OFF)
  message(WARNING "Making a debug build do NOT ship!")
else()
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2")
endif()

# Original - https://github.com/novelrt/NovelRT/blob/c877c1e870d62df98935489e9682d93b009fb2fd/ThirdParty/CMakeLists.txt#L6
# Modified version by williamjcm
macro(external_dependency name)
  FetchContent_Declare(${name}
        ${ARGN}
        PREFIX "${CMAKE_CURRENT_BINARY_DIR}/${name}"
        TMP_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/tmp"
        STAMP_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/stamp"
        DOWNLOAD_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/dl"
        SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/src"
        SUBBUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/build"
        BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/bin"
        INSTALL_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/inst"
        LOG_DIR "${CMAKE_CURRENT_BINARY_DIR}/${name}/log"
    )
  list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/cmake/${name}")
endmacro()

# Third Party Libraries
external_dependency(Corrade
  URL https://github.com/mosra/corrade/archive/783e4e4807536ec52c352986fc9317db986ace96.zip
  URL_HASH SHA256=17f3b4a0e523ad34504e99df35c018c1498afd50c72f6ce7087fda9bcb408791
)

external_dependency(Magnum
  URL https://github.com/mosra/magnum/archive/a816a15a4a8dd227734b66a529a8ccd3c26b570f.zip
  URL_HASH SHA256=3024b70f2bae833b90bc726a98652ac8d9da3cd66f58ce31865d26bda0d326ac
)

external_dependency(MagnumPlugins
  URL https://github.com/mosra/magnum-plugins/archive/4f2158f203720abeea68f393e611d5274b1ad823.zip
  URL_HASH SHA256=f677d074366ce9cfb3b29b23e58f24668fb811b35858d107d49b654cf5f5f4d9
)

foreach(dep
  Corrade
  Magnum
  MagnumPlugins
)
  message(STATUS "Fetching ${dep}...")
  add_subdirectory(external/${dep})
endforeach()

# Where to find Find*.cmake files
list(APPEND CMAKE_MODULE_PATH
    "${CMAKE_CURRENT_BINARY_DIR}/Corrade/src/modules/"
    "${CMAKE_CURRENT_BINARY_DIR}/Magnum/src/modules/"
    "${CMAKE_CURRENT_BINARY_DIR}/MagnumPlugins/src/modules/"
)

# For Magnum::Application
find_package(Magnum REQUIRED GlfwApplication)

# Building
add_library(Tourmaline SHARED
  "source/Systems/Logging.cpp"
  "source/Systems/Random.cpp"
  "source/Systems/Importer.cpp"
  "source/Types/UUID.cpp"
  "source/Types/Matrix.cpp"
  "source/Game/Program.cpp"
  "source/Game/Keyboard.cpp"
  "source/Game/Pointer.cpp"
)

# Due to TypeList
if("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-non-template-friend")
elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-unsupported-friend -Wno-unused-lambda-capture")
endif()

# Actual linking
target_link_libraries(Tourmaline PUBLIC
    Corrade::Main
    Corrade::Containers
    Corrade::Utility
    Corrade::PluginManager

    Magnum::Magnum
    Magnum::Application
    Magnum::GL
    Magnum::Trade
    Magnum::Primitives
    Magnum::MeshTools
    Magnum::Shaders
)

# Fetching source and compiled directories
FetchContent_GetProperties(Corrade SOURCE_DIR corrade_SOURCE_DIR)
FetchContent_GetProperties(Magnum SOURCE_DIR magnum_SOURCE_DIR)
FetchContent_GetProperties(MagnumPlugins SOURCE_DIR magnum-plugins_SOURCE_DIR)

# For Development
target_include_directories(Tourmaline
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/headers>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/> # This is for TourmalineExternal
    $<BUILD_INTERFACE:${corrade_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${magnum_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${magnum-plugins_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:include/Tourmaline>
    $<INSTALL_INTERFACE:include/TourmalineExternal>
)

# A way to live forever
# Please do not strip these functions from the cmake file :)
if(CMAKE_HOST_LINUX)
  add_custom_command(TARGET Tourmaline POST_BUILD
    COMMAND printf "Dedicated to my beloved Sara, I love you. - Dora" >> $<TARGET_FILE:Tourmaline>
)
elseif(CMAKE_HOST_WIN32)
  add_custom_command(TARGET Tourmaline POST_BUILD
    COMMAND Add-Content -Path $<TARGET_FILE:Tourmaline> -Value "Dedicated to my beloved Sara, I love you. - Dora")
endif()

# Tourmaline export
install(
  TARGETS Tourmaline
  EXPORT TourmalineTargets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION include/Tourmaline
)

# Pkg-config
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/module/TourmalineDebug.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/TourmalineDebug.pc
    @ONLY
  )

  install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/TourmalineDebug.pc
    DESTINATION /usr/share/pkgconfig
  )
endif()
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/module/Tourmaline.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/Tourmaline.pc
    @ONLY
)

install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/Tourmaline.pc
    DESTINATION /usr/share/pkgconfig
)

# Install includes
install(DIRECTORY headers/ DESTINATION include/Tourmaline)
install(DIRECTORY TourmalineExternal/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Unit Tests
if(TOURMALINE_WITH_TESTS)
  if(TOURMALINE_WITH_BENCHMARKS)
    add_compile_definitions(TOURMALINE_WITH_BENCHMARKS)
  endif()

  add_executable(TourmalineTest
    "tests/Tests.cpp"
    "tests/Random.cpp"
    "tests/ECS_Benchmark.cpp"
    "tests/ECS.cpp"
    "tests/Logging.cpp"
    "tests/Serialization.cpp"
    "tests/BitArray.cpp"
    "tests/Hashlist.cpp"
    "tests/ChunkList.cpp"
    "tests/Matrix.cpp"
  )

  target_link_libraries(TourmalineTest
      Corrade::TestSuite
      Tourmaline
  )

  if(TOURMALINE_TESTS_AUTORUN)
    add_custom_command(TARGET TourmalineTest POST_BUILD
      COMMAND ./bin/TourmalineTest --verbose
    )
  endif()
endif()
