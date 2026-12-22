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
/// @file simd_detection.cppm
/// @brief This file contains runtime logic for detecting the Simd.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
///
/// This file exposes two sets of functions:
/// - mystic::hal::compile_time: These functions expose the same macros defined in
///   `simd_detection_macros.hpp`, but as constexpr functions.
/// - mystic::hal::runtime: These functions expose runtime logic for detecting the Simd.
///
/// @note Simd detection layer is only supported for x64 and x86 architectures.
///
/// @sa simd_detection_macros.hpp for preprocessor macros.
/// @sa simd_detection.cpp for implementation.
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/simd_detection_macros.hpp"
#include "hal/hal_export_marker.hpp"

export module mystic.hal.simd_detection;

import mystic.hal.detail;

namespace mystic::hal {

/// @brief Enum representing different Simd instruction sets.
export enum class Simd : detail::u8 {
  kUnknown = 0,  ///< Represents unknown Simd instruction set.
  kSse,          ///< Represents the SSE instruction set.
  kSse2,         ///< Represents the SSE2 instruction set.
  kSse3,         ///< Represents the SSE3 instruction set.
  kSsse3,        ///< Represents the SSSE3 instruction set.
  kSse41,        ///< Represents the SSE4.1 instruction set.
  kSse42,        ///< Represents the SSE4.2 instruction set.
  kAvx,          ///< Represents the AVX instruction set.
  kAvx2,         ///< Represents the AVX2 instruction set.
  kAvx512,       ///< Represents the AVX-512 instruction set.
};

/// --- String Conversion Functions ---

/// @brief Converts a Simd enum value to its corresponding string representation.
/// @param simd The Simd enum value to convert.
/// @return A string representation of the Simd instruction set.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(Simd simd) noexcept {
  switch (simd) {
    case Simd::kSse:
      return "SSE";
    case Simd::kSse2:
      return "SSE2";
    case Simd::kSse3:
      return "SSE3";
    case Simd::kSsse3:
      return "SSSE3";
    case Simd::kSse41:
      return "SSE4.1";
    case Simd::kSse42:
      return "SSE4.2";
    case Simd::kAvx:
      return "AVX";
    case Simd::kAvx2:
      return "AVX2";
    case Simd::kAvx512:
      return "AVX-512";
    case Simd::kUnknown:
    default:
      return "Unknown";
  }
}

namespace compile_time {

/// @brief Returns the Simd instruction set detected at compile time.
/// @return The detected Simd instruction at compile time.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr Simd GetSimd() noexcept {
#if MYSTIC_SIMD == MYSTIC_SIMD_AVX512
  return Simd::kAvx512;
#elif MYSTIC_SIMD == MYSTIC_SIMD_AVX2
  return Simd::kAvx2;
#elif MYSTIC_SIMD == MYSTIC_SIMD_AVX
  return Simd::kAvx;
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE42
  return Simd::kSse42;
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE41
  return Simd::kSse41;
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSSE3
  return Simd::kSsse3;
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE3
  return Simd::kSse3;
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE2
  return Simd::kSse2;
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE
  return Simd::kSse;
#else
  return Simd::kUnknown;
#endif
}

}  // namespace compile_time

namespace runtime {

/// @brief Returns the Simd instruction set detected at runtime.
/// @return The detected Simd instruction at runtime.
export MYSTIC_HAL_INTERNAL_EXPORT Simd GetSimd() noexcept;

}  // namespace runtime

}  // namespace mystic::hal
