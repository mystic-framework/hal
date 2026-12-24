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
/// @file api.hpp
/// @brief This file contains API marker for the HAL module.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

#ifndef MYSTIC_HAL_PUBLIC_HAL_API_HPP_
#define MYSTIC_HAL_PUBLIC_HAL_API_HPP_

#if defined(MYSTIC_HAL_STATIC)
#  define MYSTIC_HAL_API
#elif defined(_WIN32)
#  if defined(MYSTIC_HAL_EXPORTS)
#    define MYSTIC_HAL_API __declspec(dllexport)
#  else
#    define MYSTIC_HAL_API __declspec(dllimport)
#  endif
#else
#  define MYSTIC_HAL_API __attribute__((visibility("default")))
#endif

#endif  // MYSTIC_HAL_PUBLIC_HAL_API_HPP_
