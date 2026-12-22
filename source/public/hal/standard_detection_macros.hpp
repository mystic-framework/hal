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
/// @file standard_detection_macros.hpp
/// @brief This file contains macros for detecting the C++ standard.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
///
/// @sa standard_detection.cppm for runtime C++ standard detection.
/// ------------------------------------------------------------------------------------------------

#ifndef MYSTIC_HAL_PUBLIC_HAL_STANDARD_DETECTION_MACROS_HPP_
#define MYSTIC_HAL_PUBLIC_HAL_STANDARD_DETECTION_MACROS_HPP_

#include "hal/compiler_detection_macros.hpp"

/// C++ standard tags
/// These are pre-defined constant tags used as identifiers for the C++ standard.
#define MYSTIC_STANDARD_03 1       ///< C++03 / C++98
#define MYSTIC_STANDARD_11 2       ///< C++11
#define MYSTIC_STANDARD_14 4       ///< C++14
#define MYSTIC_STANDARD_17 5       ///< C++17
#define MYSTIC_STANDARD_20 6       ///< C++20
#define MYSTIC_STANDARD_23 7       ///< C++23
#define MYSTIC_STANDARD_26 8       ///< C++26
#define MYSTIC_STANDARD_UNKNOWN 0  ///< Unknown C++ standard

/// Temporary macro to store active standard.
#if MYSTIC_COMPILER == MYSTIC_COMPILER_MSVC && defined(_MSC_LANG)
#  define MYSTIC_CPP_STANDARD _MSC_LANG
#elif defined(__cplusplus)
#  define MYSTIC_CPP_STANDARD __cplusplus
#else
#  define MYSTIC_CPP_STANDARD 0L
#endif

/// C++ standard detection
/// This section sets the following macros:
/// MYSTIC_STANDARD: The detected C++ standard (one of the above tags).
#if MYSTIC_CPP_STANDARD >= 202603L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_26
#elif MYSTIC_CPP_STANDARD >= 202302L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_23
#elif MYSTIC_CPP_STANDARD >= 202002L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_20
#elif MYSTIC_CPP_STANDARD >= 201703L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_17
#elif MYSTIC_CPP_STANDARD >= 201402L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_14
#elif MYSTIC_CPP_STANDARD >= 201103L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_11
#elif MYSTIC_CPP_STANDARD >= 199711L
#  define MYSTIC_STANDARD MYSTIC_STANDARD_03
#else
#  define MYSTIC_STANDARD MYSTIC_STANDARD_UNKNOWN
#endif

#undef MYSTIC_CPP_STANDARD

#endif  // MYSTIC_HAL_PUBLIC_HAL_STANDARD_DETECTION_MACROS_HPP_
