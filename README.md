<!-- rk-archival-hero -->
<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/readme/banner-dark.png" />
    <source media="(prefers-color-scheme: light)" srcset="assets/readme/banner-light.png" />
    <img alt="ry@nOS 4.1 for R36S — C++17 & SDL3 Handheld Launcher" src="assets/readme/banner-light.png" width="100%" />
  </picture>
</p>
<p align="center">
  <img src="https://img.shields.io/badge/Version-ry%40nOS%204.1-9b4b22.svg?style=flat-square" alt="ry@nOS 4.1" /> <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20SDL3-254032.svg?style=flat-square" alt="C++17 + SDL3" /> <img src="https://img.shields.io/badge/Host%20Checks-45%2F45%20Passing-4d7c0f.svg?style=flat-square" alt="45/45 Checks" />
</p>
<p align="center">
  <a href="https://ryan-khan.github.io/"><strong>Portfolio &amp; Live Trials</strong></a> &middot; <a href="https://github.com/Ryan-Khan"><strong>@Ryan-Khan</strong></a>
</p>
<p align="center">
  <img src="assets/readme/preview.webp" alt="R36S ry@nOS 4.1 PixelPop Home and Favorites UI" width="92%" style="border-radius:10px;" />
</p>

---

# ry@nOS 4.1 for R36S

A handheld game launcher built in C++17 with SDL3. This update brings the theme collection, game library and control center together on the R36S's 640 × 480 display.

![Tigger theme preview](images/ryanos_v4_tigger.png)

## Themes and controls

![Theme collection](images/ryanos_v4_themes_sheet.png)

| Midnight | Control center | Library selection |
|---|---|---|
| ![Midnight](images/ryanos_v4_midnight.png) | ![Control center](images/ryanos_v4_cc.png) | ![Cursor](images/ryanos_v4_pokemon_cursor.png) |

These are desktop renders of the interface. This repository contains launcher source and assets. Supply your own games and operating system.

## Build

Install CMake 3.20 or newer, a C++17 compiler, SDL3, SDL3_ttf and zlib development files.

```sh
cmake -S . -B build
cmake --build build
cp -R assets build/
```

For the ARM hard-float build, install Clang and LLD, and configure a fresh build directory with the target libraries and headers in your sysroot.

```sh
export RYANOS_SYSROOT=/path/to/armhf/sysroot
cmake -S . -B build-arm -DCMAKE_TOOLCHAIN_FILE=cmake/armhf-linux.cmake
cmake --build build-arm
cp -R assets build-arm/
```

## Run the catalog and geometry checks

```sh
g++ -std=c++17 -Isrc tests/test_ryanos.cpp src/catalog.cpp src/geom.cpp -lz -o test_ryanos
./test_ryanos
```

The ARM build and all 45 host checks passed. Hardware testing is still pending.
