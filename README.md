# Terminal Fireplace

A procedural terminal fireplace for Linux and macOS.

## Requirements

- CMake 3.20+
- C++20 compiler (Clang or GCC)
- POSIX-compatible terminal for interactive mode

The application has no mandatory third-party runtime dependencies.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The executable is created at `build/fireplace`.

## Run

```sh
./build/fireplace
./build/fireplace --help
./build/fireplace --style realistic
```

## Current status

This is the initial project foundation. The first implementation milestone establishes
the application structure, terminal lifecycle, basic procedural fire simulation,
and ASCII rendering. Additional renderers, TOML configuration, scene composition,
and the interactive settings menu will be added in subsequent milestones.

## License

MIT. See [LICENSE](LICENSE).
