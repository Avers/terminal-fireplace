# Agent Rules for Terminal Fireplace

## Primary rule

**No agent may commit, push, merge, or tag without explicit developer approval.**
Wait for a clear "yes", "approved", or "proceed". This applies to every change,
including documentation and small fixes.

## Before any change

- Read `README.md`, `CONTRIBUTING.md`, `CMakeLists.txt`,
  `Terminal_Fireplace_Codex_Handoff.md`, and the relevant source files.
- Explain the proposed change and its impact before making non-trivial edits.
- Keep the approved product decisions from the handoff document: one executable,
  no mandatory third-party runtime dependencies, native terminal grid, custom
  ANSI menu, MIT license, C++20, CMake, Linux and macOS.
- If a decision is not defined, state the assumption explicitly. Ask only when
  the choice materially affects the implementation.

## Branch workflow

- Never push directly to `main`.
- Work on `ai/<feature>` or `ai/<fix>` branches cut from `main`.
- One branch, one purpose. If a branch mixes unrelated work, cut a clean branch
  from `main` and cherry-pick only the relevant commits.
- Keep the diff reviewable: review `git log --oneline main..HEAD` and
  `git diff --stat main...HEAD` before proposing a PR.

## Build and test gate

Run the full battery in Debug and verify the release build. Do not declare a
change done on a subset, and re-run it after every fix.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./build/fireplace --help
./build/fireplace --version

cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release --parallel
```

When tests are added, build with `-DFIREPLACE_BUILD_TESTS=ON` and run
`ctest --test-dir <build-dir> --output-on-failure`. Check the CLI exit codes
(`0` success, `1` runtime/terminal error, `2` usage error) and the terminal
recovery paths (Q, Esc, Ctrl+C, resize, non-TTY input/output).

Report the exact commands and results. Never claim a test or build passed
unless it was actually run.

## Files needing separate approval

Changes to these files need their own explicit OK, even when the rest of the
task was approved:

- `VERSION`, `CHANGELOG.md`, `CMakeLists.txt`, and CI/release workflow files.
- `src/terminal/PosixTerminalBackend.cpp` and any terminal state restoration or
  signal-handling code.
- CLI argument validation in `src/app/Application.cpp`.
- Anything that adds an external dependency, changes the build system, or
  changes the single-binary / no-runtime-dependency decisions.

## What you cannot do without approval

- Commit, push, merge, create/delete branches, create tags, or open PRs.
- Force-push or amend commits.
- Modify version manifests, the changelog, or the build system.
- Install to the system (`cmake --install`) or write outside the project tree.
- Add external runtime dependencies.

## What you can do without approval

- Read files and analyze the code and architecture.
- Configure and build in a local `build/` directory, and run `--help` and
  `--version`.
- Edit files as part of an explicitly approved task, as long as nothing is
  committed or pushed.
- Report results and suggest changes.

## Communication protocol

1. Before an action, explain what is about to happen.
2. Before a commit, show the diff and wait for approval.
3. Before a push, confirm the branch and target.
4. Always report build status, test results, and any errors.
5. Write code comments in English; keep explanations clear and factual.

## Summary

> No commit, no push, no merge, no tag without developer approval.
> When in doubt, ask.
