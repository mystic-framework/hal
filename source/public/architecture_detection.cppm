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
/// @file architecture_detection.cppm
/// @brief This file contains functions exposing architecture detection macros as constexpr
/// functions.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
///
/// This file separates information in 4 categories:
/// 1. Architecture
/// 2. Vendor
/// 3. Topology
/// 4. Cache
///
/// Architecture information includes the following:
/// - Architecture type (x86, x64, ARM, ARM64)
/// - Architecture bitness (32-bit, 64-bit)
/// - Architecture endianness (little-endian, big-endian)
///
/// Vendor information includes the following:
/// - Vendor ID (GenuineIntel or AuthenticAMD)
/// - Brand string (human-readable name of the CPU)
/// - Model information (model number, family, stepping, etc.)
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
/// Cache information includes the following:
/// - Level: 1, 2, 3, (4 if present)
/// - Type: Data, Instruction, Unified
/// - Size: Size of one cache instance in bytes
/// - Line Size: Cache line size in bytes
/// - Associativity: Cache associativity (number of ways)
/// - Cores: Number of logical cores having this cache, and a bitmask of those cores
///
/// @note Advanced architecture detection (e.g., vendor, topology, cache) is ONLY SUPPORTED on
/// x86 and x64 architectures.
///
/// @sa architecture_detection_macros.hpp for preprocessor macros.
/// @sa architecture_detection/* for individual architecture detection layer files.
/// ------------------------------------------------------------------------------------------------

module;

export module mystic.hal.architecture_detection;

export import :architecture;
export import :vendor;
export import :topology;
export import :cache;
