# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

The version in [`VERSION`](VERSION) is the single source of truth. Every release
gets a dated section below, matching that version exactly.

## [0.2.1] - 2026-12-22

### Fixed

- Build with `-march=x86-64-v2` so the binary runs on older CPUs (Intel Sandy Bridge / x86-64-v2 and later) instead of requiring `x86-64-v3` (AVX2/FMA). Fixes "CPU ISA level is lower than required" on prebuilt release binaries.


## [0.2.0] - 2026-12-22

### Added

- Toggle CPU-driven flame height with `H` (samples system CPU load and scales flame height to the window).
- Cycle manual flame intensity in standard mode with `V` (20/40/60/80/100%).

## [0.1.1] - 2026-12-18

### Fixed

- Restore the original terminal mode reliably and report terminal or signal-handler cleanup failures.

### Added

- GitHub Actions CI: Debug and Release builds on Ubuntu and macOS.
- Tag-triggered release workflow: builds Release binaries for Linux and
  macOS, attaches `.sha256` checksum sidecars, `LICENSE`, and `README.md`.
- Release assets: platform-specific binaries with checksum files.


## [0.1.0] - 2026-12-18

### Added

- Initial CMake 3.20 / C++20 project scaffold for Linux and macOS.
- POSIX terminal backend with saved and restored terminal state.
- Procedural heat field and fire engine (flame, embers, sparks).
- Colorized ASCII renderer and basic command-line options (`--style`, `--fps`,
  `--speed`, `--no-sparks`, `--help`).
- `VERSION` file, this changelog, and the contribution / agent rules.
