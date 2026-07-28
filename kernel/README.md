# KKore kernel driver

`KKore.Driver.vcxproj` is a WDM x64 driver project for Visual Studio with the
Windows Driver Kit installed.

Build from a Developer PowerShell:

```powershell
msbuild KKore.Driver.vcxproj /p:Configuration=Release /p:Platform=x64
```

The driver exposes:

- ABI/version discovery
- A nonce-based ping used to verify request/response integrity
- Basic system information
- Atomic driver request and handle statistics
- Validated runtime logging configuration
- A bounded echo operation for integration testing

`IoCreateDeviceSecure` restricts the device to SYSTEM and administrators.
IOCTLs use `METHOD_BUFFERED` and validate every input/output size.

The project does not install or load the driver. Visual Studio may apply a
local test signature during development; that is not a production signature.
Kernel drivers must be properly signed and tested in an isolated VM with
kernel debugging.

The source is normal WDM code and may be extended with documented WDK APIs.
See [`../docs/extending-driver.md`](../docs/extending-driver.md) for the
protocol and validation workflow.

Put custom initialization, IOCTL dispatch, and teardown in `Extension.cpp`.
The default extension handles nothing and fails unknown requests closed.
