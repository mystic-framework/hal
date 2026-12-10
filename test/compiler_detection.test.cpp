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
/// @file compiler_detection.test.cpp
/// @brief This file contains unit tests for the compiler detection module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

import mystic.hal.compiler_detection;
import mystic.hal.detail;

#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "hal/compiler_detection_macros.hpp"

TEST_CASE("ToString() functions return expected strings.",
          "[mystic][hal][compiler_detection][to_string]") {
  using mystic::hal::ToString;

  SECTION("Compiler enum") {
    auto compiler = GENERATE(values({mystic::hal::Compiler::kUnknown,
                                     mystic::hal::Compiler::kMsvc,
                                     mystic::hal::Compiler::kClang,
                                     mystic::hal::Compiler::kGcc,
                                     mystic::hal::Compiler::kIntel}));

    auto compiler_str = ToString(compiler);
    REQUIRE_FALSE(compiler_str.Empty());
    REQUIRE_FALSE(std::string(compiler_str.CStr()).empty());
  }

  SECTION("CompilerVersion struct") {
    mystic::hal::CompilerVersion version{.major = 1, .minor = 2, .patch = 3};
    auto version_str = ToString(version);

    REQUIRE_FALSE(version_str.Empty());
    REQUIRE(std::string(version_str.CStr()) == "1.2.3");
  }

  SECTION("CompilerVersion with multi-digit components") {
    mystic::hal::CompilerVersion version{.major = 18, .minor = 10, .patch = 123};
    REQUIRE(std::string(ToString(version).CStr()) == "18.10.123");
  }

  SECTION("CompilerInfo struct") {
    mystic::hal::CompilerInfo info{
        .compiler = mystic::hal::Compiler::kGcc,
        .version = {.major = 1, .minor = 2, .patch = 3},
    };
    auto info_str = ToString(info);

    // Expected format: "<Compiler> Version: Major.Minor.Patch"
    const std::string expected =
        std::string(ToString(mystic::hal::Compiler::kGcc).CStr()) + " Version: 1.2.3";

    REQUIRE_FALSE(info_str.Empty());
    REQUIRE(std::string(info_str.CStr()) == expected);
  }
}

TEST_CASE("ToString() is usable in constant expressions.",
          "[mystic][hal][compiler_detection][to_string_constexpr]") {
  using mystic::hal::ToString;

  constexpr mystic::hal::CompilerVersion kVersion{.major = 4, .minor = 5, .patch = 6};
  static_assert(ToString(kVersion) == mystic::hal::detail::InternalString32("4.5.6"));
  static_assert(ToString(mystic::hal::Compiler::kMsvc) ==
                mystic::hal::detail::InternalString32("MSVC"));

  constexpr mystic::hal::CompilerInfo kInfo{
      .compiler = mystic::hal::Compiler::kMsvc,
      .version = {.major = 19, .minor = 40, .patch = 0},
  };
  static_assert(ToString(kInfo) == mystic::hal::detail::InternalString64("MSVC Version: 19.40.0"));

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("Correct Compiler enum is returned at compile time.",
          "[mystic][hal][compiler_detection][compile_time_compiler]") {
  constexpr auto kCompiler = mystic::hal::compile_time::GetCompiler();
  static_assert(mystic::hal::compile_time::GetCompiler() == kCompiler);

#if MYSTIC_COMPILER == MYSTIC_COMPILER_MSVC
  REQUIRE(kCompiler == mystic::hal::Compiler::kMsvc);
#elif MYSTIC_COMPILER == MYSTIC_COMPILER_CLANG
  REQUIRE(kCompiler == mystic::hal::Compiler::kClang);
#elif MYSTIC_COMPILER == MYSTIC_COMPILER_GCC
  REQUIRE(kCompiler == mystic::hal::Compiler::kGcc);
#elif MYSTIC_COMPILER == MYSTIC_COMPILER_INTEL
  REQUIRE(kCompiler == mystic::hal::Compiler::kIntel);
#else
  REQUIRE(kCompiler == mystic::hal::Compiler::kUnknown);
#endif
}

TEST_CASE("CompilerVersion struct initializes correctly.",
          "[mystic][hal][compiler_detection][compiler_version_init]") {
  // Default constructor should initialize to zeroed values.
  mystic::hal::CompilerVersion version_default;
  REQUIRE(version_default.major == 0);
  REQUIRE(version_default.minor == 0);
  REQUIRE(version_default.patch == 0);

  // Designated initializers should populate fields as provided.
  mystic::hal::CompilerVersion version{.major = 18, .minor = 1, .patch = 6};
  REQUIRE(version.major == 18);
  REQUIRE(version.minor == 1);
  REQUIRE(version.patch == 6);
}

TEST_CASE("CompilerInfo struct initializes correctly.",
          "[mystic][hal][compiler_detection][compiler_info_init]") {
  // Default initialization should produce an unknown compiler with a zeroed version.
  mystic::hal::CompilerInfo info_default;
  REQUIRE(info_default.compiler == mystic::hal::Compiler::kUnknown);
  REQUIRE(info_default.version.major == 0);
  REQUIRE(info_default.version.minor == 0);
  REQUIRE(info_default.version.patch == 0);

  // Designated initializers should populate fields as provided.
  mystic::hal::CompilerInfo info{
      .compiler = mystic::hal::Compiler::kClang,
      .version = {.major = 18, .minor = 1, .patch = 6},
  };
  REQUIRE(info.compiler == mystic::hal::Compiler::kClang);
  REQUIRE(info.version.major == 18);
  REQUIRE(info.version.minor == 1);
  REQUIRE(info.version.patch == 6);
}

TEST_CASE("GetCompilerVersion() returns valid version components.",
          "[mystic][hal][compiler_detection][get_compiler_version]") {
  constexpr auto kVersion = mystic::hal::compile_time::GetCompilerVersion();
  static_assert(mystic::hal::compile_time::GetCompilerVersion().major == kVersion.major);

  REQUIRE(kVersion.major >= 0);
  REQUIRE(kVersion.minor >= 0);
  REQUIRE(kVersion.patch >= 0);
  REQUIRE(kVersion.major == MYSTIC_COMPILER_VERSION_MAJOR);
  REQUIRE(kVersion.minor == MYSTIC_COMPILER_VERSION_MINOR);
  REQUIRE(kVersion.patch == MYSTIC_COMPILER_VERSION_PATCH);
}

TEST_CASE("GetCompilerInfo() returns consistent compiler information.",
          "[mystic][hal][compiler_detection][get_compiler_info]") {
  constexpr auto kInfo = mystic::hal::compile_time::GetCompilerInfo();
  constexpr auto kCompiler = mystic::hal::compile_time::GetCompiler();
  constexpr auto kVersion = mystic::hal::compile_time::GetCompilerVersion();

  static_assert(kInfo.compiler == kCompiler);
  static_assert(kInfo.version.major == kVersion.major);
  static_assert(kInfo.version.minor == kVersion.minor);
  static_assert(kInfo.version.patch == kVersion.patch);

  REQUIRE(kInfo.compiler == kCompiler);
  REQUIRE(kInfo.version.major == kVersion.major);
  REQUIRE(kInfo.version.minor == kVersion.minor);
  REQUIRE(kInfo.version.patch == kVersion.patch);

  // The string form must always be non-empty and contain the version suffix.
  auto info_str = mystic::hal::ToString(kInfo);
  REQUIRE_FALSE(info_str.Empty());
  REQUIRE(std::string(info_str.CStr()).find(" Version: ") != std::string::npos);
}

TEST_CASE("GetCompilerVersionAsInt() returns valid version integer.",
          "[mystic][hal][compiler_detection][get_compiler_version_int]") {
  constexpr int kVersionInt = mystic::hal::compile_time::GetCompilerVersionAsInt();
  static_assert(mystic::hal::compile_time::GetCompilerVersionAsInt() == kVersionInt);

#if MYSTIC_COMPILER != MYSTIC_COMPILER_UNKNOWN
  REQUIRE(kVersionInt > 0);
#endif
  REQUIRE(kVersionInt == MYSTIC_COMPILER_VERSION);
}
