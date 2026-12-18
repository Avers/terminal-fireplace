# Contributing to Terminal Fireplace

All changes to this repository require approval from the project developer
before they are merged. The developer has the final say on every change.

## Development rules

### 1. All changes require developer agreement

- No change is merged without explicit approval.
- Every commit, PR, and modification is reviewed.
- Discuss planned changes before writing code when the change is non-trivial.

### 2. Workflow

1. Create a branch from `main`: `feature/<name>` or `fix/<description>`
   (agents use `ai/<name>`; see `AGENTS.md`).
2. Make the change following the existing code style.
3. Run the build and test battery below.
4. Commit with a clear message describing the change.
5. Open a PR — do not push directly to `main`.
6. Wait for developer approval before merging.

Do not ship a branch that mixes unrelated work as a single PR. Cut a clean
branch from `main` and cherry-pick only the commits that belong to the PR.

### 3. Code style

- C++20, CMake 3.20+, Clang or GCC.
- Warning-clean: `-Wall -Wextra -Wpedantic` (MSVC: `/W4 /permissive-`).
- No mandatory third-party runtime dependencies. GoogleTest is allowed for
  development/testing only.
- Keep the subsystem boundaries from `Terminal_Fireplace_Codex_Handoff.md`:
  Fire Engine must not know about renderers, renderers must not simulate fire,
  and Scene Manager must not do terminal I/O.
- Write code comments in English.

### 4. Testing

Before submitting changes:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./build/fireplace --help
./build/fireplace --version

cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release --parallel
```

If tests exist, enable and run them:

```sh
cmake -S . -B cmake-build-tests -DFIREPLACE_BUILD_TESTS=ON
ctest --test-dir cmake-build-tests --output-on-failure
```

Also check CLI exit codes (`0` success, `1` runtime/terminal error, `2` usage
error) and, for terminal changes, Q/Esc, Ctrl+C, resize, and non-TTY behavior.
All checks must pass before a change is considered ready. Re-run the battery
after every fix, however small.

### 5. Version changes

- `VERSION` is the single source of truth (`0.1.0` format). CMake reads it and
  compiles it into the binary; `--version` prints that value.
- Never hardcode a version in a header or in `--help` text.
- Semantic versioning: PATCH for fixes, MINOR for backwards-compatible
  features, MAJOR for breaking changes.
- `CHANGELOG.md` (Keep a Changelog) gets an entry with every change, dated and
  matching the released version, with `Added` / `Changed` / `Fixed` sections.
- Before release, verify the version triple: `cat VERSION`, the matching
  `CHANGELOG.md` section, and `./build/fireplace --version` (plus `--help`).

### 6. Commit and PR rules

- Write clear, descriptive commit messages; each commit is one logical change.
- Never push to `main`. Force-push only with developer approval.
- Before creating a PR, review `git log main..HEAD` and the full diff.
- Put a verification section in the PR body: exact commands run and their
  results (build, CLI smoke, tests).
- After approval and merge, update `main`, clean up the branch locally and
  remotely, and confirm the PR state with `gh pr view <n>`.

### 7. Releases

- Tag only with developer approval:
  `git tag -a "vX.Y.Z" -m "Release vX.Y.Z" && git push origin vX.Y.Z`.
- Wire releases to annotated tags (`v*`): build and test on each supported
  platform (Linux and macOS), then package the binary with `LICENSE`,
  `README.md`, and `.sha256` sidecars.
- Generate release notes from the matching `CHANGELOG.md` section so notes
  cannot drift from the changelog.
- Watch tag-triggered CI for duplicate runs and cancel the spare. Confirm with
  `gh release view vX.Y.Z`: published, not draft, with all assets present.

### 8. What not to do

- Do not push to `main` directly or merge without approval.
- Do not skip tests or ignore a failure.
- Do not add external runtime dependencies or change the build system without
  approval.
- Do not modify terminal state restoration, signal handling, or CLI validation
  without explicit agreement.
- Do not create or push tags without approval.

## Summary

> All changes require developer agreement. No exceptions.
