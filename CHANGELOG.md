# Changelog

## 0.3.1 - 2026-07-28

- Namespaced bundled ImGui headers so KKore can coexist with standalone ImGui
  packages in vcpkg.

## 0.3.0 - 2026-07-28

- Added the user-mode `MenuKit` framework and Win32/D3D11 menu host.
- Bundled Dear ImGui v1.92.9 with no configure-time dependency download.
- Added custom styling, host initialization hooks, DPI/window controls, text
  input, drag controls, progress indicators, and badges.
- Added cached driver snapshots and capability queries for control panels.
- Added isolated initialize, IOCTL, and unload extension hooks.
- Expanded Windows 10/11 compatibility and driver-safety guidance.

## 0.2.0

- Added system information, driver statistics, runtime configuration, and
  bounded echo capabilities.
- Added atomic request, result, byte, uptime, and active-handle telemetry.
- Added typed user-mode client methods for every supported operation.
- Expanded protocol validation and failure-path tests.
- Documented how to extend the driver with normal, documented WDK APIs.

## 0.1.0

- Introduced the versioned shared protocol, ping operation, user-mode client,
  secure WDM control device, CMake package, and vcpkg port.

