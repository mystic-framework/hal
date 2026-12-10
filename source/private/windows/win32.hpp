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
/// @file win32.hpp
/// @brief This file includes windows.h and sets the necessary macros to prevent conflicts with
/// other libraries.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

#ifndef MYSTIC_HAL_PRIVATE_WINDOWS_WIN32_HPP_
#define MYSTIC_HAL_PRIVATE_WINDOWS_WIN32_HPP_

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN  // NOLINT
#endif

#ifndef NOMINMAX
#  define NOMINMAX  // NOLINT
#endif

#ifndef NOGDI
#  define NOGDI  // NOLINT
#endif

#include <windows.h>

#undef min
#undef max
#undef near
#undef far
#undef small
#undef interface

#endif  // MYSTIC_HAL_PRIVATE_WINDOWS_WIN32_HPP_
