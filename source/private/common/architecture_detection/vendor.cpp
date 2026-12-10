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
/// @file vendor.cpp
/// @brief This file contains definition of `vendor.cppm`.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module mystic.hal.architecture_detection;
import :vendor;

import mystic.hal.cpuid;
import mystic.hal.detail;

namespace {

constexpr unsigned int kCpuidLeafBrandStringStart = 0x80000002U;
constexpr unsigned int kCpuidLeafBrandStringEnd = 0x80000004U;

// Helper to write register bytes to a InternalString
inline void WriteRegisterBytes(mystic::hal::detail::InternalString64& str,
                               unsigned int reg) noexcept {
  for (int i = 0; i < 4; ++i) {
    char byte = static_cast<char>((reg >> (i * 8)) & 0xFF);
    if (byte != '\0') {
      str.Append(byte);
    }
  }
}

// Helper to check if the brand string is supported
inline bool SupportsBrandString() noexcept {
  const auto cpuid = mystic::hal::detail::ExecuteCpuid(mystic::hal::detail::kCpuidLeafExtendedInfo);
  return cpuid.eax >= kCpuidLeafBrandStringEnd;
}

}  // namespace

namespace mystic::hal::runtime {

ArchitectureVendor GetArchitectureVendor() noexcept {
  const auto cpuid = detail::ExecuteCpuid(detail::kCpuidLeafBasicInfo);
  detail::InternalString64 vendor_id;
  WriteRegisterBytes(vendor_id, cpuid.ebx);
  WriteRegisterBytes(vendor_id, cpuid.edx);
  WriteRegisterBytes(vendor_id, cpuid.ecx);

  if (vendor_id == "GenuineIntel") {
    return mystic::hal::ArchitectureVendor::kGenuineIntel;
  } else if (vendor_id == "AuthenticAMD") {
    return mystic::hal::ArchitectureVendor::kAuthenticAMD;
  } else {
    return mystic::hal::ArchitectureVendor::kUnknown;
  }
}

detail::InternalString64 GetArchitectureBrandString() noexcept {
  detail::InternalString64 brand_string = "";

  if (!SupportsBrandString()) {
    return brand_string;  // Return empty string if brand string is not supported
  }

  for (unsigned int leaf = kCpuidLeafBrandStringStart; leaf <= kCpuidLeafBrandStringEnd; ++leaf) {
    const auto cpuid = detail::ExecuteCpuid(leaf);
    WriteRegisterBytes(brand_string, cpuid.eax);
    WriteRegisterBytes(brand_string, cpuid.ebx);
    WriteRegisterBytes(brand_string, cpuid.ecx);
    WriteRegisterBytes(brand_string, cpuid.edx);
  }

  return brand_string.Trim();
}

ArchitectureModelInfo GetArchitectureModelInfo() noexcept {
  ArchitectureModelInfo model_info{};

  if (detail::GetMaxCpuidLeaf() < 1) {
    return model_info;  // Return default if CPUID leaf 1 is not supported
  }

  const auto cpuid = detail::ExecuteCpuid(1);

  const unsigned int stepping = cpuid.eax & 0xFU;
  unsigned int model = (cpuid.eax >> 4) & 0xFU;
  unsigned int family = (cpuid.eax >> 8) & 0xFU;
  const unsigned int extended_model = (cpuid.eax >> 16) & 0xFU;
  const unsigned int extended_family = (cpuid.eax >> 20) & 0xFFU;

  if (family == 0xF) {
    family += extended_family;
  }
  if (family == 0x6 || family == 0xF) {
    model += (extended_model << 4);
  }

  model_info.model = static_cast<int>(model);
  model_info.family = static_cast<int>(family);
  model_info.stepping = static_cast<int>(stepping);
  return model_info;
}

ArchitectureVendorInfo GetArchitectureVendorInfo() noexcept {
  ArchitectureVendorInfo vendor_info{};
  vendor_info.vendor = GetArchitectureVendor();
  vendor_info.brand_string = GetArchitectureBrandString();
  vendor_info.model_info = GetArchitectureModelInfo();
  return vendor_info;
}

}  // namespace mystic::hal::runtime
