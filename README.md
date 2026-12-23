<div align="center">
  <table>
    <tr>
      <td valign="middle">
        <img
          src="https://res.cloudinary.com/dqpszz96x/image/upload/v1788529194/favicon_ry6wga.svg"
          width="100px"
          alt="Mystic Framework Logo"
        />
      </td>
      <td valign="middle">
        <h1>mystic framework</h1>
      </td>
    </tr>
  </table>
  <div>
    <h1>HAL</h1>
    <p>Hardware Abstraction Layer for platform detection and system information.</p>
  </div>
</div>

<p align="center">
  <img
    src="https://img.shields.io/badge/C%2B%2B-444444?style=flat&logo=cplusplus&logoColor=white"
    alt="C++"
  />
  <img
    src="https://img.shields.io/badge/Apache%202.0-444444?style=flat&logo=apache&logoColor=white"
    alt="License: Apache 2.0"
  />
  <img
    src="https://img.shields.io/badge/Ver_1.0.0_(unreleased)-007acc?style=flat"
    alt="Version: 1.0.0 (unreleased)"
  />
</p>

<details>
<summary>Table of Contents (click to show)</summary>

- [About the Project](#about-the-project)
- [Features](#features)
- [How to Use](#how-to-use)
- [Documentation](#documentation)
- [Contributing](#contributing)
- [License](#license)

</details>

# About the Project

`mystic-framework/hal` is the Hardware Abstraction Layer of Mystic Framework. It identifies the platform your code is built for and runs on, so that the rest of your project doesn't have to deal with platform-specific details directly.

# Features

- **Operating System Detection.**
- **Compiler Detection.**
- **Architecture Detection.**
- **SIMD Detection.**
- **C++ Standard Detection.**
- **Fixed-width Types:** platform-specific integer types.

# How to Use

## Via FetchContent

Add this to your root `CMakeLists.txt`:

```cmake
include(FetchContent)

FetchContent_Declare(
    mystic_hal
    GIT_REPOSITORY https://github.com/mystic-framework/hal.git
    GIT_TAG        main # or other tags
)
FetchContent_MakeAvailable(mystic_hal)

target_link_libraries(app PRIVATE Mystic::Hal)
```

## Via Git Submodules

Add HAL module as a submodule inside your project:

```bash
git submodule add https://github.com/mystic-framework/hal.git third_party/mystic-hal
```

## Via MFW CMake Module

View documentation on [MFW's CMake module](https://mystic-framework.github.io/docs/modules/cmake) for steps on how to integrate a module into your project.

# Documentation

To view documentation, visit: [MFW's HAL module documentation](https://mystic-framework.github.io/docs/modules/hal).

# Contributing

Thank you for your interest in contributing to this project! To streamline the review process and maintain a healthy community, please follow:

- [Community Guidelines](https://mystic-framework.github.io/docs/contributing)
- [Code of Conduct](https://mystic-framework.github.io/docs/code-of-conduct)

# License

The project is licensed under the Apache 2.0 License. For more information regarding the licensing, visit: [License](./LICENSE) or
[Framework License](https://mystic-framework.github.io/docs/license).
