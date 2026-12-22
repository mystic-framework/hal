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
/// @file standard_detection.cppm
/// @brief This file contains constexpr functions for the C++ standard.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
///
/// @sa standard_detection_macros.hpp for preprocessor macros.
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/hal_export_marker.hpp"
#include "hal/standard_detection_macros.hpp"

export module mystic.hal.standard_detection;

import mystic.hal.detail;

namespace mystic::hal {

/// @brief Enum representing the C++ standard versions.
export enum class Standard : detail::u8 {
  kUnknown = 0,  ///< Unknown standard
  k03,           ///< C++98 / C++03 standard
  k11,           ///< C++11 standard
  k14,           ///< C++14 standard
  k17,           ///< C++17 standard
  k20,           ///< C++20 standard
  k23,           ///< C++23 standard
  k26,           ///< C++26 standard
};

/// --- String Conversion Functions ---

/// @brief Converts a Standard enum value to its corresponding string representation.
/// @param standard The Standard enum value to convert.
/// @return A string representation of the Standard enum value.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    Standard standard) noexcept {
  switch (standard) {
    case Standard::k03:
      return "C++03";
    case Standard::k11:
      return "C++11";
    case Standard::k14:
      return "C++14";
    case Standard::k17:
      return "C++17";
    case Standard::k20:
      return "C++20";
    case Standard::k23:
      return "C++23";
    case Standard::k26:
      return "C++26";
    case Standard::kUnknown:
    default:
      return "Unknown";
  }
}

namespace compile_time {

/// @brief Detects the C++ standard version at compile time.
/// @return The detected C++ standard version as a Standard enum value.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr Standard GetStandard() noexcept {
#if MYSTIC_STANDARD == MYSTIC_STANDARD_03
  return Standard::k03;
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_11
  return Standard::k11;
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_14
  return Standard::k14;
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_17
  return Standard::k17;
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_20
  return Standard::k20;
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_23
  return Standard::k23;
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_26
  return Standard::k26;
#else
  return Standard::kUnknown;
#endif
}

}  // namespace compile_time

}  // namespace mystic::hal
