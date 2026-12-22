# Terminal Fireplace

A procedural terminal fireplace for Linux and macOS.

## Demo

![Animated preview of Terminal Fireplace in Realistic ASCII, Pixel Art, and Unicode Fire](assets/terminal-fireplace-demo.gif)

Press **S** to cycle styles, **H** to toggle CPU-driven flame height, **V** to cycle flame intensity in standard mode, and **Q** to quit.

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
./build/fireplace --version
./build/fireplace --style realistic
```

## Contributing and versions

Contributions and agent changes follow [`CONTRIBUTING.md`](CONTRIBUTING.md) and
[`AGENTS.md`](AGENTS.md): all changes require developer approval, work happens
on feature branches, and the build plus CLI checks must pass before a change is
considered done.

[`VERSION`](VERSION) is the single source of truth. CMake compiles it into the
binary, so `fireplace --version` always reports the same value as the file and
the matching section in [`CHANGELOG.md`](CHANGELOG.md). Releases use semantic
versioning (`X.Y.Z`) with annotated `vX.Y.Z` tags.

## Current status

The project includes a POSIX terminal backend, a procedural heat and flame simulation,
independent ember and spark systems, a diffing frame buffer, and three renderers: colorized
ASCII, Pixel Art, and Unicode Fire. Scene composition, TOML configuration, and the interactive
settings menu remain planned work.

## License

MIT. See [LICENSE](LICENSE).
