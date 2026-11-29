/// ------------------------------------------------------------------------------------------------
/// Copyright 2026-present The Mystic Framework Authors
///
/// Licensed under the Apache License, Version 2.0 (the "License");
/// you may not use this file except in compliance with the License.
/// You may obtain a copy of the License at
///
///     http://www.apache.org/licenses/LICENSE-2.0
///
/// Unless required by applicable law or agreed to in writing, software
/// distributed under the License is distributed on an "AS IS" BASIS,
/// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
/// See the License for the specific language governing permissions and
/// limitations under the License.
/// ------------------------------------------------------------------------------------------------
/// @file architecture_detection_macros.hpp
/// @brief This file contains macros for detecting the architecture being used to run the program.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// This file provides a set of preprocessor macros that can be used to detect the architecture
/// being used to compile/run the program. It defines macros for various architectures, including
/// x86, x64, ARM, and others. These macros can be used to conditionally compile code based on the
/// detected architecture.
/// ------------------------------------------------------------------------------------------------

#ifndef MYSTIC_HAL_PUBLIC_HAL_ARCHITECTURE_DETECTION_MACROS_HPP_
#define MYSTIC_HAL_PUBLIC_HAL_ARCHITECTURE_DETECTION_MACROS_HPP_

/// Architecture tags
/// These are pre-defined constant tags used as identifiers for the architectures.
#define MYSTIC_ARCHITECTURE_X86 1
#define MYSTIC_ARCHITECTURE_X64 2
#define MYSTIC_ARCHITECTURE_ARM 3
#define MYSTIC_ARCHITECTURE_ARM64 4
#define MYSTIC_ARCHITECTURE_UNKNOWN 999

/// Architecture detection
/// This section sets the following macros:
/// MYSTIC_ARCHITECTURE: The detected architecture (one of the above tags).
#if defined(_M_X64) || defined(__x86_64__) || defined(__amd64__)
#  define MYSTIC_ARCHITECTURE MYSTIC_ARCHITECTURE_X64
#elif defined(_M_IX86) || defined(__i386__)
#  define MYSTIC_ARCHITECTURE MYSTIC_ARCHITECTURE_X86
#elif defined(_M_ARM) || defined(__arm__)
#  define MYSTIC_ARCHITECTURE MYSTIC_ARCHITECTURE_ARM
#elif defined(_M_ARM64) || defined(__aarch64__)
#  define MYSTIC_ARCHITECTURE MYSTIC_ARCHITECTURE_ARM64
#else
#  define MYSTIC_ARCHITECTURE MYSTIC_ARCHITECTURE_UNKNOWN
#endif

/// Architecture bitness detection
/// This section sets the following macro:
/// MYSTIC_ARCHITECTURE_BITS: The bitness of the detected architecture (32 or 64).
#if defined(__SIZEOF_POINTER__)
#  if __SIZEOF_POINTER__ == 8
#    define MYSTIC_ARCHITECTURE_BITS 64
#  elif __SIZEOF_POINTER__ == 4
#    define MYSTIC_ARCHITECTURE_BITS 32
#  else
#    define MYSTIC_ARCHITECTURE_BITS 0
#  endif
#elif defined(_M_X64) || defined(__x86_64__) || defined(__amd64__) || defined(_M_ARM64) || \
    defined(__aarch64__)
#  define MYSTIC_ARCHITECTURE_BITS 64
#elif defined(_M_IX86) || defined(__i386__) || defined(_M_ARM) || defined(__arm__)
#  define MYSTIC_ARCHITECTURE_BITS 32
#else
#  define MYSTIC_ARCHITECTURE_BITS 0
#endif

/// Endianness tags
/// These are pre-defined constant tags used as identifiers for the endianness of the architecture.
#define MYSTIC_ENDIANNESS_LITTLE 1
#define MYSTIC_ENDIANNESS_BIG 2
#define MYSTIC_ENDIANNESS_UNKNOWN 999

/// Endianness detection
/// This section sets the following macro:
/// MYSTIC_ENDIANNESS: The endianness of the detected architecture (little, big, or unknown).
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && defined(__ORDER_BIG_ENDIAN__)
#  if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#    define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_LITTLE
#  elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#    define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_BIG
#  else
#    define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_UNKNOWN
#  endif

/// Windows is always little-endian.
#elif defined(_WIN32) || defined(_WIN64)
#  define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_LITTLE

/// x64 and x86 architectures are always little-endian.
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X64 || \
    MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X86
#  define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_LITTLE

/// ARM and ARM64 architectures can be either little-endian or big-endian.
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM || \
    MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM64
#  if defined(__ARMEB__) || defined(__AARCH64EB__)
#    define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_BIG
#  elif defined(__ARMEL__) || defined(__AARCH64EL__) || defined(_M_ARM) || defined(_M_ARM64)
#    define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_LITTLE
#  else
#    define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_UNKNOWN
#  endif

#else
#  define MYSTIC_ENDIANNESS MYSTIC_ENDIANNESS_UNKNOWN
#endif

/// Guardrail 1
/// This section checks if the architecture is unknown and raises a compile-time error if it is,
/// unless the user has explicitly defined MYSTIC_ALLOW_UNKNOWN_ARCHITECTURE to allow unknown
/// architectures.
#if MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_UNKNOWN && \
    !defined(MYSTIC_ALLOW_UNKNOWN_ARCHITECTURE)
#  error \
      "Unknown architecture detected. Either use a supported architecture or define MYSTIC_ALLOW_UNKNOWN_ARCHITECTURE to allow unknown architectures."
#endif

/// Guardrail 2
/// MFW is a 64-bit-only framework.
/// This section first checks if the bitness is unknown and raises a compile-time error if it is,
/// unless the user has explicitly defined MYSTIC_ALLOW_UNKNOWN_ARCHITECTURE to allow unknown
/// architectures. Then, it checks if the bitness is 32 and raises a compile-time error if it is,
/// unless the user has explicitly defined MYSTIC_ALLOW_32BIT_ARCHITECTURE to allow 32-bit
/// architectures.
#if MYSTIC_ARCHITECTURE_BITS == 0 && !defined(MYSTIC_ALLOW_UNKNOWN_ARCHITECTURE)
#  error \
      "Unknown architecture bitness detected. " \
      "Either use a supported architecture or define MYSTIC_ALLOW_UNKNOWN_ARCHITECTURE to allow unknown architectures."
#elif MYSTIC_ARCHITECTURE_BITS == 32 && !defined(MYSTIC_ALLOW_32BIT_ARCHITECTURE)
#  error \
      "32-bit architecture detected. MFW is a 64-bit framework and does not support 32-bit architectures. " \
      "Either use a 64-bit architecture or define MYSTIC_ALLOW_32BIT_ARCHITECTURE to allow 32-bit architectures."
#endif

/// Guardrail 3
/// This section checks if the endianness is unknown and raises a compile-time error if it is,
/// unless the user has explicitly defined MYSTIC_ALLOW_UNKNOWN_ENDIANNESS to allow unknown
/// endianness.
#if MYSTIC_ENDIANNESS == MYSTIC_ENDIANNESS_UNKNOWN && !defined(MYSTIC_ALLOW_UNKNOWN_ENDIANNESS)
#  error \
      "Unknown endianness detected. " \
      "Either use a supported architecture or define MYSTIC_ALLOW_UNKNOWN_ENDIANNESS to allow unknown endianness."
#endif

/// Guardrail 4
/// Currently, MFW does not support ARM architectures. This section checks if the architecture is
/// ARM or ARM64 and raises a compile-time error if it is, unless the user has explicitly defined
/// MYSTIC_ALLOW_ARM_ARCHITECTURE to allow ARM architectures. This will be removed in the future
/// when ARM support is added to MFW.
#if (MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM ||    \
     MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM64) && \
    !defined(MYSTIC_ALLOW_ARM_ARCHITECTURE)
#  error \
      "ARM architecture detected. MFW does not currently support ARM architectures. " \
      "Either use a supported architecture or define MYSTIC_ALLOW_ARM_ARCHITECTURE to allow ARM architectures."
#endif

#endif  // MYSTIC_HAL_PUBLIC_HAL_ARCHITECTURE_DETECTION_MACROS_HPP_
