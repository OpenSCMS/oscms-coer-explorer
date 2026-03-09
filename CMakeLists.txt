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

cmake_minimum_required(VERSION 3.28.3)
project(
  OscmsCoerExplorer
  VERSION 1.0.0
  LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(
  oscms_cmake_helpers
  GIT_REPOSITORY https://github.com/OpenSCMS/oscms-cmake-helpers.git
  GIT_TAG main)
FetchContent_MakeAvailable(oscms_cmake_helpers)

oscms_enable_cppcheck()
oscms_enable_testing()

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
      --set-version="${PROJECT_VERSION}" && cp
      ${CMAKE_CURRENT_BINARY_DIR}/parse_options.[ch]
      ${CMAKE_CURRENT_SOURCE_DIR}/src
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/explorer.ggo)
  set(PARSE_SRC_DIR ${CMAKE_CURRENT_BINARY_DIR})
endif()

# Build the common CODECS library
#
# We want our install target to only include the explorer executable, so we
# override any command line options and force SKIP_INSTALL to be set
set(SKIP_INSTALL
    ON
    CACHE BOOL "" FORCE)
add_subdirectory(oscms-codecs-bridge)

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

# We don't respect the SKIP_INSTALL option ourselves
install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_BINDIR})

if(RUN_CPPCHECK)
  message(STATUS "Adding cppcheck custom command")

  # The standard CPPCHECK_OPTIONS are defined in oscms-cmake-helpers
  # specifically for the C stack, but this is the only C++ project. So
  # manipulate them here by changing the `language` option while keeping the
  # others the same.

  list(TRANSFORM CPPCHECK_OPTIONS REPLACE "--language=c" "--language=c++"
                                          OUTPUT_VARIABLE OUR_CPPCHECK_OPTIONS)

  # we use a custom command to ensure that cppcheck is run after the build, sees
  # all the source files at once, and stops the build if there are errors

  add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND
      "${CPPCHECK}" ARGS "${OUR_CPPCHECK_OPTIONS}"
      # Don't analyze codecs
      -i"${PROJECT_SOURCE_DIR}/oscms-codecs-bridge/"
      "$<JOIN:$<TARGET_PROPERTY:oscms_codecs_api,INCLUDE_DIRECTORIES>,;-I>"
      ${sources}
    COMMENT "Running cppcheck"
    COMMAND_EXPAND_LISTS)
endif()

# Bring in any Unit tests

if(BUILD_TESTS)
  # add_subdirectory(tests)
endif()
