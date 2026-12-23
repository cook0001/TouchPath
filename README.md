# TouchPath

Windows 11 touch companion overlay for RuneLite. Provides a relative multi-touch trackpad and non-focus-stealing edge controls so you can play on a Windows tablet without attaching a physical keyboard or modifying RuneLite.

## Design goals

- **No client modification**: Runs as a standalone Win32 process and never injects into RuneLite or Old School RuneScape.
- **Relative pointer motion**: Sends human-driven relative `SendInput` deltas (`MOUSEEVENTF_MOVE | MOUSEEVENTF_MOVE_NOCOALESCE`) rather than teleporting absolute tap coordinates or synthesizing artificial cursor paths.
- **Non-focus-stealing HUD**: Uses `WS_EX_NOACTIVATE`, `MA_NOACTIVATE`, and `PA_NOACTIVATE` with Direct2D per-pixel alpha layered rendering so RuneLite keeps input focus at all times.
- **No stuck keys**: Tracks every held modifier and mouse button and releases all of them on focus loss, minimize, mode change, collapse, or exit.

## Gestures (Docked and Fullscreen Trackpad modes)

| Gesture | Action |
|---|---|
| 1-finger drag | Relative mouse move (hover tooltips work normally) |
| 1-finger tap | Left-click (or Right-click while `RMB` is held/latched) |
| 2-finger tap | Right-click |
| 2-finger drag | Middle-mouse hold + drag (3D camera rotation) |
| 2-finger pinch | Mouse wheel zoom |
| 3-finger vertical drag | Mouse wheel scroll (bank, chat, quest list) |
| `DRAG` + 1-finger drag | Left-mouse hold + drag (rearrange inventory/bank items without eating or equipping) |

## Edge rails

- **Modifier rail**: `SHFT`, `CTRL`, `RMB`, `CAM` (middle-mouse drag lock), `DRAG` (left-mouse drag lock), `ESC`, `SPC`, `1-5` (expandable quest/NPC dialogue strip), and `KB` (toggles the Windows 11 Touch Keyboard via `ITipInvocation` with `TabTip.exe` fallback).
  - Tap a modifier briefly (< 260 ms) to latch it on; tap again to release.
  - Hold a modifier with one thumb while tapping or dragging with the other to use it momentarily without latching.
- **Hotkey rail**: Trackpad mode cycle (`DOCK` -> `FULL` -> `OFF`), configurable F-key buttons (`INV`, `CMB`, `EQP`, `PRAY`, `MAG` by default), and a collapse handle (`>` / `<`).
- **Docked Trackpad (`DOCK`, default)**: Drag its `TRACKPAD` header bar to reposition it anywhere over RuneLite. Position is saved automatically to `config.ini`.
- **Fullscreen Trackpad (`FULL`)**: Covers the RuneLite viewport below its title bar (`fullscreen_top_inset_dip`) using a 5x5 cursor hotspot cutout so mouse hover, clicks, and camera drags pass directly to RuneLite. Automatically yields back to `DOCK` if you touch the screen with an active stylus (`PT_PEN`) or click with a physical mouse.
- **Rails Only (`OFF`)**: Hides trackpad surfaces and keeps only the edge controls (useful with a Surface Pen or other active stylus).

## Suggested RuneLite settings

- Enable **Stretched Mode** so inventory icons and menus scale cleanly on high-DPI tablet displays.
- Enable **Menu Entry Swapper** to minimize right-click menus during routine gameplay.
- In Windows Settings, consider disabling **Enhance pointer precision** under Mouse settings for consistent 1:1 relative trackpad sensitivity.

## Configuration

`config.ini` is created automatically on first launch next to `TouchPath.exe` (or in `%APPDATA%\TouchPath\config.ini` if the install folder is read-only). See [config.example.ini](config.example.ini) for all keys, or right-click the system tray icon to reload settings, switch modes, mirror the layout for left-handed use, or switch between `Auto (RuneLite)` and `Always Visible`.

## Building on Windows 11

Requires CMake 3.22+ and Visual Studio (Desktop development with C++ and Windows 10/11 SDK).

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The built binary is at `build\Release\TouchPath.exe` with no external DLL dependencies beyond standard Windows 11 system libraries (`user32`, `gdi32`, `d2d1`, `dwrite`, `dwmapi`, `ole32`, `shell32`, `shcore`, `uuid`).

## Running core unit tests on macOS / Linux

The gesture engine, modifier state machine, INI config parser, and DIP layout engine are platform-independent C++20 and can be built and tested on any OS:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## License

TouchPath is dual-licensed:

- **Open Source (CPAL-1.0):** Licensed under the [Common Public Attribution License Version 1.0 (CPAL-1.0)](LICENSE). Distributions and External Deployments (including network services) of Covered Code or Modifications must make corresponding Source Code available under CPAL-1.0, preserve Exhibit A notices, and display Exhibit B attribution (`Powered by TouchPath (PatchCraft)`, `Copyright (c) 2026 Daniel Cook (cook0001). All Rights Reserved.`, `https://github.com/cook0001/TouchPath`).
- **Commercial License:** Closed-source forks, white-labeling, OEM bundling, and attribution waivers are available under a Commercial License from Daniel Cook (d/b/a PatchCraft). See [COMMERCIAL-LICENSE.md](COMMERCIAL-LICENSE.md) and [patchcraft.dev/licensing/](https://patchcraft.dev/licensing/).

See [NOTICE](NOTICE) (including 17 U.S.C. § 1202 Copyright Management Information notice), [TRADEMARKS.md](TRADEMARKS.md), and [DISCLAIMER.md](DISCLAIMER.md) for trademark boundaries and domain-specific safety/operational disclaimers.
