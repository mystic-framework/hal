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
/// @file topology.cpp
/// @brief This file contains implementation of topology section of HAL module's architecture
/// detection layer for Linux.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include <dirent.h>
#include <fcntl.h>
#include <sched.h>
#include <unistd.h>

#include <cerrno>

#include "hal/platform_ints.hpp"

module mystic.hal.architecture_detection;
import :topology;

import :architecture;
import :topology_common;
import :topology_helpers;

import mystic.hal.detail;

// NOLINTBEGIN(modernize-avoid-c-arrays)

namespace {

namespace detail = ::mystic::hal::detail;

// ------------------------------------------------------------------------------------------------
//  Parsing Helpers
// ------------------------------------------------------------------------------------------------

/// @brief Parses a raw character buffer and converts it into a non-negative integer (or -1 when
/// error).
inline bool ParseIntegerFromBuffer(const char* buffer,
                                   detail::usize length,
                                   detail::i32& result) noexcept {
  // When the buffer is null or the length is zero, we cannot parse any integer.
  if (buffer == nullptr || length == 0) {
    result = -1;
    return false;
  }

  detail::i64 value = 0;
  result = -1;
  bool seen_digit = false;
  for (detail::usize i = 0; i < length; ++i) {
    const char c = buffer[i];
    if (c >= '0' && c <= '9') {
      seen_digit = true;
      value = (value * 10) + (c - '0');
      // Check for overflow
      if (value > MYSTIC_INT32_MAX) {
        return false;
      }
    } else if (c == '\n' || c == '\r' || c == ' ' || c == '\t' || c == '\0') {
      if (seen_digit) {
        break;  // Stop parsing if we've already seen digits and hit whitespace or null
      }
    } else {
      // Invalid character encountered
      return false;
    }
  }

  if (!seen_digit) {
    return false;
  }

  result = static_cast<detail::i32>(value);
  return true;
}

/// @brief Reads a file and parses its content as a non-negative integer.
inline bool ReadIntegerFromFile(const char* path, detail::i32& result) noexcept {
  int fd = ::open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0) {
    result = -1;
    return false;  // Failed to open the file
  }

  char buffer[32];
  detail::usize total_read = 0;
  while (total_read < sizeof(buffer) - 1) {  // Leave space for null terminator
    const detail::isize bytes_read =
        ::read(fd, buffer + total_read, sizeof(buffer) - 1 - total_read);
    if (bytes_read > 0) {
      total_read += static_cast<detail::usize>(bytes_read);
    } else if (bytes_read == 0) {
      break;  // EOF reached
    } else {
      ::close(fd);
      result = -1;
      return false;  // Read error
    }
  }

  ::close(fd);
  buffer[total_read] = '\0';  // Null-terminate the buffer
  return ParseIntegerFromBuffer(buffer, total_read, result);
}

/// @brief Reads a file into a C-style string buffer.
inline bool ReadFileToBuffer(const char* path, char* buffer, detail::usize buffer_size) noexcept {
  if (buffer_size == 0) {
    return false;  // Cannot read into a zero-sized buffer
  }

  int fd = ::open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0) {
    buffer[0] = '\0';  // Ensure the buffer is null-terminated
    return false;      // Failed to open the file
  }

  detail::usize total_read = 0;
  while (total_read < buffer_size - 1) {  // Leave space for null terminator
    const detail::isize bytes_read = ::read(fd, buffer + total_read, buffer_size - 1 - total_read);
    if (bytes_read > 0) {
      total_read += static_cast<detail::usize>(bytes_read);
    } else if (bytes_read == 0) {
      break;  // EOF reached
    } else {
      ::close(fd);
      buffer[0] = '\0';  // Ensure the buffer is null-terminated
      return false;      // Read error
    }
  }

  ::close(fd);
  buffer[total_read] = '\0';  // Null-terminate the buffer
  return true;
}

/// @brief Checks whether a directory entry name matches the pattern "node[0-9]+" and extracts the
/// index. It ignores entries other than NUMA nodes.
inline bool ParseNumaNodeDirIndex(const char* name, detail::i32& node_index) noexcept {
  // Matches "node0", "node1", ... (no trailing chars after digits)
  if (name[0] != 'n' || name[1] != 'o' || name[2] != 'd' || name[3] != 'e' || name[4] < '0' ||
      name[4] > '9') {
    return false;
  }

  detail::i32 index = 0;
  for (detail::usize i = 4; name[i] != '\0'; ++i) {
    if (name[i] < '0' || name[i] > '9') {
      return false;
    }
    index = (index * 10) + (name[i] - '0');
  }
  node_index = index;
  return true;
}

/// @brief Builds a path from <prefix>, <id>, and <suffix> into the provided buffer. The buffer
/// must be large enough to hold the resulting string.
inline void BuildPath(const char* prefix,
                      detail::i32 id,
                      const char* suffix,
                      char* buffer,
                      detail::usize buffer_size) noexcept {
  if (buffer_size == 0) {
    return;  // Cannot write to a zero-sized buffer
  }

  detail::usize written = 0;

  // Write prefix
  for (detail::usize i = 0; prefix[i] != '\0' && written < buffer_size - 1; ++i) {
    buffer[written++] = prefix[i];
  }

  // Write ID
  char id_buffer[16];  // Enough to hold any 32-bit integer
  detail::usize id_length = 0;
  detail::i32 temp_id = id;
  do {
    id_buffer[id_length++] = static_cast<char>('0' + (temp_id % 10));
    temp_id /= 10;
  } while (temp_id > 0 && id_length < sizeof(id_buffer));

  // Reverse the ID digits and write to buffer
  for (detail::usize i = id_length; i > 0 && written < buffer_size - 1; --i) {
    buffer[written++] = id_buffer[i - 1];
  }

  // Write suffix
  for (detail::usize i = 0; suffix[i] != '\0' && written < buffer_size - 1; ++i) {
    buffer[written++] = suffix[i];
  }

  buffer[written] = '\0';  // Null-terminate the buffer
}

/// @brief Reads a non-negative ID from /sys/devices/system/cpu/cpu<id><suffix>.
inline detail::i32 ReadCpuValue(detail::i32 id, const char* suffix) noexcept {
  char path[128] = {0};
  BuildPath("/sys/devices/system/cpu/cpu", id, suffix, path, sizeof(path));

  detail::i32 value = -1;
  return ReadIntegerFromFile(path, value) ? value : -1;
}

/// @brief Calls `func(cpu_index)` for every CPU in a Linux CPU-list file (e.g., "0-3,5,7-9").
template <typename Func>
inline detail::i32 ForEachCpuInList(const char* cpu_list, const Func& func) noexcept {
  if (cpu_list == nullptr) {
    return -1;  // Invalid input
  }

  char buffer[4096];
  if (!ReadFileToBuffer(cpu_list, buffer, sizeof(buffer))) {
    return -1;  // Failed to read the CPU list file
  }

  detail::usize index = 0;
  const auto is_digit = [&]() { return buffer[index] >= '0' && buffer[index] <= '9'; };
  const auto read_number = [&]() -> detail::i32 {
    detail::i32 value = 0;
    for (; is_digit(); ++index) {
      if (value <= detail::kMaxId) {  // Prevent overflow
        value = (value * 10) + (buffer[index] - '0');
      }
    }
    return value;
  };

  detail::i32 count = 0;
  while (buffer[index] != '\0') {
    if (!is_digit()) {
      ++index;  // Skip non-digit characters
      continue;
    }

    detail::i32 start = read_number();
    detail::i32 end = start;
    if (buffer[index] == '-') {
      ++index;  // Skip the '-'
      if (is_digit()) {
        end = read_number();
      } else {
        return -1;  // Invalid range
      }
    }

    for (detail::i32 cpu_index = start; cpu_index <= end && cpu_index <= detail::kMaxId;
         ++cpu_index) {
      func(cpu_index);
      ++count;
    }
  }

  return count;
}

// -------------------------------------------------------------------------------------------------
//  Logical Core Counts
// -------------------------------------------------------------------------------------------------

/// @brief Queries the number of present logical cores in the hardware.
inline detail::i32 QueryPresentLogicalCores() noexcept {
  const detail::i32 present =
      ForEachCpuInList("/sys/devices/system/cpu/present", [](detail::i32) {});
  if (present > 0) {
    return present;
  }
  const detail::i64 conf = ::sysconf(_SC_NPROCESSORS_CONF);
  return (conf > 0 && conf <= detail::kMaxId) ? static_cast<detail::i32>(conf)
                                              : -1;  // -1 indicates unknown
}

/// @brief Queries the number of logical cores that are usable by the current process, considering
/// affinity masks and other restrictions.
inline detail::i32 QueryUsableLogicalCores() noexcept {
  for (detail::i32 cpus = CPU_SETSIZE; cpus <= (detail::kMaxId + 1) * 2; cpus *= 2) {
    cpu_set_t* mask = CPU_ALLOC(cpus);
    if (mask == nullptr) {
      break;  // Allocation failed
    }

    const detail::usize size = CPU_ALLOC_SIZE(cpus);
    CPU_ZERO_S(size, mask);

    const bool ok = (::sched_getaffinity(0, size, mask) == 0);
    const bool too_small = (!ok && errno == EINVAL);
    const detail::i32 usable = ok ? CPU_COUNT_S(size, mask) : -1;
    CPU_FREE(mask);

    if (ok || !too_small) {
      return usable ? usable : -1;  // Return usable count or -1 if unknown
    }
  }

  return -1;  // Failed to determine usable logical cores
}

/// @brief Queries the NUMA node of a CPU from its "node<id>" directory entry.
inline detail::i32 QueryNumaNode(detail::i32 cpu_index) noexcept {
  char path[128] = {0};
  BuildPath("/sys/devices/system/cpu/cpu", cpu_index, "", path, sizeof(path));

  DIR* dir = ::opendir(path);
  if (dir == nullptr) {
    return -1;  // Failed to open the CPU directory
  }

  detail::i32 numa_id = -1;
  struct dirent* entry = nullptr;
  // NOLINTNEXTLINE(concurrency-mt-unsafe)
  while ((entry = ::readdir(dir)) != nullptr) {
    if (ParseNumaNodeDirIndex(entry->d_name, numa_id)) {
      break;  // Found a valid NUMA node directory
    }
  }

  ::closedir(dir);
  return numa_id;  // -1 if no NUMA node was found
}

/// @brief Queries the NUMA node count on the system by reading from
/// /sys/devices/system/node/node*/. It includes memory-only nodes.
inline detail::i32 QueryNumaNodeCount() noexcept {
  DIR* dir = ::opendir("/sys/devices/system/node");
  if (dir == nullptr) {
    return -1;  // Failed to open the directory
  }

  detail::i32 count = 0;
  struct dirent* entry = nullptr;
  // NOLINTNEXTLINE(concurrency-mt-unsafe)
  while ((entry = ::readdir(dir)) != nullptr) {
    detail::i32 node_index = -1;
    if (ParseNumaNodeDirIndex(entry->d_name, node_index)) {
      ++count;  // Found a valid NUMA node directory
    }
  }

  ::closedir(dir);
  return count ? count : -1;  // Return -1 if no NUMA nodes were found
}

// -------------------------------------------------------------------------------------------------
//  Logical Core Scanning
// -------------------------------------------------------------------------------------------------

/// @brief Scans online CPUs (the first kMaxLogicalCores of them) into the `cpus` array.
inline detail::usize ScanOnlineCpus(detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                                    detail::i32& online) noexcept {
  detail::usize count = 0;
  const auto add = [&](detail::i32 cpu_index) {
    if (count < static_cast<detail::usize>(mystic::hal::kMaxLogicalCores)) {
      cpus[count++].os_id = cpu_index;
    }
  };

  online = ForEachCpuInList("/sys/devices/system/cpu/online", add);
  if (online <= 0) {
    // Assume OS IDs are contiguous.
    online = 0;
    const detail::i64 conf = ::sysconf(_SC_NPROCESSORS_ONLN);
    for (; online < conf && online <= detail::kMaxId; ++online) {
      add(online);
    }
  }

  for (detail::usize i = 0; i < count; ++i) {
    const detail::i32 cpu_index = cpus[i].os_id;
    cpus[i].package_id = ReadCpuValue(cpu_index, "/topology/physical_package_id");
    cpus[i].die_id = ReadCpuValue(cpu_index, "/topology/die_id");
    cpus[i].cluster_id = ReadCpuValue(cpu_index, "/topology/cluster_id");
    cpus[i].core_id = ReadCpuValue(cpu_index, "/topology/core_id");
    cpus[i].numa_id = QueryNumaNode(cpu_index);
    cpus[i].capacity = ReadCpuValue(cpu_index, "/cpu_capacity");
  }

  return count;
}

// -------------------------------------------------------------------------------------------------
//  Core Class Classification
// -------------------------------------------------------------------------------------------------

/// @brief Assigns core classes from the hybrid PMU CPU-lists.
inline bool ClassifyFromPmu(detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                            detail::usize count) noexcept {
  struct PathToType {
    const char* path;
    mystic::hal::CoreClass type;
  };

  constexpr PathToType kPaths[] = {
      {
          .path = "/sys/devices/cpu_core/cpus",
          .type = mystic::hal::CoreClass::kPerformance,
      },
      {
          .path = "/sys/devices/cpu_atom/cpus",
          .type = mystic::hal::CoreClass::kEfficiency,
      },
      {
          .path = "/sys/devices/cpu_lowpower/cpus",
          .type = mystic::hal::CoreClass::kLowPowerEfficiency,
      },
  };

  bool found = false;
  for (const auto& path : kPaths) {
    const detail::i32 assigned = ForEachCpuInList(path.path, [&](detail::i32 id) {
      for (detail::usize i = 0; i < count; ++i) {
        if (cpus[i].os_id == id) {
          cpus[i].core_class = path.type;
          break;
        }
      }
    });
    found = found || (assigned > 0);
  }

  return found;  // Return true if any core classes were assigned
}

/// @brief Assigns core classes based on the capacity values of the cores.
/// @note This is a fallback method when PMU CPU-lists are not available.
/// It assumes:
/// - Highest Capacity = Performance
/// - Lowest Capacity = Low-power Efficiency
/// - Anything in between = Efficiency
/// It makes this function not very reliable but it best-effort.
inline void ClassifyFromCapacity(detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                                 detail::usize count) noexcept {
  detail::i32 highest = -1;
  detail::i32 lowest = MYSTIC_INT32_MAX;
  for (detail::usize i = 0; i < count; ++i) {
    const detail::i32 capacity = cpus[i].capacity;
    if (capacity <= 0) {
      return;  // Capacity must be known for every CPU
    }
    highest = (capacity > highest) ? capacity : highest;
    lowest = (capacity < lowest) ? capacity : lowest;
  }
  if (highest <= lowest) {
    return;  // Not hybrid
  }

  bool has_middle = false;
  for (detail::usize i = 0; i < count; ++i) {
    const detail::i32 capacity = cpus[i].capacity;
    has_middle = has_middle || (capacity > lowest && capacity < highest);
  }

  for (detail::usize i = 0; i < count; ++i) {
    const detail::i32 capacity = cpus[i].capacity;
    if (capacity == highest) {
      cpus[i].core_class = mystic::hal::CoreClass::kPerformance;
    } else if (has_middle && capacity == lowest) {
      cpus[i].core_class = mystic::hal::CoreClass::kLowPowerEfficiency;
    } else {
      cpus[i].core_class = mystic::hal::CoreClass::kEfficiency;
    }
  }
}

}  // namespace

// NOLINTEND(modernize-avoid-c-arrays)

namespace mystic::hal::detail {

::mystic::hal::ArchitectureTopologyInfo QueryTopology() noexcept {
  ::mystic::hal::ArchitectureTopologyInfo info{};

  // Hypervisor Detection
  info.hypervisor_present = HypervisorPresent();

  // Logical Core Scan
  RawCoreInfo cpus[kMaxLogicalCores];  // NOLINT(modernize-avoid-c-arrays)
  i32 online = 0;
  const usize count = ScanOnlineCpus(cpus, online);
  info.truncated = online > kMaxLogicalCores;

  // Logical Core Counts
  info.logical_core_counts.present = ToCount(QueryPresentLogicalCores());
  info.logical_core_counts.online = ToCount(online);
  info.logical_core_counts.usable = ToCount(QueryUsableLogicalCores());

  // Core Classification
  const bool classified = ClassifyFromPmu(cpus, count);
  const ::mystic::hal::Architecture arch = ::mystic::hal::compile_time::GetArchitecture();
  const bool is_x86 =
      (arch == ::mystic::hal::Architecture::kX86 || arch == ::mystic::hal::Architecture::kX64);

  // Not used on x86, where favored cores of the same class can differ in capacity.
  if (!is_x86 && !classified) {
    ClassifyFromCapacity(cpus, count);
  } else {
    static_cast<void>(classified);
    static_cast<void>(&ClassifyFromCapacity);
  }

  // Table and Summaries
  const i32 numa_count = QueryNumaNodeCount();
  FillLogicalCores(info, cpus, count);
  NormalizeLogicalCores(info);
  BuildCoreSummary(info, numa_count);
  BuildHybridCoreSummary(info, cpus, count);

  // Validation
  info.complete = ValidateTopology(info);

  return info;
}

}  // namespace mystic::hal::detail
