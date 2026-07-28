#pragma once

#if defined(_KERNEL_MODE)
#include <ntddk.h>
#else
#include <Windows.h>
#include <winioctl.h>
#endif

namespace KKore::Protocol {

inline constexpr ULONG kAbiVersion = 1;
inline constexpr USHORT kVersionMajor = 0;
inline constexpr USHORT kVersionMinor = 1;
inline constexpr USHORT kVersionPatch = 0;

inline constexpr wchar_t kDeviceName[] = L"\\Device\\KKore";
inline constexpr wchar_t kDosDeviceName[] = L"\\DosDevices\\KKore";
inline constexpr wchar_t kUserDevicePath[] = L"\\\\.\\KKore";

inline constexpr ULONG kFunctionGetVersion = 0x800;
inline constexpr ULONG kFunctionPing = 0x801;

inline constexpr ULONG kIoctlGetVersion = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionGetVersion,
    METHOD_BUFFERED,
    FILE_READ_DATA);

inline constexpr ULONG kIoctlPing = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionPing,
    METHOD_BUFFERED,
    FILE_READ_DATA | FILE_WRITE_DATA);

enum Capability : ULONGLONG {
    CapabilityNone = 0,
    CapabilityPing = 1ull << 0,
};

struct VersionResponse {
    ULONG     size;
    ULONG     abiVersion;
    USHORT    versionMajor;
    USHORT    versionMinor;
    USHORT    versionPatch;
    USHORT    reserved;
    ULONGLONG capabilities;
};

struct PingRequest {
    ULONGLONG nonce;
};

struct PingResponse {
    ULONGLONG nonce;
    ULONGLONG capabilities;
};

static_assert(sizeof(VersionResponse) == 24);
static_assert(sizeof(PingRequest) == 8);
static_assert(sizeof(PingResponse) == 16);

} // namespace KKore::Protocol

