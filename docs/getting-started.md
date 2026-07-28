# Getting started

## User-mode requirements

- Windows
- CMake 3.21+
- MSVC with C++20

Build and test:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Driver requirements

- Visual Studio
- Windows Driver Kit matching an installed Windows SDK
- An x64 isolated test VM
- A valid development/test or production signing workflow
- Kernel debugging for driver development

The project targets the documented Windows 10 driver API surface and is
compatible with Windows 10 and Windows 11 when rebuilt with a WDK/SDK supported
for the target release. Do not reuse a production driver binary across systems
without testing and signing it for the intended deployment policy.

Build:

```powershell
msbuild kernel/KKore.Driver.vcxproj `
  /p:Configuration=Debug `
  /p:Platform=x64
```

KKore does not change boot policy, enable test signing, install certificates,
register services, or load drivers for you.

No kernel framework can promise that extension code will never crash Windows.
Use Driver Verifier, checked return values, static analysis, kernel debugging,
and snapshot-enabled virtual machines before deploying a driver.

## Connect

```cpp
KKore::Client client;
if (!client.ConnectWithWait(std::chrono::seconds(5))) {
    std::cerr << client.LastErrorMessage() << '\n';
    return 1;
}

const auto version = client.Version();
if (!version ||
    version->abiVersion != KKore::Protocol::kAbiVersion) {
    return 1;
}

const auto system = client.SystemInformation();
const auto statistics = client.Statistics();
if (!system || !statistics)
    return 1;

client.SetConfiguration(
    KKore::Protocol::LogLevel::Information);
```
