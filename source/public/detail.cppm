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
/// @file detail.cppm
/// @brief This submodule contains private helper functions.
/// @author thedevmystic (Surya) <thedevmystic@gmail>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

module;

#include "hal/platform_ints.hpp"
#include "hal/hal_export_marker.hpp"

export module mystic.hal.detail;

namespace mystic::hal::detail {

// ------------------------------------------------------------------------------------------------
//  Integer Type Aliases
// ------------------------------------------------------------------------------------------------

// Aliases for platform-specific integer types.
export using i8 = MYSTIC_INT8;
export using i16 = MYSTIC_INT16;
export using i32 = MYSTIC_INT32;
export using i64 = MYSTIC_INT64;

export using u8 = MYSTIC_UINT8;
export using u16 = MYSTIC_UINT16;
export using u32 = MYSTIC_UINT32;
export using u64 = MYSTIC_UINT64;

export using isize = MYSTIC_SSIZE;
export using usize = MYSTIC_SIZE;

// ------------------------------------------------------------------------------------------------
//  String Helper Functions
// ------------------------------------------------------------------------------------------------

export constexpr usize Strlen(const char* str) noexcept {
  if (str == nullptr) {
    return 0;
  }
  usize length = 0;
  while (str[length] != '\0') {
    ++length;
  }
  return length;
}

export constexpr bool Strcmp(const char* str1, const char* str2) noexcept {
  if (str1 == nullptr || str2 == nullptr) {
    return false;
  }
  while (*str1 && (*str1 == *str2)) {
    ++str1;
    ++str2;
  }
  return *str1 == *str2;
}

/// @brief Helper function to check if a string starts with a given prefix
/// @param str The string to check.
/// @param prefix The prefix to look for.
/// @return True if `str` starts with `prefix`, false otherwise.
export constexpr bool StartsWith(const char* str, const char* prefix) noexcept {
  if (str == nullptr || prefix == nullptr) {
    return false;
  }
  for (; *prefix != '\0'; ++str, ++prefix) {
    if (*str != *prefix) {
      return false;
    }
  }
  return true;
}

/// @brief Helper function to check if a character is a whitespace character.
export constexpr bool IsWhitespace(char ch) noexcept {
  return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

// ------------------------------------------------------------------------------------------------
//  Internal String Representation
// ------------------------------------------------------------------------------------------------

/// @brief Internal string representation.
/// This is a lightweight string representation for HAL module.
///
/// `InternalString` doesn't have a << overload for std::cout, so we use CStr() to get the
/// underlying buffer. Prefer using auto for it since the type is long and verbose.
/// For actual string type, see Container Module's mystic::String.
export template <usize Capacity>
class MYSTIC_HAL_INTERNAL_EXPORT InternalStringImpl {
  static_assert(Capacity > 1, "Capacity must be greater than 1.");

 private:
  char buffer_[Capacity]{};  // NOLINT(modernize-avoid-c-arrays)
  usize length_{0};

  /// @brief Helper function to append bytes to the internal buffer.
  /// @param bytes The bytes to append.
  /// @param count The number of bytes to append.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& AppendBytes(const char* bytes, usize count) noexcept {
    if (bytes && count > 0) {
      // When buffer is already full, we cannot append any more bytes
      if (length_ >= Capacity - 1) {
        return *this;
      }

      // Calculate the remaining space in the buffer, accounting for the null terminator
      usize remaining_space = Capacity - 1 - length_;
      count = (count < remaining_space) ? count : remaining_space;

      // Write the bytes to the buffer and update the length (truncate if necessary)
      for (usize i = 0; i < count; ++i) {
        buffer_[length_++] = bytes[i];
      }
      buffer_[length_] = '\0';  // Null-terminate
    }

    return *this;
  }

 public:
  /// @brief Default constructor.
  constexpr InternalStringImpl() noexcept = default;

  /// @brief Constructor from a C-style string.
  /// @param str The C-style string to initialize from.
  // NOLINTNEXTLINE(google-explicit-constructor)
  constexpr InternalStringImpl(const char* str) noexcept : InternalStringImpl() { Append(str); }

  /// @brief Constructor from an integer.
  /// @param value The integer value to initialize from.
  // NOLINTNEXTLINE(google-explicit-constructor)
  constexpr InternalStringImpl(int value) noexcept : InternalStringImpl() { Append(value); }

  /// @brief Returns the C-style string representation.
  /// @return Pointer to the internal buffer.
  constexpr const char* CStr() const noexcept { return buffer_; }

  /// @brief Returns the length of the string.
  /// @return Length of the string.
  constexpr usize Length() const noexcept { return length_; }

  /// @brief Checks if the string is empty.
  /// @return True if the string is empty, false otherwise.
  constexpr bool Empty() const noexcept { return length_ == 0; }

  /// @brief Appends a C-style string to the internal string.
  /// @param str The C-style string to append.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& Append(const char* str) noexcept {
    return AppendBytes(str, Strlen(str));
  }

  /// @brief Appends an integer to the internal string.
  /// @param value The integer value to append.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& Append(int value) noexcept {
    // Temporary buffer to hold the string representation of the integer
    char temp[12];  // NOLINT(modernize-avoid-c-arrays)
    usize index = 0;

    // Handle negative values and convert to unsigned for processing
    unsigned int magnitude = 0;
    if (value < 0) {
      temp[index++] = '-';
      magnitude = static_cast<unsigned int>(-(value + 1)) + 1U;
    } else {
      magnitude = static_cast<unsigned int>(value);
    }

    if (magnitude == 0) {
      temp[index++] = '0';
      return AppendBytes(temp, index);
    }

    // Convert the magnitude to string in reverse order
    usize start_index = index;
    while (magnitude > 0) {
      temp[index++] = static_cast<char>('0' + (magnitude % 10));
      magnitude /= 10;
    }

    // Reverse the digits to get the correct order
    for (usize i = start_index, j = index - 1; i < j; ++i, --j) {
      char tmp = temp[i];
      temp[i] = temp[j];
      temp[j] = tmp;
    }

    return AppendBytes(temp, index);
  }

  /// @brief Appends an ID to the internal string, or "?" if the ID is unknown (-1).
  /// @param id The ID to append.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& AppendId(int id) noexcept {
    if (id == -1) {
      return Append("?");
    }
    return Append(id);
  }

  /// @brief Appends a character to the internal string.
  /// @param a The character to append.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& Append(char a) noexcept { return AppendBytes(&a, 1); }

  /// @brief Appends another InternalStringImpl to the current string.
  /// @param other The other InternalStringImpl to append.
  /// @return Reference to the current InternalStringImpl object.
  template <usize OtherCapacity>
  constexpr InternalStringImpl& Append(const InternalStringImpl<OtherCapacity>& other) noexcept {
    return AppendBytes(other.CStr(), other.Length());
  }

  /// @brief Variadic template function to append multiple arguments to the internal string.
  /// @note The valid types for the arguments are: const char*, int, char, and InternalStringImpl.
  /// But we don't check it at compile time, so be careful.
  /// @tparam Args Variadic template parameter pack.
  /// @param args The arguments to append.
  /// @return Reference to the current InternalStringImpl object.
  template <typename... Args>
    requires(sizeof...(Args) >= 2)  // Ensure at least two arguments are provided
  constexpr InternalStringImpl& Append(Args... args) noexcept {
    (Append(args), ...);
    return *this;
  }

  /// @brief Removes leading and trailing whitespace characters in-place.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& Trim() noexcept {
    if (length_ == 0) {
      buffer_[0] = '\0';
      return *this;
    }

    usize start = 0;
    while (start < length_ && IsWhitespace(buffer_[start])) {
      ++start;
    }

    usize end = length_;
    while (end > start && IsWhitespace(buffer_[end - 1])) {
      --end;
    }

    const usize new_length = end - start;
    if (start > 0 && new_length > 0) {
      for (usize i = 0; i < new_length; ++i) {
        buffer_[i] = buffer_[start + i];
      }
    }

    length_ = new_length;
    buffer_[length_] = '\0';
    return *this;
  }

  /// @brief Clears the internal string.
  /// @return Reference to the current InternalStringImpl object.
  constexpr InternalStringImpl& Clear() noexcept {
    length_ = 0;
    buffer_[0] = '\0';
    return *this;
  }

  /// @brief Equality operator to compare two InternalStringImpl objects.
  /// @param other The other InternalStringImpl object to compare with.
  /// @return True if both strings are equal, false otherwise.
  constexpr bool operator==(const InternalStringImpl& other) const noexcept {
    if (length_ != other.length_) {
      return false;
    }
    return Strcmp(buffer_, other.buffer_);
  }

  /// @brief Inequality operator to compare two InternalStringImpl objects.
  /// @param other The other InternalStringImpl object to compare with.
  /// @return True if both strings are not equal, false otherwise.
  constexpr bool operator!=(const InternalStringImpl& other) const noexcept {
    return !(*this == other);
  }
};

/// @brief Internal string representation with a capacity of 32 characters.
export using InternalString32 = InternalStringImpl<32>;
/// @brief Internal string representation with a capacity of 64 characters.
export using InternalString64 = InternalStringImpl<64>;
/// @brief Internal string representation with a capacity of 128 characters.
export using InternalString128 = InternalStringImpl<128>;
/// @brief Internal string representation with a capacity of 256 characters.
export using InternalString256 = InternalStringImpl<256>;
/// @brief Internal string representation with a capacity of 512 characters.
export using InternalString512 = InternalStringImpl<512>;

// ------------------------------------------------------------------------------------------------
//  Sort
// ------------------------------------------------------------------------------------------------

/// @brief Default comparison functor for sorting.
struct DefaultLess {
  template <typename T>
  constexpr bool operator()(const T& a, const T& b) const noexcept {
    return a < b;
  }
};

/// @brief Stable insertion sort, meant for small ranges of cheaply copyable elements.
///
/// HAL module doesn't require a full-featured sort algorithm, so we implement a simple insertion
/// sort here.
export template <typename It, typename Compare>
constexpr void Sort(It begin, It end, Compare compare) noexcept {
  if (begin == end) {
    return;
  }
  for (It i = begin + 1; i != end; ++i) {
    auto key = *i;
    It j = i;
    while (j != begin && compare(key, *(j - 1))) {
      *j = *(j - 1);
      --j;
    }
    *j = key;
  }
}

/// @brief Overload for Sort with DefaultLess.
export template <typename It>
constexpr void Sort(It begin, It end) noexcept {
  Sort(begin, end, DefaultLess{});
}

}  // namespace mystic::hal::detail
