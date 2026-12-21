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
/// detection layer for Windows.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include "../win32.hpp"  // IWYU pragma: keep

module mystic.hal.architecture_detection;
import :topology;

import :parser_helpers;
import :topology_common;
import :topology_helpers;

import mystic.hal.detail;

// NOLINTBEGIN(modernize-avoid-c-arrays)

namespace {

namespace detail = mystic::hal::detail;

// -------------------------------------------------------------------------------------------------
//  Logical Core Counts
// -------------------------------------------------------------------------------------------------

/// @brief Queries active logical cores count.
inline detail::i32 QueryActiveLogicalCoreCount() noexcept {
  const DWORD count = ::GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
  return (count > 0) ? static_cast<detail::i32>(count) : detail::kUnknown;
}

/// @brief Queries usable logical cores count. This honors the process affinity mask.
inline detail::i32 QueryUsableLogicalCoreCount() noexcept {
  const HANDLE process = ::GetCurrentProcess();  // NOLINT(misc-misplaced-const)
  USHORT groups[detail::kMaxProcessorGroups] = {0};
  USHORT group_count = static_cast<USHORT>(detail::kMaxProcessorGroups);

  // The process spans multiple groups.
  if (::GetProcessGroupAffinity(process, &group_count, groups) && group_count > 1) {
    detail::i32 usable = 0;
    for (USHORT i = 0; i < group_count; ++i) {
      usable += static_cast<detail::i32>(::GetActiveProcessorCount(groups[i]));
    }
    return usable;
  }

  // The process is in a single group.
  DWORD_PTR process_mask = 0;
  DWORD_PTR system_mask = 0;
  if (!::GetProcessAffinityMask(process, &process_mask, &system_mask) || process_mask == 0) {
    return detail::kUnknown;
  }

  detail::i32 usable = 0;
  for (; process_mask != 0; process_mask >>= 1) {
    usable += static_cast<detail::i32>(process_mask & 1U);
  }
  return (usable > 0) ? usable : detail::kUnknown;
}

// -------------------------------------------------------------------------------------------------
//  Logical Core Scanning
// -------------------------------------------------------------------------------------------------

/// @brief Finds the entry by the given OS ID.
inline detail::RawCoreInfo* FindCpu(detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                                    detail::usize count,
                                    detail::i32 os_id) noexcept {
  for (detail::usize i = 0; i < count; ++i) {
    if (cpus[i].os_id == os_id) {
      return &cpus[i];
    }
  }
  return nullptr;
}

/// @brief Gives every record of a relation an index, and stores it in `field` of its cores.
inline bool AssignRecordIndex(LOGICAL_PROCESSOR_RELATIONSHIP relation,
                              detail::i32 detail::RawCoreInfo::* field,
                              const detail::GroupBases& bases,
                              detail::ProcessorInfoBuffer& buffer,
                              detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                              detail::usize& cpu_count) noexcept {
  if (!detail::QueryProcessorInfo(relation, buffer)) {
    return false;
  }

  detail::i32 index = 0;
  detail::ForEachRecord(buffer, [&](const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX& record) {
    detail::ForEachProcessorInRecord(record, bases, [&](detail::i32 os_id) {
      if (detail::RawCoreInfo* cpu = FindCpu(cpus, cpu_count, os_id)) {
        cpu->*field = index;
      }
    });
    ++index;
  });

  return true;
}

/// @brief Scans online CPUs (the first kMaxLogicalCores of them) into the `cpus` array, inserts
/// EfficiencyClass into `efficiency` array and total NUMA node count in `numa_nodes`.
inline detail::usize ScanOnlineCpus(detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                                    detail::i32 (&efficiency)[mystic::hal::kMaxLogicalCores],
                                    detail::i32& numa_nodes) noexcept {
  const detail::GroupBases bases = detail::QueryGroupBases();
  detail::ProcessorInfoBuffer buffer;
  detail::usize count = 0;
  numa_nodes = detail::kUnknown;

  // Cores: Each record is one physical core, with its SMT siblings in the mask.
  if (!detail::QueryProcessorInfo(RelationProcessorCore, buffer)) {
    return 0;
  }
  detail::i32 core_id = 0;
  detail::ForEachRecord(buffer, [&](const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX& record) {
    detail::ForEachProcessorInRecord(record, bases, [&](detail::i32 os_id) {
      if (count < static_cast<detail::usize>(mystic::hal::kMaxLogicalCores)) {
        cpus[count].os_id = os_id;
        cpus[count].core_id = core_id;
        efficiency[count] = record.Processor.EfficiencyClass;
        ++count;
      }
    });
    ++core_id;
  });

  // Packages and Dies
  AssignRecordIndex(
      RelationProcessorPackage, &detail::RawCoreInfo::package_id, bases, buffer, cpus, count);
  AssignRecordIndex(
      detail::kRelationProcessorDie, &detail::RawCoreInfo::die_id, bases, buffer, cpus, count);

  // NUMA nodes
  if (detail::QueryProcessorInfo(detail::kRelationNumaNodeEx, buffer) ||
      detail::QueryProcessorInfo(RelationNumaNode, buffer)) {
    numa_nodes = 0;
    detail::ForEachRecord(buffer, [&](const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX& record) {
      detail::ForEachProcessorInRecord(record, bases, [&](detail::i32 os_id) {
        if (detail::RawCoreInfo* cpu = FindCpu(cpus, count, os_id)) {
          cpu->numa_id = static_cast<detail::i32>(record.NumaNode.NodeNumber);
        }
      });
      ++numa_nodes;  // Includes memory-only nodes.
    });
  }

  return count;
}

// ------------------------------------------------------------------------------------------------
//  Core Classification
// ------------------------------------------------------------------------------------------------

/// @brief Classifies cores based on their efficiency class.
inline void ClassifyCores(detail::RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                          const detail::i32 (&efficiency)[mystic::hal::kMaxLogicalCores],
                          detail::usize count) noexcept {
  detail::i32 highest = -1;
  detail::i32 lowest = 0x7FFFFFFF;
  for (detail::usize i = 0; i < count; ++i) {
    highest = (efficiency[i] > highest) ? efficiency[i] : highest;
    lowest = (efficiency[i] < lowest) ? efficiency[i] : lowest;
  }
  if (highest <= lowest) {
    return;  // Not hybrid
  }

  bool has_middle = false;
  for (detail::usize i = 0; i < count; ++i) {
    has_middle = has_middle || (efficiency[i] > lowest && efficiency[i] < highest);
  }

  for (detail::usize i = 0; i < count; ++i) {
    if (efficiency[i] == highest) {
      cpus[i].core_class = mystic::hal::CoreClass::kPerformance;
    } else if (has_middle && efficiency[i] == lowest) {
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
  RawCoreInfo cpus[kMaxLogicalCores];      // NOLINT(modernize-avoid-c-arrays)
  i32 efficiency[kMaxLogicalCores] = {0};  // NOLINT(modernize-avoid-c-arrays)
  i32 numa_nodes = kUnknown;
  const usize count = ScanOnlineCpus(cpus, efficiency, numa_nodes);

  // Logical Core Counts
  const i32 active = QueryActiveLogicalCoreCount();
  info.truncated = (active > kMaxLogicalCores);
  info.logical_core_counts.present = ToCount(active);
  // Windows does not provide a unique "online" count.
  info.logical_core_counts.online = ToCount(active);
  info.logical_core_counts.usable = ToCount(QueryUsableLogicalCoreCount());

  // Core Classification
  ClassifyCores(cpus, efficiency, count);

  // Tables and Summaries
  FillLogicalCores(info, cpus, count);
  NormalizeLogicalCores(info);
  BuildCoreSummary(info, numa_nodes);
  BuildHybridCoreSummary(info, cpus, count);

  // Validation
  info.complete = ValidateTopology(info);

  return info;
}

}  // namespace mystic::hal::detail
