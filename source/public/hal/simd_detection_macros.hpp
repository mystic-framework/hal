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
/// @file simd_detection_macros.hpp
/// @brief This file contains macros for detecting the SIMD.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
///
/// @note SIMD detection layer is only supported on x86/x64 architectures. For other architectures,
/// the SIMD detection layer will not be available.
///
/// @sa simd_detection.cppm for runtime SIMD detection.
/// ------------------------------------------------------------------------------------------------

#ifndef MYSTIC_HAL_PUBLIC_HAL_SIMD_DETECTION_MACROS_HPP_
#define MYSTIC_HAL_PUBLIC_HAL_SIMD_DETECTION_MACROS_HPP_

/// SIMD tags
/// These are pre-defined constant tags used as identifiers for the SIMD.
#define MYSTIC_SIMD_AVX512 1  ///< AVX-512
#define MYSTIC_SIMD_AVX2 2    ///< AVX 2
#define MYSTIC_SIMD_AVX 3     ///< AVX
#define MYSTIC_SIMD_SSE4_2 4  ///< SSE 4.2
#define MYSTIC_SIMD_SSE4_1 5  ///< SSE 4.1
#define MYSTIC_SIMD_SSSE3 6   ///< SSSE 3
#define MYSTIC_SIMD_SSE3 7    ///< SSE 3
#define MYSTIC_SIMD_SSE2 8    ///< SSE 2
#define MYSTIC_SIMD_SSE 9     ///< SSE
#define MYSTIC_SIMD_NONE 0    ///< No SIMD support

/// SIMD detection
/// This section sets the following macros:
/// MYSTIC_SIMD: The detected SIMD (one of the above tags).
#if defined(__AVX512F__)
#  define MYSTIC_SIMD MYSTIC_SIMD_AVX512
#elif defined(__AVX2__)
#  define MYSTIC_SIMD MYSTIC_SIMD_AVX2
#elif defined(__AVX__)
#  define MYSTIC_SIMD MYSTIC_SIMD_AVX
#elif defined(__SSE4_2__)
#  define MYSTIC_SIMD MYSTIC_SIMD_SSE4_2
#elif defined(__SSE4_1__)
#  define MYSTIC_SIMD MYSTIC_SIMD_SSE4_1
#elif defined(__SSSE3__)
#  define MYSTIC_SIMD MYSTIC_SIMD_SSSE3
#elif defined(__SSE3__)
#  define MYSTIC_SIMD MYSTIC_SIMD_SSE3
#elif defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#  define MYSTIC_SIMD MYSTIC_SIMD_SSE2
#elif defined(_M_IX86_FP) && _M_IX86_FP == 1
#  define MYSTIC_SIMD MYSTIC_SIMD_SSE
#else
#  define MYSTIC_SIMD MYSTIC_SIMD_NONE
#endif

#endif  // MYSTIC_HAL_PUBLIC_HAL_SIMD_DETECTION_MACROS_HPP_
