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
/// @file parser_helpers.cppm
/// @brief This file contains parser helper functions for topology and cache detection.
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include "../win32.hpp"  // IWYU pragma: keep

export module mystic.hal.architecture_detection:parser_helpers;

import mystic.hal.detail;

namespace mystic::hal::detail {

// NOLINTBEGIN(modernize-avoid-c-arrays)

/// @brief Older Windows SDK may not define die and NUMA node in LOGICAL_PROCESSOR_RELATIONSHIP
/// enum.
constexpr LOGICAL_PROCESSOR_RELATIONSHIP kRelationProcessorDie =
    static_cast<LOGICAL_PROCESSOR_RELATIONSHIP>(5);
constexpr LOGICAL_PROCESSOR_RELATIONSHIP kRelationNumaNodeEx =
    static_cast<LOGICAL_PROCESSOR_RELATIONSHIP>(6);

/// @brief Maximum processor groups tracked. Windows currently supports up to 20 groups.
export inline constexpr detail::usize kMaxProcessorGroups = 64;

// -------------------------------------------------------------------------------------------------
//  Processor Information
// -------------------------------------------------------------------------------------------------

/// @brief Buffer to hold processor information.
export class ProcessorInfoBuffer {
 public:
  ProcessorInfoBuffer() noexcept = default;
  ProcessorInfoBuffer(const ProcessorInfoBuffer&) = delete;
  ProcessorInfoBuffer& operator=(const ProcessorInfoBuffer&) = delete;
  ~ProcessorInfoBuffer() noexcept {
    if (heap_ != nullptr) {
      ::HeapFree(::GetProcessHeap(), 0, heap_);
    }
  }

  bool Reserve(DWORD size) noexcept {
    if (capacity_ >= size) {
      return true;
    }
    if (heap_ != nullptr) {
      ::HeapFree(::GetProcessHeap(), 0, heap_);
      heap_ = nullptr;
      capacity_ = sizeof(inline_);
    }
    heap_ = ::HeapAlloc(::GetProcessHeap(), 0, size);
    if (heap_ == nullptr) {
      capacity_ = sizeof(inline_);
      return false;
    }
    capacity_ = size;
    return true;
  }

  BYTE* Data() noexcept { return (heap_ != nullptr) ? static_cast<BYTE*>(heap_) : inline_; }
  const BYTE* Data() const noexcept {
    return (heap_ != nullptr) ? static_cast<const BYTE*>(heap_) : inline_;
  }
  DWORD Capacity() const noexcept { return capacity_; }
  DWORD Length() const noexcept { return length_; }
  void SetLength(DWORD length) noexcept { length_ = length; }

 private:
  alignas(SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX) BYTE inline_[16384]{};
  void* heap_ = nullptr;
  DWORD capacity_ = sizeof(inline_);
  DWORD length_ = 0;
};

/// @brief Queries the logical processor information for the specified relationship type.
export inline bool QueryProcessorInfo(LOGICAL_PROCESSOR_RELATIONSHIP relation,
                                      ProcessorInfoBuffer& buffer) noexcept {
  const auto query = [&](DWORD& length) {
    return ::GetLogicalProcessorInformationEx(
        relation,
        reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buffer.Data()),
        &length);
  };

  DWORD length = buffer.Capacity();
  if (!query(length)) {
    // On failure, length holds the required buffer size.
    if (::GetLastError() != ERROR_INSUFFICIENT_BUFFER || !buffer.Reserve(length) ||
        !query(length)) {
      return false;
    }
  }
  buffer.SetLength(length);
  return true;
}

/// @brief Calls `func(record)` for each record in the buffer.
export template <typename Func>
inline void ForEachRecord(const ProcessorInfoBuffer& buffer, const Func& func) noexcept {
  const BYTE* bytes = buffer.Data();
  for (DWORD offset = 0; offset < buffer.Length();) {
    const auto& record =
        *reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(bytes + offset);
    if (record.Size == 0 || record.Size > buffer.Length() - offset) {
      break;  // Malformed buffer.
    }
    func(record);
    offset += record.Size;
  }
}

// -------------------------------------------------------------------------------------------------
//  Processor Groups
// -------------------------------------------------------------------------------------------------

/// @brief Flat OS ID of the first processor in every group.
export struct GroupBases {
  detail::i32 first[kMaxProcessorGroups] = {0};
  detail::usize count = 0;
};

/// @brief Queries group bases for all processor groups.
export inline GroupBases QueryGroupBases() noexcept {
  GroupBases bases{};
  const WORD groups = ::GetActiveProcessorGroupCount();
  bases.count =
      (groups > kMaxProcessorGroups) ? kMaxProcessorGroups : static_cast<detail::usize>(groups);

  detail::i32 index = 0;
  for (WORD group = 0; group < static_cast<WORD>(bases.count); ++group) {
    bases.first[group] = index;
    index += static_cast<detail::i32>(::GetActiveProcessorCount(group));
  }

  return bases;
}

/// @brief Calls `func(os_id)` for each processor in the group affinity.
export template <typename Func>
inline void ForEachProcessorInGroup(const GROUP_AFFINITY& affinity,
                                    const GroupBases& bases,
                                    const Func& func) noexcept {
  if (affinity.Group >= bases.count) {
    return;
  }

  constexpr detail::i32 kAffinityBits = static_cast<detail::i32>(sizeof(KAFFINITY) * 8);
  for (detail::i32 bit = 0; bit < kAffinityBits; ++bit) {
    if (((affinity.Mask >> bit) & 1U) != 0) {
      func(bases.first[affinity.Group] + bit);
    }
  }
}

/// @brief Calls `func(os_id)` for each logical core of a processor, NUMA node or cache record.
export template <typename Func>
inline void ForEachProcessorInRecord(const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX& record,
                                     const GroupBases& bases,
                                     const Func& func) noexcept {
  const GROUP_AFFINITY* masks = nullptr;
  detail::usize count = 0;

  if (record.Relationship == RelationCache) {
    masks = &record.Cache.GroupMask;
    count = record.Cache.GroupCount;
  } else if (record.Relationship == RelationNumaNode ||
             record.Relationship == kRelationNumaNodeEx) {
    masks = &record.NumaNode.GroupMask;
    count = record.NumaNode.GroupCount;
  } else {
    masks = record.Processor.GroupMask;
    count = record.Processor.GroupCount;
  }

  // Older Windows versions leave GroupCount as 0 for the single mask of NUMA and cache records.
  if (count == 0 &&
      (record.Relationship == RelationCache || record.Relationship == RelationNumaNode ||
       record.Relationship == kRelationNumaNodeEx)) {
    count = 1;
  }

  const BYTE* start = reinterpret_cast<const BYTE*>(masks);
  const BYTE* end = reinterpret_cast<const BYTE*>(&record) + record.Size;
  const detail::usize available =
      (end > start) ? static_cast<detail::usize>((end - start) / sizeof(GROUP_AFFINITY)) : 0;
  count = (count > available) ? available : count;

  for (detail::usize i = 0; i < count; ++i) {
    ForEachProcessorInGroup(masks[i], bases, func);
  }
}

// NOLINTEND(modernize-avoid-c-arrays)

}  // namespace mystic::hal::detail
