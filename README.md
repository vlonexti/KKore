# KKore

KKore (KernelKore) is the kernel-side member of the Kore C++20 libraries. This
library establishes a versioned, security-conscious interface
between a Windows kernel driver and a user-mode application.

It currently provides:

- A shared fixed-width IOCTL protocol
- ABI and semantic version discovery
- A nonce-based ping capability
- System, uptime, request, handle, and byte-count telemetry
- Validated runtime logging configuration
- A bounded binary echo channel for integration testing
- An admin/SYSTEM-only WDM driver device
- Strict `METHOD_BUFFERED` input/output validation
- A move-only user-mode `KKore::Client`
- CMake packaging for the client and protocol
- A Visual Studio/WDK x64 driver project
- A bundled Dear ImGui v1.92.9 user-mode menu framework and D3D11 host

It intentionally does **not** implement arbitrary kernel/process memory access,
driver hiding, unsigned-driver loading, callback removal, security-product
bypass, or anti-cheat evasion.

## Repository layout

```text
include/KKore/   shared protocol and user-mode API
src/             user-mode client implementation
kernel/          WDK driver source, INF, and project
tests/           user-mode ABI and failure-path tests
docs/            architecture, build, and security notes
```

## Build the user-mode library

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

```cmake
add_subdirectory(external/KKore)
target_link_libraries(MyController PRIVATE KKore::Library)
```

```cpp
#include <KKore/KKore.hpp>

KKore::Client client;
if (!client.Connect())
    return 1;

if (!client.Compatible())
    return 1;

const auto pong = client.Ping(0x12345678);
const auto system = client.SystemInformation();
const auto statistics = client.Statistics();
```

## Build the driver

Install the Visual Studio Windows Driver Kit integration, then:

```powershell
msbuild kernel/KKore.Driver.vcxproj `
  /p:Configuration=Release `
  /p:Platform=x64
```

Building a `.sys` does not make it loadable on a normal system. Use proper
driver signing and an isolated test VM. See
[`kernel/README.md`](kernel/README.md).

## vcpkg

The vcpkg package installs the user-mode client/static library, shared protocol
headers, and driver scaffold sources. It never installs or loads a driver.
Dear ImGui is included in the package and does not need a separate download.
See the [overlay-port instructions](packaging/vcpkg/README.md).

## Related libraries

- [IKore](https://github.com/vlonexti/IKore): internal/in-process framework
- [EKore](https://github.com/vlonexti/EKore): external process-memory library

## Documentation

- [Architecture](docs/architecture.md)
- [Getting started](docs/getting-started.md)
- [Security model](docs/security.md)
- [Extending the driver](docs/extending-driver.md)
- [MenuKit and user-mode control panel](docs/menu-kit.md)
- [Changelog](CHANGELOG.md)

## License

MIT
