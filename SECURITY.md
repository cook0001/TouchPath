# Security Policy

## Supported Versions

| Version | Supported | Notes |
| :--- | :--- | :--- |
| 0.1.x | Yes | Active Windows 11 x64 release line |

## Reporting a Vulnerability

If you find an input-handling flaw, focus-trapping vulnerability, privilege-escalation bug, or other security issue in TouchPath, report it privately rather than opening a public issue.

1. Open the Security tab of `cook0001/TouchPath` on GitHub and click **Report a vulnerability** to start a private security advisory.
2. Include your Windows 11 build, TouchPath version, tablet/digitizer model, and minimal reproduction steps.

Target response times are 48 hours for initial acknowledgment and 5 business days for triage.

## Security & Input Architecture

- External process only: TouchPath never injects DLLs, hooks target process memory, or modifies RuneLite or Old School RuneScape files.
- Human-driven relative input: Pointer movement emits relative `SendInput` deltas (`MOUSEEVENTF_MOVE | MOUSEEVENTF_MOVE_NOCOALESCE`) directly from human touch contact deltas. TouchPath does not automate actions, fabricate synthetic cursor trajectories, or emit macro sequences.
- Stuck-input protection: `InputDispatcher` and `ButtonStateManager` track every held virtual key and mouse button and call `ReleaseAll()` on foreground change, window minimize/close, pointer capture loss, mode switch, rail collapse, and shutdown.
- Offline operation: TouchPath makes zero network connections and collects no telemetry or crash reports.
- Standalone runtime: Release builds statically link the MSVC runtime (`/MT`) and load only standard Windows 11 system libraries.
