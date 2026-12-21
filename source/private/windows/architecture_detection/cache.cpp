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
/// @file cache.cpp
/// @brief Windows implementation of cache detection.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include "../win32.hpp"  // IWYU pragma: keep

module mystic.hal.architecture_detection;

import :cache;
import :cache_helpers;
import :parser_helpers;

import mystic.hal.detail;

namespace {

namespace detail = mystic::hal::detail;

/// @brief Converts a cache record to a CacheInfo without its cores.
mystic::hal::CacheInfo ToCacheInfo(const CACHE_RELATIONSHIP& cache) noexcept {
  mystic::hal::CacheInfo entry{};

  if (cache.Level >= 1 && cache.Level <= 4) {
    entry.level = static_cast<mystic::hal::CacheLevel>(cache.Level);
  }

  if (cache.Type == CacheData) {
    entry.type = mystic::hal::CacheType::kData;
  } else if (cache.Type == CacheInstruction) {
    entry.type = mystic::hal::CacheType::kInstruction;
  } else if (cache.Type == CacheUnified) {
    entry.type = mystic::hal::CacheType::kUnified;
  }

  if (cache.CacheSize > 0 && cache.CacheSize <= 0x7FFFFFFFU) {
    entry.size = static_cast<detail::i32>(cache.CacheSize);
  }
  if (cache.LineSize > 0) {
    entry.line_size = cache.LineSize;
  }

  if (cache.Associativity == CACHE_FULLY_ASSOCIATIVE) {
    // One set, so the number of ways is the number of lines.
    if (entry.size > 0 && entry.line_size > 0) {
      entry.associativity = entry.size / entry.line_size;
    }
  } else if (cache.Associativity > 0) {
    entry.associativity = cache.Associativity;
  }

  return entry;
}

/// @brief Reads every cache record.
mystic::hal::ArchitectureCacheInfo QueryCacheInfo() noexcept {
  mystic::hal::ArchitectureCacheInfo info{};

  detail::ProcessorInfoBuffer buffer;
  if (detail::QueryProcessorInfo(RelationCache, buffer)) {
    const detail::GroupBases bases = detail::QueryGroupBases();

    detail::ForEachRecord(buffer, [&](const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX& record) {
      // Trace caches have no CacheType, so they are not reported.
      if (record.Relationship != RelationCache || record.Cache.Type == CacheTrace) {
        return;
      }

      const mystic::hal::CacheInfo entry = ToCacheInfo(record.Cache);
      detail::ForEachProcessorInRecord(
          record, bases, [&](detail::i32 os_id) { detail::AddCache(info, entry, os_id); });
    });
  }

  info.complete = detail::ValidateInfo(info);
  return info;
}

}  // namespace

namespace mystic::hal::runtime {

ArchitectureCacheInfo GetArchitectureCacheInfo() noexcept {
  static const ArchitectureCacheInfo kInfo = QueryCacheInfo();
  return kInfo;
}

}  // namespace mystic::hal::runtime
