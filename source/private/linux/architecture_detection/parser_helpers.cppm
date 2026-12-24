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

#include <fcntl.h>
#include <unistd.h>

#include "hal/platform_types.hpp"

export module mystic.hal.architecture_detection:parser_helpers;

import :topology_helpers;

import mystic.hal.detail;

namespace mystic::hal::detail {

// NOLINTBEGIN(modernize-avoid-c-arrays)

/// @brief Parses a raw character buffer and converts it into a non-negative integer (or -1 when
/// error).
export inline bool ParseIntegerFromBuffer(const char* buffer,
                                          detail::usize length,
                                          detail::i32& result) noexcept {
  // Set to initial unknown state
  result = -1;

  // When the buffer is null or the length is zero, we cannot parse any integer.
  if (buffer == nullptr || length == 0) {
    return false;
  }

  detail::i64 value = 0;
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

/// @brief Parses size (in format NM, N = int, M = prefix) from a buffer. It reads the size as in
/// bytes.
export inline bool ParseSizeFromBuffer(const char* buffer,
                                       detail::usize length,
                                       detail::i32& result) noexcept {
  // Set to initial unknown state
  result = -1;

  // When the buffer is null or the length is zero, we cannot parse any size.
  if (buffer == nullptr || length == 0) {
    return false;
  }

  constexpr detail::i64 kMaxValue = MYSTIC_INT32_MAX;

  detail::i64 value = 0;
  detail::i32 multiplier = 1;
  bool seen_digit = false;
  for (detail::usize i = 0; i < length; ++i) {
    const char c = buffer[i];
    if (c >= '0' && c <= '9') {
      seen_digit = true;
      value = (value * 10) + (c - '0');
      // Check for overflow
      if (value > kMaxValue) {
        return false;
      }
    } else if (c == 'K' || c == 'k') {
      multiplier = 1024;
      break;
    } else if (c == 'M' || c == 'm') {
      multiplier = 1024 * 1024;
      break;
    } else if (c == 'G' || c == 'g') {
      multiplier = 1024 * 1024 * 1024;
      break;
    } else if (c == '\n' || c == '\r' || c == ' ' || c == '\t' || c == '\0') {
      if (seen_digit) {
        break;  // Stop parsing if we've already seen digits and hit whitespace or null
      }
    } else {
      return false;  // Invalid character encountered
    }
  }

  // Didn't see any digits, so we cannot parse a valid size.
  if (!seen_digit) {
    return false;
  }

  // Check that applying the unit does not overflow.
  if (value > kMaxValue / multiplier) {
    return false;
  }

  result = static_cast<detail::i32>(value * multiplier);
  return true;
}

/// @brief Reads a file into a C-style string buffer.
export inline bool ReadFileToBuffer(const char* path,
                                    char* buffer,
                                    detail::usize buffer_size,
                                    detail::usize& total_read) noexcept {
  if (buffer_size == 0) {
    return false;  // Cannot read into a zero-sized buffer
  }

  int fd = ::open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0) {
    buffer[0] = '\0';  // Ensure the buffer is null-terminated
    return false;      // Failed to open the file
  }

  total_read = 0;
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

/// @brief Reads a file and parses its content as a non-negative integer.
export inline bool ReadIntegerFromFile(const char* path, detail::i32& result) noexcept {
  char buffer[64] = {0};  // Buffer to hold file content
  detail::usize total_read = 0;
  if (!ReadFileToBuffer(path, buffer, sizeof(buffer), total_read)) {
    return false;  // Failed to read the file
  }
  return ParseIntegerFromBuffer(buffer, total_read, result);
}

/// @brief Reads a file and parses its content as a size in bytes.
export inline bool ReadSizeFromFile(const char* path, detail::i32& result) noexcept {
  char buffer[64] = {0};  // Buffer to hold file content
  detail::usize total_read = 0;
  if (!ReadFileToBuffer(path, buffer, sizeof(buffer), total_read)) {
    return false;  // Failed to read the file
  }
  return ParseSizeFromBuffer(buffer, total_read, result);
}

/// @brief Builds a path from <prefix>, <id>, and <suffix> into the provided buffer. The buffer
/// must be large enough to hold the resulting string.
export inline void BuildPath(const char* prefix,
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
  id = (id < 0) ? 0 : id;  // Ensure ID is non-negative
  char id_buffer[16];      // Enough to hold any 32-bit integer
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
export inline detail::i32 ReadCpuValue(detail::i32 id, const char* suffix) noexcept {
  char path[128] = {0};
  detail::BuildPath("/sys/devices/system/cpu/cpu", id, suffix, path, sizeof(path));

  detail::i32 value = -1;
  return detail::ReadIntegerFromFile(path, value) ? value : -1;
}

/// @brief Calls `func(cpu_index)` for every CPU in a Linux CPU-list file (e.g., "0-3,5,7-9").
export template <typename Func>
inline detail::i32 ForEachCpuInList(const char* cpu_list, const Func& func) noexcept {
  if (cpu_list == nullptr) {
    return -1;  // Invalid input
  }

  char buffer[4096];
  detail::usize total_read = 0;
  if (!ReadFileToBuffer(cpu_list, buffer, sizeof(buffer), total_read)) {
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

// NOLINTEND(modernize-avoid-c-arrays)

}  // namespace mystic::hal::detail
