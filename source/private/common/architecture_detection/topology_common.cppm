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
/// @file topology_common.cppm
/// @brief This file contains common functions for topology section of HAL module's
/// architecture detection layer. These functions are not OS-specific and can be used across
/// different platforms.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// @sa topology.cppm for public topology section of HAL module's architecture detection layer.
/// @sa linux/topology.cpp for Linux-specific topology detection implementation.
/// @sa windows/topology.cpp for Windows-specific topology detection implementation.
/// ------------------------------------------------------------------------------------------------

export module mystic.hal.architecture_detection:topology_common;

import :topology;
import :vendor;

import mystic.hal.cpuid;

namespace mystic::hal::detail {

// -------------------------------------------------------------------------------------------------
// Constants for CPUID leafs and bits related to hypervisor and SMT detection.
// -------------------------------------------------------------------------------------------------

/// Leaf 0x01, shared by Intel and AMD.
inline constexpr unsigned int kCpuidLeafVersionAndFeatures = 0x01U;
inline constexpr unsigned int kCpuidLeaf01EcxHypervisorBit = 1U << 31U;
inline constexpr unsigned int kCpuidLeaf01EdxHttBit = 1U << 28U;

/// Upper bound on subleafs scanned per topology leaf. Both the Intel (0x0B/0x1F) and AMD
/// (0x80000026) enumerations define only a handful of level types, so a valid enumeration always
/// terminates well within this. It guards against a misbehaving hypervisor never returning an
/// invalid level.
inline constexpr unsigned int kTopologyMaxSubleafs = 8U;

/// Level types for the Intel-style leaves (0x0B, 0x1F). AMD's 0x0B uses the same encoding.
inline constexpr unsigned int kTopologyLevelInvalid = 0U;
inline constexpr unsigned int kTopologyLevelSmt = 1U;
inline constexpr unsigned int kTopologyLevelCore = 2U;

/// Intel Leaves
///
/// We check in order for SMT support:
/// - TopologyV2 leaf
/// - TopologyV1 leaf
/// - VersionAndFeatures + HTT Bit + DeterministicCache leaf (Fallback for older Intel CPUs)
inline constexpr unsigned int kCpuidLeafExtendedTopologyV1 = 0x0BU;
inline constexpr unsigned int kCpuidLeafExtendedTopologyV2 = 0x1FU;
inline constexpr unsigned int kCpuidLeafDeterministicCache = 0x04U;

/// AMD Leaves
///
/// We check in order for SMT support:
/// - ExtTopology leaf (0x80000026)
/// - ExtendedTopologyV1 leaf (0x0B, Intel-style encoding)
/// - ExtApicId leaf (0x8000001E), only if TopologyExtensions is reported
inline constexpr unsigned int kCpuidLeafExtFeatures = 0x80000001U;
inline constexpr unsigned int kCpuidLeafExtTopology = 0x80000026U;
inline constexpr unsigned int kCpuidLeafExtApicId = 0x8000001EU;

/// Fn8000_0001_ECX[22]: TopologyExtensions. Gates the validity of Fn8000_001E.
inline constexpr unsigned int kCpuidLeafExtFeaturesEcxTopoExtBit = 1U << 22U;

/// Fn8000_0026_ECX[LevelType] encoding. Not the same as the Intel-style encoding above.
inline constexpr unsigned int kAmdTopologyLevelInvalid = 0U;
inline constexpr unsigned int kAmdTopologyLevelCore = 1U;
// Complex = 2, Die = 3, Socket = 4 (not needed for SMT detection).

// -------------------------------------------------------------------------------------------------
// Helpers
//
// Each TrySmtFrom* helper returns true if its leaf gave a usable answer (stored in `smt`), and
// false if the leaf is unsupported or unusable (e.g. zeroed by a hypervisor). On false, the caller
// moves on to the next method.
// -------------------------------------------------------------------------------------------------

/// @brief Helper to check if Hypervisor is present.
/// @returns True if present, false otherwise.
export inline bool HypervisorPresent() noexcept {
  const CpuidResult cpuid = ExecuteCpuid(kCpuidLeafVersionAndFeatures);
  return (cpuid.ecx & kCpuidLeaf01EcxHypervisorBit) != 0U;
}

/// @brief Reads an Intel-style topology leaf (0x0B / 0x1F) for an SMT level. AMD's leaf 0x0B uses
/// the same encoding, so this is shared by both vendors.
inline bool TrySmtFromTopologyLeaf(unsigned int leaf, bool& smt) noexcept {
  for (unsigned int subleaf = 0U; subleaf < kTopologyMaxSubleafs; ++subleaf) {
    const CpuidResult topo = ExecuteCpuid(leaf, subleaf);
    const unsigned int logical_in_level = topo.ebx & 0xFFFFU;
    const unsigned int level_type = (topo.ecx >> 8U) & 0xFFU;

    if (logical_in_level == 0U || level_type == kTopologyLevelInvalid) {
      // Nothing at subleaf 0 means the leaf is unusable. Running out of levels later means the
      // enumeration ended without an SMT level, so there is no SMT.
      smt = false;
      return subleaf != 0U;
    }

    if (level_type == kTopologyLevelSmt) {
      smt = logical_in_level > 1U;
      return true;
    }

    // SMT is always enumerated first. Reaching Core without an SMT level means no SMT.
    if (level_type == kTopologyLevelCore) {
      smt = false;
      return true;
    }
  }
  return false;
}

/// @brief Reads AMD CPUID Fn8000_0026. Level types differ from the Intel-style leaves
/// (1 = Core, 2 = Complex, 3 = Die, 4 = Socket) and there is no SMT level: the number of logical
/// processors at the Core level is the number of threads per core. Levels are enumerated with
/// increasing ECX until LevelType is 0, and not every level is guaranteed to be present.
inline bool TrySmtFromAmdExtTopology(bool& smt) noexcept {
  for (unsigned int subleaf = 0U; subleaf < kTopologyMaxSubleafs; ++subleaf) {
    const CpuidResult topo = ExecuteCpuid(kCpuidLeafExtTopology, subleaf);
    const unsigned int level_type = (topo.ecx >> 8U) & 0xFFU;

    if (level_type == kAmdTopologyLevelInvalid) {
      break;
    }

    if (level_type == kAmdTopologyLevelCore) {
      const unsigned int threads_per_core = topo.ebx & 0xFFFFU;  // NumLogProc
      if (threads_per_core == 0U) {
        return false;
      }
      smt = threads_per_core > 1U;
      return true;
    }
  }
  return false;
}

/// @brief Reads CPUID leaf 0x01 for Intel CPUs. This is a fallback for older Intel CPUs that do
/// not support the extended topology leafs.
inline bool TrySmtFromLeaf01(bool& smt) noexcept {
  const unsigned int max_leaf = GetMaxCpuidLeaf();
  if (max_leaf < kCpuidLeafVersionAndFeatures) {
    return false;
  }

  smt = false;
  const CpuidResult ver = ExecuteCpuid(kCpuidLeafVersionAndFeatures);
  if ((ver.edx & kCpuidLeaf01EdxHttBit) == 0U) {
    return true;
  }

  const unsigned int max_logical_in_pkg = (ver.ebx >> 16U) & 0xFFU;
  if (max_logical_in_pkg <= 1U) {
    return true;
  }

  if (max_leaf >= kCpuidLeafDeterministicCache) {
    const CpuidResult cache0 = ExecuteCpuid(kCpuidLeafDeterministicCache, 0U);
    const unsigned int max_cores_in_pkg = ((cache0.eax >> 26U) & 0x3FU) + 1U;
    smt = max_logical_in_pkg > max_cores_in_pkg;
    return true;
  }

  smt = true;
  return true;
}

/// @brief Reads CPUID Fn8000_001E for AMD CPUs. This is a fallback for CPUs without the extended
/// topology leafs. The leaf is only valid when TopologyExtensions (Fn8000_0001_ECX[22]) is set.
inline bool TrySmtFromAmdLeaf0x8000001E(bool& smt) noexcept {
  if (GetMaxExtendedCpuidLeaf() < kCpuidLeafExtApicId) {
    return false;
  }

  const CpuidResult features = ExecuteCpuid(kCpuidLeafExtFeatures);
  if ((features.ecx & kCpuidLeafExtFeaturesEcxTopoExtBit) == 0U) {
    return false;
  }

  const CpuidResult apic = ExecuteCpuid(kCpuidLeafExtApicId);
  // ThreadsPerComputeUnit is encoded in EBX[15:8] as (actual_threads - 1).
  const unsigned int threads_per_compute_unit = ((apic.ebx >> 8U) & 0xFFU) + 1U;
  smt = threads_per_compute_unit > 1U;
  return true;
}

/// @brief Helper to check if SMT is supported for Intel. Tries each method in order and uses the
/// first one that works.
inline bool SmtSupportedIntel() noexcept {
  const unsigned int max_leaf = GetMaxCpuidLeaf();
  bool smt = false;

  if (max_leaf >= kCpuidLeafExtendedTopologyV2 &&
      TrySmtFromTopologyLeaf(kCpuidLeafExtendedTopologyV2, smt)) {
    return smt;
  }
  if (max_leaf >= kCpuidLeafExtendedTopologyV1 &&
      TrySmtFromTopologyLeaf(kCpuidLeafExtendedTopologyV1, smt)) {
    return smt;
  }
  if (TrySmtFromLeaf01(smt)) {
    return smt;
  }
  return false;
}

/// @brief Helper to check if SMT is supported for AMD. Tries each method in order and uses the
/// first one that works.
inline bool SmtSupportedAmd() noexcept {
  bool smt = false;

  if (GetMaxExtendedCpuidLeaf() >= kCpuidLeafExtTopology && TrySmtFromAmdExtTopology(smt)) {
    return smt;
  }
  if (GetMaxCpuidLeaf() >= kCpuidLeafExtendedTopologyV1 &&
      TrySmtFromTopologyLeaf(kCpuidLeafExtendedTopologyV1, smt)) {
    return smt;
  }
  if (TrySmtFromAmdLeaf0x8000001E(smt)) {
    return smt;
  }
  return false;
}

/// @brief Helper to check if SMT is supported.
/// @returns True if supported, false otherwise.
export inline bool SmtSupported() noexcept {
  const ArchitectureVendor vendor = runtime::GetArchitectureVendor();
  switch (vendor) {
    case ArchitectureVendor::kGenuineIntel:
      return SmtSupportedIntel();
    case ArchitectureVendor::kAuthenticAMD:
      return SmtSupportedAmd();
    default:
      return false;
  }
}

}  // namespace mystic::hal::detail
