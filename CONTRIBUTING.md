# Contributing to TouchPath

Contributions are welcome under the [CPAL-1.0 License](LICENSE) (with commercial dual-licensing in [COMMERCIAL-LICENSE.md](COMMERCIAL-LICENSE.md)).

## Guidelines

- Keep TouchPath external to RuneLite and Old School RuneScape. Never add client injection, memory reads/writes, automated gameplay macros, or synthetic cursor-path interpolation.
- Fix bugs at the root cause rather than layering silent fallbacks or timing workarounds.
- Keep `src/core/` platform-independent standard C++20 so the gesture engine, button state machine, config parser, and DIP layout engine stay unit-testable on macOS, Linux, and Windows.
- Keep pull requests focused and include unit tests in `tests/test_core.cpp` for any core behavioral change.

## Development Setup

### Windows 11 (full app + unit tests)

```powershell
git clone https://github.com/cook0001/TouchPath.git
cd TouchPath
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### macOS / Linux (core library + unit tests)

```bash
git clone https://github.com/cook0001/TouchPath.git
cd TouchPath
cmake -S . -B build -DCMAKE_CXX_FLAGS="-Werror"
cmake --build build
ctest --test-dir build --output-on-failure
```

## Verification Before Opening a PR

Run all applicable checks locally:

```bash
cmake --build build
ctest --test-dir build --output-on-failure
python3 .github/scripts/check_agent_policy.py --root .
python3 -I -W error .github/scripts/test_check_agent_policy.py -v
```

## Submitting Changes

1. Branch from `main`: `git checkout -b fix/short-description` or `feat/short-description`.
2. Add a concise entry under `## [Unreleased]` in `CHANGELOG.md`.
3. Open a pull request against `main` describing the root cause, input/focus safety impact, and the checks you ran.

## Licensing & Developer Certificate of Origin (DCO)

By submitting a pull request or contribution to this repository, you certify that your submission complies with the [Developer Certificate of Origin (DCO 1.1)](https://developercertificate.org/) (please include a `Signed-off-by: Your Name <email>` trailer on commits), and you agree that your contribution is licensed to Daniel Cook (d/b/a PatchCraft) and all recipients under the repository's [CPAL-1.0 License](LICENSE) and may also be included in commercial dual-licensed distributions offered under [COMMERCIAL-LICENSE.md](COMMERCIAL-LICENSE.md).
