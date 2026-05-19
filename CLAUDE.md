# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Reference Images

Visual reference images are placed in `claude-refrens-img/` at the repo root. When a file appears there, read it to understand the visual problem being described before suggesting or making changes.

## Icons

Always use Google Icons SVG.

## Build

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

Executables are output to `build/`: `orbit_browser.exe` and `orbit_updater.exe`.

## Architecture

This is a C++20/Qt6 desktop browser named **Orbit**, embedding Chromium via CEF (Chromium Embedded Framework). Two executables are produced:

- **orbit_browser** — main browser process; links `orbit_browser_module`, `orbit_cef_integration`, `orbit_ui`, plus supporting libs.
- **orbit_updater** — standalone updater process; links `orbit_updater_module`.

Source modules under `src/`:

| Module | Purpose |
|---|---|
| `ui/` | Qt widgets: `BrowserWindow`, `TabItem`, `TabFolder`, `SidebarTabBar`, `AddressBar`, `CommandPalette`, `SuggestionPopup`; icon loading (`Icons.cpp`) |
| `browser/` | Update lifecycle: `UpdateChecker`, `UpdateDownloader`, `UpdateManager` |
| `browser/cef/` | CEF integration: `CefBrowserApp`, `CefBrowserClient`, `CefBrowserWidget` |
| `sessions/` | `SessionManager` / `SessionData` — tab/session persistence |
| `storage/` | `UpdateCache`, `UpdateMetadata` — local update state |
| `networking/` | `HttpClient`, `VersionFetcher` — HTTP layer |
| `common/` | `Logger`, `Version`, `HashVerifier` — shared utilities |
| `updater/` | `UpdaterApp`, `FileReplacer`, `ProcessWatcher` — in-place binary replacement |

Icons are SVG files embedded via Qt's resource system (`resources.qrc`) and loaded through `Icons::` namespace functions in `src/ui/Icons.cpp`. SVGs live under `src/ui/` (referenced as `:/icons/*.svg` at runtime).

## Debugging Principle

When something doesn't work correctly check if and how Chromium does it.
