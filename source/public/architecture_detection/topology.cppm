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
/// @file topology.cppm
/// @brief This file contains topology section of HAL module's architecture detection layer.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// Topology information includes the following:
/// - Cores count
/// - Logical cores count
/// - Sockets count
/// - Present, online and usable logical cores count
/// - Hybrid core information
/// - NUMA node count
/// - SMT (Simultaneous Multithreading) support and state
/// - Per logical core information (core, socket, die, NUMA node, core class and SMT index)
/// - Whether a hypervisor is present
///
/// Topology information is queried at runtime, so it is not available at compile time.
///
/// The topology is a snapshot captured on the first query. CPU hotplug and container resizing can
/// change the real topology afterwards, and the snapshot will not reflect that.
///
/// @sa architecture_detection_macros.hpp for preprocessor macros.
/// @sa architecture_detection.cppm for the complete architecture detection layer.
/// @sa architecture.cppm for architecture detection layer.
/// @sa vendor.cppm for vendor detection layer.
/// @sa cache.cppm for cache detection layer.
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/hal_export_marker.hpp"

export module mystic.hal.architecture_detection:topology;

import mystic.hal.detail;

namespace mystic::hal {

/// @brief Maximum logical cores stored in the topology info table.
export constexpr detail::i16 kMaxLogicalCores = 512;

/// @brief Maximum NUMA nodes. There can be in-memory NUMA nodes so we support
/// `kMaxLogicalCores * 2` NUMA nodes.
export constexpr detail::i16 kMaxNumaNodes = kMaxLogicalCores * 2;

/// @brief Maximum core classes.
export constexpr detail::i8 kMaxCoreClasses = 3;  ///< Performance, Efficiency, Low-power Efficiency

/// @brief Default aximum capacity value for a CPU core
export constexpr detail::i16 kDefaultMaxCapacityValue = 1024;

/// @brief Enum representing the core classes.
export enum class CoreClass : detail::u8 {
  kUnknown = 0,         ///< Unknown core class
  kPerformance,         ///< Performance core class
  kEfficiency,          ///< Efficiency core class
  kLowPowerEfficiency,  ///< Low power efficiency core class
};

/// @brief Struct representing summary of all CPU cores.
/// @note These are true counts, they are not capped by kMaxLogicalCores.
export struct MYSTIC_HAL_INTERNAL_EXPORT CoreSummary {
  detail::i16 cores = -1;          ///< Physical cores
  detail::i16 logical_cores = -1;  ///< Logical cores (hardware threads)
  detail::i16 sockets = -1;        ///< CPU sockets
  detail::i16 dies = -1;           ///< CPU dies
  detail::i16 numa_nodes = -1;     ///< NUMA nodes
  bool smt_supported = false;      ///< Simultaneous Multithreading (SMT) support
  bool smt_enabled = false;        ///< Simultaneous Multithreading (SMT) enabled
};

/// @brief Struct representing CPU logical core counts.
/// @note These are true counts, they are not capped by kMaxLogicalCores.
export struct MYSTIC_HAL_INTERNAL_EXPORT LogicalCoreCounts {
  detail::i16 present = -1;  ///< Number of logical cores present in the hardware
  detail::i16 online = -1;   ///< Number of logical cores that are powered on
  /// Number of logical cores this process may run on. It honors affinity masks.
  detail::i16 usable = -1;
};

/// @brief Struct representing all cores of same class.
export struct MYSTIC_HAL_INTERNAL_EXPORT CoreClassInfo {
  CoreClass type = CoreClass::kUnknown;  ///< Core class
  detail::i16 cores = -1;                ///< Number of cores of this class
  detail::i16 logical_cores = -1;        ///< Number of logical cores of this class
  detail::i16 relative_capacity = -1;    ///< Fastest class is 1024, -1 = unknown
};

/// @brief Struct representing hybrid core information of the CPU.
/// @note The sum of classes[N].cores should be equal to CoreSummary.cores and the sum of
/// classes[N].logical_cores should be equal to CoreSummary.logical_cores.
export struct MYSTIC_HAL_INTERNAL_EXPORT HybridCoreSummary {
  bool hybrid = false;          ///< Indicates if the CPU has hybrid cores (class_count > 1)
  detail::i8 class_count = -1;  ///< Number of core classes
  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  CoreClassInfo classes[kMaxCoreClasses]{};  ///< Array of core class information
};

/// @brief Struct representing per logical core information of the CPU.
export struct MYSTIC_HAL_INTERNAL_EXPORT LogicalCoreInfo {
  // For IDs and smt_index, -1 indicates invalid/unavailable information
  detail::i16 os_id = -1;                      ///< ID the OS uses for this logical core
  detail::i16 core_id = -1;                    ///< Physical core ID
  detail::i16 socket_id = -1;                  ///< Socket ID
  detail::i16 die_id = -1;                     ///< Die ID
  detail::i16 numa_id = -1;                    ///< NUMA node ID
  CoreClass core_class = CoreClass::kUnknown;  ///< Core class
  detail::i8 smt_index = -1;                   ///< 0 = Primary thread of its core
};

/// @brief Struct representing the topology information of the CPU.
///
/// The following invariants hold when the information is valid:
/// 1. Common:
/// - `complete` is set by ValidateTopology(): it is true only if every rule below holds
/// - `complete` implies `!truncated`
/// - `0 <= mapped_logical_cores <= kMaxLogicalCores`
/// - All counts are non-negative, IDs are -1 (unknown) or non-negative
///
/// 2. Core Summary:
/// - `cores`, `sockets` and `numa_nodes` are at least 1
/// - `logical_cores >= cores` and `logical_cores == logical_core_counts.present`
/// - `dies` is 0 (unknown) or `dies >= sockets`
/// - `smt_enabled` implies `smt_supported` and `logical_cores > cores`
///
/// 3. Hybrid Core Summary:
/// - `1 <= class_count <= kMaxCoreClasses` and `hybrid == (class_count > 1)`
/// - When hybrid: class types are known and distinct, and
///   the class `cores` and `logical_cores` sum to the summary totals
/// - `relative_capacity` is -1 (unknown) for every class, or in [1, 1024] for every class with
///   the fastest at 1024
/// - `classes[0]` is the fastest class, and `classes[class_count-1]` is the slowest class
/// - Each class has `core >= 1` and `logical_cores >= core`
///
/// 4. Logical Core Counts:
/// - `present >= online >= usable >= 1`
///
/// 5. Logical Core Info (the array holds online cores only):
/// - `mapped_logical_cores == min(online, kMaxLogicalCores)`
/// - `truncated == (online > kMaxLogicalCores)`
/// - `os_id` is known and unique, entries past `mapped_logical_cores` are default values
/// - Sorted by (socket_id, die_id, core_id, smt_index), unknown IDs last per key
/// - `socket_id`, `die_id` and `core_id` start at 0 and never skip a value
/// - `smt_index` is 0, 1, 2... within a core, so `(core_id, smt_index)` is unique
/// - When `!truncated` and `present == online`: the highest `socket_id`, `core_id` (and `die_id`,
///   if known) plus one equal the summary counts. Otherwise they must not exceed them, and the
///   same applies to the per class counts
/// - If any entry has `smt_index > 0`, then `smt_enabled` is true and `smt_supported` is true
/// - Number of distinct NUMA IDs is at most `numa_nodes`
/// - Die ID is known for every entry or none, and the same for NUMA ID.
/// - On non-hybrid platform, every `core_class` is `CoreClass:kUnknown`
/// - All counts equals to summaries.
///
/// 6. Hierarchy:
/// - Every `die_id` has only one parent (`socket_id`)
/// - Every `core_id` has only one parent (`socket_id` and `die_id`)
/// - Every SMT sibling shares `core_class` and `numa_id`
export struct MYSTIC_HAL_INTERNAL_EXPORT ArchitectureTopologyInfo {
  // Source information
  /// Indicates if the topology information is complete.
  ///
  /// When it is true, the topology information is complete and accurate.
  /// When it is false, the topology information may be incomplete or inaccurate. The results are
  /// best try to guess the topology, but it may not be accurate.
  bool complete = false;
  bool hypervisor_present = false;  ///< VMs may fabricate topology information

  // Summaries
  CoreSummary core_summary{};               ///< Summary of all CPU cores
  LogicalCoreCounts logical_core_counts{};  ///< CPU logical core counts
  HybridCoreSummary hybrid_core_summary{};  ///< Summary of hybrid cores

  // Per logical core information
  /// Number of logical cores correctly mapped in the `logical_cores` array. It's value is always
  /// min(logical_core_counts.online, kMaxLogicalCores).
  detail::i16 mapped_logical_cores = -1;
  /// Indicates if the logical_cores array was truncated due to exceeding kMaxLogicalCores. If true,
  /// the logical_cores array contains only the first kMaxLogicalCores logical cores,
  /// and the rest are not mapped.
  bool truncated = false;
  /// Array of per logical core information. The number of valid entries is given by
  /// `mapped_logical_cores`. When truncated, the remaining valid entries could not be mapped.
  ///
  /// It is then sorted as (socket_id, die_id, core_id, smt_index) to make it easier to iterate over
  /// cores and sockets. SMT siblings are adjacent in this array, and the first entry of each core
  /// is the primary thread.
  ///
  /// The array itself is a compact array:
  ///   - `Socket ID` is 0 to S-1, where S is the number of sockets.
  ///   - `Die ID` is 0 to D-1, where D is the number of dies (irrelevant of socket count).
  ///   - `Core ID` is 0 to C-1, where C is the number of cores (irrelevant of die count).
  ///   - `SMT Index` is 0 to T-1, where T is the number of threads in the core.
  ///
  /// NUMA ID and OS ID are raw values since OS APIs (Affinity, NUMA allocation) expect them to be
  /// used as-is. They are not guaranteed to be contiguous or start from 0.
  LogicalCoreInfo logical_cores[kMaxLogicalCores]{};  // NOLINT(modernize-avoid-c-arrays)
};

/// --- String Conversion Functions ---

/// @brief Converts a CoreClass enum value to its corresponding string representation.
/// @param core_class The CoreClass enum value to convert.
/// @return A string representation of the core class.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    CoreClass core_class) noexcept {
  switch (core_class) {
    case CoreClass::kPerformance:
      return "Performance";
    case CoreClass::kEfficiency:
      return "Efficiency";
    case CoreClass::kLowPowerEfficiency:
      return "Low-power Efficiency";
    case CoreClass::kUnknown:
    default:
      return "Unknown";
  }
}

/// @brief Converts a CoreSummary struct to its corresponding string representation.
/// @param summary The CoreSummary struct to convert.
/// @return A string representation of the core summary in the format:
/// "Cores: <cores>, Logical Cores: <logical_cores>, Sockets: <sockets>, Dies: <dies>, NUMA Nodes:
/// <numa_nodes>, SMT: <smt_supported>/<smt_enabled>"
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString128 ToString(
    const CoreSummary& summary) noexcept {
  detail::InternalString128 result;
  result.Append("Cores: ",
                summary.cores,
                ", Logical Cores: ",
                summary.logical_cores,
                ", Sockets: ",
                summary.sockets,
                ", Dies: ",
                summary.dies,
                ", NUMA Nodes: ",
                summary.numa_nodes,
                ", SMT: ");
  if (summary.smt_supported) {
    result.Append(summary.smt_enabled ? "Enabled" : "Disabled");
  } else {
    result.Append("Unsupported");
  }
  return result;
}

/// @brief Converts a LogicalCoreCounts struct to its corresponding string representation.
/// @param counts The LogicalCoreCounts struct to convert.
/// @return A string representation of the logical core counts in the format:
/// "Present: <present>, Online: <online>, Usable: <usable>"
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString64 ToString(
    const LogicalCoreCounts& counts) noexcept {
  detail::InternalString64 result;
  result.Append(
      "Present: ", counts.present, ", Online: ", counts.online, ", Usable: ", counts.usable);
  return result;
}

/// @brief Converts a CoreClassInfo struct to its corresponding string representation.
/// @param info The CoreClassInfo struct to convert.
/// @return A string representation of the core class information in the format:
/// "<CoreClass>: <cores> Cores, <logical_cores> Logical Cores, Capacity: <relative_capacity>"
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString64 ToString(
    const CoreClassInfo& info) noexcept {
  detail::InternalString64 result;
  result.Append(ToString(info.type),
                ": ",
                info.cores,
                " Cores, ",
                info.logical_cores,
                " Logical Cores, Capacity: ");
  if (info.relative_capacity == -1) {
    result.Append("?");
  } else {
    result.Append(info.relative_capacity);
  }
  return result;
}

/// @brief Converts a HybridCoreSummary struct to its corresponding string representation.
/// @param summary The HybridCoreSummary struct to convert.
/// @return A string representation of the hybrid core summary in the format:
/// "Hybrid: <ClassCount> Classes / Not Hybrid"
///
/// @note Per-class information is not included in this string representation as it would easily
/// overflow the buffer. Use ToString(CoreClassInfo) for that.
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString32 ToString(
    const HybridCoreSummary& summary) noexcept {
  detail::InternalString32 result;
  if (summary.hybrid) {
    result.Append("Hybrid: ", summary.class_count, " Classes");
  } else {
    result.Append("Not Hybrid");
  }
  return result;
}

/// @brief Converts a LogicalCoreInfo struct to its corresponding string representation.
/// @param info The LogicalCoreInfo struct to convert.
/// @return A string representation of the logical core information in the format:
/// "OS ID: <os_id>, Core ID: <core_id>, Socket ID: <socket_id>, Die ID: <die_id>, NUMA ID:
/// <numa_id>, Class: <core_class>, SMT Index: <smt_index>"
export MYSTIC_HAL_INTERNAL_EXPORT constexpr detail::InternalString128 ToString(
    const LogicalCoreInfo& info) noexcept {
  detail::InternalString128 result;
  const auto append_id = [&](const char* label, detail::i16 id) {
    result.Append(label);
    if (id == -1) {
      result.Append("?");
    } else {
      result.Append(id);
    }
  };
  append_id("OS ID: ", info.os_id);
  result.Append(", ");
  append_id("Core ID: ", info.core_id);
  result.Append(", ");
  append_id("Socket ID: ", info.socket_id);
  result.Append(", ");
  append_id("Die ID: ", info.die_id);
  result.Append(", ");
  append_id("NUMA ID: ", info.numa_id);
  result.Append(", Class: ");
  result.Append(ToString(info.core_class).CStr());
  result.Append(", ");
  append_id("SMT Index: ", info.smt_index);
  return result;
}

// We don't provide a ToString for ArchitectureTopologyInfo because it is too large to fit in a
// string buffer because it can reach 6KBs.

namespace detail {

/// @brief Queries the architecture topology information of the CPU.
/// @return ArchitectureTopologyInfo struct containing the queried CPU topology information.
export MYSTIC_HAL_INTERNAL_EXPORT ArchitectureTopologyInfo QueryTopology() noexcept;

/// @brief Returns a cached reference to the architecture topology information of the CPU.
/// @return A constant reference to the ArchitectureTopologyInfo struct.
export MYSTIC_HAL_INTERNAL_EXPORT const ArchitectureTopologyInfo& GetCachedTopology() noexcept {
  static const ArchitectureTopologyInfo kCachedInfo = QueryTopology();
  return kCachedInfo;
}

}  // namespace detail

namespace runtime {

/// @brief Returns whether the topology information is complete and accurate.
/// @return True if the topology information is complete, false otherwise.
export MYSTIC_HAL_INTERNAL_EXPORT bool IsTopologyInfoComplete() noexcept {
  return detail::GetCachedTopology().complete;
}

/// @brief Returns whether a hypervisor is present on the system.
/// @return True if a hypervisor is present, false otherwise.
export MYSTIC_HAL_INTERNAL_EXPORT bool IsHypervisorPresent() noexcept {
  return detail::GetCachedTopology().hypervisor_present;
}

/// @brief Returns the summary of all CPU cores.
/// @return CoreSummary struct containing the summary of all CPU cores.
export MYSTIC_HAL_INTERNAL_EXPORT CoreSummary GetCoreSummary() noexcept {
  return detail::GetCachedTopology().core_summary;
}

/// @brief Returns the logical core counts of the CPU.
/// @return LogicalCoreCounts struct containing the logical core counts.
export MYSTIC_HAL_INTERNAL_EXPORT LogicalCoreCounts GetLogicalCoreCounts() noexcept {
  return detail::GetCachedTopology().logical_core_counts;
}

/// @brief Returns the hybrid core summary of the CPU.
/// @return HybridCoreSummary struct containing the hybrid core summary.
export MYSTIC_HAL_INTERNAL_EXPORT HybridCoreSummary GetHybridCoreSummary() noexcept {
  return detail::GetCachedTopology().hybrid_core_summary;
}

/// @brief Returns the architecture topology information of the CPU.
/// @return A constant reference to the ArchitectureTopologyInfo struct containing the CPU topology
/// information.
export MYSTIC_HAL_INTERNAL_EXPORT const ArchitectureTopologyInfo&
GetArchitectureTopologyInfo() noexcept {
  return detail::GetCachedTopology();
}

}  // namespace runtime

}  // namespace mystic::hal
