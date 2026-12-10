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
/// @file detail.test.cpp
/// @brief This file contains unit tests for the HAL detail module (string helpers and
///        InternalString32).
///
/// @note Tests for integer types are in `test/platform_ints.test.cpp` and not here.
///
/// @author thedevmystic (Surya) <thedevmystic@gmail.com>
/// @license Apache-2.0
/// ------------------------------------------------------------------------------------------------

import mystic.hal.detail;

#include <cstddef>
#include <limits>
#include <string>

#include <catch2/catch_test_macros.hpp>

namespace {

using mystic::hal::detail::InternalString32;

// InternalString32 has no operator<<, so convert to std::string for readable Catch2 output.
std::string Str(const InternalString32& str) {
  return {str.CStr()};
}

}  // namespace

TEST_CASE("Strlen() computes string length.", "[mystic][hal][detail][strlen]") {
  using mystic::hal::detail::Strlen;

  REQUIRE(Strlen("") == 0);
  REQUIRE(Strlen("a") == 1);
  REQUIRE(Strlen("hello") == 5);
  REQUIRE(Strlen(nullptr) == 0);

  static_assert(Strlen("mystic") == 6);
  static_assert(Strlen(nullptr) == 0);
}

TEST_CASE("Strcmp() reports equality.", "[mystic][hal][detail][strcmp]") {
  using mystic::hal::detail::Strcmp;

  // Strcmp() returns true when the strings are EQUAL (unlike std::strcmp).
  REQUIRE(Strcmp("", ""));
  REQUIRE(Strcmp("abc", "abc"));
  REQUIRE_FALSE(Strcmp("foo", "bar"));
  REQUIRE_FALSE(Strcmp("foo", "fooo"));
  REQUIRE_FALSE(Strcmp("abc", ""));

  // Null pointers are never considered equal, even to each other.
  REQUIRE_FALSE(Strcmp(nullptr, "abc"));
  REQUIRE_FALSE(Strcmp("abc", nullptr));
  REQUIRE_FALSE(Strcmp(nullptr, nullptr));

  static_assert(Strcmp("abc", "abc"));
  static_assert(!Strcmp("abc", "abcd"));
}

TEST_CASE("StartsWith() checks prefixes.", "[mystic][hal][detail][starts_with]") {
  using mystic::hal::detail::StartsWith;

  REQUIRE(StartsWith("hello world", "hello"));
  REQUIRE(StartsWith("hello", "hello"));
  REQUIRE(StartsWith("hello", ""));
  REQUIRE(StartsWith("", ""));

  REQUIRE_FALSE(StartsWith("hello", "world"));
  REQUIRE_FALSE(StartsWith("hell", "hello"));  // Prefix longer than the string.
  REQUIRE_FALSE(StartsWith("", "a"));
  REQUIRE_FALSE(StartsWith("Hello", "hello"));  // Case-sensitive.

  REQUIRE_FALSE(StartsWith(nullptr, "a"));
  REQUIRE_FALSE(StartsWith("a", nullptr));
  REQUIRE_FALSE(StartsWith(nullptr, nullptr));

  static_assert(StartsWith("mystic", "my"));
  static_assert(!StartsWith("mystic", "hal"));
}

TEST_CASE("InternalString32 constructors.", "[mystic][hal][detail][internal_string][ctor]") {
  SECTION("Default constructor creates an empty string") {
    InternalString32 str;
    REQUIRE(str.Empty());
    REQUIRE(str.Length() == 0);
    REQUIRE(Str(str).empty());
  }

  SECTION("From C-style string") {
    InternalString32 str("hello");
    REQUIRE_FALSE(str.Empty());
    REQUIRE(str.Length() == 5);
    REQUIRE(Str(str) == "hello");
  }

  SECTION("From nullptr C-style string") {
    InternalString32 str(static_cast<const char*>(nullptr));
    REQUIRE(str.Empty());
    REQUIRE(str.Length() == 0);
  }

  SECTION("From empty C-style string") {
    InternalString32 str("");
    REQUIRE(str.Empty());
    REQUIRE(str.Length() == 0);
  }

  SECTION("From integer") {
    REQUIRE(Str(InternalString32(42)) == "42");
    REQUIRE(Str(InternalString32(0)) == "0");
    REQUIRE(Str(InternalString32(-7)) == "-7");
  }

  SECTION("Implicit conversion from C-style string") {
    InternalString32 str = "implicit";
    REQUIRE(Str(str) == "implicit");
  }

  SECTION("Usable in constant expressions") {
    constexpr InternalString32 kStr("constexpr");
    static_assert(kStr.Length() == 9);
    static_assert(!kStr.Empty());
    static_assert(kStr == InternalString32("constexpr"));
    SUCCEED("Compile-time checks passed.");
  }
}

TEST_CASE("InternalString32::Append() with strings and characters.",
          "[mystic][hal][detail][internal_string][append_str]") {
  InternalString32 str;

  str.Append("foo");
  REQUIRE(Str(str) == "foo");
  REQUIRE(str.Length() == 3);

  str.Append('-');
  REQUIRE(Str(str) == "foo-");

  str.Append("bar");
  REQUIRE(Str(str) == "foo-bar");
  REQUIRE(str.Length() == 7);

  // Appending nullptr / empty string is a no-op.
  str.Append(static_cast<const char*>(nullptr));
  str.Append("");
  REQUIRE(Str(str) == "foo-bar");
  REQUIRE(str.Length() == 7);

  // Appending another InternalString32.
  InternalString32 other("!!");
  str.Append(other);
  REQUIRE(Str(str) == "foo-bar!!");
}

TEST_CASE("InternalString32::Append() chaining returns the same object.",
          "[mystic][hal][detail][internal_string][append_chain]") {
  InternalString32 str;
  InternalString32& ref = str.Append("a").Append('b').Append(1).Append(InternalString32("c"));

  REQUIRE(&ref == &str);
  REQUIRE(Str(str) == "ab1c");
}

TEST_CASE("InternalString32::Append() with integers.",
          "[mystic][hal][detail][internal_string][append_int]") {
  using Limits = std::numeric_limits<int>;

  SECTION("Zero") {
    InternalString32 str;
    str.Append(0);
    REQUIRE(Str(str) == "0");
  }

  SECTION("Single and multiple digits") {
    REQUIRE(Str(InternalString32().Append(7)) == "7");
    REQUIRE(Str(InternalString32().Append(10)) == "10");
    REQUIRE(Str(InternalString32().Append(12345)) == "12345");
  }

  SECTION("Negative values") {
    REQUIRE(Str(InternalString32().Append(-1)) == "-1");
    REQUIRE(Str(InternalString32().Append(-10)) == "-10");
    REQUIRE(Str(InternalString32().Append(-12345)) == "-12345");
  }

  SECTION("INT_MAX") {
    REQUIRE(Str(InternalString32().Append(Limits::max())) == "2147483647");
  }

  SECTION("INT_MIN does not overflow") {
    // -INT_MIN is UB for plain negation; the implementation uses -(value + 1) + 1U instead.
    REQUIRE(Str(InternalString32().Append(Limits::min())) == "-2147483648");
  }

  SECTION("Appends after existing content") {
    InternalString32 str("v");
    str.Append(1).Append('.').Append(-2);
    REQUIRE(Str(str) == "v1.-2");
  }

  SECTION("Usable in constant expressions") {
    constexpr auto kMake = [] {
      InternalString32 str;
      str.Append(-123).Append('/').Append(0).Append('/').Append(2147483647);
      return str;
    };
    constexpr InternalString32 kResult = kMake();
    static_assert(kResult == InternalString32("-123/0/2147483647"));
    SUCCEED("Compile-time checks passed.");
  }
}

TEST_CASE("InternalString32 truncates safely when the buffer is full.",
          "[mystic][hal][detail][internal_string][truncation]") {
  // InternalString32: 31 usable characters + null terminator.
  constexpr std::size_t kMaxChars = 31;

  SECTION("Appending a long C-string truncates to capacity - 1") {
    const std::string long_str(100, 'x');
    InternalString32 str;
    str.Append(long_str.c_str());

    REQUIRE(str.Length() == kMaxChars);
    REQUIRE(Str(str) == std::string(kMaxChars, 'x'));
    REQUIRE(str.CStr()[kMaxChars] == '\0');
  }

  SECTION("Appending exactly to capacity fills the buffer") {
    const std::string exact(kMaxChars, 'y');
    InternalString32 str(exact.c_str());

    REQUIRE(str.Length() == kMaxChars);
    REQUIRE(Str(str) == exact);
    REQUIRE(str.CStr()[kMaxChars] == '\0');
  }

  SECTION("Appending to a full buffer is a no-op") {
    const std::string exact(kMaxChars, 'z');
    InternalString32 str(exact.c_str());

    str.Append('!');
    str.Append("more");
    str.Append(12345);
    str.Append(InternalString32("other"));

    REQUIRE(str.Length() == kMaxChars);
    REQUIRE(Str(str) == exact);
    REQUIRE(str.CStr()[kMaxChars] == '\0');
  }

  SECTION("Partial append fills the remaining space only") {
    const std::string almost(kMaxChars - 2, 'a');
    InternalString32 str(almost.c_str());

    str.Append("bcdef");

    REQUIRE(str.Length() == kMaxChars);
    REQUIRE(Str(str) == almost + "bc");
    REQUIRE(str.CStr()[kMaxChars] == '\0');
  }

  SECTION("A truncated integer append is cut off, not wrapped") {
    const std::string almost(kMaxChars - 3, 'n');
    InternalString32 str(almost.c_str());

    str.Append(123456);

    REQUIRE(str.Length() == kMaxChars);
    REQUIRE(Str(str) == almost + "123");
  }

  SECTION("Construction from a long C-string truncates") {
    const std::string long_str(200, 'q');
    InternalString32 str(long_str.c_str());

    REQUIRE(str.Length() == kMaxChars);
    REQUIRE(str.CStr()[kMaxChars] == '\0');
  }
}

TEST_CASE("InternalString32::Clear() resets the string.",
          "[mystic][hal][detail][internal_string][clear]") {
  InternalString32 str("some content");
  REQUIRE_FALSE(str.Empty());

  InternalString32& ref = str.Clear();
  REQUIRE(&ref == &str);
  REQUIRE(str.Empty());
  REQUIRE(str.Length() == 0);
  REQUIRE(std::string(str.CStr()).empty());

  // Reusable after clearing.
  str.Append("again");
  REQUIRE(Str(str) == "again");
  REQUIRE(str.Length() == 5);

  // Clearing a full buffer makes it appendable again.
  const std::string full(100, 'f');
  str.Clear().Append(full.c_str());
  REQUIRE(str.Length() == 31);
  str.Clear().Append("ok");
  REQUIRE(Str(str) == "ok");
}

TEST_CASE("InternalString32 equality operators.",
          "[mystic][hal][detail][internal_string][comparison]") {
  InternalString32 a("hello");
  InternalString32 b("hello");
  InternalString32 c("world");
  InternalString32 d("hell");
  InternalString32 empty_a;
  InternalString32 empty_b;

  REQUIRE(a == b);
  REQUIRE_FALSE(a != b);

  REQUIRE(a != c);
  REQUIRE_FALSE(a == c);

  // Different lengthstr.
  REQUIRE(a != d);
  REQUIRE_FALSE(a == d);

  REQUIRE(empty_a == empty_b);
  REQUIRE(a != empty_a);

  // Content built through different paths still compares equal.
  InternalString32 built;
  built.Append("hell").Append("o");
  REQUIRE(built == a);

  // Integer-constructed vs string-constructed.
  REQUIRE(InternalString32(123) == InternalString32("123"));

  // Clearing makes it equal to a default-constructed string.
  InternalString32 cleared("something");
  cleared.Clear();
  REQUIRE(cleared == empty_a);
}
