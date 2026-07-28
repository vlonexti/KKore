#include "Extension.hpp"

namespace KKore::Kernel::Extension {

NTSTATUS Initialize(
    PDRIVER_OBJECT driver,
    PDEVICE_OBJECT device,
    PUNICODE_STRING registryPath) {
    UNREFERENCED_PARAMETER(driver);
    UNREFERENCED_PARAMETER(device);
    UNREFERENCED_PARAMETER(registryPath);
    return STATUS_SUCCESS;
}

NTSTATUS DeviceControl(
    ULONG code,
    void* systemBuffer,
    ULONG inputLength,
    ULONG outputLength,
    ULONG_PTR& information) {
    UNREFERENCED_PARAMETER(code);
    UNREFERENCED_PARAMETER(systemBuffer);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    information = 0;
    return STATUS_INVALID_DEVICE_REQUEST;
}

void Unload(PDRIVER_OBJECT driver) {
    UNREFERENCED_PARAMETER(driver);
}

} // namespace KKore::Kernel::Extension
