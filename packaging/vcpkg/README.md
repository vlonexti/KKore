# KKore vcpkg port

The `ports/kkore` directory is the canonical overlay port for KKore.

To install it directly from this repository:

```powershell
vcpkg install kkore:x64-windows-static `
  --overlay-ports=packaging/vcpkg/ports
```

The package contains the user-mode static library, public protocol headers,
CMake package files, and kernel driver source scaffold. It does not install or
load a kernel driver.

