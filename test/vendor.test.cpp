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
/// @file vendor.test.cpp
/// @brief This file contains unit tests for Vendor section of the architecture detection
/// module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

import mystic.hal.architecture_detection;
import mystic.hal.detail;

#include <string>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "hal/architecture_detection_macros.hpp"

// On GitHub Actions, all runners (Linux and Windows) are x64, 64-bit and little-endian.

TEST_CASE("Vendor ToString() functions return expected strings.",
          "[mystic][hal][architecture_detection][vendor][to_string]") {
  using mystic::hal::ArchitectureModelInfo;
  using mystic::hal::ArchitectureVendor;
  using mystic::hal::ArchitectureVendorInfo;
  using mystic::hal::ToString;

  SECTION("ArchitectureVendor enum") {
    auto vendor = GENERATE(values({ArchitectureVendor::kUnknown,
                                   ArchitectureVendor::kGenuineIntel,
                                   ArchitectureVendor::kAuthenticAMD}));

    auto vendor_str = ToString(vendor);
    REQUIRE_FALSE(vendor_str.Empty());
    REQUIRE_FALSE(std::string(vendor_str.CStr()).empty());
  }

  SECTION("ArchitectureVendor enum exact strings") {
    REQUIRE(std::string(ToString(ArchitectureVendor::kUnknown).CStr()) == "Unknown");
    REQUIRE(std::string(ToString(ArchitectureVendor::kGenuineIntel).CStr()) == "GenuineIntel");
    REQUIRE(std::string(ToString(ArchitectureVendor::kAuthenticAMD).CStr()) == "AuthenticAMD");
  }

  SECTION("ArchitectureVendor enum out-of-range value falls back to Unknown") {
    auto vendor_str = ToString(static_cast<ArchitectureVendor>(99));
    REQUIRE(std::string(vendor_str.CStr()) == "Unknown");
  }

  SECTION("ArchitectureModelInfo struct") {
    ArchitectureModelInfo model_info{
        .model = 183,
        .family = 6,
        .stepping = 1,
    };
    auto model_str = ToString(model_info);

    REQUIRE_FALSE(model_str.Empty());
    REQUIRE(std::string(model_str.CStr()) == "Family: 6, Model: 183, Stepping: 1");
  }

  SECTION("ArchitectureModelInfo struct with default values") {
    ArchitectureModelInfo model_info;
    REQUIRE(std::string(ToString(model_info).CStr()) == "Family: 0, Model: 0, Stepping: 0");
  }

  SECTION("ArchitectureVendorInfo struct") {
    ArchitectureVendorInfo vendor_info{
        .vendor = ArchitectureVendor::kGenuineIntel,
        .brand_string = "Intel(R) Core(TM) i7-14700K",
        .model_info =
            ArchitectureModelInfo{
                .model = 183,
                .family = 6,
                .stepping = 1,
            },
    };
    auto info_str = ToString(vendor_info);

    REQUIRE_FALSE(info_str.Empty());
    REQUIRE(std::string(info_str.CStr()) ==
            "CPU: Intel(R) Core(TM) i7-14700K\n"
            "Vendor: GenuineIntel\n"
            "Family: 6, Model: 183, Stepping: 1");
  }

  SECTION("ArchitectureVendorInfo struct with default values") {
    ArchitectureVendorInfo vendor_info;
    REQUIRE(std::string(ToString(vendor_info).CStr()) ==
            "CPU: \n"
            "Vendor: Unknown\n"
            "Family: 0, Model: 0, Stepping: 0");
  }
}

TEST_CASE("Vendor ToString() is usable in constant expressions.",
          "[mystic][hal][architecture_detection][vendor][to_string_constexpr]") {
  using mystic::hal::ArchitectureModelInfo;
  using mystic::hal::ArchitectureVendor;
  using mystic::hal::ArchitectureVendorInfo;
  using mystic::hal::ToString;
  using mystic::hal::detail::InternalString256;
  using mystic::hal::detail::InternalString32;
  using mystic::hal::detail::InternalString64;

  static_assert(ToString(ArchitectureVendor::kUnknown) == InternalString32("Unknown"));
  static_assert(ToString(ArchitectureVendor::kGenuineIntel) == InternalString32("GenuineIntel"));
  static_assert(ToString(ArchitectureVendor::kAuthenticAMD) == InternalString32("AuthenticAMD"));

  constexpr ArchitectureModelInfo kModelInfo{
      .model = 183,
      .family = 6,
      .stepping = 1,
  };
  static_assert(ToString(kModelInfo) == InternalString64("Family: 6, Model: 183, Stepping: 1"));

  constexpr ArchitectureModelInfo kDefaultModelInfo;
  static_assert(ToString(kDefaultModelInfo) ==
                InternalString64("Family: 0, Model: 0, Stepping: 0"));

  constexpr ArchitectureVendorInfo kVendorInfo{
      .vendor = ArchitectureVendor::kAuthenticAMD,
      .brand_string = "AMD Ryzen 9 7950X",
      .model_info = kModelInfo,
  };

  static_assert(ToString(kVendorInfo) == InternalString256("CPU: AMD Ryzen 9 7950X\n"
                                                           "Vendor: AuthenticAMD\n"
                                                           "Family: 6, Model: 183, Stepping: 1"));

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("ArchitectureVendor enum has the expected underlying type and layout.",
          "[mystic][hal][architecture_detection][vendor][enum_layout]") {
  static_assert(sizeof(mystic::hal::ArchitectureVendor) == 1);
  static_assert(std::is_unsigned_v<std::underlying_type_t<mystic::hal::ArchitectureVendor>>);
  static_assert(static_cast<int>(mystic::hal::ArchitectureVendor::kUnknown) == 0);

  SUCCEED("Compile-time checks passed.");
}

TEST_CASE("ArchitectureModelInfo and ArchitectureVendorInfo initialize correctly.",
          "[mystic][hal][architecture_detection][vendor][struct_init]") {
  mystic::hal::ArchitectureModelInfo default_model;
  REQUIRE(default_model.model == 0);
  REQUIRE(default_model.family == 0);
  REQUIRE(default_model.stepping == 0);

  mystic::hal::ArchitectureVendorInfo default_vendor;
  REQUIRE(default_vendor.vendor == mystic::hal::ArchitectureVendor::kUnknown);
  REQUIRE(default_vendor.brand_string.Empty());
  REQUIRE(default_vendor.model_info.model == 0);
  REQUIRE(default_vendor.model_info.family == 0);
  REQUIRE(default_vendor.model_info.stepping == 0);

  mystic::hal::ArchitectureVendorInfo populated_vendor{
      .vendor = mystic::hal::ArchitectureVendor::kGenuineIntel,
      .brand_string = "Test CPU",
      .model_info = {.model = 15, .family = 6, .stepping = 2},
  };
  REQUIRE(populated_vendor.vendor == mystic::hal::ArchitectureVendor::kGenuineIntel);
  REQUIRE(std::string(populated_vendor.brand_string.CStr()) == "Test CPU");
  REQUIRE(populated_vendor.model_info.model == 15);
  REQUIRE(populated_vendor.model_info.family == 6);
  REQUIRE(populated_vendor.model_info.stepping == 2);
}

TEST_CASE("Runtime vendor detection functions return valid and consistent results.",
          "[mystic][hal][architecture_detection][vendor][runtime]") {
  using mystic::hal::ArchitectureVendor;
  using mystic::hal::runtime::GetArchitectureBrandString;
  using mystic::hal::runtime::GetArchitectureModelInfo;
  using mystic::hal::runtime::GetArchitectureVendor;
  using mystic::hal::runtime::GetArchitectureVendorInfo;

#if MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X86 || MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X64
  const auto vendor = GetArchitectureVendor();
  REQUIRE((vendor == ArchitectureVendor::kUnknown || vendor == ArchitectureVendor::kGenuineIntel ||
           vendor == ArchitectureVendor::kAuthenticAMD));

  const auto model_info = GetArchitectureModelInfo();
  REQUIRE(model_info.model >= 0);
  REQUIRE(model_info.stepping >= 0);

  const auto brand_string = GetArchitectureBrandString();
  const auto vendor_info = GetArchitectureVendorInfo();

  REQUIRE(vendor_info.vendor == vendor);
  REQUIRE(std::string(vendor_info.brand_string.CStr()) == std::string(brand_string.CStr()));
  REQUIRE(vendor_info.model_info.family == model_info.family);
  REQUIRE(vendor_info.model_info.model == model_info.model);
  REQUIRE(vendor_info.model_info.stepping == model_info.stepping);

#  ifndef MYSTIC_HAL_LOCAL_BUILD
  // GitHub Actions runners are x64 and support CPUID leaf 1.
  REQUIRE(vendor_info.model_info.family > 0);
  REQUIRE_FALSE(vendor_info.brand_string.Empty());
#  endif  // MYSTIC_HAL_LOCAL_BUILD
#else
  SUCCEED("Non-x86 architecture; skipping runtime CPUID vendor checks.");
#endif
}
