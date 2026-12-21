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
/// @brief Linux implementation of cache detection.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// @sa cache.cppm for public cache section of HAL module's architecture detection layer.
/// ------------------------------------------------------------------------------------------------

module;

#include <unistd.h>

module mystic.hal.architecture_detection;

import :cache;
import :cache_helpers;
import :parser_helpers;

import mystic.hal.detail;

namespace {

// NOLINTBEGIN(modernize-avoid-c-arrays)

namespace detail = mystic::hal::detail;

/// @brief Maximum number of cache index directories read per CPU.
constexpr detail::i32 kMaxCacheIndices = 16;

/// @brief Reads an integer attribute of a cache index directory, -1 on failure.
detail::i32 ReadCacheValue(const char* base, detail::i32 index, const char* suffix) noexcept {
  char path[128] = {0};
  detail::BuildPath(base, index, suffix, path, sizeof(path));

  detail::i32 value = -1;
  return detail::ReadIntegerFromFile(path, value) ? value : -1;
}

mystic::hal::CacheLevel ReadCacheLevel(const char* base, detail::i32 index) noexcept {
  const detail::i32 level = ReadCacheValue(base, index, "/level");
  return (level >= 1 && level <= 4) ? static_cast<mystic::hal::CacheLevel>(level)
                                    : mystic::hal::CacheLevel::kUnknown;
}

mystic::hal::CacheType ReadCacheType(const char* base, detail::i32 index) noexcept {
  char path[128] = {0};
  detail::BuildPath(base, index, "/type", path, sizeof(path));

  char buffer[32] = {0};
  detail::usize total_read = 0;
  if (!detail::ReadFileToBuffer(path, buffer, sizeof(buffer), total_read)) {
    return mystic::hal::CacheType::kUnknown;
  }
  // sysfs ends the value with a newline.
  if (total_read > 0 && buffer[total_read - 1] == '\n') {
    buffer[total_read - 1] = '\0';
  }
  if (detail::Strcmp(buffer, "Data")) {
    return mystic::hal::CacheType::kData;
  }
  if (detail::Strcmp(buffer, "Instruction")) {
    return mystic::hal::CacheType::kInstruction;
  }
  if (detail::Strcmp(buffer, "Unified")) {
    return mystic::hal::CacheType::kUnified;
  }
  return mystic::hal::CacheType::kUnknown;
}

/// @brief Reads one cache index directory.
mystic::hal::CacheInfo ReadCacheEntry(const char* base, detail::i32 index) noexcept {
  mystic::hal::CacheInfo entry{};
  entry.level = ReadCacheLevel(base, index);
  entry.type = ReadCacheType(base, index);

  char path[128] = {0};
  detail::BuildPath(base, index, "/size", path, sizeof(path));
  detail::i32 size = -1;
  if (detail::ReadSizeFromFile(path, size)) {
    entry.size = size;
  }

  entry.line_size = ReadCacheValue(base, index, "/coherency_line_size");
  entry.associativity = ReadCacheValue(base, index, "/ways_of_associativity");

  return entry;
}

/// @brief Reads every cache of every online CPU.
mystic::hal::ArchitectureCacheInfo QueryCacheInfo() noexcept {
  mystic::hal::ArchitectureCacheInfo info{};

  detail::ForEachCpuInList("/sys/devices/system/cpu/online", [&info](detail::i32 cpu) noexcept {
    char base[128] = {0};
    detail::BuildPath("/sys/devices/system/cpu/cpu", cpu, "/cache/index", base, sizeof(base));

    for (detail::i32 index = 0; index < kMaxCacheIndices; ++index) {
      char dir[128] = {0};
      detail::BuildPath(base, index, "", dir, sizeof(dir));
      if (::access(dir, F_OK) != 0) {
        break;  // No more caches for this CPU.
      }
      detail::AddCache(info, ReadCacheEntry(base, index), cpu);
    }
  });

  info.complete = detail::ValidateInfo(info);
  return info;
}

// NOLINTEND(modernize-avoid-c-arrays)

}  // namespace

namespace mystic::hal::runtime {

ArchitectureCacheInfo GetArchitectureCacheInfo() noexcept {
  static const ArchitectureCacheInfo kInfo = QueryCacheInfo();
  return kInfo;
}

}  // namespace mystic::hal::runtime
