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
#include <sched.h>
#include <unistd.h>

#include <cerrno>

#include "hal/platform_types.hpp"

module mystic.hal.architecture_detection;
import :topology;

import :architecture;
import :parser_helpers;
import :topology_common;
import :topology_helpers;

import mystic.hal.detail;

// NOLINTBEGIN(modernize-avoid-c-arrays)

namespace {

namespace detail = ::mystic::hal::detail;

// ------------------------------------------------------------------------------------------------
//  Parsing Helpers
// ------------------------------------------------------------------------------------------------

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

// -------------------------------------------------------------------------------------------------
//  Logical Core Counts
// -------------------------------------------------------------------------------------------------

/// @brief Queries the number of present logical cores in the hardware.
inline detail::i32 QueryPresentLogicalCores() noexcept {
  const detail::i32 present =
      detail::ForEachCpuInList("/sys/devices/system/cpu/present", [](detail::i32) {});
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
  detail::BuildPath("/sys/devices/system/cpu/cpu", cpu_index, "", path, sizeof(path));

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

  online = detail::ForEachCpuInList("/sys/devices/system/cpu/online", add);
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
    cpus[i].package_id = detail::ReadCpuValue(cpu_index, "/topology/physical_package_id");
    cpus[i].die_id = detail::ReadCpuValue(cpu_index, "/topology/die_id");
    cpus[i].cluster_id = detail::ReadCpuValue(cpu_index, "/topology/cluster_id");
    cpus[i].core_id = detail::ReadCpuValue(cpu_index, "/topology/core_id");
    cpus[i].numa_id = QueryNumaNode(cpu_index);
    cpus[i].capacity = detail::ReadCpuValue(cpu_index, "/cpu_capacity");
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
    const detail::i32 assigned = detail::ForEachCpuInList(path.path, [&](detail::i32 id) {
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
