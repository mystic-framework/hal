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
/// @file cpuid.cppm
/// @brief This file contains the implementation of the CPUID instruction for x86/x64 architectures.
///
/// @note For CPUID-related code such a leaf constants and returns we use `unsigned int` instead of
/// `detail::u32` to match GLIBC's `__get_cpuid` and `__get_cpuid_count` functions, which also use
/// `unsigned int`.
///
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/compiler_detection_macros.hpp"

#if MYSTIC_COMPILER == MYSTIC_COMPILER_MSVC
#  include <intrin.h>  // For __cpuidex
#else
#  include <cpuid.h>  // For __get_cpuid and __get_cpuid_count
#endif

export module mystic.hal.cpuid;

namespace mystic::hal::detail {

export inline constexpr unsigned int kCpuidLeafBasicInfo = 0x0U;
export inline constexpr unsigned int kCpuidLeafExtendedInfo = 0x80000000U;

/// @brief Struct to hold the result of the CPUID instruction.
export struct CpuidResult {
  unsigned int eax = 0;  ///< EAX register value
  unsigned int ebx = 0;  ///< EBX register value
  unsigned int ecx = 0;  ///< ECX register value
  unsigned int edx = 0;  ///< EDX register value
};

/// @brief Executes the CPUID instruction with the given function and subfunction IDs.
///
/// @param function_id The CPUID function ID.
/// @param subfunction_id The CPUID subfunction ID (default is 0).
/// @return A CpuidResult struct containing the values of the EAX, EBX, ECX, and EDX registers after
/// executing the CPUID instruction.
export inline CpuidResult ExecuteCpuid(unsigned int function_id,
                                       unsigned int subfunction_id = 0U) noexcept {
  CpuidResult result{};

#if MYSTIC_COMPILER == MYSTIC_COMPILER_MSVC
  int cpu_info[4];  // NOLINT(modernize-avoid-c-arrays)
  __cpuidex(cpu_info, static_cast<int>(function_id), static_cast<int>(subfunction_id));
  result.eax = static_cast<unsigned int>(cpu_info[0]);
  result.ebx = static_cast<unsigned int>(cpu_info[1]);
  result.ecx = static_cast<unsigned int>(cpu_info[2]);
  result.edx = static_cast<unsigned int>(cpu_info[3]);
#else
  unsigned int eax = 0, ebx = 0, ecx = 0, edx = 0;
  __cpuid_count(function_id, subfunction_id, eax, ebx, ecx, edx);
  result.eax = eax;
  result.ebx = ebx;
  result.ecx = ecx;
  result.edx = edx;
#endif

  return result;
}

/// @brief Retrieves the maximum supported CPUID leaf.
/// @return The maximum supported CPUID leaf as an unsigned integer.
export inline unsigned int GetMaxCpuidLeaf() noexcept {
  const auto result = ExecuteCpuid(kCpuidLeafBasicInfo);
  return result.eax;
}

/// @brief Retrieves the maximum supported extended CPUID leaf.
/// @return The maximum supported extended CPUID leaf as an unsigned integer.
export inline unsigned int GetMaxExtendedCpuidLeaf() noexcept {
  const auto result = ExecuteCpuid(kCpuidLeafExtendedInfo);
  if (result.eax >= kCpuidLeafExtendedInfo) {
    return result.eax;
  }
  return 0U;
}

}  // namespace mystic::hal::detail
