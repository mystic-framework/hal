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
/// @file simd_detection.test.cpp
/// @brief This file contains unit tests for the SIMD detection module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

import mystic.hal.simd_detection;
import mystic.hal.detail;

#include <string>

#include <catch2/catch_test_macros.hpp>

#include "hal/simd_detection_macros.hpp"

TEST_CASE("ToString() returns expected strings for Simd.",
          "[mystic][hal][simd_detection][to_string]") {
  using mystic::hal::Simd;
  using mystic::hal::ToString;

  REQUIRE(std::string(ToString(Simd::kUnknown).CStr()) == "Unknown");
  REQUIRE(std::string(ToString(Simd::kSse).CStr()) == "SSE");
  REQUIRE(std::string(ToString(Simd::kSse2).CStr()) == "SSE2");
  REQUIRE(std::string(ToString(Simd::kSse3).CStr()) == "SSE3");
  REQUIRE(std::string(ToString(Simd::kSsse3).CStr()) == "SSSE3");
  REQUIRE(std::string(ToString(Simd::kSse41).CStr()) == "SSE4.1");
  REQUIRE(std::string(ToString(Simd::kSse42).CStr()) == "SSE4.2");
  REQUIRE(std::string(ToString(Simd::kAvx).CStr()) == "AVX");
  REQUIRE(std::string(ToString(Simd::kAvx2).CStr()) == "AVX2");
  REQUIRE(std::string(ToString(Simd::kAvx512).CStr()) == "AVX-512");
}

TEST_CASE("ToString() returns Unknown for out-of-range Simd values.",
          "[mystic][hal][simd_detection][to_string_out_of_range]") {
  const auto simd = static_cast<mystic::hal::Simd>(100);
  REQUIRE(std::string(mystic::hal::ToString(simd).CStr()) == "Unknown");
}

TEST_CASE("Simd ToString() is usable in constant expressions.",
          "[mystic][hal][simd_detection][to_string_constexpr]") {
  using mystic::hal::Simd;
  using mystic::hal::ToString;

  static_assert(ToString(Simd::kUnknown) == mystic::hal::detail::InternalString32("Unknown"));
  static_assert(ToString(Simd::kAvx2) == mystic::hal::detail::InternalString32("AVX2"));
  static_assert(ToString(Simd::kAvx512) == mystic::hal::detail::InternalString32("AVX-512"));

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("Correct Simd enum is returned at compile time.",
          "[mystic][hal][simd_detection][compile_time_simd]") {
  constexpr auto kSimd = mystic::hal::compile_time::GetSimd();
  static_assert(mystic::hal::compile_time::GetSimd() == kSimd);

#if MYSTIC_SIMD == MYSTIC_SIMD_AVX512
  REQUIRE(kSimd == mystic::hal::Simd::kAvx512);
#elif MYSTIC_SIMD == MYSTIC_SIMD_AVX2
  REQUIRE(kSimd == mystic::hal::Simd::kAvx2);
#elif MYSTIC_SIMD == MYSTIC_SIMD_AVX
  REQUIRE(kSimd == mystic::hal::Simd::kAvx);
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE42
  REQUIRE(kSimd == mystic::hal::Simd::kSse42);
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE41
  REQUIRE(kSimd == mystic::hal::Simd::kSse41);
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSSE3
  REQUIRE(kSimd == mystic::hal::Simd::kSsse3);
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE3
  REQUIRE(kSimd == mystic::hal::Simd::kSse3);
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE2
  REQUIRE(kSimd == mystic::hal::Simd::kSse2);
#elif MYSTIC_SIMD == MYSTIC_SIMD_SSE
  REQUIRE(kSimd == mystic::hal::Simd::kSse);
#else
  REQUIRE(kSimd == mystic::hal::Simd::kUnknown);
#endif
}

TEST_CASE("Runtime GetSimd() returns a valid and stable value.",
          "[mystic][hal][simd_detection][runtime_simd]") {
  const auto simd = mystic::hal::runtime::GetSimd();

  REQUIRE(static_cast<int>(simd) >= static_cast<int>(mystic::hal::Simd::kUnknown));
  REQUIRE(static_cast<int>(simd) <= static_cast<int>(mystic::hal::Simd::kAvx512));
  REQUIRE(mystic::hal::runtime::GetSimd() == simd);
}

TEST_CASE("Runtime Simd is at least the compile-time Simd.",
          "[mystic][hal][simd_detection][runtime_vs_compile_time]") {
  constexpr auto kCompileTimeSimd = mystic::hal::compile_time::GetSimd();
  const auto runtime_simd = mystic::hal::runtime::GetSimd();

  REQUIRE(static_cast<int>(runtime_simd) >= static_cast<int>(kCompileTimeSimd));
}

TEST_CASE("Runtime Simd is at least AVX2 on CI runners.",
          "[mystic][hal][simd_detection][runtime_ci]") {
#if defined(MYSTIC_HAL_LOCAL_BUILD)
  SKIP("Runner-specific expectation, skipped on local builds.");
#else
  const auto simd = mystic::hal::runtime::GetSimd();
  REQUIRE(static_cast<int>(simd) >= static_cast<int>(mystic::hal::Simd::kAvx2));
#endif
}
