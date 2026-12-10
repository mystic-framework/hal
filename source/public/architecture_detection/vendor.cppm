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
/// @file vendor.cppm
/// @brief This file contains vendor section of HAL module's architecture detection layer.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// Vendor information includes the following:
/// - Vendor ID (GenuineIntel or AuthenticAMD)
/// - Brand string (human-readable name of the CPU)
/// - Model information (model number, family, stepping, etc.)
///
/// Since Vendor information needs querying the CPU using CPUID instruction, it is not available at
/// compile time and can only be determined at runtime.
///
/// @sa architecture_detection_macros.hpp for preprocessor macros.
/// @sa architecture_detection.cppm for the complete architecture detection layer.
/// @sa architecture.cppm for architecture detection layer.
/// @sa topology.cppm for topology detection layer.
/// @sa cache.cppm for cache detection layer.
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/hal_export_marker.hpp"

export module mystic.hal.architecture_detection:vendor;

import mystic.hal.detail;

namespace mystic::hal {

/// @brief Enum representing the vendor of the CPU.
export enum class ArchitectureVendor : detail::i8 {
  kUnknown = 0,   ///< Represents unknown vendor.
  kGenuineIntel,  ///< Represents GenuineIntel vendor.
  kAuthenticAMD,  ///< Represents AuthenticAMD vendor.
};

/// @brief Model information of the CPU.
export struct MYSTIC_HAL_INTERNAL_EXPORT ArchitectureModelInfo {
  int model = 0;     ///< Model number of the CPU.
  int family = 0;    ///< Family number of the CPU.
  int stepping = 0;  ///< Stepping number of the CPU.
};

/// @brief Struct representing the vendor information of the CPU.
export struct MYSTIC_HAL_INTERNAL_EXPORT ArchitectureVendorInfo {
  ArchitectureVendor vendor = ArchitectureVendor::kUnknown;
  detail::InternalString64 brand_string = "";
  ArchitectureModelInfo model_info;
};

/// @brief Converts an ArchitectureVendor enum value to its corresponding string representation.
/// @param vendor The ArchitectureVendor enum value to convert.
/// @return A string representation of the architecture vendor.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    ArchitectureVendor vendor) noexcept {
  switch (vendor) {
    case ArchitectureVendor::kGenuineIntel:
      return "GenuineIntel";
    case ArchitectureVendor::kAuthenticAMD:
      return "AuthenticAMD";
    case ArchitectureVendor::kUnknown:
    default:
      return "Unknown";
  }
}

/// @brief Converts an ArchitectureModelInfo struct to its corresponding string representation.
/// @param model_info The ArchitectureModelInfo struct to convert.
/// @return A string representation of the architecture model information in the format
///        "Family: <family>, Model: <model>, Stepping: <stepping>".
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString64 ToString(
    const ArchitectureModelInfo& model_info) noexcept {
  detail::InternalString64 result;
  result.Append("Family: ",
                model_info.family,
                ", Model: ",
                model_info.model,
                ", Stepping: ",
                model_info.stepping);
  return result;
}

/// @brief Converts an ArchitectureVendorInfo struct to its corresponding string representation.
/// @param vendor_info The ArchitectureVendorInfo struct to convert.
/// @return A string representation of the architecture vendor information in the format:
/// """
/// CPU: <brand_string>
/// Vendor: <vendor>
/// Family: <family>, Model: <model>, Stepping: <stepping>
/// """
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString256 ToString(
    const ArchitectureVendorInfo& vendor_info) noexcept {
  detail::InternalString256 result;
  result.Append("CPU: ", vendor_info.brand_string, "\n");
  result.Append("Vendor: ", ToString(vendor_info.vendor), "\n");
  result.Append(ToString(vendor_info.model_info));
  return result;
}

namespace runtime {

/// @brief Retrieves the vendor ID of the CPU at runtime.
/// @return The ArchitectureVendor enum value representing the CPU vendor.
export MYSTIC_HAL_INTERNAL_EXPORT ArchitectureVendor GetArchitectureVendor() noexcept;

/// @brief Retrieves the brand string of the CPU at runtime.
/// @return A string representing the brand of the CPU.
export MYSTIC_HAL_INTERNAL_EXPORT detail::InternalString64 GetArchitectureBrandString() noexcept;

/// @brief Retrieves the model information of the CPU at runtime.
/// @return An ArchitectureModelInfo struct containing the model, family, and stepping of the CPU.
export MYSTIC_HAL_INTERNAL_EXPORT ArchitectureModelInfo GetArchitectureModelInfo() noexcept;

/// @brief Retrieves the complete vendor information of the CPU at runtime.
/// @return An ArchitectureVendorInfo struct containing the vendor, brand string, and model
/// information of the CPU.
export MYSTIC_HAL_INTERNAL_EXPORT ArchitectureVendorInfo GetArchitectureVendorInfo() noexcept;

}  // namespace runtime

}  // namespace mystic::hal
