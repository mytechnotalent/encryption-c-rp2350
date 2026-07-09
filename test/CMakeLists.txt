# MIT License
#
# Copyright (c) 2026 Kevin Thomas
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
# Author:  Kevin Thomas
# Email:   kevin@mytechnotalent.com
# GitHub:  https://github.com/mytechnotalent/encryption-c-rp2350
# File:    CMakeLists.txt
# Desc:    CMake configuration for native host unit testing with Unity.
# Created: 2026

cmake_minimum_required(VERSION 3.13)
project(encryption_c_rp2350_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
elseif(EXISTS "$ENV{HOME}/.pico-sdk/sdk/2.2.0")
    set(PICO_SDK_PATH "$ENV{HOME}/.pico-sdk/sdk/2.2.0")
elseif(EXISTS "$ENV{HOME}/.pico-sdk/sdk/2.3.1")
    set(PICO_SDK_PATH "$ENV{HOME}/.pico-sdk/sdk/2.3.1")
endif()

if(DEFINED ENV{PICO_MBEDTLS_PATH})
    set(PICO_MBEDTLS_PATH $ENV{PICO_MBEDTLS_PATH})
else()
    set(PICO_MBEDTLS_PATH "${PICO_SDK_PATH}/lib/mbedtls")
endif()

set(ARGON2_REF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../build/_deps/argon2_ref-src")

set(MBEDTLS_SOURCES
    ${PICO_MBEDTLS_PATH}/library/chachapoly.c
    ${PICO_MBEDTLS_PATH}/library/chacha20.c
    ${PICO_MBEDTLS_PATH}/library/poly1305.c
    ${PICO_MBEDTLS_PATH}/library/constant_time.c
)

set(ARGON2_SOURCES
    ${ARGON2_REF_DIR}/src/argon2.c
    ${ARGON2_REF_DIR}/src/core.c
    ${ARGON2_REF_DIR}/src/ref.c
    ${ARGON2_REF_DIR}/src/encoding.c
    ${ARGON2_REF_DIR}/src/blake2/blake2b.c
)

add_executable(test_ouroboros_and_security
    unity/unity.c
    test_ouroboros_and_security.c
    ${MBEDTLS_SOURCES}
    ${ARGON2_SOURCES}
)

target_compile_definitions(test_ouroboros_and_security PRIVATE
    MBEDTLS_CONFIG_FILE="mbedtls_config.h"
    ARGON2_NO_THREADS
)

target_include_directories(test_ouroboros_and_security PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/mock
    ${CMAKE_CURRENT_SOURCE_DIR}/unity
    ${PICO_MBEDTLS_PATH}/include
    ${PICO_MBEDTLS_PATH}/library
    ${ARGON2_REF_DIR}/include
    ${ARGON2_REF_DIR}/src
)

enable_testing()
add_test(NAME test_ouroboros_and_security COMMAND test_ouroboros_and_security)
