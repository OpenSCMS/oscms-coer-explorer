# Copyright (c) 2025 LG Electronics, Inc.
#
# Licensed under the Apache License, Version 2.0 (the "License"); you may not
# use this file except in compliance with the License. You may obtain a copy of
# the License at
#
# http:#www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
# WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
# License for the specific language governing permissions and limitations under
# the License.
#
# SPDX-License-Identifier: Apache-2.0

# Enforce out-of-source builds
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(
    FATAL_ERROR
      "In-source builds are not allowed. Please create a build directory and run CMake from there.\n"
      "You will need to remove CMakeCache.txt and CMakeFiles/ to clean up the generated files."
  )
endif()

# Ensure one of the two acceptable build types are selected: DEBUG or RELEASE.
# Default to DEBUG
if(NOT CMAKE_BUILD_TYPE)
  # No build type specified, default to Debug and force it into the cache
  message(STATUS "No build type specified, defaulting to Debug")
  set(CMAKE_BUILD_TYPE
      Debug
      CACHE STRING "Build type" FORCE)
else()
  # Check they chose an acceptable one
  set(valid_build_types "Debug" "Release")
  list(FIND valid_build_types ${CMAKE_BUILD_TYPE} _index)
  if(${_index} EQUAL -1)
    message(
      FATAL_ERROR
        "Unknown build type ${CMAKE_BUILD_TYPE}. Supported build types are Debug and Release"
    )
  endif()
  unset(valid_build_types)
endif()

cmake_minimum_required(VERSION 3.28.3)
project(
  OscmsCoerExplorer
  VERSION 1.0.0
  LANGUAGES C CXX)

# set cmake build options
option(BUILD_TESTS "Build unit tests" ON)
option(RUN_CPPCHECK "Enable cppcheck" ON)

# set compiler flags Standard compile options
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED TRUE)
set(C_EXTENSIONS ON) # Enable gnu11
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)
set(CXX_EXTENSIONS ON) # Enable gnu11

# Enforce C compiler minimum version of 11 (which is what comes with Ubuntu
# 22.04). CI jobs actually use gcc:12
#
# C++ is only used for unit tests, so we don't care about its version

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  if(CMAKE_C_COMPILER_VERSION VERSION_LESS 11)
    message(
      FATAL_ERROR
        "C compiler version must be at least 11.0.0, you are running ${CMAKE_C_COMPILER_VERSION}. Please update your C compiler.\n"
        "You will need to remove CMakeCache.txt and CMakeFiles/ to clean up the generated files."
    )
  endif()
else()
  message(
    FATAL_ERROR
      "C compiler must be GNU, version >= 11. Please update your C compiler.\n"
      "You will need to remove CMakeCache.txt and CMakeFiles/ to clean up the generated files."
  )
endif()

if(BUILD_TESTS)
  # Set up for unit testing using googletest
  include(FetchContent)

  # Disable installation of googletest into the install tree
  set(INSTALL_GTEST
      OFF
      CACHE BOOL "" FORCE)

  # Disable installation of gmock
  set(INSTALL_GMOCK
      OFF
      CACHE BOOL "" FORCE)

  # Download and unpack googletest at configure time
  FetchContent_Declare(
    googletest # Specify the commit you depend on and update it regularly.
    URL https://github.com/google/googletest/archive/refs/tags/v1.16.0.zip)

  # For Windows: Prevent overriding the parent project's compiler/linker
  # settings
  set(gtest_force_shared_crt
      ON
      CACHE BOOL "" FORCE)

  # Add googletest directly to our build. This adds the following targets: *
  # gtest * gtest_main
  FetchContent_MakeAvailable(googletest)
  # FetchContent_MakeAvailable(googlemock)

  # Enable unit testing
  enable_testing()

  include(GoogleTest)

  set(MEMORYCHECK_COMMAND_OPTIONS
      "--tool=memcheck --leak-check=full --num-callers=50 --show-reachable=yes \
       --suppressions=${PROJECT_SOURCE_DIR}/.valgrind.suppressions \
       ${EXTRA_MEMCHECK_OPTIONS}")
  include(CTest)
endif()

# Find cppcheck
option(RUN_CPPCHECK "Enable cppcheck" ON)
if(RUN_CPPCHECK)
  find_program(CPPCHECK cppcheck)
  if(NOT CPPCHECK)
    message(WARNING "cppcheck not found. Disabling cppcheck.")
    set(RUN_CPPCHECK OFF)
  else()
    message(STATUS "Found cppcheck: ${CPPCHECK}")
    set(CPPCHECK_OPTIONS
        --language=c++
        --inline-suppr
        --platform=unix64
        --enable=all
        "--suppressions-list=${PROJECT_SOURCE_DIR}/.cppcheck-suppress"
        --force
        --error-exitcode=1)
  endif()
endif()

# Find OpenSSL
find_package(OpenSSL REQUIRED)
message(STATUS "Found OpenSSL Version: ${OPENSSL_VERSION}")

# Find gengetopt
find_program(GENGETOPT gengetopt)

if(GENGETOPT STREQUAL "GENGETOPT-NOTFOUND")
  set(PARSE_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
else()
  message(
    STATUS
      "gengetopt found, adding commands to generate parse_options.c and parse_options.h"
  )
  # Add a command to generate the parsers. Note that we copy the output back
  # into the source tree so that they can be committed into git
  add_custom_command(
    OUTPUT parse_options.c parse_options.h
    COMMAND
      ${GENGETOPT} < ${PROJECT_SOURCE_DIR}/src/explorer.ggo
      --set-version="${PROJECT_VERSION}"
      --output-dir=${CMAKE_CURRENT_BINARY_DIR} && cp
      ${CMAKE_CURRENT_BINARY_DIR}/parse_options.[ch]
      ${CMAKE_CURRENT_SOURCE_DIR}/src
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/explorer.ggo)
  set(PARSE_SRC_DIR ${CMAKE_CURRENT_BINARY_DIR})
endif()

# Build the common CODECS library
add_subdirectory(oscms-codecs-bridge EXCLUDE_FROM_ALL)

# add source files
file(GLOB sources "src/*.cpp" CMAKE_CONFIGURE_DEPENDS)

add_executable(${PROJECT_NAME} ${sources} ${PARSE_SRC_DIR}/parse_options.c)
target_link_libraries(
  ${PROJECT_NAME} PUBLIC "$<LINK_LIBRARY:WHOLE_ARCHIVE,oscms_bridge_static>")
target_link_libraries(${PROJECT_NAME} PRIVATE ${OPENSSL_LIBRARIES})

# NOTE: Pathological knowledge of the internals of the CODECS library
# implementation
target_include_directories(
  ${PROJECT_NAME}
  PRIVATE "$<TARGET_PROPERTY:oscms_codecs_api,INCLUDE_DIRECTORIES>"
          ${PROJECT_SOURCE_DIR}/oscms-codecs-bridge/codecs/asn1c/src
          ${PROJECT_SOURCE_DIR}/oscms-codecs-bridge/src)

target_compile_options(
  ${PROJECT_NAME}
  PRIVATE -Wall
          -Wextra
          --pedantic
          -fPIC
          $<IF:$<CONFIG:Debug>,-O0,-O2>
          $<IF:$<CONFIG:Debug>,-g,>
          -fvisibility=hidden
          -Werror
          -Wno-unused-function # Because we're a library
          -Wno-unused-parameter
          -Wno-unused-const-variable
          -Wno-missing-field-initializers # Helps when only initializing one
                                          # variant of a Union
          -Wno-variadic-macros # Needed to compile the debug code
)

# These definitions prevent the compilation of code related to all the unwanted
# encoding schemes.
#
# We need these, even though the bridge doesn't, as we reach deep into the stack
# of the CODECS library and directly reference the ASN.1 types.
#
# This is not only a nice code-size reduction but is also required as we don't
# generate any of the support code for them.
target_compile_definitions(
  ${PROJECT_NAME}
  PRIVATE -DASN_DISABLE_APER_SUPPORT -DASN_DISABLE_BER_SUPPORT
          -DASN_DISABLE_JER_SUPPORT -DASN_DISABLE_UPER_SUPPORT
          -DASN_DISABLE_XER_SUPPORT)

include(GNUInstallDirs)

install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_BINDIR})

if(RUN_CPPCHECK)
  message(STATUS "Adding cppcheck custom command")
  # we use a custom command to ensure that cppcheck is run after the build, sees
  # all the source files at once, and stops the build if there are errors

  add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND
      "${CPPCHECK}" ARGS "${CPPCHECK_OPTIONS}"
      # Don't analyze codecs
      -i"${PROJECT_SOURCE_DIR}/oscms-codecs-bridge/"
      "$<JOIN:$<TARGET_PROPERTY:oscms_codecs_api,INCLUDE_DIRECTORIES>,;-I>"
      ${sources}
    COMMENT "Running cppcheck"
    COMMAND_EXPAND_LISTS)
endif()

# if(BUILD_TESTS) # Bring in the Unit tests add_subdirectory(tests) endif()
