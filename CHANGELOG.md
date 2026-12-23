# Changelog

## [Unreleased]

- Added repository governance, security policy, contributing guide, issue/PR templates, CodeQL C/C++ scanning, workflow linting (`actionlint` + `zizmor`), Dependabot configuration, and agent policy integrity checks.

## 0.1.0

- Initial Windows 11 x64 companion overlay for RuneLite (`WM_POINTER` + Direct2D layered HUD).
- Relative multi-touch trackpad engine: 1-finger move/tap, 2-finger right-click tap, 2-finger middle-mouse camera drag, 2-finger pinch zoom, and 3-finger scroll.
- Non-focus-stealing edge rails with smart hold-or-latch modifiers (`SHFT`, `CTRL`, `RMB`, `CAM`, `DRAG`), `ESC`, `SPC`, expandable `1-5` dialogue strip, configurable F-key buttons, and Windows 11 Touch Keyboard toggle (`KB`).
- Docked (draggable) and Fullscreen trackpad modes, automatic stylus/physical-mouse yield, system tray menu, and portable `config.ini`.
- Static MSVC runtime linking (`/MT`) for zero external redistributable dependencies.
