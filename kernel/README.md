# KKore kernel driver

`KKore.Driver.vcxproj` is a WDM x64 driver project for Visual Studio with the
Windows Driver Kit installed.

Build from a Developer PowerShell:

```powershell
msbuild KKore.Driver.vcxproj /p:Configuration=Release /p:Platform=x64
```

The initial driver exposes only:

- ABI/version discovery
- A nonce-based ping used to verify request/response integrity

`IoCreateDeviceSecure` restricts the device to SYSTEM and administrators.
IOCTLs use `METHOD_BUFFERED` and validate every input/output size.

The project does not install or load the driver. Visual Studio may apply a
local test signature during development; that is not a production signature.
Kernel drivers must be properly signed and tested in an isolated VM with
kernel debugging.
