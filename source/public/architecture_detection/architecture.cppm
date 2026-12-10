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
/// @file architecture.cppm
/// @brief This file contains architecture section of HAL module's architecture detection layer.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// This file defines the basic architecture information which includes:
/// - Architecture type (x86, x64, ARM, ARM64)
/// - Architecture bitness (32-bit, 64-bit)
/// - Architecture endianness (little-endian, big-endian)
///
/// @sa architecture_detection_macros.hpp for preprocessor macros.
/// @sa architecture_detection.cppm for the complete architecture detection layer.
/// @sa vendor.cppm for vendor detection layer.
/// @sa topology.cppm for topology detection layer.
/// @sa cache.cppm for cache detection layer.
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/architecture_detection_macros.hpp"
#include "hal/hal_export_marker.hpp"

export module mystic.hal.architecture_detection:architecture;

import mystic.hal.detail;

namespace mystic::hal {

/// @brief Enum representing the architecture of the system.
export enum class Architecture : detail::i8 {
  kUnknown = 0,  ///< Represents unknown architecture.
  kX86,          ///< Represents x86 architecture (32-bit).
  kX64,          ///< Represents x64 architecture (64-bit).
  kArm,          ///< Represents ARM architecture (32-bit).
  kArm64,        ///< Represents ARM64 architecture (64-bit).
};

/// @brief Enum representing the bitness of the architecture.
export enum class ArchitectureBitness : detail::i8 {
  kUnknown = 0,  ///< Represents unknown bitness.
  k32Bit,        ///< Represents 32-bit architecture.
  k64Bit,        ///< Represents 64-bit architecture.
};

/// @brief Enum representing the endianness of the architecture.
export enum class ArchitectureEndianness : detail::i8 {
  kUnknown = 0,  ///< Represents unknown endianness.
  kLittle,       ///< Represents little-endian architecture.
  kBig,          ///< Represents big-endian architecture.
};

/// @brief Struct representing the architecture information of the system.
export struct MYSTIC_HAL_INTERNAL_EXPORT ArchitectureInfo {
  Architecture architecture = Architecture::kUnknown;
  ArchitectureBitness bitness = ArchitectureBitness::kUnknown;
  ArchitectureEndianness endianness = ArchitectureEndianness::kUnknown;
};

/// @brief Converts an Architecture enum value to its corresponding string representation.
/// @param architecture The Architecture enum value to convert.
/// @return A string representation of the architecture.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    Architecture architecture) noexcept {
  switch (architecture) {
    case Architecture::kX86:
      return "x86";
    case Architecture::kX64:
      return "x64";
    case Architecture::kArm:
      return "ARM";
    case Architecture::kArm64:
      return "ARM64";
    default:
      return "Unknown";
  }
}

/// @brief Converts an ArchitectureBitness enum value to its corresponding string representation.
/// @param bitness The ArchitectureBitness enum value to convert.
/// @return A string representation of the architecture bitness.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    ArchitectureBitness bitness) noexcept {
  switch (bitness) {
    case ArchitectureBitness::k32Bit:
      return "32-bit";
    case ArchitectureBitness::k64Bit:
      return "64-bit";
    default:
      return "Unknown";
  }
}

/// @brief Converts an ArchitectureEndianness enum value to its corresponding string representation.
/// @param endianness The ArchitectureEndianness enum value to convert.
/// @return A string representation of the architecture endianness.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    ArchitectureEndianness endianness) noexcept {
  switch (endianness) {
    case ArchitectureEndianness::kLittle:
      return "Little-endian";
    case ArchitectureEndianness::kBig:
      return "Big-endian";
    default:
      return "Unknown";
  }
}

/// @brief Converts an ArchitectureInfo struct to its corresponding string representation.
/// @param info The ArchitectureInfo struct to convert.
/// @return A string representation of the architecture information in the format
///         "Architecture (Bitness, Endianness)".
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString64 ToString(
    const ArchitectureInfo& info) noexcept {
  detail::InternalString64 result;
  result.Append(ToString(info.architecture),
                " (",
                ToString(info.bitness),
                ", ",
                ToString(info.endianness),
                ")");
  return result;
}

namespace compile_time {

/// @brief Returns the architecture of the system at compile time.
/// @return The architecture of the system at compile time.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr Architecture GetArchitecture() noexcept {
#if MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X86
  return Architecture::kX86;
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_X64
  return Architecture::kX64;
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM
  return Architecture::kArm;
#elif MYSTIC_ARCHITECTURE == MYSTIC_ARCHITECTURE_ARM64
  return Architecture::kArm64;
#else
  return Architecture::kUnknown;
#endif
}

/// @brief Returns the bitness of the architecture at compile time.
/// @return The bitness of the architecture at compile time.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr ArchitectureBitness GetArchitectureBitness() noexcept {
#if MYSTIC_ARCHITECTURE_BITS == 32
  return ArchitectureBitness::k32Bit;
#elif MYSTIC_ARCHITECTURE_BITS == 64
  return ArchitectureBitness::k64Bit;
#else
  return ArchitectureBitness::kUnknown;
#endif
}

/// @brief Returns the endianness of the architecture at compile time.
/// @return The endianness of the architecture at compile time.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr ArchitectureEndianness
GetArchitectureEndianness() noexcept {
#if MYSTIC_ENDIANNESS == MYSTIC_ENDIANNESS_LITTLE
  return ArchitectureEndianness::kLittle;
#elif MYSTIC_ENDIANNESS == MYSTIC_ENDIANNESS_BIG
  return ArchitectureEndianness::kBig;
#else
  return ArchitectureEndianness::kUnknown;
#endif
}

/// @brief Returns the architecture information of the system at compile time.
/// @return The architecture information of the system at compile time.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr ArchitectureInfo GetArchitectureInfo() noexcept {
  ArchitectureInfo info;
  info.architecture = GetArchitecture();
  info.bitness = GetArchitectureBitness();
  info.endianness = GetArchitectureEndianness();
  return info;
}

}  // namespace compile_time

}  // namespace mystic::hal
