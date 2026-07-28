#pragma once

#include <ntddk.h>

namespace KKore::Kernel::Extension {

/// Called after the secure device object is created but before its user-mode
/// symbolic link is published. Return a failing NTSTATUS to abort DriverEntry;
/// Unload will still be called so partial initialization can be reverted.
NTSTATUS Initialize(
    PDRIVER_OBJECT driver,
    PDEVICE_OBJECT device,
    PUNICODE_STRING registryPath);

/// Called for IOCTLs not owned by the core KKore protocol. Validate all input
/// and output sizes, write the number of initialized output bytes to
/// information, and return STATUS_INVALID_DEVICE_REQUEST when unhandled. Core
/// dispatch accepts only METHOD_BUFFERED extension IOCTLs.
NTSTATUS DeviceControl(
    ULONG code,
    void* systemBuffer,
    ULONG inputLength,
    ULONG outputLength,
    ULONG_PTR& information);

/// Called before KKore removes its symbolic link and device object.
void Unload(PDRIVER_OBJECT driver);

} // namespace KKore::Kernel::Extension
