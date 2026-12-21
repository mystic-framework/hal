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
/// @file cache.test.cpp
/// @brief This file contains unit tests for Cache section of the architecture detection module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include <catch2/catch_test_macros.hpp>

module mystic.hal.architecture_detection;
import :cache;
import :cache_helpers;

import mystic.hal.detail;

namespace {

using mystic::hal::ArchitectureCacheInfo;
using mystic::hal::CacheInfo;
using mystic::hal::CacheLevel;
using mystic::hal::CacheType;
using mystic::hal::kMaxCacheMaskWords;
using mystic::hal::kMaxCaches;
using mystic::hal::detail::AddCache;
using mystic::hal::detail::CacheInfoLess;
using mystic::hal::detail::i32;
using mystic::hal::detail::u64;
using mystic::hal::detail::ValidateInfoError;

// -------------------------------------------------------------------------------------------------
//  Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Creates a cache without cores, the way a platform scan would report it.
CacheInfo Cache(CacheLevel level, CacheType type, i32 size, i32 line_size = 64, i32 ways = 8) {
  CacheInfo entry{};
  entry.level = level;
  entry.type = type;
  entry.size = size;
  entry.line_size = line_size;
  entry.associativity = ways;
  return entry;
}

/// @brief Creates a valid table with a shared L2 and a private L1d per core.
ArchitectureCacheInfo ValidTable() {
  ArchitectureCacheInfo info{};
  const CacheInfo l1d = Cache(CacheLevel::kL1, CacheType::kData, 32768);
  const CacheInfo l2 = Cache(CacheLevel::kL2, CacheType::kUnified, 1048576);
  for (i32 cpu = 0; cpu < 4; ++cpu) {
    AddCache(info, l2, cpu);
    AddCache(info, l1d, cpu);
  }
  return info;
}

/// @brief Returns the error code the validator reports for the info.
ValidateInfoError ErrorOf(const ArchitectureCacheInfo& info) {
  return mystic::hal::detail::ValidateInfoWithErrorCode(info);
}

}  // namespace

// -------------------------------------------------------------------------------------------------
//  Table Helpers
// -------------------------------------------------------------------------------------------------

TEST_CASE("CacheInfoLess() orders by the five-field key.",
          "[mystic][hal][architecture_detection][cache][less]") {
  const CacheInfo base = Cache(CacheLevel::kL1, CacheType::kData, 32768);

  REQUIRE_FALSE(CacheInfoLess(base, base));
  REQUIRE(CacheInfoLess(base, Cache(CacheLevel::kL2, CacheType::kData, 1024)));
  REQUIRE(CacheInfoLess(base, Cache(CacheLevel::kL1, CacheType::kInstruction, 1024)));
  REQUIRE(CacheInfoLess(base, Cache(CacheLevel::kL1, CacheType::kData, 49152)));
  REQUIRE(CacheInfoLess(base, Cache(CacheLevel::kL1, CacheType::kData, 32768, 128)));
  REQUIRE(CacheInfoLess(base, Cache(CacheLevel::kL1, CacheType::kData, 32768, 64, 12)));
}

TEST_CASE("AddCache() merges equal caches and keeps the table sorted.",
          "[mystic][hal][architecture_detection][cache][add_cache]") {
  ArchitectureCacheInfo info = ValidTable();

  REQUIRE(info.cache_count == 2);
  REQUIRE(info.caches[0].level == CacheLevel::kL1);
  REQUIRE(info.caches[0].cores_count == 4);
  REQUIRE(info.caches[0].cores_mask[0] == u64{0xF});
  REQUIRE(info.caches[1].level == CacheLevel::kL2);

  SECTION("The same core is counted once") {
    AddCache(info, Cache(CacheLevel::kL1, CacheType::kData, 32768), 0);
    REQUIRE(info.caches[0].cores_count == 4);
  }

  SECTION("A hybrid core with another geometry gets its own entry") {
    AddCache(info, Cache(CacheLevel::kL1, CacheType::kData, 49152, 64, 12), 64);
    REQUIRE(info.cache_count == 3);
    REQUIRE(info.caches[1].size == 49152);
    REQUIRE(info.caches[1].cores_mask[1] == u64{1});
    REQUIRE(ErrorOf(info) == ValidateInfoError::kNone);
  }

  SECTION("CPUs without a mask bit are ignored") {
    AddCache(info, Cache(CacheLevel::kL3, CacheType::kUnified, 8388608), -1);
    AddCache(info, Cache(CacheLevel::kL3, CacheType::kUnified, 8388608), kMaxCacheMaskWords * 64);
    REQUIRE(info.cache_count == 2);
  }
}

TEST_CASE("AddCache() drops entries when the table is full.",
          "[mystic][hal][architecture_detection][cache][add_cache_full]") {
  ArchitectureCacheInfo info{};
  for (i32 i = 0; i <= kMaxCaches; ++i) {
    AddCache(info, Cache(CacheLevel::kL1, CacheType::kData, 1024 * (i + 1)), i);
  }
  REQUIRE(info.cache_count == kMaxCaches);
  REQUIRE(ErrorOf(info) == ValidateInfoError::kNone);
}

// -------------------------------------------------------------------------------------------------
//  Validation
// -------------------------------------------------------------------------------------------------

TEST_CASE("ValidateInfo() reports each broken invariant.",
          "[mystic][hal][architecture_detection][cache][validate]") {
  ArchitectureCacheInfo info = ValidTable();
  REQUIRE(ErrorOf(info) == ValidateInfoError::kNone);
  REQUIRE(mystic::hal::detail::ValidateInfo(info));

  SECTION("Cache count out of range") {
    REQUIRE(ErrorOf(ArchitectureCacheInfo{}) == ValidateInfoError::kInvalidCacheCount);
    info.cache_count = kMaxCaches + 1;
    REQUIRE(ErrorOf(info) == ValidateInfoError::kInvalidCacheCount);
  }

  SECTION("Unknown value") {
    info.caches[0].line_size = -1;
    REQUIRE(ErrorOf(info) == ValidateInfoError::kInvalidCacheInfo);
  }

  SECTION("Core count does not match the mask") {
    info.caches[0].cores_count = 3;
    REQUIRE(ErrorOf(info) == ValidateInfoError::kInvalidCacheInfo);
  }

  SECTION("Duplicate key") {
    info.caches[1] = info.caches[0];
    REQUIRE(ErrorOf(info) == ValidateInfoError::kInvalidCacheOrder);
  }

  SECTION("One core in two caches of the same level and type") {
    AddCache(info, Cache(CacheLevel::kL1, CacheType::kData, 49152), 0);
    REQUIRE(ErrorOf(info) == ValidateInfoError::kOverlappingCoreMask);
  }

  SECTION("Unused entry is not default") {
    info.caches[info.cache_count].size = 1;
    REQUIRE(ErrorOf(info) == ValidateInfoError::kInvalidUnusedEntry);
  }
}

// -------------------------------------------------------------------------------------------------
//  Real Machine
// -------------------------------------------------------------------------------------------------

TEST_CASE("Queried cache info is consistent with its own validator.",
          "[mystic][hal][architecture_detection][cache][runtime_consistency]") {
  const auto info = mystic::hal::runtime::GetArchitectureCacheInfo();

  INFO("validator error: " << static_cast<int>(ErrorOf(info)));
  REQUIRE(info.complete == mystic::hal::detail::ValidateInfo(info));

// Containers and virtual machines can hide cache details, so completeness is only required on the
// CI runners.
#ifndef MYSTIC_HAL_LOCAL_BUILD
  REQUIRE(info.complete);
#endif  // MYSTIC_HAL_LOCAL_BUILD
}
