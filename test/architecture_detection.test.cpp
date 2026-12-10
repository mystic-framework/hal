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
/// @file architecture_detection.test.cpp
/// @brief This file contains unit tests for the architecture detection module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

import mystic.hal.architecture_detection;
import mystic.hal.detail;

#include <bit>
#include <string>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "hal/architecture_detection_macros.hpp"

// On GitHub Actions, all runners (Linux and Windows) are x64, 64-bit and little-endian.

TEST_CASE("Architecture ToString() functions return expected strings.",
          "[mystic][hal][architecture_detection][to_string]") {
  using mystic::hal::ToString;

  SECTION("Architecture enum") {
    auto architecture = GENERATE(values({mystic::hal::Architecture::kUnknown,
                                         mystic::hal::Architecture::kX86,
                                         mystic::hal::Architecture::kX64,
                                         mystic::hal::Architecture::kArm,
                                         mystic::hal::Architecture::kArm64}));

    auto architecture_str = ToString(architecture);
    REQUIRE_FALSE(architecture_str.Empty());
    REQUIRE_FALSE(std::string(architecture_str.CStr()).empty());
  }

  SECTION("Architecture enum exact strings") {
    REQUIRE(std::string(ToString(mystic::hal::Architecture::kUnknown).CStr()) == "Unknown");
    REQUIRE(std::string(ToString(mystic::hal::Architecture::kX86).CStr()) == "x86");
    REQUIRE(std::string(ToString(mystic::hal::Architecture::kX64).CStr()) == "x64");
    REQUIRE(std::string(ToString(mystic::hal::Architecture::kArm).CStr()) == "ARM");
    REQUIRE(std::string(ToString(mystic::hal::Architecture::kArm64).CStr()) == "ARM64");
  }

  SECTION("Architecture enum out-of-range value falls back to Unknown") {
    auto architecture_str = ToString(static_cast<mystic::hal::Architecture>(99));
    REQUIRE(std::string(architecture_str.CStr()) == "Unknown");
  }

  SECTION("ArchitectureBitness enum") {
    auto bitness = GENERATE(values({mystic::hal::ArchitectureBitness::kUnknown,
                                    mystic::hal::ArchitectureBitness::k32Bit,
                                    mystic::hal::ArchitectureBitness::k64Bit}));

    auto bitness_str = ToString(bitness);
    REQUIRE_FALSE(bitness_str.Empty());
    REQUIRE_FALSE(std::string(bitness_str.CStr()).empty());
  }

  SECTION("ArchitectureBitness enum exact strings") {
    REQUIRE(std::string(ToString(mystic::hal::ArchitectureBitness::kUnknown).CStr()) == "Unknown");
    REQUIRE(std::string(ToString(mystic::hal::ArchitectureBitness::k32Bit).CStr()) == "32-bit");
    REQUIRE(std::string(ToString(mystic::hal::ArchitectureBitness::k64Bit).CStr()) == "64-bit");
  }

  SECTION("ArchitectureBitness enum out-of-range value falls back to Unknown") {
    auto bitness_str = ToString(static_cast<mystic::hal::ArchitectureBitness>(99));
    REQUIRE(std::string(bitness_str.CStr()) == "Unknown");
  }

  SECTION("ArchitectureEndianness enum") {
    auto endianness = GENERATE(values({mystic::hal::ArchitectureEndianness::kUnknown,
                                       mystic::hal::ArchitectureEndianness::kLittle,
                                       mystic::hal::ArchitectureEndianness::kBig}));

    auto endianness_str = ToString(endianness);
    REQUIRE_FALSE(endianness_str.Empty());
    REQUIRE_FALSE(std::string(endianness_str.CStr()).empty());
  }

  SECTION("ArchitectureEndianness enum exact strings") {
    REQUIRE(std::string(ToString(mystic::hal::ArchitectureEndianness::kUnknown).CStr()) ==
            "Unknown");
    REQUIRE(std::string(ToString(mystic::hal::ArchitectureEndianness::kLittle).CStr()) ==
            "Little-endian");
    REQUIRE(std::string(ToString(mystic::hal::ArchitectureEndianness::kBig).CStr()) ==
            "Big-endian");
  }

  SECTION("ArchitectureEndianness enum out-of-range value falls back to Unknown") {
    auto endianness_str = ToString(static_cast<mystic::hal::ArchitectureEndianness>(99));
    REQUIRE(std::string(endianness_str.CStr()) == "Unknown");
  }

  SECTION("ArchitectureInfo struct") {
    mystic::hal::ArchitectureInfo info{
        .architecture = mystic::hal::Architecture::kX64,
        .bitness = mystic::hal::ArchitectureBitness::k64Bit,
        .endianness = mystic::hal::ArchitectureEndianness::kLittle,
    };
    auto info_str = ToString(info);

    // Expected format: "<Architecture> (<Bitness>, <Endianness>)"
    REQUIRE_FALSE(info_str.Empty());
    REQUIRE(std::string(info_str.CStr()) == "x64 (64-bit, Little-endian)");
  }

  SECTION("ArchitectureInfo struct with default values") {
    mystic::hal::ArchitectureInfo info;
    REQUIRE(std::string(ToString(info).CStr()) == "Unknown (Unknown, Unknown)");
  }

  SECTION("ArchitectureInfo struct with other values") {
    mystic::hal::ArchitectureInfo info{
        .architecture = mystic::hal::Architecture::kArm,
        .bitness = mystic::hal::ArchitectureBitness::k32Bit,
        .endianness = mystic::hal::ArchitectureEndianness::kBig,
    };
    REQUIRE(std::string(ToString(info).CStr()) == "ARM (32-bit, Big-endian)");
  }
}

TEST_CASE("Architecture ToString() is usable in constant expressions.",
          "[mystic][hal][architecture_detection][to_string_constexpr]") {
  using mystic::hal::ToString;
  using mystic::hal::detail::InternalString32;
  using mystic::hal::detail::InternalString64;

  static_assert(ToString(mystic::hal::Architecture::kX64) == InternalString32("x64"));
  static_assert(ToString(mystic::hal::ArchitectureBitness::k64Bit) == InternalString32("64-bit"));
  static_assert(ToString(mystic::hal::ArchitectureEndianness::kLittle) ==
                InternalString32("Little-endian"));

  constexpr mystic::hal::ArchitectureInfo kInfo{
      .architecture = mystic::hal::Architecture::kX64,
      .bitness = mystic::hal::ArchitectureBitness::k64Bit,
      .endianness = mystic::hal::ArchitectureEndianness::kLittle,
  };
  static_assert(ToString(kInfo) == InternalString64("x64 (64-bit, Little-endian)"));

  constexpr mystic::hal::ArchitectureInfo kDefaultInfo;
  static_assert(ToString(kDefaultInfo) == InternalString64("Unknown (Unknown, Unknown)"));

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("Architecture enums have the expected underlying types.",
          "[mystic][hal][architecture_detection][enum_layout]") {
  static_assert(sizeof(mystic::hal::Architecture) == 1);
  static_assert(sizeof(mystic::hal::ArchitectureBitness) == 1);
  static_assert(sizeof(mystic::hal::ArchitectureEndianness) == 1);

  static_assert(std::is_signed_v<std::underlying_type_t<mystic::hal::Architecture>>);
  static_assert(std::is_signed_v<std::underlying_type_t<mystic::hal::ArchitectureBitness>>);
  static_assert(std::is_signed_v<std::underlying_type_t<mystic::hal::ArchitectureEndianness>>);

  // kUnknown must be the zero value so that value-initialization yields "unknown".
  static_assert(static_cast<int>(mystic::hal::Architecture::kUnknown) == 0);
  static_assert(static_cast<int>(mystic::hal::ArchitectureBitness::kUnknown) == 0);
  static_assert(static_cast<int>(mystic::hal::ArchitectureEndianness::kUnknown) == 0);

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("ArchitectureInfo struct initializes correctly.",
          "[mystic][hal][architecture_detection][architecture_info_init]") {
  // Default initialization should produce unknown values.
  mystic::hal::ArchitectureInfo info_default;
  REQUIRE(info_default.architecture == mystic::hal::Architecture::kUnknown);
  REQUIRE(info_default.bitness == mystic::hal::ArchitectureBitness::kUnknown);
  REQUIRE(info_default.endianness == mystic::hal::ArchitectureEndianness::kUnknown);

  // Designated initializers should populate fields as provided.
  mystic::hal::ArchitectureInfo info{
      .architecture = mystic::hal::Architecture::kArm64,
      .bitness = mystic::hal::ArchitectureBitness::k64Bit,
      .endianness = mystic::hal::ArchitectureEndianness::kBig,
  };
  REQUIRE(info.architecture == mystic::hal::Architecture::kArm64);
  REQUIRE(info.bitness == mystic::hal::ArchitectureBitness::k64Bit);
  REQUIRE(info.endianness == mystic::hal::ArchitectureEndianness::kBig);
}

TEST_CASE("Correct Architecture enum is returned at compile time.",
          "[mystic][hal][architecture_detection][compile_time_architecture]") {
  constexpr auto kArchitecture = mystic::hal::compile_time::GetArchitecture();
  static_assert(mystic::hal::compile_time::GetArchitecture() == kArchitecture);

#if MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X86
  REQUIRE(kArchitecture == mystic::hal::Architecture::kX86);
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X64
  REQUIRE(kArchitecture == mystic::hal::Architecture::kX64);
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM
  REQUIRE(kArchitecture == mystic::hal::Architecture::kArm);
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM64
  REQUIRE(kArchitecture == mystic::hal::Architecture::kArm64);
#else
  REQUIRE(kArchitecture == mystic::hal::Architecture::kUnknown);
#endif

// Since these tests rely on a specific architecture, we'll skip on local builds.
#ifndef MYSTIC_HAL_LOCAL_BUILD
  // GitHub Actions runners are x64.
  REQUIRE(kArchitecture == mystic::hal::Architecture::kX64);
#endif  // MYSTIC_HAL_LOCAL_BUILD
}

TEST_CASE("Correct ArchitectureBitness enum is returned at compile time.",
          "[mystic][hal][architecture_detection][compile_time_bitness]") {
  constexpr auto kBitness = mystic::hal::compile_time::GetArchitectureBitness();
  static_assert(mystic::hal::compile_time::GetArchitectureBitness() == kBitness);

#if MYSTIC_ARCHITECTURE_BITS == 32
  REQUIRE(kBitness == mystic::hal::ArchitectureBitness::k32Bit);
#elif MYSTIC_ARCHITECTURE_BITS == 64
  REQUIRE(kBitness == mystic::hal::ArchitectureBitness::k64Bit);
#else
  REQUIRE(kBitness == mystic::hal::ArchitectureBitness::kUnknown);
#endif

// Since these tests rely on a specific architecture, we'll skip on local builds.
#ifndef MYSTIC_HAL_LOCAL_BUILD
  // GitHub Actions runners are 64-bit.
  REQUIRE(kBitness == mystic::hal::ArchitectureBitness::k64Bit);
#endif  // MYSTIC_HAL_LOCAL_BUILD
}

TEST_CASE("Correct ArchitectureEndianness enum is returned at compile time.",
          "[mystic][hal][architecture_detection][compile_time_endianness]") {
  constexpr auto kEndianness = mystic::hal::compile_time::GetArchitectureEndianness();
  static_assert(mystic::hal::compile_time::GetArchitectureEndianness() == kEndianness);

#if MYSTIC_ENDIANNESS == MYSTIC_ENDIANNESS_LITTLE
  REQUIRE(kEndianness == mystic::hal::ArchitectureEndianness::kLittle);
#elif MYSTIC_ENDIANNESS == MYSTIC_ENDIANNESS_BIG
  REQUIRE(kEndianness == mystic::hal::ArchitectureEndianness::kBig);
#else
  REQUIRE(kEndianness == mystic::hal::ArchitectureEndianness::kUnknown);
#endif

// Since these tests rely on a specific architecture, we'll skip on local builds.
#ifndef MYSTIC_HAL_LOCAL_BUILD
  // GitHub Actions runners are little-endian.
  REQUIRE(kEndianness == mystic::hal::ArchitectureEndianness::kLittle);
#endif  // MYSTIC_HAL_LOCAL_BUILD
}

TEST_CASE("Detected bitness matches the actual pointer size.",
          "[mystic][hal][architecture_detection][bitness_vs_sizeof]") {
  constexpr auto kBitness = mystic::hal::compile_time::GetArchitectureBitness();

  // Cross-check against the compiler's own view of the target, independent of the macros.
  if (kBitness == mystic::hal::ArchitectureBitness::k64Bit) {
    REQUIRE(sizeof(void*) == 8U);
  } else if (kBitness == mystic::hal::ArchitectureBitness::k32Bit) {
    REQUIRE(sizeof(void*) == 4U);
  } else {
    SUCCEED("Bitness is unknown; nothing to cross-check.");
  }
}

TEST_CASE("Detected endianness matches std::endian::native.",
          "[mystic][hal][architecture_detection][endianness_vs_std_endian]") {
  constexpr auto kEndianness = mystic::hal::compile_time::GetArchitectureEndianness();

  // Cross-check against the standard library's own view of the target, independent of the macros.
  if (kEndianness == mystic::hal::ArchitectureEndianness::kLittle) {
    REQUIRE((std::endian::native == std::endian::little));
  } else if (kEndianness == mystic::hal::ArchitectureEndianness::kBig) {
    REQUIRE((std::endian::native == std::endian::big));
  } else {
    SUCCEED("Endianness is unknown; nothing to cross-check.");
  }
}

TEST_CASE("Detected architecture and bitness are consistent with each other.",
          "[mystic][hal][architecture_detection][architecture_bitness_consistency]") {
  constexpr auto kArchitecture = mystic::hal::compile_time::GetArchitecture();
  constexpr auto kBitness = mystic::hal::compile_time::GetArchitectureBitness();

  switch (kArchitecture) {
    case mystic::hal::Architecture::kX64:
    case mystic::hal::Architecture::kArm64:
      REQUIRE(kBitness == mystic::hal::ArchitectureBitness::k64Bit);
      break;
    case mystic::hal::Architecture::kX86:
    case mystic::hal::Architecture::kArm:
      REQUIRE(kBitness == mystic::hal::ArchitectureBitness::k32Bit);
      break;
    default:
      SUCCEED("Architecture is unknown; nothing to cross-check.");
      break;
  }
}

TEST_CASE("Full ArchitectureInfo can be assembled from compile-time functions.",
          "[mystic][hal][architecture_detection][compile_time_info]") {
  constexpr mystic::hal::ArchitectureInfo kInfo{
      .architecture = mystic::hal::compile_time::GetArchitecture(),
      .bitness = mystic::hal::compile_time::GetArchitectureBitness(),
      .endianness = mystic::hal::compile_time::GetArchitectureEndianness(),
  };

  auto info_str = mystic::hal::ToString(kInfo);
  REQUIRE_FALSE(info_str.Empty());

  // Expected format: "<Architecture> (<Bitness>, <Endianness>)"
  const std::string expected = std::string(mystic::hal::ToString(kInfo.architecture).CStr()) +
                               " (" + std::string(mystic::hal::ToString(kInfo.bitness).CStr()) +
                               ", " + std::string(mystic::hal::ToString(kInfo.endianness).CStr()) +
                               ")";
  REQUIRE(std::string(info_str.CStr()) == expected);

#ifndef MYSTIC_HAL_LOCAL_BUILD
  // GitHub Actions runners are x64, 64-bit and little-endian.
  REQUIRE(std::string(info_str.CStr()) == "x64 (64-bit, Little-endian)");
#endif  // MYSTIC_HAL_LOCAL_BUILD
}
