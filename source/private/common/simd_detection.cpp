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
/// @file simd_detection.cpp
/// @brief This file contains implementation for runtime logic for detecting the SIMD.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/compiler_detection_macros.hpp"

#if MYSTIC_COMPILER == MYSTIC_COMPILER_MSVC
#  include <intrin.h>
#endif

module mystic.hal.simd_detection;

import mystic.hal.cpuid;
import mystic.hal.detail;

namespace detail = mystic::hal::detail;

namespace {

/// --- SIMD Bits ---
constexpr detail::u32 kSseBit = 1U << 25;      // EDX
constexpr detail::u32 kSse2Bit = 1U << 26;     // EDX
constexpr detail::u32 kSse3Bit = 1U << 0;      // ECX
constexpr detail::u32 kSsee3Bit = 1U << 9;     // ECX
constexpr detail::u32 kSse41Bit = 1U << 19;    // ECX
constexpr detail::u32 kSse42Bit = 1U << 20;    // ECX
constexpr detail::u32 kOsxsaveBit = 1U << 27;  // ECX
constexpr detail::u32 kAvxBit = 1U << 28;      // ECX
constexpr detail::u32 kAvx2Bit = 1U << 5;      // EBX
constexpr detail::u32 kAvx512FBit = 1U << 16;  // EBX

/// --- XCR0 Bits ---
constexpr detail::u64 kXmmStateBit = 1ULL << 1;
constexpr detail::u64 kYmmStateBit = 1ULL << 2;
constexpr detail::u64 kOpmaskStateBit = 1ULL << 5;
constexpr detail::u64 kZmmHi256StateBit = 1ULL << 6;
constexpr detail::u64 kHi16ZmmStateBit = 1ULL << 7;

/// @brief Reads the value of the XCR0 register using the appropriate instruction based on the
/// compiler.
detail::u64 ReadXcr0() noexcept {
#if MYSTIC_COMPILER == MYSTIC_COMPILER_MSVC
  return static_cast<detail::u64>(_xgetbv(0));
#elif MYSTIC_COMPILER == MYSTIC_COMPILER_GCC || MYSTIC_COMPILER == MYSTIC_COMPILER_CLANG
  detail::u32 eax = 0, edx = 0;
  __asm__ volatile(".byte 0x0f, 0x01, 0xd0" : "=a"(eax), "=d"(edx) : "c"(0));  // NOLINT
  return (static_cast<detail::u64>(edx) << 32) | eax;
#else
  return 0;
#endif
}

}  // namespace

namespace mystic::hal::runtime {

Simd GetSimd() noexcept {
  detail::u32 max_leaf = detail::GetMaxCpuidLeaf();
  if (max_leaf < detail::kCpuidLeafBasicInfo) {
    return Simd::kUnknown;
  }

  const auto leaf1 = detail::ExecuteCpuid(1);
  Simd simd = Simd::kUnknown;
  if (leaf1.edx & kSseBit) {
    simd = Simd::kSse;
  }
  if (leaf1.edx & kSse2Bit) {
    simd = Simd::kSse2;
  }
  if (leaf1.ecx & kSse3Bit) {
    simd = Simd::kSse3;
  }
  if (leaf1.ecx & kSsee3Bit) {
    simd = Simd::kSsse3;
  }
  if (leaf1.ecx & kSse41Bit) {
    simd = Simd::kSse41;
  }
  if (leaf1.ecx & kSse42Bit) {
    simd = Simd::kSse42;
  }

  const bool has_osxsave = (leaf1.ecx & kOsxsaveBit) != 0;
  const bool has_avx_hw = (leaf1.ecx & kAvxBit) != 0;
  if (!has_osxsave || !has_avx_hw) {
    return simd;
  }

  const detail::u64 xcr0 = ReadXcr0();
  const bool os_supports_avx =
      (xcr0 & (kXmmStateBit | kYmmStateBit)) == (kXmmStateBit | kYmmStateBit);
  if (!os_supports_avx) {
    return simd;
  }
  simd = Simd::kAvx;

  if (max_leaf >= 7) {
    const auto leaf7 = detail::ExecuteCpuid(7);
    if (leaf7.ebx & kAvx2Bit) {
      simd = Simd::kAvx2;
    }
    if (leaf7.ebx & kAvx512FBit) {
      const bool os_supports_avx512 =
          (xcr0 & (kOpmaskStateBit | kZmmHi256StateBit | kHi16ZmmStateBit)) ==
          (kOpmaskStateBit | kZmmHi256StateBit | kHi16ZmmStateBit);
      if (os_supports_avx512) {
        simd = Simd::kAvx512;
      }
    }
  }

  return simd;
}

}  // namespace mystic::hal::runtime
