## Summary & Root Cause

Describe the problem being solved, the underlying root cause, and what this PR changes.

## Type of Change

- [ ] Bug fix
- [ ] New feature
- [ ] Input / gesture engine improvement
- [ ] Win32 / Direct2D overlay or DPI fix
- [ ] Build, CI, or dependencies

## Input, Focus & Anti-Cheat Safety Impact

List which invariants this change touches (for example: human-driven relative `MOUSEEVENTF_MOVE` deltas, `WS_EX_NOACTIVATE`/`MA_NOACTIVATE`/`PA_NOACTIVATE` focus preservation, `ReleaseAll()` stuck-key prevention, `TrackpadWindow` 5x5 cursor cutout & stylus/mouse auto-yield, `PerMonitorV2` DPI scaling, static `/MT` runtime, or zero-telemetry offline policy) and explain how those invariants remain intact.

## Verification Checklist

- [ ] `cmake -S . -B build -DCMAKE_CXX_FLAGS="-Werror" && cmake --build build` passes with zero warnings.
- [ ] `ctest --test-dir build --output-on-failure` passes.
- [ ] `python3 .github/scripts/check_agent_policy.py --root .` passes.
- [ ] `python3 -I -W error .github/scripts/test_check_agent_policy.py -v` passes.
- [ ] Confirmed no client injection, synthetic cursor-path interpolation, or unrequested network calls were introduced.
- [ ] Documented notable changes in `CHANGELOG.md` under `## [Unreleased]`.

**Not verified locally:** (Explicitly state what could not be verified, such as live Windows 11 touch digitizer hardware or stylus tests.)

## AI Assistance Disclosure

State honestly whether an AI coding agent was used to draft, analyze, or modify any part of this PR. If yes, note which parts it assisted with and confirm that you reviewed and understand every changed line.

## Pre-Merge Checklist

- [ ] Relative-only pointer motion, `WS_EX_NOACTIVATE`, and `ReleaseAll()` safety invariants remain intact.
- [ ] `AGENTS.md`, `CLAUDE.md`, `.github/copilot-instructions.md`, and `.github/CODEOWNERS` are intact.
- [ ] Unit tests in `tests/test_core.cpp` were added or updated for core behavioral changes.
