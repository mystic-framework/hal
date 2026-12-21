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
/// @file cache_helpers.cppm
/// @brief This file contains private common helpers for cache section of HAL module's
/// architecture detection layer.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// @sa cache.cppm for public cache section of HAL module's architecture detection layer.
/// ------------------------------------------------------------------------------------------------

export module mystic.hal.architecture_detection:cache_helpers;

import :cache;
import :topology;

import mystic.hal.detail;

namespace mystic::hal::detail {

// -------------------------------------------------------------------------------------------------
//  Ordering Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Orders two CacheInfo by (level, type, size, line_size, associativity), which is also the
/// key that identifies an entry. Unknown values get no special treatment.
export inline bool CacheInfoLess(const CacheInfo& a, const CacheInfo& b) noexcept {
  if (a.level != b.level) {
    return a.level < b.level;
  }
  if (a.type != b.type) {
    return a.type < b.type;
  }
  if (a.size != b.size) {
    return a.size < b.size;
  }
  if (a.line_size != b.line_size) {
    return a.line_size < b.line_size;
  }
  return a.associativity < b.associativity;
}

// -------------------------------------------------------------------------------------------------
//  Validation Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Enum representing ValidateInfo error codes.
/// Used for testing purposes.
export enum class ValidateInfoError : u8 {
  kNone = 0,             ///< No error, cache information is valid.
  kInvalidCacheCount,    ///< cache_count is out of range.
  kInvalidCacheInfo,     ///< One or more CacheInfo entries are invalid.
  kInvalidCacheOrder,    ///< Entries are unsorted or duplicated.
  kOverlappingCoreMask,  ///< A core has two caches of the same level and type.
  kInvalidUnusedEntry,   ///< An unused entry does not hold its default values.
};

/// @brief Helper to count the set bits of a cache's core mask.
inline int CountMaskCores(const CacheInfo& info) noexcept {
  int count = 0;
  for (const auto& mask_word : info.cores_mask) {
    for (u64 bits = mask_word; bits != 0; bits &= bits - 1) {
      ++count;  // Each iteration clears the lowest set bit.
    }
  }
  return count;
}

/// @brief Helper to check if a CacheInfo still holds its default (unused) values.
inline bool IsDefaultCacheInfo(const CacheInfo& info) noexcept {
  const CacheInfo defaults{};
  return info.level == defaults.level && info.type == defaults.type && info.size == defaults.size &&
         info.line_size == defaults.line_size && info.associativity == defaults.associativity &&
         info.cores_count == defaults.cores_count && CountMaskCores(info) == 0;
}

/// @brief Helper to validate a single CacheInfo entry on its own.
inline ValidateInfoError ValidateCacheEntry(const CacheInfo& info) noexcept {
  bool valid = true;
  valid &= info.level >= CacheLevel::kL1 && info.level <= CacheLevel::kL4;
  valid &= info.type >= CacheType::kData && info.type <= CacheType::kUnified;
  valid &= info.size > 0;
  valid &= info.line_size > 0;
  valid &= info.associativity > 0;
  valid &= info.cores_count > 0;
  valid &= info.cores_count == CountMaskCores(info);
  return valid ? ValidateInfoError::kNone : ValidateInfoError::kInvalidCacheInfo;
}

/// @brief Validates the whole ArchitectureCacheInfo and returns a ValidateInfoError code. It does
/// not modify the info and never reads `complete`. Used for testing purposes.
///
/// Invariants:
/// - 1 <= cache_count <= kMaxCaches.
/// - Every valid entry has a known level and type, and size, line_size, associativity and
///   cores_count are all > 0.
/// - cores_count equals the number of bits set in cores_mask.
/// - Entries are strictly increasing by (level, type, size, line_size, associativity), so they are
///   sorted and unique.
/// - Entries with the same (level, type) have disjoint cores_mask.
/// - Entries at index >= cache_count are default-initialized.
///
/// @param info The ArchitectureCacheInfo to validate.
/// @return ValidateInfoError code indicating the validation result.
export inline ValidateInfoError ValidateInfoWithErrorCode(
    const ArchitectureCacheInfo& info) noexcept {
  // The checks below index caches[], so the count must be in range first.
  const int count = info.cache_count;
  if (count < 1 || count > kMaxCaches) {
    return ValidateInfoError::kInvalidCacheCount;
  }

  for (int i = 0; i < count; ++i) {
    const CacheInfo& current = info.caches[i];

    const ValidateInfoError error = ValidateCacheEntry(current);
    if (error != ValidateInfoError::kNone) {
      return error;
    }

    if (i > 0 && !CacheInfoLess(info.caches[i - 1], current)) {
      return ValidateInfoError::kInvalidCacheOrder;
    }

    for (int j = 0; j < i; ++j) {
      const CacheInfo& other = info.caches[j];
      if (other.level != current.level || other.type != current.type) {
        continue;
      }
      for (int word = 0; word < kMaxCacheMaskWords; ++word) {
        if ((other.cores_mask[word] & current.cores_mask[word]) != 0) {
          return ValidateInfoError::kOverlappingCoreMask;
        }
      }
    }
  }

  for (int i = count; i < kMaxCaches; ++i) {
    if (!IsDefaultCacheInfo(info.caches[i])) {
      return ValidateInfoError::kInvalidUnusedEntry;
    }
  }
  return ValidateInfoError::kNone;
}

/// @brief Validates the whole ArchitectureCacheInfo. Returns true if valid, false otherwise. It
/// does not modify the info.
export inline bool ValidateInfo(const ArchitectureCacheInfo& info) noexcept {
  return ValidateInfoWithErrorCode(info) == ValidateInfoError::kNone;
}

// -------------------------------------------------------------------------------------------------
//  Add Cache
// -------------------------------------------------------------------------------------------------

/// @brief Adds `cpu` to the entry matching `entry`, inserting it in sorted order if it is new.
export inline void AddCache(mystic::hal::ArchitectureCacheInfo& info,
                            const mystic::hal::CacheInfo& entry,
                            detail::i32 cpu) noexcept {
  if (cpu < 0 || cpu >= mystic::hal::kMaxLogicalCores) {
    return;  // No bit for this CPU in the mask.
  }

  const int count = (info.cache_count > 0) ? info.cache_count : 0;

  // Position of the first entry that is not less than the new one.
  int pos = 0;
  while (pos < count && detail::CacheInfoLess(info.caches[pos], entry)) {
    ++pos;
  }

  if (pos == count || detail::CacheInfoLess(entry, info.caches[pos])) {
    if (count >= mystic::hal::kMaxCaches) {
      return;  // Table is full.
    }
    for (int i = count; i > pos; --i) {
      info.caches[i] = info.caches[i - 1];
    }
    info.caches[pos] = entry;
    info.caches[pos].cores_count = 0;
    info.cache_count = static_cast<detail::i16>(count + 1);
  }

  mystic::hal::CacheInfo& target = info.caches[pos];
  detail::u64& word = target.cores_mask[cpu / 64];
  const detail::u64 bit = static_cast<detail::u64>(1) << (cpu % 64);
  if ((word & bit) == 0) {
    word |= bit;
    ++target.cores_count;
  }
}

}  // namespace mystic::hal::detail
