#include <ntddk.h>
#include <wdmsec.h>
#include <initguid.h>

#include <KKore/Protocol.hpp>

// Unique class GUID for IoCreateDeviceSecure.
DEFINE_GUID(
    GUID_DEVCLASS_KKORE,
    0x0e1ff9bb,
    0x3405,
    0x47e7,
    0x8f,
    0x68,
    0x4a,
    0x0d,
    0x1a,
    0x55,
    0x37,
    0xc2);

namespace {

NTSTATUS Complete(
    PIRP irp,
    NTSTATUS status,
    ULONG_PTR information = 0) {
    irp->IoStatus.Status = status;
    irp->IoStatus.Information = information;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return status;
}

NTSTATUS Unsupported(PDEVICE_OBJECT, PIRP irp) {
    return Complete(irp, STATUS_INVALID_DEVICE_REQUEST);
}

NTSTATUS CreateClose(PDEVICE_OBJECT, PIRP irp) {
    return Complete(irp, STATUS_SUCCESS);
}

NTSTATUS DeviceControl(PDEVICE_OBJECT, PIRP irp) {
    const auto stack = IoGetCurrentIrpStackLocation(irp);
    if (!stack)
        return Complete(irp, STATUS_INVALID_PARAMETER);

    const ULONG code =
        stack->Parameters.DeviceIoControl.IoControlCode;
    const ULONG inputLength =
        stack->Parameters.DeviceIoControl.InputBufferLength;
    const ULONG outputLength =
        stack->Parameters.DeviceIoControl.OutputBufferLength;
    void* const buffer = irp->AssociatedIrp.SystemBuffer;

    switch (code) {
        case KKore::Protocol::kIoctlGetVersion: {
            if (!buffer ||
                outputLength <
                    sizeof(KKore::Protocol::VersionResponse)) {
                return Complete(irp, STATUS_BUFFER_TOO_SMALL);
            }

            auto response =
                static_cast<KKore::Protocol::VersionResponse*>(buffer);
            *response = {
                sizeof(*response),
                KKore::Protocol::kAbiVersion,
                KKore::Protocol::kVersionMajor,
                KKore::Protocol::kVersionMinor,
                KKore::Protocol::kVersionPatch,
                0,
                KKore::Protocol::CapabilityPing,
            };
            return Complete(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        case KKore::Protocol::kIoctlPing: {
            if (!buffer ||
                inputLength < sizeof(KKore::Protocol::PingRequest) ||
                outputLength <
                    sizeof(KKore::Protocol::PingResponse)) {
                return Complete(irp, STATUS_BUFFER_TOO_SMALL);
            }

            const auto request =
                *static_cast<KKore::Protocol::PingRequest*>(buffer);
            auto response =
                static_cast<KKore::Protocol::PingResponse*>(buffer);
            *response = {
                request.nonce,
                KKore::Protocol::CapabilityPing,
            };
            return Complete(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        default:
            return Complete(irp, STATUS_INVALID_DEVICE_REQUEST);
    }
}

void Unload(PDRIVER_OBJECT driver) {
    UNICODE_STRING symbolicLink{};
    RtlInitUnicodeString(
        &symbolicLink, KKore::Protocol::kDosDeviceName);
    IoDeleteSymbolicLink(&symbolicLink);

    if (driver->DeviceObject)
        IoDeleteDevice(driver->DeviceObject);
}

} // namespace

extern "C" NTSTATUS DriverEntry(
    PDRIVER_OBJECT driver,
    PUNICODE_STRING registryPath) {
    UNREFERENCED_PARAMETER(registryPath);

    for (ULONG index = 0;
         index <= IRP_MJ_MAXIMUM_FUNCTION;
         ++index) {
        driver->MajorFunction[index] = Unsupported;
    }
    driver->MajorFunction[IRP_MJ_CREATE] = CreateClose;
    driver->MajorFunction[IRP_MJ_CLOSE] = CreateClose;
    driver->MajorFunction[IRP_MJ_DEVICE_CONTROL] =
        DeviceControl;
    driver->DriverUnload = Unload;

    UNICODE_STRING deviceName{};
    RtlInitUnicodeString(
        &deviceName, KKore::Protocol::kDeviceName);

    PDEVICE_OBJECT device = nullptr;
    NTSTATUS status = IoCreateDeviceSecure(
        driver,
        0,
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        FILE_DEVICE_SECURE_OPEN,
        FALSE,
        &SDDL_DEVOBJ_SYS_ALL_ADM_ALL,
        &GUID_DEVCLASS_KKORE,
        &device);
    if (!NT_SUCCESS(status))
        return status;

    device->Flags |= DO_BUFFERED_IO;

    UNICODE_STRING symbolicLink{};
    RtlInitUnicodeString(
        &symbolicLink, KKore::Protocol::kDosDeviceName);
    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(device);
        return status;
    }

    device->Flags &= ~DO_DEVICE_INITIALIZING;
    return STATUS_SUCCESS;
}
