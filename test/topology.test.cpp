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
/// @file topology.test.cpp
/// @brief This file contains unit tests for Topology section of the architecture detection module.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

module mystic.hal.architecture_detection;
import :topology;
import :topology_helpers;

import mystic.hal.detail;

namespace {

using mystic::hal::ArchitectureTopologyInfo;
using mystic::hal::CoreClass;
using mystic::hal::kMaxCoreClasses;
using mystic::hal::kMaxLogicalCores;
using mystic::hal::detail::i32;
using mystic::hal::detail::kUnknown;
using mystic::hal::detail::RawCoreInfo;
using mystic::hal::detail::usize;
using mystic::hal::detail::ValidateTopologyError;

// -------------------------------------------------------------------------------------------------
//  Helpers
// -------------------------------------------------------------------------------------------------

/// @brief Creates a raw core, the way a platform scan would report it. -1 is unavailable.
RawCoreInfo Cpu(i32 os_id,
                i32 package,
                i32 core,
                i32 die = 0,
                i32 numa = -1,
                CoreClass core_class = CoreClass::kUnknown,
                i32 capacity = -1,
                i32 cluster = -1) {
  RawCoreInfo raw;
  raw.os_id = os_id;
  raw.package_id = package;
  raw.die_id = die;
  raw.cluster_id = cluster;
  raw.core_id = core;
  raw.numa_id = numa;
  raw.capacity = capacity;
  raw.core_class = core_class;
  return raw;
}

/// @brief Logical core counts for BuildTopology(). 0 means "same as the number of raw cores".
struct Counts {
  i32 present = 0;
  i32 online = 0;
  i32 usable = 0;
  i32 numa_nodes = 1;
};

/// @brief Runs the platform independent part of QueryTopology() on the given raw cores.
ArchitectureTopologyInfo BuildTopology(const std::vector<RawCoreInfo>& raw, Counts counts = {}) {
  using namespace mystic::hal::detail;  // NOLINT(google-build-using-namespace)

  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  RawCoreInfo cpus[kMaxLogicalCores];
  const i32 total = static_cast<i32>(raw.size());
  const usize count = (total < kMaxLogicalCores) ? raw.size() : usize{kMaxLogicalCores};
  for (usize i = 0; i < count; ++i) {
    cpus[i] = raw[i];
  }

  const i32 present = (counts.present != 0) ? counts.present : total;
  const i32 online = (counts.online != 0) ? counts.online : total;
  const i32 usable = (counts.usable != 0) ? counts.usable : online;

  ArchitectureTopologyInfo info{};
  info.truncated = online > kMaxLogicalCores;
  info.logical_core_counts.present = ToCount(present);
  info.logical_core_counts.online = ToCount(online);
  info.logical_core_counts.usable = ToCount(usable);

  FillLogicalCores(info, cpus, count);
  NormalizeLogicalCores(info);
  BuildCoreSummary(info, counts.numa_nodes);
  BuildHybridCoreSummary(info, cpus, count);
  info.complete = ValidateTopology(info);
  return info;
}

/// @brief Creates `sockets * cores_per_socket * threads` raw cores, with OS IDs that are assigned
/// the Linux way (all first threads, then all second threads) and sparse core IDs.
std::vector<RawCoreInfo> SymmetricCpus(int sockets, int cores_per_socket, int threads) {
  std::vector<RawCoreInfo> raw;
  const int total_cores = sockets * cores_per_socket;
  for (int thread = 0; thread < threads; ++thread) {
    for (int socket = 0; socket < sockets; ++socket) {
      for (int core = 0; core < cores_per_socket; ++core) {
        const int os_id = (thread * total_cores) + (socket * cores_per_socket) + core;
        raw.push_back(Cpu(os_id, socket, core * 2, 0, socket));
      }
    }
  }
  return raw;
}

/// @brief Returns the error code the validator reports for the info.
ValidateTopologyError ErrorOf(const ArchitectureTopologyInfo& info) {
  return mystic::hal::detail::ValidateTopologyWithErrorCode(info);
}

}  // namespace

// -------------------------------------------------------------------------------------------------
//  Conversion Helpers
// -------------------------------------------------------------------------------------------------

TEST_CASE("ToId() converts raw IDs to the 16-bit range.",
          "[mystic][hal][architecture_detection][topology][to_id]") {
  using mystic::hal::detail::ToId;

  REQUIRE(ToId(0) == 0);
  REQUIRE(ToId(1) == 1);
  REQUIRE(ToId(32767) == 32767);

  // Out of range and negative IDs are unknown.
  REQUIRE(ToId(32768) == kUnknown);
  REQUIRE(ToId(1 << 20) == kUnknown);
  REQUIRE(ToId(-1) == kUnknown);
  REQUIRE(ToId(-100) == kUnknown);
}

TEST_CASE("ToCount() clamps counts to the 16-bit range.",
          "[mystic][hal][architecture_detection][topology][to_count]") {
  using mystic::hal::detail::ToCount;

  REQUIRE(ToCount(1) == 1);
  REQUIRE(ToCount(512) == 512);
  REQUIRE(ToCount(32767) == 32767);

  // Large counts are clamped, not wrapped around.
  REQUIRE(ToCount(32768) == 32767);
  REQUIRE(ToCount(1 << 20) == 32767);

  // A count of zero or less means it could not be determined.
  REQUIRE(ToCount(0) == kUnknown);
  REQUIRE(ToCount(-1) == kUnknown);
}

// -------------------------------------------------------------------------------------------------
//  Table Normalization
// -------------------------------------------------------------------------------------------------

TEST_CASE("NormalizeLogicalCores() sorts and renumbers IDs to be dense.",
          "[mystic][hal][architecture_detection][topology][normalize]") {
  using mystic::hal::LogicalCoreInfo;

  const auto make = [](int os_id, int socket, int die, int core) {
    LogicalCoreInfo entry;
    entry.os_id = static_cast<mystic::hal::detail::i16>(os_id);
    entry.socket_id = static_cast<mystic::hal::detail::i16>(socket);
    entry.die_id = static_cast<mystic::hal::detail::i16>(die);
    entry.core_id = static_cast<mystic::hal::detail::i16>(core);
    return entry;
  };

  ArchitectureTopologyInfo info{};

  SECTION("Unsorted entries with sparse IDs") {
    // Two sockets (IDs 4 and 9), three cores in the first one and two in the second.
    info.logical_cores[0] = make(5, 9, 7, 40);
    info.logical_cores[1] = make(2, 4, 3, 30);
    info.logical_cores[2] = make(6, 4, 3, 30);
    info.logical_cores[3] = make(3, 4, 3, 31);
    info.logical_cores[4] = make(1, 9, 7, 40);
    info.logical_cores[5] = make(0, 9, 7, 41);
    info.mapped_logical_cores = 6;

    mystic::hal::detail::NormalizeLogicalCores(info);

    const int os_id[] = {2, 6, 3, 1, 5, 0};      // NOLINT(modernize-avoid-c-arrays)
    const int socket[] = {0, 0, 0, 1, 1, 1};     // NOLINT(modernize-avoid-c-arrays)
    const int die[] = {0, 0, 0, 1, 1, 1};        // NOLINT(modernize-avoid-c-arrays)
    const int core[] = {0, 0, 1, 2, 2, 3};       // NOLINT(modernize-avoid-c-arrays)
    const int smt_index[] = {0, 1, 0, 0, 1, 0};  // NOLINT(modernize-avoid-c-arrays)
    for (int i = 0; i < 6; ++i) {
      INFO("entry " << i);
      REQUIRE(info.logical_cores[i].os_id == os_id[i]);
      REQUIRE(info.logical_cores[i].socket_id == socket[i]);
      REQUIRE(info.logical_cores[i].die_id == die[i]);
      REQUIRE(info.logical_cores[i].core_id == core[i]);
      REQUIRE(info.logical_cores[i].smt_index == smt_index[i]);
    }
  }

  SECTION("Unknown die IDs stay unknown") {
    info.logical_cores[0] = make(1, 0, -1, 5);
    info.logical_cores[1] = make(0, 0, -1, 5);
    info.logical_cores[2] = make(2, 0, -1, 6);
    info.mapped_logical_cores = 3;

    mystic::hal::detail::NormalizeLogicalCores(info);

    for (int i = 0; i < 3; ++i) {
      REQUIRE(info.logical_cores[i].die_id == kUnknown);
    }
    REQUIRE(info.logical_cores[0].os_id == 0);
    REQUIRE(info.logical_cores[1].os_id == 1);
    REQUIRE(info.logical_cores[2].os_id == 2);
    REQUIRE(info.logical_cores[2].core_id == 1);
  }

  SECTION("An empty table is left alone") {
    info.mapped_logical_cores = 0;
    mystic::hal::detail::NormalizeLogicalCores(info);
    REQUIRE(info.logical_cores[0].os_id == -1);
  }
}

// -------------------------------------------------------------------------------------------------
//  Topology Scenarios
// -------------------------------------------------------------------------------------------------

TEST_CASE("A single core is a complete topology.",
          "[mystic][hal][architecture_detection][topology][scenario_single_core]") {
  const auto info = BuildTopology({Cpu(0, 0, 0)});

  REQUIRE(ErrorOf(info) == ValidateTopologyError::kNone);
  REQUIRE(info.complete);
  REQUIRE_FALSE(info.truncated);
  REQUIRE(info.mapped_logical_cores == 1);

  REQUIRE(info.core_summary.cores == 1);
  REQUIRE(info.core_summary.logical_cores == 1);
  REQUIRE(info.core_summary.sockets == 1);
  REQUIRE(info.core_summary.dies == 1);
  REQUIRE(info.core_summary.numa_nodes == 1);
  REQUIRE_FALSE(info.core_summary.smt_enabled);

  REQUIRE_FALSE(info.hybrid_core_summary.hybrid);
  REQUIRE(info.hybrid_core_summary.class_count == 1);
}

TEST_CASE("SMT siblings are grouped under their core.",
          "[mystic][hal][architecture_detection][topology][scenario_smt]") {
  const auto info = BuildTopology(SymmetricCpus(1, 8, 2));

  REQUIRE(info.complete);
  REQUIRE(info.core_summary.cores == 8);
  REQUIRE(info.core_summary.logical_cores == 16);
  REQUIRE(info.core_summary.sockets == 1);
  REQUIRE(info.core_summary.smt_enabled);
  REQUIRE(info.core_summary.smt_supported);

  // The table is sorted, so every core has its primary thread first and then its sibling.
  for (int i = 0; i < 16; ++i) {
    INFO("entry " << i);
    REQUIRE(info.logical_cores[i].core_id == i / 2);
    REQUIRE(info.logical_cores[i].smt_index == i % 2);
  }

  // The sibling of core N is at OS ID N + 8, with the Linux numbering used by SymmetricCpus().
  REQUIRE(info.logical_cores[0].os_id == 0);
  REQUIRE(info.logical_cores[1].os_id == 8);
  REQUIRE(info.logical_cores[14].os_id == 7);
  REQUIRE(info.logical_cores[15].os_id == 15);
}

TEST_CASE("Sockets, dies and NUMA nodes are counted.",
          "[mystic][hal][architecture_detection][topology][scenario_multi_socket]") {
  Counts counts;
  counts.numa_nodes = 2;
  const auto info = BuildTopology(SymmetricCpus(2, 4, 2), counts);

  REQUIRE(info.complete);
  REQUIRE(info.core_summary.sockets == 2);
  REQUIRE(info.core_summary.dies == 2);
  REQUIRE(info.core_summary.cores == 8);
  REQUIRE(info.core_summary.logical_cores == 16);
  REQUIRE(info.core_summary.numa_nodes == 2);

  // The second half of the sorted table is the second socket.
  REQUIRE(info.logical_cores[7].socket_id == 0);
  REQUIRE(info.logical_cores[8].socket_id == 1);
  REQUIRE(info.logical_cores[7].numa_id == 0);
  REQUIRE(info.logical_cores[8].numa_id == 1);
  REQUIRE(info.logical_cores[15].core_id == 7);
}

TEST_CASE("Memory-only NUMA nodes only count in the summary.",
          "[mystic][hal][architecture_detection][topology][scenario_memory_only_numa]") {
  Counts counts;
  counts.numa_nodes = 3;  // The cores only use node 0.
  const auto info = BuildTopology(SymmetricCpus(1, 4, 1), counts);

  REQUIRE(info.complete);
  REQUIRE(info.core_summary.numa_nodes == 3);
}

TEST_CASE("Unknown NUMA node count is treated as a single node.",
          "[mystic][hal][architecture_detection][topology][scenario_unknown_numa_count]") {
  Counts counts;
  counts.numa_nodes = -1;
  const auto info = BuildTopology(SymmetricCpus(1, 4, 1), counts);

  REQUIRE(info.complete);
  REQUIRE(info.core_summary.numa_nodes == 1);
}

TEST_CASE("Hybrid cores are split into ordered classes.",
          "[mystic][hal][architecture_detection][topology][scenario_hybrid]") {
  using mystic::hal::CoreClass;

  // 2 performance cores with SMT, 4 efficiency cores and 2 low-power efficiency cores.
  std::vector<RawCoreInfo> raw;
  int os_id = 0;
  const auto add = [&](int core, int threads, CoreClass core_class, int capacity) {
    for (int thread = 0; thread < threads; ++thread) {
      raw.push_back(Cpu(os_id++, 0, core, 0, 0, core_class, capacity));
    }
  };

  // Added slowest first, since the order of the scan must not matter.
  add(10, 1, CoreClass::kLowPowerEfficiency, 400);
  add(11, 1, CoreClass::kLowPowerEfficiency, 400);
  for (int core = 0; core < 4; ++core) {
    add(20 + core, 1, CoreClass::kEfficiency, 600);
  }
  add(30, 2, CoreClass::kPerformance, 1024);
  add(31, 2, CoreClass::kPerformance, 1024);

  SECTION("With capacity") {
    const auto info = BuildTopology(raw);
    const auto& hybrid = info.hybrid_core_summary;

    REQUIRE(info.complete);
    REQUIRE(hybrid.hybrid);
    REQUIRE(hybrid.class_count == 3);

    // Fastest first.
    REQUIRE(hybrid.classes[0].type == CoreClass::kPerformance);
    REQUIRE(hybrid.classes[0].cores == 2);
    REQUIRE(hybrid.classes[0].logical_cores == 4);
    REQUIRE(hybrid.classes[0].relative_capacity == 1024);

    REQUIRE(hybrid.classes[1].type == CoreClass::kEfficiency);
    REQUIRE(hybrid.classes[1].cores == 4);
    REQUIRE(hybrid.classes[1].logical_cores == 4);
    REQUIRE(hybrid.classes[1].relative_capacity == 600);

    REQUIRE(hybrid.classes[2].type == CoreClass::kLowPowerEfficiency);
    REQUIRE(hybrid.classes[2].cores == 2);
    REQUIRE(hybrid.classes[2].logical_cores == 2);
    REQUIRE(hybrid.classes[2].relative_capacity == 400);

    // The classes add up to the summary.
    REQUIRE(info.core_summary.cores == 8);
    REQUIRE(info.core_summary.logical_cores == 10);

    // The table entries carry the class of their core.
    int performance_entries = 0;
    for (int i = 0; i < info.mapped_logical_cores; ++i) {
      performance_entries += (info.logical_cores[i].core_class == CoreClass::kPerformance) ? 1 : 0;
    }
    REQUIRE(performance_entries == 4);
  }

  SECTION("Capacity is relative to the fastest class") {
    for (auto& cpu : raw) {
      cpu.capacity *= 2;  // The scale of the OS must not matter, only the ratios.
    }
    const auto info = BuildTopology(raw);

    REQUIRE(info.complete);
    REQUIRE(info.hybrid_core_summary.classes[0].relative_capacity == 1024);
    REQUIRE(info.hybrid_core_summary.classes[1].relative_capacity == 600);
    REQUIRE(info.hybrid_core_summary.classes[2].relative_capacity == 400);
  }

  SECTION("Without capacity") {
    for (auto& cpu : raw) {
      cpu.capacity = -1;
    }
    const auto info = BuildTopology(raw);
    const auto& hybrid = info.hybrid_core_summary;

    // Capacity is unknown for every class, but the topology is still complete.
    REQUIRE(info.complete);
    REQUIRE(hybrid.hybrid);
    REQUIRE(hybrid.class_count == 3);
    for (int i = 0; i < hybrid.class_count; ++i) {
      REQUIRE(hybrid.classes[i].relative_capacity == kUnknown);
    }
  }

  SECTION("Capacity known for only some classes is treated as unknown") {
    for (auto& cpu : raw) {
      cpu.capacity = (cpu.core_class == CoreClass::kEfficiency) ? -1 : cpu.capacity;
    }
    const auto info = BuildTopology(raw);

    REQUIRE(info.complete);
    for (int i = 0; i < info.hybrid_core_summary.class_count; ++i) {
      REQUIRE(info.hybrid_core_summary.classes[i].relative_capacity == kUnknown);
    }
  }
}

TEST_CASE("A single core class is not hybrid.",
          "[mystic][hal][architecture_detection][topology][scenario_not_hybrid]") {
  auto raw = SymmetricCpus(1, 4, 2);
  for (auto& cpu : raw) {
    cpu.core_class = CoreClass::kPerformance;
  }

  const auto info = BuildTopology(raw);
  const auto& hybrid = info.hybrid_core_summary;

  REQUIRE(info.complete);
  REQUIRE_FALSE(hybrid.hybrid);
  REQUIRE(hybrid.class_count == 1);

  // The only class covers every core, and it has no type or capacity.
  REQUIRE(hybrid.classes[0].type == CoreClass::kUnknown);
  REQUIRE(hybrid.classes[0].cores == info.core_summary.cores);
  REQUIRE(hybrid.classes[0].logical_cores == info.core_summary.logical_cores);
  REQUIRE(hybrid.classes[0].relative_capacity == kUnknown);
  for (int i = 0; i < info.mapped_logical_cores; ++i) {
    REQUIRE(info.logical_cores[i].core_class == CoreClass::kUnknown);
  }
}

TEST_CASE("Die and NUMA IDs are known for every core or none.",
          "[mystic][hal][architecture_detection][topology][scenario_partial_ids]") {
  SECTION("One core without a die") {
    auto raw = SymmetricCpus(1, 4, 1);
    raw[2].die_id = -1;

    const auto info = BuildTopology(raw);

    REQUIRE(info.complete);
    REQUIRE(info.core_summary.dies == kUnknown);
    for (int i = 0; i < info.mapped_logical_cores; ++i) {
      REQUIRE(info.logical_cores[i].die_id == kUnknown);
    }
    // Everything else is untouched.
    REQUIRE(info.core_summary.sockets == 1);
    REQUIRE(info.core_summary.cores == 4);
  }

  SECTION("One core without a NUMA node") {
    auto raw = SymmetricCpus(1, 4, 1);
    raw[1].numa_id = -1;

    const auto info = BuildTopology(raw);

    REQUIRE(info.complete);
    REQUIRE(info.core_summary.dies == 1);
    for (int i = 0; i < info.mapped_logical_cores; ++i) {
      REQUIRE(info.logical_cores[i].numa_id == kUnknown);
    }
  }

  SECTION("No die and no NUMA node at all") {
    auto raw = SymmetricCpus(1, 4, 2);
    for (auto& cpu : raw) {
      cpu.die_id = -1;
      cpu.numa_id = -1;
    }

    const auto info = BuildTopology(raw);

    REQUIRE(info.complete);
    REQUIRE(info.core_summary.dies == kUnknown);
    REQUIRE(info.core_summary.cores == 4);
    REQUIRE(info.core_summary.logical_cores == 8);
  }
}

TEST_CASE("Cores of different clusters are not merged into SMT siblings.",
          "[mystic][hal][architecture_detection][topology][scenario_clusters]") {
  // Some ARM kernels number cores from 0 inside every cluster.
  const auto info = BuildTopology({
      Cpu(0, 0, 0, 0, -1, CoreClass::kUnknown, -1, 0),
      Cpu(1, 0, 1, 0, -1, CoreClass::kUnknown, -1, 0),
      Cpu(2, 0, 0, 0, -1, CoreClass::kUnknown, -1, 1),
      Cpu(3, 0, 1, 0, -1, CoreClass::kUnknown, -1, 1),
  });

  REQUIRE(info.complete);
  REQUIRE(info.core_summary.cores == 4);
  REQUIRE(info.core_summary.logical_cores == 4);
  REQUIRE_FALSE(info.core_summary.smt_enabled);
  for (int i = 0; i < 4; ++i) {
    REQUIRE(info.logical_cores[i].core_id == i);
    REQUIRE(info.logical_cores[i].smt_index == 0);
  }
}

TEST_CASE("Cluster IDs do not split SMT siblings.",
          "[mystic][hal][architecture_detection][topology][scenario_cluster_smt]") {
  // Siblings always share their cluster, even when the cluster is known.
  const auto info = BuildTopology({
      Cpu(0, 0, 0, 0, -1, CoreClass::kUnknown, -1, 2),
      Cpu(1, 0, 0, 0, -1, CoreClass::kUnknown, -1, 2),
      Cpu(2, 0, 1, 0, -1, CoreClass::kUnknown, -1, 2),
      Cpu(3, 0, 1, 0, -1, CoreClass::kUnknown, -1, 2),
  });

  REQUIRE(info.complete);
  REQUIRE(info.core_summary.cores == 2);
  REQUIRE(info.core_summary.logical_cores == 4);
  REQUIRE(info.core_summary.smt_enabled);
}

TEST_CASE("Missing IDs make the topology incomplete.",
          "[mystic][hal][architecture_detection][topology][scenario_missing_ids]") {
  auto raw = SymmetricCpus(1, 4, 1);

  SECTION("Unknown socket") {
    raw[1].package_id = -1;
    const auto info = BuildTopology(raw);
    REQUIRE_FALSE(info.complete);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreInfo);
  }

  SECTION("Unknown core") {
    raw[3].core_id = -1;
    const auto info = BuildTopology(raw);
    REQUIRE_FALSE(info.complete);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreInfo);
  }

  SECTION("No cores at all") {
    const auto info = BuildTopology({});
    REQUIRE_FALSE(info.complete);
    REQUIRE(info.mapped_logical_cores == 0);
  }
}

TEST_CASE("Offline cores keep the topology complete.",
          "[mystic][hal][architecture_detection][topology][scenario_offline]") {
  Counts counts;
  counts.present = 8;  // Only 4 of the 8 cores are online.
  counts.online = 4;
  counts.usable = 2;
  const auto info = BuildTopology(SymmetricCpus(1, 4, 1), counts);

  REQUIRE(info.complete);
  REQUIRE(info.logical_core_counts.present == 8);
  REQUIRE(info.logical_core_counts.online == 4);
  REQUIRE(info.logical_core_counts.usable == 2);
  REQUIRE(info.core_summary.logical_cores == 8);
  REQUIRE(info.mapped_logical_cores == 4);
}

TEST_CASE("Unusable core counts make the topology incomplete.",
          "[mystic][hal][architecture_detection][topology][scenario_bad_counts]") {
  SECTION("Usable cores could not be determined") {
    Counts counts;
    counts.usable = -1;
    const auto info = BuildTopology(SymmetricCpus(1, 4, 1), counts);
    REQUIRE_FALSE(info.complete);
    REQUIRE(info.logical_core_counts.usable == kUnknown);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreCounts);
  }

  SECTION("More usable cores than online cores") {
    Counts counts;
    counts.usable = 100;
    const auto info = BuildTopology(SymmetricCpus(1, 4, 1), counts);
    REQUIRE_FALSE(info.complete);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreCounts);
  }
}

TEST_CASE("More cores than the table holds truncate it.",
          "[mystic][hal][architecture_detection][topology][scenario_truncated]") {
  // 600 online cores, but the table only holds the first kMaxLogicalCores.
  std::vector<RawCoreInfo> raw;
  raw.reserve(600);
  for (int i = 0; i < kMaxLogicalCores; ++i) {
    raw.push_back(Cpu(i, 0, i / 2, 0, 0));
  }
  Counts counts;
  counts.present = 600;
  counts.online = 600;
  const auto info = BuildTopology(raw, counts);

  REQUIRE(info.truncated);
  REQUIRE(info.mapped_logical_cores == kMaxLogicalCores);
  REQUIRE(info.logical_core_counts.online == 600);
  REQUIRE(info.core_summary.logical_cores == 600);

  // A truncated topology is never complete.
  REQUIRE_FALSE(info.complete);
  REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
}

TEST_CASE("A table that is exactly full is not truncated.",
          "[mystic][hal][architecture_detection][topology][scenario_exactly_full]") {
  std::vector<RawCoreInfo> raw;
  raw.reserve(kMaxLogicalCores);
  for (int i = 0; i < kMaxLogicalCores; ++i) {
    raw.push_back(Cpu(i, 0, i / 2, 0, 0));
  }
  const auto info = BuildTopology(raw);

  REQUIRE_FALSE(info.truncated);
  REQUIRE(info.mapped_logical_cores == kMaxLogicalCores);
  REQUIRE(info.complete);
  REQUIRE(info.core_summary.cores == kMaxLogicalCores / 2);
}

// -------------------------------------------------------------------------------------------------
//  Validation
// -------------------------------------------------------------------------------------------------

TEST_CASE("ValidateTopologyWithErrorCode() reports which part is broken.",
          "[mystic][hal][architecture_detection][topology][validate]") {
  // A valid dual socket, SMT topology to break one rule at a time.
  Counts counts;
  counts.numa_nodes = 2;
  auto info = BuildTopology(SymmetricCpus(2, 2, 2), counts);
  REQUIRE(info.complete);
  REQUIRE(ErrorOf(info) == ValidateTopologyError::kNone);
  REQUIRE(mystic::hal::detail::ValidateTopology(info));

  SECTION("Core summary") {
    info.core_summary.cores = 0;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidCoreSummary);
    REQUIRE_FALSE(mystic::hal::detail::ValidateTopology(info));
  }

  SECTION("SMT enabled without support") {
    info.core_summary.smt_supported = false;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidCoreSummary);
  }

  SECTION("Fewer logical cores than cores") {
    info.core_summary.logical_cores = 1;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidCoreSummary);
  }

  SECTION("Hybrid summary") {
    info.hybrid_core_summary.class_count = 0;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Hybrid flag disagrees with the class count") {
    info.hybrid_core_summary.hybrid = true;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("More classes than supported") {
    info.hybrid_core_summary.class_count =
        static_cast<mystic::hal::detail::i8>(kMaxCoreClasses + 1);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Logical core counts") {
    info.logical_core_counts.usable = 0;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreCounts);
  }

  SECTION("Present fewer than online") {
    info.logical_core_counts.present = 1;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreCounts);
  }

  SECTION("A single entry") {
    info.logical_cores[3].os_id = -1;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreInfo);
  }

  SECTION("Duplicate OS IDs") {
    info.logical_cores[1].os_id = info.logical_cores[0].os_id;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreTable);
  }

  SECTION("A skipped core ID") {
    info.logical_cores[4].core_id =
        static_cast<mystic::hal::detail::i16>(info.logical_cores[4].core_id + 1);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreTable);
  }

  SECTION("SMT siblings with different NUMA nodes") {
    info.logical_cores[1].numa_id = 1;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreTable);
  }

  SECTION("Table out of order") {
    const auto first = info.logical_cores[0];
    info.logical_cores[0] = info.logical_cores[2];
    info.logical_cores[2] = first;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreTable);
  }

  SECTION("Die known for only some entries") {
    info.logical_cores[5].die_id = kUnknown;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidLogicalCoreTable);
  }

  SECTION("Mapped count disagrees with the online count") {
    info.mapped_logical_cores =
        static_cast<mystic::hal::detail::i16>(info.mapped_logical_cores - 1);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
  }

  SECTION("Mapped count out of range") {
    info.mapped_logical_cores = -1;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
  }

  SECTION("Truncated flag") {
    info.truncated = true;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
  }

  SECTION("Present count disagrees with the summary") {
    info.core_summary.logical_cores =
        static_cast<mystic::hal::detail::i16>(info.core_summary.logical_cores + 1);
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
  }

  SECTION("Entry past the mapped ones is not default") {
    info.logical_cores[info.mapped_logical_cores].os_id = 0;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
  }

  SECTION("The complete flag is not read") {
    info.complete = false;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kNone);
    info.complete = true;
    info.core_summary.cores = 0;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidCoreSummary);
  }
}

TEST_CASE("ValidateTopologyWithErrorCode() checks hybrid classes.",
          "[mystic][hal][architecture_detection][topology][validate_hybrid]") {
  std::vector<RawCoreInfo> raw;
  raw.reserve(6);
  for (int core = 0; core < 2; ++core) {
    raw.push_back(Cpu(core, 0, core, 0, 0, CoreClass::kPerformance, 1024));
  }
  for (int core = 2; core < 6; ++core) {
    raw.push_back(Cpu(core, 0, core, 0, 0, CoreClass::kEfficiency, 512));
  }

  auto info = BuildTopology(raw);
  REQUIRE(info.complete);
  REQUIRE(info.hybrid_core_summary.hybrid);
  REQUIRE(info.hybrid_core_summary.class_count == 2);

  SECTION("Duplicate class types") {
    info.hybrid_core_summary.classes[1].type = info.hybrid_core_summary.classes[0].type;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Unknown class type on a hybrid CPU") {
    info.hybrid_core_summary.classes[1].type = CoreClass::kUnknown;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Fastest class is not the reference") {
    info.hybrid_core_summary.classes[0].relative_capacity = 900;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Classes not ordered fastest first") {
    info.hybrid_core_summary.classes[1].relative_capacity = 1024;
    info.hybrid_core_summary.classes[0].relative_capacity = 1000;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Capacity known for only one class") {
    info.hybrid_core_summary.classes[1].relative_capacity = kUnknown;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kInvalidHybridCoreSummary);
  }

  SECTION("Class totals disagree with the summary") {
    info.hybrid_core_summary.classes[0].cores = 1;
    info.hybrid_core_summary.classes[0].logical_cores = 1;
    REQUIRE(ErrorOf(info) == ValidateTopologyError::kCrossStructMismatch);
  }

  SECTION("Table entry of a class that is not listed") {
    info.logical_cores[0].core_class = CoreClass::kLowPowerEfficiency;
    REQUIRE(ErrorOf(info) != ValidateTopologyError::kNone);
  }
}

// -------------------------------------------------------------------------------------------------
//  String Conversion
// -------------------------------------------------------------------------------------------------

TEST_CASE("CoreClass ToString() returns expected strings.",
          "[mystic][hal][architecture_detection][topology][to_string]") {
  using mystic::hal::ToString;

  SECTION("Every core class has a string") {
    auto core_class = GENERATE(values({CoreClass::kUnknown,
                                       CoreClass::kPerformance,
                                       CoreClass::kEfficiency,
                                       CoreClass::kLowPowerEfficiency}));

    auto core_class_str = ToString(core_class);
    REQUIRE_FALSE(core_class_str.Empty());
    REQUIRE_FALSE(std::string(core_class_str.CStr()).empty());
  }

  SECTION("Exact strings") {
    REQUIRE(std::string(ToString(CoreClass::kUnknown).CStr()) == "Unknown");
    REQUIRE(std::string(ToString(CoreClass::kPerformance).CStr()) == "Performance");
    REQUIRE(std::string(ToString(CoreClass::kEfficiency).CStr()) == "Efficiency");
    REQUIRE(std::string(ToString(CoreClass::kLowPowerEfficiency).CStr()) == "Low-power Efficiency");
  }

  SECTION("Out-of-range value falls back to Unknown") {
    REQUIRE(std::string(ToString(static_cast<CoreClass>(99)).CStr()) == "Unknown");
  }
}

TEST_CASE("CoreSummary ToString() returns expected strings.",
          "[mystic][hal][architecture_detection][topology][to_string_core_summary]") {
  using mystic::hal::ToString;

  SECTION("SMT enabled") {
    mystic::hal::CoreSummary summary{
        .cores = 8,
        .logical_cores = 16,
        .sockets = 1,
        .dies = 1,
        .numa_nodes = 2,
        .smt_supported = true,
        .smt_enabled = true,
    };
    REQUIRE(std::string(ToString(summary).CStr()) ==
            "Cores: 8, Logical Cores: 16, Sockets: 1, Dies: 1, NUMA Nodes: 2, SMT: Enabled");
  }

  SECTION("SMT supported but disabled") {
    mystic::hal::CoreSummary summary{
        .cores = 4,
        .logical_cores = 4,
        .sockets = 1,
        .dies = 1,
        .numa_nodes = 1,
        .smt_supported = true,
        .smt_enabled = false,
    };
    REQUIRE(std::string(ToString(summary).CStr()) ==
            "Cores: 4, Logical Cores: 4, Sockets: 1, Dies: 1, NUMA Nodes: 1, SMT: Disabled");
  }

  SECTION("SMT unsupported") {
    mystic::hal::CoreSummary summary{
        .cores = 4,
        .logical_cores = 4,
        .sockets = 1,
        .dies = 1,
        .numa_nodes = 1,
        .smt_supported = false,
        .smt_enabled = false,
    };
    REQUIRE(std::string(ToString(summary).CStr()) ==
            "Cores: 4, Logical Cores: 4, Sockets: 1, Dies: 1, NUMA Nodes: 1, SMT: Unsupported");
  }

  SECTION("Unknown values print as '?'") {
    REQUIRE(std::string(ToString(mystic::hal::CoreSummary{}).CStr()) ==
            "Cores: ?, Logical Cores: ?, Sockets: ?, Dies: ?, NUMA Nodes: ?, SMT: Unsupported");
  }

  SECTION("Longest realistic value fits the string") {
    mystic::hal::CoreSummary summary{
        .cores = 32767,
        .logical_cores = 32767,
        .sockets = 32767,
        .dies = 32767,
        .numa_nodes = 32767,
        .smt_supported = true,
        .smt_enabled = false,
    };
    REQUIRE(std::string(ToString(summary).CStr()) ==
            "Cores: 32767, Logical Cores: 32767, Sockets: 32767, Dies: 32767, NUMA Nodes: 32767, "
            "SMT: Disabled");
  }
}

TEST_CASE("LogicalCoreCounts ToString() returns expected strings.",
          "[mystic][hal][architecture_detection][topology][to_string_logical_core_counts]") {
  using mystic::hal::ToString;

  mystic::hal::LogicalCoreCounts counts{.present = 16, .online = 8, .usable = 4};
  REQUIRE(std::string(ToString(counts).CStr()) == "Present: 16, Online: 8, Usable: 4");

  REQUIRE(std::string(ToString(mystic::hal::LogicalCoreCounts{}).CStr()) ==
          "Present: ?, Online: ?, Usable: ?");
}

TEST_CASE("CoreClassInfo ToString() returns expected strings.",
          "[mystic][hal][architecture_detection][topology][to_string_core_class_info]") {
  using mystic::hal::ToString;

  mystic::hal::CoreClassInfo info{
      .type = CoreClass::kPerformance,
      .cores = 2,
      .logical_cores = 4,
      .relative_capacity = 1024,
  };
  REQUIRE(std::string(ToString(info).CStr()) ==
          "Performance: 2 Cores, 4 Logical Cores, Capacity: 1024");

  // Unknown capacity prints as '?'.
  info.relative_capacity = kUnknown;
  REQUIRE(std::string(ToString(info).CStr()) ==
          "Performance: 2 Cores, 4 Logical Cores, Capacity: ?");

  REQUIRE(std::string(ToString(mystic::hal::CoreClassInfo{}).CStr()) ==
          "Unknown: ? Cores, ? Logical Cores, Capacity: ?");
}

TEST_CASE("HybridCoreSummary ToString() returns expected strings.",
          "[mystic][hal][architecture_detection][topology][to_string_hybrid_core_summary]") {
  using mystic::hal::ToString;

  mystic::hal::HybridCoreSummary hybrid;
  hybrid.hybrid = true;
  hybrid.class_count = 3;
  REQUIRE(std::string(ToString(hybrid).CStr()) == "Hybrid: 3 Classes");

  hybrid.hybrid = false;
  hybrid.class_count = 1;
  REQUIRE(std::string(ToString(hybrid).CStr()) == "Not Hybrid");

  REQUIRE(std::string(ToString(mystic::hal::HybridCoreSummary{}).CStr()) == "Not Hybrid");
}

TEST_CASE("LogicalCoreInfo ToString() returns expected strings.",
          "[mystic][hal][architecture_detection][topology][to_string_logical_core_info]") {
  using mystic::hal::ToString;

  mystic::hal::LogicalCoreInfo info;
  info.os_id = 5;
  info.core_id = 2;
  info.socket_id = 1;
  info.die_id = 0;
  info.numa_id = 1;
  info.core_class = CoreClass::kEfficiency;
  info.smt_index = 1;
  REQUIRE(std::string(ToString(info).CStr()) ==
          "OS ID: 5, Core ID: 2, Socket ID: 1, Die ID: 0, NUMA ID: 1, Class: Efficiency, "
          "SMT Index: 1");

  // A default entry has no known values.
  REQUIRE(std::string(ToString(mystic::hal::LogicalCoreInfo{}).CStr()) ==
          "OS ID: ?, Core ID: ?, Socket ID: ?, Die ID: ?, NUMA ID: ?, Class: Unknown, "
          "SMT Index: ?");
}

TEST_CASE("Topology ToString() is usable in constant expressions.",
          "[mystic][hal][architecture_detection][topology][to_string_constexpr]") {
  using mystic::hal::ToString;
  using mystic::hal::detail::InternalString128;
  using mystic::hal::detail::InternalString32;
  using mystic::hal::detail::InternalString64;

  static_assert(ToString(CoreClass::kPerformance) == InternalString32("Performance"));

  constexpr mystic::hal::LogicalCoreCounts kCounts{.present = 2, .online = 2, .usable = 1};
  static_assert(ToString(kCounts) == InternalString64("Present: 2, Online: 2, Usable: 1"));

  constexpr mystic::hal::CoreSummary kSummary{
      .cores = 1,
      .logical_cores = 1,
      .sockets = 1,
      .dies = 1,
      .numa_nodes = 1,
      .smt_supported = false,
      .smt_enabled = false,
  };
  static_assert(
      ToString(kSummary) ==
      InternalString128("Cores: 1, Logical Cores: 1, Sockets: 1, Dies: 1, NUMA Nodes: 1, SMT: "
                        "Unsupported"));

  SUCCEED("Compile-time checks passed.");
}

// -------------------------------------------------------------------------------------------------
//  Real Machine
// -------------------------------------------------------------------------------------------------

TEST_CASE("Queried topology is consistent with its own validator.",
          "[mystic][hal][architecture_detection][topology][runtime_consistency]") {
  const auto info = mystic::hal::detail::QueryTopology();

  // `complete` is exactly what the validator says, whatever machine this runs on.
  INFO("validator error: " << static_cast<int>(ErrorOf(info)));
  REQUIRE(info.complete == mystic::hal::detail::ValidateTopology(info));
  REQUIRE(info.mapped_logical_cores >= 0);
  REQUIRE(info.mapped_logical_cores <= kMaxLogicalCores);
  REQUIRE(info.hybrid_core_summary.class_count >= 1);

// Containers and unusual machines can hide parts of the topology, so completeness is only required
// on the CI runners.
#ifndef MYSTIC_HAL_LOCAL_BUILD
  REQUIRE(info.complete);
#endif  // MYSTIC_HAL_LOCAL_BUILD
}

TEST_CASE("Queried topology of this machine has sane values.",
          "[mystic][hal][architecture_detection][topology][runtime_values]") {
  const auto& info = mystic::hal::runtime::GetArchitectureTopologyInfo();
  if (!info.complete) {
    SKIP("The topology of this machine is not complete. Validator error: "
         << static_cast<int>(ErrorOf(info)));
  }

  const auto& summary = info.core_summary;
  const auto& counts = info.logical_core_counts;

  REQUIRE(summary.cores >= 1);
  REQUIRE(summary.logical_cores >= summary.cores);
  REQUIRE(summary.sockets >= 1);
  REQUIRE(summary.numa_nodes >= 1);
  REQUIRE(counts.present >= counts.online);
  REQUIRE(counts.online >= counts.usable);
  REQUIRE(counts.usable >= 1);
  REQUIRE(summary.logical_cores == counts.present);

  // The table holds every online core when there are not too many of them.
  REQUIRE_FALSE(info.truncated);
  REQUIRE(info.mapped_logical_cores == counts.online);

  // SMT can only be enabled when the CPU supports it.
  if (summary.smt_enabled) {
    REQUIRE(summary.smt_supported);
    REQUIRE(summary.logical_cores > summary.cores);
  }

  // Every OS ID in the table is unique.
  for (int i = 0; i < info.mapped_logical_cores; ++i) {
    for (int j = 0; j < i; ++j) {
      REQUIRE(info.logical_cores[i].os_id != info.logical_cores[j].os_id);
    }
  }

  // This test process can use at least one of the listed cores.
  REQUIRE(counts.usable <= counts.online);
}

TEST_CASE("Topology getters return the cached topology.",
          "[mystic][hal][architecture_detection][topology][runtime_getters]") {
  const auto& cached = mystic::hal::detail::GetCachedTopology();
  const auto& info = mystic::hal::runtime::GetArchitectureTopologyInfo();

  // The topology is queried once, and every getter reads that same copy.
  REQUIRE(&cached == &info);
  REQUIRE(&mystic::hal::detail::GetCachedTopology() == &cached);

  REQUIRE(mystic::hal::runtime::IsTopologyInfoComplete() == info.complete);
  REQUIRE(mystic::hal::runtime::IsHypervisorPresent() == info.hypervisor_present);

  const auto summary = mystic::hal::runtime::GetCoreSummary();
  REQUIRE(summary.cores == info.core_summary.cores);
  REQUIRE(summary.logical_cores == info.core_summary.logical_cores);
  REQUIRE(summary.sockets == info.core_summary.sockets);
  REQUIRE(summary.dies == info.core_summary.dies);
  REQUIRE(summary.numa_nodes == info.core_summary.numa_nodes);
  REQUIRE(summary.smt_supported == info.core_summary.smt_supported);
  REQUIRE(summary.smt_enabled == info.core_summary.smt_enabled);

  const auto counts = mystic::hal::runtime::GetLogicalCoreCounts();
  REQUIRE(counts.present == info.logical_core_counts.present);
  REQUIRE(counts.online == info.logical_core_counts.online);
  REQUIRE(counts.usable == info.logical_core_counts.usable);

  const auto hybrid = mystic::hal::runtime::GetHybridCoreSummary();
  REQUIRE(hybrid.hybrid == info.hybrid_core_summary.hybrid);
  REQUIRE(hybrid.class_count == info.hybrid_core_summary.class_count);
}
