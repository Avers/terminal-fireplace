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

The project includes a POSIX terminal backend, a procedural heat and flame simulation,
independent ember and spark systems, and a colorized ASCII renderer. The current renderer
shows the heat field; displaying embers and sparks, adding Pixel Art and Unicode renderers,
scene composition, TOML configuration, and the interactive settings menu remain planned work.

## License

MIT. See [LICENSE](LICENSE).
