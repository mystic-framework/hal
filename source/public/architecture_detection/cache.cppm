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
/// @file cache.cppm
/// @brief This file contains the cache section of the HAL module's architecture detection layer.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// Cache information is stored per cache kind (one entry per level and type, e.g. L1 data) and
/// includes the following:
/// - Level: 1, 2, 3, (4 if present)
/// - Type: Data, Instruction, Unified
/// - Size: Size of one cache instance in bytes
/// - Line Size: Cache line size in bytes
/// - Associativity: Cache associativity (number of ways)
/// - Cores: Number of logical cores having this cache, and a bitmask of those cores
///
/// Cache information is queried at runtime, so it is not available at compile time.
///
/// @sa architecture_detection_macros.hpp for preprocessor macros.
/// @sa architecture_detection.cppm for the complete architecture detection layer.
/// @sa architecture.cppm for the basic architecture detection layer.
/// @sa vendor.cppm for the vendor detection layer.
/// @sa topology.cppm for the topology detection layer.
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/hal_export_marker.hpp"

export module mystic.hal.architecture_detection:cache;

import :topology;

import mystic.hal.detail;

namespace mystic::hal {

/// @brief Maximum number of entries stored in the caches array.
export inline constexpr detail::i16 kMaxCaches = 16;

/// @brief Number of 64-bit words needed to hold one bit per logical core.
export inline constexpr detail::i16 kMaxCacheMaskWords = (kMaxLogicalCores + 63) / 64;

/// @brief Enum representing cache levels.
export enum class CacheLevel : detail::u8 {
  kUnknown = 0,  ///< Unknown cache level
  kL1,           ///< Level 1 cache
  kL2,           ///< Level 2 cache
  kL3,           ///< Level 3 cache
  kL4,           ///< Level 4 cache
};

/// @brief Enum representing cache types.
export enum class CacheType : detail::u8 {
  kUnknown = 0,  ///< Unknown cache type
  kData,         ///< Data cache
  kInstruction,  ///< Instruction cache
  kUnified,      ///< Unified cache (data + instruction)
};

/// @brief Struct representing information about one cache kind (a level and type pair).
/// @note Size, line size and associativity describe a single cache instance, not the total
/// across all cores.
export struct MYSTIC_HAL_INTERNAL_EXPORT CacheInfo {
  CacheLevel level = CacheLevel::kUnknown;  ///< Cache level (L1, L2, L3, L4)
  CacheType type = CacheType::kUnknown;     ///< Cache type (Data, Instruction, Unified)
  detail::i32 size = -1;                    ///< Size of one cache instance in bytes
  detail::i32 line_size = -1;               ///< Cache line size in bytes
  detail::i32 associativity = -1;           ///< Cache associativity (number of ways)
  detail::i16 cores_count = -1;             ///< Number of logical cores having this cache

  /// Bitmask of logical cores having this cache. Bit n refers to the logical core at index n of
  /// the topology's logical core table.
  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  detail::u64 cores_mask[kMaxCacheMaskWords]{};
};

/// @brief Struct representing all cache information of the CPU.
///
/// A valid ArchitectureCacheInfo struct has the following invariants:
/// - 1 <= cache_count <= kMaxCaches.
/// - Every valid entry has a known level and type, and size, line_size,
///   associativity and cores_count are all > 0.
/// - cores_count equals the number of bits set in cores_mask.
/// - (level, type, size, line_size, associativity) is unique across entries.
/// - Entries with the same (level, type) have disjoint cores_mask.
/// - Entries are sorted by that five-field key, in that order.
/// - Entries at index >= cache_count are default-initialized.
export struct MYSTIC_HAL_INTERNAL_EXPORT ArchitectureCacheInfo {
  /// Whether all information was queried successfully. If false, some information may be missing
  /// or inaccurate.
  bool complete = false;
  detail::i16 cache_count = -1;  ///< Number of valid entries in caches (-1 if not queried)
  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  CacheInfo caches[kMaxCaches]{};  ///< Cache entries, one per cache kind
};

/// --- String Conversion Functions ---

/// @brief Converts a CacheLevel enum value to its corresponding string representation.
/// @param level The CacheLevel enum value to convert.
/// @return A string representation of the cache level.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    CacheLevel level) noexcept {
  switch (level) {
    case CacheLevel::kL1:
      return "L1";
    case CacheLevel::kL2:
      return "L2";
    case CacheLevel::kL3:
      return "L3";
    case CacheLevel::kL4:
      return "L4";
    case CacheLevel::kUnknown:
    default:
      return "Unknown";
  }
}

/// @brief Converts a CacheType enum value to its corresponding string representation.
/// @param type The CacheType enum value to convert.
/// @return A string representation of the cache type.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    CacheType type) noexcept {
  switch (type) {
    case CacheType::kData:
      return "Data";
    case CacheType::kInstruction:
      return "Instruction";
    case CacheType::kUnified:
      return "Unified";
    case CacheType::kUnknown:
    default:
      return "Unknown";
  }
}

/// @brief Converts a CacheInfo struct to its corresponding string representation.
/// @param info The CacheInfo struct to convert.
/// @return A string representation of the cache information in the format:
/// "Level: <level>, Type: <type>, Size: <size> bytes, Line Size: <line_size> bytes, Associativity:
/// <associativity>, Cores Count: <cores_count>"
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString128 ToString(
    const CacheInfo& info) noexcept {
  detail::InternalString128 result;
  result.Append("Level: ", ToString(info.level), ", ");
  result.Append("Type: ", ToString(info.type), ", ");
  result.Append("Size: ").AppendId(info.size).Append(" bytes, ");
  result.Append("Line Size: ").AppendId(info.line_size).Append(" bytes, ");
  result.Append("Associativity: ").AppendId(info.associativity).Append(", ");
  result.Append("Cores Count: ").AppendId(info.cores_count);
  return result;
}

// We don't provide a ToString for ArchitectureCacheInfo because it is too large to fit in a string
// buffer.

namespace runtime {

/// @brief Queries the cache information of the CPU at runtime.
/// @return An ArchitectureCacheInfo struct containing the cache information.
export MYSTIC_HAL_INTERNAL_EXPORT ArchitectureCacheInfo GetArchitectureCacheInfo() noexcept;

}  // namespace runtime

}  // namespace mystic::hal
