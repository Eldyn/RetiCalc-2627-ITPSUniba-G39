# RetiCalc

ITPS course project (group G39), written in C17 and built with CMake.

## Layout

```
.
├── CMakeLists.txt
├── CMakePresets.json
├── src/
│   ├── TCP/
│   │   └── main.c
│   └── UDP/
│       └── main.c
└── .github/workflows/build.yml
```

Two independent exam programs are built from the same tree:

| Executable     | Source           |
| -------------- | ---------------- |
| `reticalc-tcp` | `src/TCP/main.c` |
| `reticalc-udp` | `src/UDP/main.c` |

## Requirements

- CMake 3.20 or newer
- A C17 compiler:
  - **Windows:** Visual Studio 2022 (MSVC) or MSYS2 MinGW-w64
  - **Linux:** GCC or Clang
  - **macOS:** Xcode Command Line Tools (Apple Clang)
  - **BSD:** the base Clang (FreeBSD, OpenBSD, NetBSD) or GCC
- Ninja (optional, used by the default presets; `make` works too)

## Build

### Presets

```sh
cmake --preset debug
cmake --build --preset debug
```

Use `release` instead of `debug` for an optimised build. Binaries land in
`build/debug/reticalc-tcp`, `build/debug/reticalc-udp`, and the same under
`build/release`.

On Windows with Visual Studio:

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc
```

With MinGW-w64 (run from an MSYS2 MinGW shell):

```sh
cmake --preset windows-mingw
cmake --build --preset windows-mingw
```

The MSVC build writes `build\msvc\Release\reticalc-tcp.exe` and
`build\msvc\Release\reticalc-udp.exe`.

### Manual configuration

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

On Windows, omit `-DCMAKE_BUILD_TYPE` for the Visual Studio generator and pass
`--config Release` to the build instead.

Add `-DRETICALC_WERROR=ON` to treat compiler warnings as errors.

## Install

```sh
cmake --install build/release --prefix "$HOME/.local"
```

## CI

`.github/workflows/build.yml` builds on every push and pull request:

| Job            | Compiler                     |
| -------------- | ---------------------------- |
| `linux-gcc`    | GCC on Ubuntu                |
| `linux-clang`  | Clang on Ubuntu              |
| `macos-clang`  | Apple Clang on macOS         |
| `windows-msvc` | MSVC on Windows              |
| `windows-mingw`| MinGW-w64 on Windows (MSYS2) |
| `freebsd-clang`| Clang on FreeBSD             |
