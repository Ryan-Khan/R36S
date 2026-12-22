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
