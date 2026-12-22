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
/// @file standard_detection.test.cpp
/// @brief This file contains unit tests for the C++ standard detection module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

import mystic.hal.standard_detection;
import mystic.hal.detail;

#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "hal/standard_detection_macros.hpp"

TEST_CASE("ToString() returns expected strings for Standard enum.",
          "[mystic][hal][standard_detection][to_string]") {
  using mystic::hal::Standard;
  using mystic::hal::ToString;

  SECTION("All enumerators produce non-empty strings") {
    auto standard = GENERATE(values({Standard::kUnknown,
                                     Standard::k03,
                                     Standard::k11,
                                     Standard::k14,
                                     Standard::k17,
                                     Standard::k20,
                                     Standard::k23,
                                     Standard::k26}));

    auto standard_str = ToString(standard);
    REQUIRE_FALSE(standard_str.Empty());
    REQUIRE_FALSE(std::string(standard_str.CStr()).empty());
  }

  SECTION("Specific enumerators match expected labels") {
    REQUIRE(std::string(ToString(Standard::kUnknown).CStr()) == "Unknown");
    REQUIRE(std::string(ToString(Standard::k03).CStr()) == "C++03");
    REQUIRE(std::string(ToString(Standard::k11).CStr()) == "C++11");
    REQUIRE(std::string(ToString(Standard::k14).CStr()) == "C++14");
    REQUIRE(std::string(ToString(Standard::k17).CStr()) == "C++17");
    REQUIRE(std::string(ToString(Standard::k20).CStr()) == "C++20");
    REQUIRE(std::string(ToString(Standard::k23).CStr()) == "C++23");
    REQUIRE(std::string(ToString(Standard::k26).CStr()) == "C++26");
  }
}

TEST_CASE("ToString() is usable in constant expressions.",
          "[mystic][hal][standard_detection][to_string_constexpr]") {
  using mystic::hal::Standard;
  using mystic::hal::ToString;
  using mystic::hal::detail::InternalString32;

  static_assert(ToString(Standard::kUnknown) == InternalString32("Unknown"));
  static_assert(ToString(Standard::k03) == InternalString32("C++03"));
  static_assert(ToString(Standard::k11) == InternalString32("C++11"));
  static_assert(ToString(Standard::k14) == InternalString32("C++14"));
  static_assert(ToString(Standard::k17) == InternalString32("C++17"));
  static_assert(ToString(Standard::k20) == InternalString32("C++20"));
  static_assert(ToString(Standard::k23) == InternalString32("C++23"));
  static_assert(ToString(Standard::k26) == InternalString32("C++26"));

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("Correct Standard enum is returned at compile time.",
          "[mystic][hal][standard_detection][compile_time_standard]") {
  constexpr auto kStandard = mystic::hal::compile_time::GetStandard();
  static_assert(mystic::hal::compile_time::GetStandard() == kStandard);

#if MYSTIC_STANDARD == MYSTIC_STANDARD_03
  REQUIRE(kStandard == mystic::hal::Standard::k03);
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_11
  REQUIRE(kStandard == mystic::hal::Standard::k11);
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_14
  REQUIRE(kStandard == mystic::hal::Standard::k14);
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_17
  REQUIRE(kStandard == mystic::hal::Standard::k17);
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_20
  REQUIRE(kStandard == mystic::hal::Standard::k20);
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_23
  REQUIRE(kStandard == mystic::hal::Standard::k23);
#elif MYSTIC_STANDARD == MYSTIC_STANDARD_26
  REQUIRE(kStandard == mystic::hal::Standard::k26);
#else
  REQUIRE(kStandard == mystic::hal::Standard::kUnknown);
#endif
}
