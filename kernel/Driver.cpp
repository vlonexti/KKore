#include <ntddk.h>
#include <wdmsec.h>
#include <initguid.h>

#include <KKore/Protocol.hpp>

#include "Extension.hpp"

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

struct RuntimeState {
    volatile LONG   activeHandles;
    volatile LONG   logLevel;
    volatile LONG   configurationFlags;
    volatile LONG64 totalRequests;
    volatile LONG64 successfulRequests;
    volatile LONG64 failedRequests;
    volatile LONG64 bytesReturned;
    ULONGLONG       startInterruptTime100ns;
};

RuntimeState g_runtime{};

#if defined(_M_AMD64)
constexpr auto kSystemArchitecture =
    KKore::Protocol::SystemArchitecture::X64;
#elif defined(_M_IX86)
constexpr auto kSystemArchitecture =
    KKore::Protocol::SystemArchitecture::X86;
#elif defined(_M_ARM64)
constexpr auto kSystemArchitecture =
    KKore::Protocol::SystemArchitecture::Arm64;
#else
constexpr auto kSystemArchitecture =
    KKore::Protocol::SystemArchitecture::Unknown;
#endif

NTSTATUS Complete(
    PIRP irp,
    NTSTATUS status,
    ULONG_PTR information = 0) {
    irp->IoStatus.Status = status;
    irp->IoStatus.Information = information;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return status;
}

NTSTATUS CompleteIoctl(
    PIRP irp,
    NTSTATUS status,
    ULONG_PTR information = 0) {
    if (NT_SUCCESS(status)) {
        InterlockedIncrement64(&g_runtime.successfulRequests);
        InterlockedExchangeAdd64(
            &g_runtime.bytesReturned,
            static_cast<LONG64>(information));
    } else {
        InterlockedIncrement64(&g_runtime.failedRequests);
    }
    return Complete(irp, status, information);
}

ULONGLONG ReadCounter(volatile LONG64* counter) {
    return static_cast<ULONGLONG>(
        InterlockedCompareExchange64(counter, 0, 0));
}

ULONG ReadValue(volatile LONG* value) {
    return static_cast<ULONG>(
        InterlockedCompareExchange(value, 0, 0));
}

void TraceIoctl(ULONG code, ULONG inputLength, ULONG outputLength) {
    if ((ReadValue(&g_runtime.configurationFlags) &
         KKore::Protocol::ConfigurationFlagDebugLogging) == 0 ||
        ReadValue(&g_runtime.logLevel) <
            static_cast<ULONG>(
                KKore::Protocol::LogLevel::Information)) {
        return;
    }

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        "KKore: IOCTL 0x%08lX input=%lu output=%lu\n",
        code,
        inputLength,
        outputLength);
}

NTSTATUS Unsupported(PDEVICE_OBJECT, PIRP irp) {
    return Complete(irp, STATUS_INVALID_DEVICE_REQUEST);
}

NTSTATUS CreateClose(PDEVICE_OBJECT, PIRP irp) {
    const auto stack = IoGetCurrentIrpStackLocation(irp);
    if (!stack)
        return Complete(irp, STATUS_INVALID_PARAMETER);

    if (stack->MajorFunction == IRP_MJ_CREATE)
        InterlockedIncrement(&g_runtime.activeHandles);
    else if (stack->MajorFunction == IRP_MJ_CLOSE)
        InterlockedDecrement(&g_runtime.activeHandles);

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

    InterlockedIncrement64(&g_runtime.totalRequests);
    TraceIoctl(code, inputLength, outputLength);

    switch (code) {
        case KKore::Protocol::kIoctlGetVersion: {
            if (!buffer ||
                outputLength <
                    sizeof(KKore::Protocol::VersionResponse)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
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
                KKore::Protocol::kCapabilities,
            };
            return CompleteIoctl(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        case KKore::Protocol::kIoctlPing: {
            if (!buffer ||
                inputLength < sizeof(KKore::Protocol::PingRequest) ||
                outputLength <
                    sizeof(KKore::Protocol::PingResponse)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
            }

            const auto request =
                *static_cast<KKore::Protocol::PingRequest*>(buffer);
            auto response =
                static_cast<KKore::Protocol::PingResponse*>(buffer);
            *response = {
                request.nonce,
                KKore::Protocol::kCapabilities,
            };
            return CompleteIoctl(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        case KKore::Protocol::kIoctlGetSystemInformation: {
            if (!buffer ||
                outputLength <
                    sizeof(KKore::Protocol::
                               SystemInformationResponse)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
            }

            LARGE_INTEGER systemTime{};
            KeQuerySystemTimePrecise(&systemTime);
            auto response = static_cast<
                KKore::Protocol::SystemInformationResponse*>(
                buffer);
            *response = {
                sizeof(*response),
                KeQueryActiveProcessorCountEx(
                    ALL_PROCESSOR_GROUPS),
                PAGE_SIZE,
                kSystemArchitecture,
                static_cast<ULONGLONG>(
                    systemTime.QuadPart),
                KeQueryInterruptTime(),
            };
            return CompleteIoctl(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        case KKore::Protocol::kIoctlGetStatistics: {
            if (!buffer ||
                outputLength <
                    sizeof(KKore::Protocol::
                               StatisticsResponse)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
            }

            auto response = static_cast<
                KKore::Protocol::StatisticsResponse*>(buffer);
            *response = {
                sizeof(*response),
                ReadValue(&g_runtime.activeHandles),
                ReadCounter(&g_runtime.totalRequests),
                ReadCounter(&g_runtime.successfulRequests),
                ReadCounter(&g_runtime.failedRequests),
                ReadCounter(&g_runtime.bytesReturned),
                KeQueryInterruptTime() -
                    g_runtime.startInterruptTime100ns,
            };
            return CompleteIoctl(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        case KKore::Protocol::kIoctlGetConfiguration: {
            if (!buffer ||
                outputLength <
                    sizeof(KKore::Protocol::Configuration)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
            }

            auto response =
                static_cast<KKore::Protocol::Configuration*>(
                    buffer);
            *response = {
                sizeof(*response),
                static_cast<KKore::Protocol::LogLevel>(
                    ReadValue(&g_runtime.logLevel)),
                ReadValue(&g_runtime.configurationFlags),
                0,
            };
            return CompleteIoctl(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        case KKore::Protocol::kIoctlSetConfiguration: {
            if (!buffer ||
                inputLength <
                    sizeof(KKore::Protocol::Configuration)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
            }

            const auto request =
                *static_cast<KKore::Protocol::Configuration*>(
                    buffer);
            if (!KKore::Protocol::IsValidConfiguration(
                    request)) {
                return CompleteIoctl(
                    irp, STATUS_INVALID_PARAMETER);
            }

            InterlockedExchange(
                &g_runtime.logLevel,
                static_cast<LONG>(request.logLevel));
            InterlockedExchange(
                &g_runtime.configurationFlags,
                static_cast<LONG>(request.flags));
            return CompleteIoctl(irp, STATUS_SUCCESS);
        }

        case KKore::Protocol::kIoctlEcho: {
            if (!buffer ||
                inputLength <
                    sizeof(KKore::Protocol::EchoBuffer) ||
                outputLength <
                    sizeof(KKore::Protocol::EchoBuffer)) {
                return CompleteIoctl(
                    irp, STATUS_BUFFER_TOO_SMALL);
            }

            const auto request =
                *static_cast<KKore::Protocol::EchoBuffer*>(
                    buffer);
            if (request.size != sizeof(request) ||
                request.dataLength >
                    KKore::Protocol::kMaximumEchoBytes) {
                return CompleteIoctl(
                    irp, STATUS_INVALID_PARAMETER);
            }

            RtlZeroMemory(
                buffer, sizeof(KKore::Protocol::EchoBuffer));
            auto response =
                static_cast<KKore::Protocol::EchoBuffer*>(buffer);
            response->size = sizeof(*response);
            response->dataLength = request.dataLength;
            if (request.dataLength != 0) {
                RtlCopyMemory(
                    response->data,
                    request.data,
                    request.dataLength);
            }
            return CompleteIoctl(
                irp, STATUS_SUCCESS, sizeof(*response));
        }

        default: {
            if ((code & 3u) != METHOD_BUFFERED) {
                return CompleteIoctl(
                    irp, STATUS_INVALID_DEVICE_REQUEST);
            }
            ULONG_PTR information = 0;
            const NTSTATUS status =
                KKore::Kernel::Extension::DeviceControl(
                    code,
                    buffer,
                    inputLength,
                    outputLength,
                    information);
            if (information > outputLength) {
                return CompleteIoctl(
                    irp, STATUS_INVALID_BUFFER_SIZE);
            }
            return CompleteIoctl(
                irp,
                status,
                NT_SUCCESS(status) ? information : 0);
        }
    }
}

void Unload(PDRIVER_OBJECT driver) {
    KKore::Kernel::Extension::Unload(driver);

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
    g_runtime.startInterruptTime100ns =
        KeQueryInterruptTime();
    g_runtime.logLevel = static_cast<LONG>(
        KKore::Protocol::LogLevel::Error);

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

    status = KKore::Kernel::Extension::Initialize(
        driver, device, registryPath);
    if (!NT_SUCCESS(status)) {
        KKore::Kernel::Extension::Unload(driver);
        IoDeleteDevice(device);
        return status;
    }

    UNICODE_STRING symbolicLink{};
    RtlInitUnicodeString(
        &symbolicLink, KKore::Protocol::kDosDeviceName);
    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    if (!NT_SUCCESS(status)) {
        KKore::Kernel::Extension::Unload(driver);
        IoDeleteDevice(device);
        return status;
    }

    device->Flags &= ~DO_DEVICE_INITIALIZING;
    return STATUS_SUCCESS;
}
