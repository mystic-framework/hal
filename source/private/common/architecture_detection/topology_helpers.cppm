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
/// @file topology_helpers.cppm
/// @brief This file contains private common helpers for topology section of HAL module's
/// architecture detection layer.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// @sa topology.cppm for public topology section of HAL module's architecture detection layer.
/// @sa linux/topology.cpp for Linux-specific topology detection implementation.
/// @sa windows/topology.cpp for Windows-specific topology detection implementation.
/// ------------------------------------------------------------------------------------------------

export module mystic.hal.architecture_detection:topology_helpers;

import :topology;
import :topology_common;

import mystic.hal.detail;

namespace mystic::hal::detail {

/// @brief Maximum OS ID.
export inline constexpr i16 kMaxId = 0x7FFF;

/// Unknown value for IDs, counts and capacity.
export inline constexpr i16 kUnknown = -1;

// -------------------------------------------------------------------------------------------------
//  Normalization Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Orders one key so that unknown IDs are sorted last.
inline bool KeyLess(i16 a, i16 b) noexcept {
  if (a == kUnknown && b == kUnknown) {
    return false;  // equal
  }
  if (a == kUnknown) {
    return false;  // unknown is greater than known
  }
  if (b == kUnknown) {
    return true;  // known is less than unknown
  }
  return a < b;  // both are known, compare normally
}

/// @brief Orders two LogicalCoreInfo by with unknown IDs last.
/// It orders by (socket_id, die_id, core_id, smt_index, os_id) in that order.
inline bool LogicalCoreInfoLess(const LogicalCoreInfo& a, const LogicalCoreInfo& b) noexcept {
  if (a.socket_id != b.socket_id) {
    return KeyLess(a.socket_id, b.socket_id);
  }
  if (a.die_id != b.die_id) {
    return KeyLess(a.die_id, b.die_id);
  }
  if (a.core_id != b.core_id) {
    return KeyLess(a.core_id, b.core_id);
  }
  if (a.smt_index != b.smt_index) {
    return KeyLess(a.smt_index, b.smt_index);
  }
  return KeyLess(a.os_id, b.os_id);  // fallback to OS ID for total ordering
}

/// @brief Renumbers the IDs to be globally dense. Assumes [begin, end) is sorted by
/// `LogicalCoreInfoLess`.
inline void RenumberLogicalCores(LogicalCoreInfo* begin, LogicalCoreInfo* end) noexcept {
  i16 socket_rank = -1;
  i16 die_rank = -1;
  i16 core_rank = -1;
  i8 smt_rank = 0;
  LogicalCoreInfo prev{};  // Raw (pre-renumber) values of the previous entry.

  for (LogicalCoreInfo* it = begin; it != end; ++it) {
    const LogicalCoreInfo raw = *it;  // Copy before overwriting.
    const bool first = (it == begin);
    // A change in a parent level always starts a new group at every level below it.
    const bool new_socket = first || raw.socket_id != prev.socket_id;
    const bool new_die = new_socket || raw.die_id != prev.die_id;
    const bool new_core = new_die || raw.core_id != prev.core_id;

    if (raw.socket_id != kUnknown) {
      if (new_socket) {
        ++socket_rank;
      }
      it->socket_id = socket_rank;
    }
    if (raw.die_id != kUnknown) {
      if (new_die) {
        ++die_rank;
      }
      it->die_id = die_rank;
    }
    if (raw.core_id != kUnknown) {
      if (new_core) {
        ++core_rank;
        smt_rank = 0;
      } else {
        ++smt_rank;  // Next hardware thread of the same core.
      }
      it->core_id = core_rank;
      it->smt_index = smt_rank;
    } else {
      it->smt_index = -1;  // Can't group siblings without a core.
    }
    prev = raw;
  }
}

/// @brief Normalizes the logical core information by sorting and renumbering the IDs to be globally
/// dense.
export inline void NormalizeLogicalCores(ArchitectureTopologyInfo& info) noexcept {
  if (info.mapped_logical_cores <= 0) {
    return;
  }
  LogicalCoreInfo* begin = info.logical_cores;
  LogicalCoreInfo* end = begin + info.mapped_logical_cores;
  Sort(begin, end, LogicalCoreInfoLess);
  RenumberLogicalCores(begin, end);
}

// -------------------------------------------------------------------------------------------------
//  Validation Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Relative capacity of the fastest core class.
inline constexpr i16 kFastestRelativeCapacity = 1024;

/// @brief Enum representing ValidateTopology error codes.
/// Used for testing purposes.
export enum class ValidateTopologyError : u8 {
  kNone = 0,                  ///< No error, topology is valid.
  kInvalidCoreSummary,        ///< CoreSummary is invalid.
  kInvalidHybridCoreSummary,  ///< HybridCoreSummary is invalid.
  kInvalidLogicalCoreCounts,  ///< LogicalCoreCounts is invalid.
  kInvalidLogicalCoreInfo,    ///< One or more LogicalCoreInfo entries are invalid.
  kInvalidLogicalCoreTable,   ///< The logical core table has inconsistent entries.
  kCrossStructMismatch,       ///< Cross-struct fields do not match or are inconsistent.
};

/// @brief Helper to check if a CoreClass value is one of the defined enumerators.
inline bool IsValidCoreClass(CoreClass core_class) noexcept {
  switch (core_class) {
    case CoreClass::kUnknown:
    case CoreClass::kPerformance:
    case CoreClass::kEfficiency:
    case CoreClass::kLowPowerEfficiency:
      return true;
  }
  return false;
}

/// @brief Helper to check if a CoreClassInfo still holds its default (unmapped) values.
inline bool IsDefaultCoreClass(const CoreClassInfo& info) noexcept {
  const CoreClassInfo defaults{};
  return info.type == defaults.type && info.cores == defaults.cores &&
         info.logical_cores == defaults.logical_cores &&
         info.relative_capacity == defaults.relative_capacity;
}

/// @brief Helper to check if a LogicalCoreInfo still holds its default (unmapped) values.
inline bool IsDefaultLogicalCore(const LogicalCoreInfo& core) noexcept {
  const LogicalCoreInfo defaults{};
  return core.os_id == defaults.os_id && core.core_id == defaults.core_id &&
         core.socket_id == defaults.socket_id && core.die_id == defaults.die_id &&
         core.numa_id == defaults.numa_id && core.core_class == defaults.core_class &&
         core.smt_index == defaults.smt_index;
}

/// @brief Helper to validate the CoreSummary struct. Returns kNone if valid, kErrorCode otherwise.
inline ValidateTopologyError ValidateCoreSummary(const CoreSummary& summary) noexcept {
  bool valid = true;
  valid &= summary.cores >= 1;
  valid &= summary.logical_cores >= 1;
  valid &= summary.sockets >= 1;
  valid &= summary.numa_nodes >= 1;
  valid &= summary.logical_cores >= summary.cores;
  // Some platforms may not expose die information.
  valid &= summary.dies == kUnknown || summary.dies >= summary.sockets;
  // When SMT is enabled:
  if (summary.smt_enabled) {
    // 1. SMT must be supported
    valid &= summary.smt_supported;
    // 2. Logical cores must be greater than physical cores.
    valid &= summary.logical_cores > summary.cores;
  }
  return valid ? ValidateTopologyError::kNone : ValidateTopologyError::kInvalidCoreSummary;
}

/// @brief Helper to validate HybridCoreSummary struct. Returns kNone if valid, kErrorCode
/// otherwise.
inline ValidateTopologyError ValidateHybridCoreSummary(const HybridCoreSummary& hybrid) noexcept {
  bool valid = true;
  // At least one class must be present and no more than kMaxCoreClasses.
  if (hybrid.class_count < 1 || hybrid.class_count > kMaxCoreClasses) {
    return ValidateTopologyError::kInvalidHybridCoreSummary;  // The checks below index classes[]
                                                              // and need a sane class_count.
  }
  valid &= hybrid.hybrid == (hybrid.class_count > 1);

  // Capacity must be known for every class or for none of them.
  const bool capacity_known = hybrid.classes[0].relative_capacity != kUnknown;

  for (int i = 0; i < hybrid.class_count; ++i) {
    const CoreClassInfo& info = hybrid.classes[i];
    valid &= IsValidCoreClass(info.type);
    valid &= info.cores >= 1;
    valid &= info.logical_cores >= info.cores;
    if (capacity_known) {
      valid &= info.relative_capacity >= 1 && info.relative_capacity <= kFastestRelativeCapacity;
    } else {
      valid &= info.relative_capacity == kUnknown;
    }

    if (hybrid.hybrid) {
      // Classes of a hybrid CPU must be known and distinct.
      valid &= info.type != CoreClass::kUnknown;
      for (int j = 0; j < i; ++j) {
        valid &= hybrid.classes[j].type != info.type;
      }
    }

    // Classes are ordered from the fastest to the slowest.
    if (i > 0 && capacity_known) {
      valid &= hybrid.classes[i - 1].relative_capacity >= info.relative_capacity;
    }
  }

  // The fastest class is the reference for capacity.
  if (capacity_known) {
    valid &= hybrid.classes[0].relative_capacity == kFastestRelativeCapacity;
  }

  // Unused class slots must stay at their default values.
  for (i8 i = hybrid.class_count; i < kMaxCoreClasses; ++i) {
    const CoreClassInfo& info = hybrid.classes[i];
    valid &= IsDefaultCoreClass(info);
  }
  return valid ? ValidateTopologyError::kNone : ValidateTopologyError::kInvalidHybridCoreSummary;
}

/// @brief Helper to validate the LogicalCoreCounts struct. Returns kNone if valid, kErrorCode
/// otherwise.
inline ValidateTopologyError ValidateLogicalCoreCounts(const LogicalCoreCounts& counts) noexcept {
  bool valid = true;
  valid &= counts.usable >= 1;
  valid &= counts.online >= counts.usable;
  valid &= counts.present >= counts.online;
  return valid ? ValidateTopologyError::kNone : ValidateTopologyError::kInvalidLogicalCoreCounts;
}

/// @brief Helper to validate a single LogicalCoreInfo entry of the table. Returns true if valid,
/// false otherwise. Only checks the entry on its own, see ValidateLogicalCoreTable() for the
/// relations between entries.
inline ValidateTopologyError ValidateLogicalCoreInfo(const LogicalCoreInfo& core) noexcept {
  bool valid = true;
  // Entries in the table are online cores, so everything but Die ID and NUMA ID must be known.
  valid &= core.os_id >= 0;
  valid &= core.socket_id >= 0;
  valid &= core.core_id >= 0;
  valid &= core.smt_index >= 0;
  valid &= core.die_id >= kUnknown;   // -1 = unknown, Some platforms don't expose dies.
  valid &= core.numa_id >= kUnknown;  // -1 = unknown
  valid &= IsValidCoreClass(core.core_class);
  return valid ? ValidateTopologyError::kNone : ValidateTopologyError::kInvalidLogicalCoreInfo;
}

/// @brief Helper to validate the relations between the entries of the logical cores table.
/// Returns kNone if valid, kErrorCode otherwise.
/// @param cores The first entry of the table.
/// @param count The number of valid entries in the table.
inline ValidateTopologyError ValidateLogicalCoreTable(const LogicalCoreInfo* cores,
                                                      int count) noexcept {
  if (count <= 0) {
    // An empty table is trivially consistent.
    return count == 0 ? ValidateTopologyError::kNone
                      : ValidateTopologyError::kInvalidLogicalCoreTable;
  }

  bool valid = true;

  // Die ID and NUMA ID are known for every entry or for none of them.
  const bool die_known = cores[0].die_id >= 0;
  const bool numa_known = cores[0].numa_id >= 0;

  // Every range starts at 0.
  valid &= cores[0].socket_id == 0;
  valid &= cores[0].core_id == 0;
  valid &= cores[0].smt_index == 0;
  if (die_known) {
    valid &= cores[0].die_id == 0;
  }

  // An ID either stays the same or moves to the next value, it never skips one.
  const auto same_or_next = [](int current, int previous) noexcept {
    return current == previous || current == previous + 1;
  };

  for (int i = 0; i < count; ++i) {
    const LogicalCoreInfo& current = cores[i];

    valid &= (current.die_id >= 0) == die_known;
    valid &= (current.numa_id >= 0) == numa_known;

    // OS ID is unique.
    for (int j = 0; j < i; ++j) {
      valid &= cores[j].os_id != current.os_id;
    }

    if (i == 0) {
      continue;
    }
    const LogicalCoreInfo& previous = cores[i - 1];

    valid &= !LogicalCoreInfoLess(current, previous);  // Same order the table was sorted by.
    valid &= same_or_next(current.socket_id, previous.socket_id);
    if (die_known) {
      valid &= same_or_next(current.die_id, previous.die_id);
    }
    valid &= same_or_next(current.core_id, previous.core_id);

    const bool new_socket = current.socket_id != previous.socket_id;
    const bool new_die = die_known && current.die_id != previous.die_id;
    const bool new_core = current.core_id != previous.core_id;

    // Hierarchy: a die has one socket, a core has one socket and one die. So whenever the parent
    // changes, the child must change too.
    if (new_socket) {
      valid &= new_core;
      if (die_known) {
        valid &= new_die;
      }
    }
    if (new_die) {
      valid &= new_core;
    }

    if (new_core) {
      // First thread of a core is the primary thread.
      valid &= current.smt_index == 0;
    } else {
      // SMT siblings: next index, same class and same NUMA node.
      valid &= current.smt_index == previous.smt_index + 1;
      valid &= current.core_class == previous.core_class;
      valid &= current.numa_id == previous.numa_id;
    }
  }
  return valid ? ValidateTopologyError::kNone : ValidateTopologyError::kInvalidLogicalCoreTable;
}

/// @brief Helper to validate the relations between the fields of different structs of the
/// ArchitectureTopologyInfo. Returns kNone if valid, kErrorCode otherwise.
///
/// The structs themselves are validated by their own helpers, this only checks that they agree
/// with each other. It does not read `complete`.
inline ValidateTopologyError ValidateCrossStructFields(
    const ArchitectureTopologyInfo& info) noexcept {
  const CoreSummary& summary = info.core_summary;
  const HybridCoreSummary& hybrid = info.hybrid_core_summary;
  const LogicalCoreCounts& counts = info.logical_core_counts;
  const int mapped = info.mapped_logical_cores;

  // The checks below index logical_cores[] and classes[], so their counts must be sane first.
  if (mapped < 0 || mapped > kMaxLogicalCores) {
    return ValidateTopologyError::kCrossStructMismatch;
  }
  if (hybrid.class_count < 0 || hybrid.class_count > kMaxCoreClasses) {
    return ValidateTopologyError::kCrossStructMismatch;
  }

  bool valid = true;

  // The table holds the online cores, capped to kMaxLogicalCores.
  valid &= info.truncated == (counts.online > kMaxLogicalCores);
  valid &= mapped == (counts.online < kMaxLogicalCores ? counts.online : kMaxLogicalCores);
  valid &= summary.logical_cores == counts.present;

  // Entries past the mapped ones must stay at their default values.
  for (int i = mapped; i < kMaxLogicalCores; ++i) {
    valid &= IsDefaultLogicalCore(info.logical_cores[i]);
  }

  // Core classes add up to the summary.
  int class_cores = 0;
  int class_logical_cores = 0;
  for (int i = 0; i < hybrid.class_count; ++i) {
    class_cores += hybrid.classes[i].cores;
    class_logical_cores += hybrid.classes[i].logical_cores;
  }
  valid &= class_cores == summary.cores;
  valid &= class_logical_cores == summary.logical_cores;

  // Gather what the table says.
  int max_socket = -1;
  int max_die = -1;
  int max_core = -1;
  int distinct_numa = 0;
  bool any_smt_sibling = false;
  for (int i = 0; i < mapped; ++i) {
    const LogicalCoreInfo& core = info.logical_cores[i];
    max_socket = core.socket_id > max_socket ? core.socket_id : max_socket;
    max_die = core.die_id > max_die ? core.die_id : max_die;
    max_core = core.core_id > max_core ? core.core_id : max_core;
    any_smt_sibling |= core.smt_index > 0;

    if (hybrid.hybrid) {
      // Every entry belongs to one of the listed classes.
      bool listed = false;
      for (int j = 0; j < hybrid.class_count; ++j) {
        listed |= hybrid.classes[j].type == core.core_class;
      }
      valid &= listed;
    } else {
      // On a non-hybrid CPU, cores have no class.
      valid &= core.core_class == CoreClass::kUnknown;
    }

    if (core.numa_id >= 0) {
      bool seen = false;
      for (int j = 0; j < i; ++j) {
        seen |= info.logical_cores[j].numa_id == core.numa_id;
      }
      distinct_numa += seen ? 0 : 1;
    }
  }

  // Any SMT sibling in the table proves that SMT is supported and enabled.
  if (any_smt_sibling) {
    valid &= summary.smt_supported;
    valid &= summary.smt_enabled;
  }

  // NUMA nodes without cores exist, so the table can only have fewer of them.
  valid &= distinct_numa <= summary.numa_nodes;

  // A full table must match the summaries exactly. A partial one (offline or unmapped cores) can
  // only have fewer of everything.
  const bool table_is_full = !info.truncated && counts.present == counts.online;
  const auto matches = [table_is_full](int in_table, int total) noexcept {
    return table_is_full ? in_table == total : in_table <= total;
  };

  valid &= matches(mapped, summary.logical_cores);
  valid &= matches(max_socket + 1, summary.sockets);
  valid &= matches(max_core + 1, summary.cores);
  if (max_die >= 0) {
    valid &= matches(max_die + 1, summary.dies);
  } else if (table_is_full) {
    valid &= summary.dies == kUnknown;  // Die information is unknown everywhere.
  }
  if (table_is_full && summary.smt_enabled) {
    valid &= any_smt_sibling;
  }
  if (hybrid.hybrid) {
    for (int i = 0; i < hybrid.class_count; ++i) {
      int class_entries = 0;
      int class_primary_threads = 0;  // One per core.
      for (int j = 0; j < mapped; ++j) {
        const LogicalCoreInfo& core = info.logical_cores[j];
        if (core.core_class == hybrid.classes[i].type) {
          ++class_entries;
          class_primary_threads += core.smt_index == 0 ? 1 : 0;
        }
      }
      valid &= matches(class_entries, hybrid.classes[i].logical_cores);
      valid &= matches(class_primary_threads, hybrid.classes[i].cores);
    }
  }
  return valid ? ValidateTopologyError::kNone : ValidateTopologyError::kCrossStructMismatch;
}

/// @brief Helper macro to return the error code of a validation step if it fails.
#define MYSTIC_VALID_OR_RETURN(expr)             \
  do {                                           \
    const ValidateTopologyError error = (expr);  \
    if (error != ValidateTopologyError::kNone) { \
      return error;                              \
    }                                            \
  } while (0)

/// @brief Validates the whole ArchitectureTopologyInfo and returns a ValidateTopologyError code. It
/// does not modify the info and never reads `complete`. Used for testing purposes.
///
/// @param info The ArchitectureTopologyInfo to validate.
/// @return ValidateTopologyError code indicating the validation result.
export inline ValidateTopologyError ValidateTopologyWithErrorCode(
    const ArchitectureTopologyInfo& info) noexcept {
  if (info.truncated) {
    return ValidateTopologyError::kCrossStructMismatch;  // `complete` implies `!truncated`
  }
  MYSTIC_VALID_OR_RETURN(ValidateCoreSummary(info.core_summary));
  MYSTIC_VALID_OR_RETURN(ValidateHybridCoreSummary(info.hybrid_core_summary));
  MYSTIC_VALID_OR_RETURN(ValidateLogicalCoreCounts(info.logical_core_counts));

  // The entry and table checks index logical_cores[], so the count must be in range first.
  const int mapped = info.mapped_logical_cores;
  if (mapped < 0 || mapped > kMaxLogicalCores) {
    return ValidateTopologyError::kCrossStructMismatch;
  }
  for (int i = 0; i < mapped; ++i) {
    MYSTIC_VALID_OR_RETURN(ValidateLogicalCoreInfo(info.logical_cores[i]));
  }
  MYSTIC_VALID_OR_RETURN(ValidateLogicalCoreTable(info.logical_cores, mapped));
  MYSTIC_VALID_OR_RETURN(ValidateCrossStructFields(info));
  return ValidateTopologyError::kNone;
}

#undef MYSTIC_VALID_OR_RETURN

/// @brief Validates the whole ArchitectureTopologyInfo. Returns true if valid, false otherwise. It
/// does not modify the info.
///
/// Used to decide `complete`: `info.complete = ValidateTopology(info);`.
export inline bool ValidateTopology(const ArchitectureTopologyInfo& info) noexcept {
  return ValidateTopologyWithErrorCode(info) == ValidateTopologyError::kNone;
}

// -------------------------------------------------------------------------------------------------
//  Conversion Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Converts a raw ID to the 16-bit range of the public structs.
export inline i16 ToId(i32 value) noexcept {
  return static_cast<i16>((value >= 0 && value <= kMaxId) ? value : kUnknown);
}

/// @brief Clamps a count to the 16-bit range of the public structs. Unknown stays unknown.
export inline i16 ToCount(i32 value) noexcept {
  if (value > kMaxId) {
    return kMaxId;
  }
  return (value > 0) ? static_cast<i16>(value) : kUnknown;
}

// -------------------------------------------------------------------------------------------------
//  Table and Summaries Builders
// -------------------------------------------------------------------------------------------------

// NOLINTBEGIN(modernize-avoid-c-arrays)

/// @brief Raw per logical core values, as reported by the OS. -1 indicates unavailable.
export struct RawCoreInfo {
  i32 os_id = -1;
  i32 package_id = -1;
  i32 die_id = -1;
  i32 cluster_id = -1;
  i32 core_id = -1;
  i32 numa_id = -1;
  i32 capacity = -1;
  mystic::hal::CoreClass core_class = mystic::hal::CoreClass::kUnknown;
};

/// @brief Fills the logical core table from the raw values.
export inline void FillLogicalCores(mystic::hal::ArchitectureTopologyInfo& info,
                                    const RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                                    usize count) noexcept {
  // Die ID and NUMA ID must be known for every entry or none of them.
  bool dies_known = count > 0;
  bool numa_known = count > 0;
  i32 max_cluster = 0;
  i32 max_core = 0;
  for (usize i = 0; i < count; ++i) {
    dies_known = dies_known && cpus[i].die_id >= 0;
    numa_known = numa_known && cpus[i].numa_id >= 0;
    max_cluster = (cpus[i].cluster_id > max_cluster) ? cpus[i].cluster_id : max_cluster;
    max_core = (cpus[i].core_id > max_core) ? cpus[i].core_id : max_core;
  }

  const bool fold_cluster = ((max_cluster + 1) * (max_core + 1)) - 1 <= kMaxId;

  for (usize i = 0; i < count; ++i) {
    i32 core_id = cpus[i].core_id;
    if (fold_cluster && core_id >= 0 && cpus[i].cluster_id > 0) {
      core_id += cpus[i].cluster_id * (max_core + 1);
    }

    mystic::hal::LogicalCoreInfo& core = info.logical_cores[i];
    core.os_id = ToId(cpus[i].os_id);
    core.socket_id = ToId(cpus[i].package_id);
    core.die_id = dies_known ? ToId(cpus[i].die_id) : static_cast<i16>(kUnknown);
    core.core_id = ToId(core_id);
    core.numa_id = numa_known ? ToId(cpus[i].numa_id) : static_cast<i16>(kUnknown);
    core.core_class = cpus[i].core_class;
  }
  info.mapped_logical_cores = static_cast<i16>(count);
}

/// @brief Fills CoreSummary from the normalized table. When the table is truncated, only the
/// mapped cores are covered, except for `logical_cores` and `numa_nodes`.
export inline void BuildCoreSummary(mystic::hal::ArchitectureTopologyInfo& info,
                                    i32 numa_nodes) noexcept {
  i32 max_socket = -1;
  i32 max_die = -1;
  i32 max_core = -1;
  bool smt_enabled = false;

  for (i32 i = 0; i < info.mapped_logical_cores; ++i) {
    const mystic::hal::LogicalCoreInfo& core = info.logical_cores[i];
    max_socket = (core.socket_id > max_socket) ? core.socket_id : max_socket;
    max_die = (core.die_id > max_die) ? core.die_id : max_die;
    max_core = (core.core_id > max_core) ? core.core_id : max_core;
    smt_enabled = smt_enabled || core.smt_index > 0;
  }

  mystic::hal::CoreSummary& summary = info.core_summary;
  summary.cores = ToCount(max_core + 1);
  summary.logical_cores = info.logical_core_counts.present;
  summary.sockets = ToCount(max_socket + 1);
  summary.dies = ToCount(max_die + 1);
  summary.numa_nodes = ToCount(numa_nodes > 0 ? numa_nodes : 1);
  summary.smt_enabled = smt_enabled;
  summary.smt_supported = smt_enabled || SmtSupported();
}

/// @brief Fills HybridCoreSummary from the normalized table.
export inline void BuildHybridCoreSummary(mystic::hal::ArchitectureTopologyInfo& info,
                                          const RawCoreInfo (&cpus)[mystic::hal::kMaxLogicalCores],
                                          usize count) noexcept {
  // Fastest first.
  constexpr mystic::hal::CoreClass kOrder[] = {
      mystic::hal::CoreClass::kPerformance,
      mystic::hal::CoreClass::kEfficiency,
      mystic::hal::CoreClass::kLowPowerEfficiency,
  };

  mystic::hal::HybridCoreSummary hybrid{};
  i32 capacity[mystic::hal::kMaxCoreClasses] = {0};
  i32 max_capacity = 0;
  bool capacity_known = true;
  i32 class_count = 0;

  for (const mystic::hal::CoreClass type : kOrder) {
    mystic::hal::CoreClassInfo& current = hybrid.classes[class_count];
    current.type = type;
    current.cores = 0;
    current.logical_cores = 0;

    for (i32 i = 0; i < info.mapped_logical_cores; ++i) {
      const mystic::hal::LogicalCoreInfo& core = info.logical_cores[i];
      if (core.core_class == type) {
        ++current.logical_cores;
        current.cores += (core.smt_index == 0) ? 1 : 0;  // One per core
      }
    }
    if (current.logical_cores == 0) {
      current = mystic::hal::CoreClassInfo{};  // Class is not present
      continue;
    }

    for (usize i = 0; i < count; ++i) {
      capacity[class_count] =
          (cpus[i].core_class == type && cpus[i].capacity > capacity[class_count])
              ? cpus[i].capacity
              : capacity[class_count];
    }
    capacity_known = capacity_known && capacity[class_count] > 0;
    max_capacity = (capacity[class_count] > max_capacity) ? capacity[class_count] : max_capacity;
    ++class_count;
  }

  if (class_count < 2) {
    // Not hybrid: a single class covers every core, and it has no type or capacity.
    for (i32 i = 0; i < info.mapped_logical_cores; ++i) {
      info.logical_cores[i].core_class = mystic::hal::CoreClass::kUnknown;
    }
    hybrid = mystic::hal::HybridCoreSummary{};
    hybrid.classes[0].cores = info.core_summary.cores;
    hybrid.classes[0].logical_cores = info.core_summary.logical_cores;
    hybrid.classes[0].relative_capacity = static_cast<i16>(kUnknown);
    hybrid.class_count = 1;
  } else {
    for (i32 i = 0; i < class_count; ++i) {
      // The fastest class is the reference, and no class goes below 1.
      i32 relative = kUnknown;
      if (capacity_known) {
        relative = static_cast<i32>(static_cast<i64>(capacity[i]) * kFastestRelativeCapacity /
                                    max_capacity);
        relative = (relative > 0) ? relative : 1;
      }
      hybrid.classes[i].relative_capacity = static_cast<i16>(relative);
    }
    hybrid.class_count = static_cast<i8>(class_count);
    hybrid.hybrid = true;
  }
  info.hybrid_core_summary = hybrid;
}

// NOLINTEND(modernize-avoid-c-arrays)

}  // namespace mystic::hal::detail
