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
inline constexpr USHORT kVersionMinor = 2;
inline constexpr USHORT kVersionPatch = 0;

inline constexpr wchar_t kDeviceName[] = L"\\Device\\KKore";
inline constexpr wchar_t kDosDeviceName[] = L"\\DosDevices\\KKore";
inline constexpr wchar_t kUserDevicePath[] = L"\\\\.\\KKore";

inline constexpr ULONG kFunctionGetVersion = 0x800;
inline constexpr ULONG kFunctionPing = 0x801;
inline constexpr ULONG kFunctionGetSystemInformation = 0x802;
inline constexpr ULONG kFunctionGetStatistics = 0x803;
inline constexpr ULONG kFunctionGetConfiguration = 0x804;
inline constexpr ULONG kFunctionSetConfiguration = 0x805;
inline constexpr ULONG kFunctionEcho = 0x806;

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

inline constexpr ULONG kIoctlGetSystemInformation = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionGetSystemInformation,
    METHOD_BUFFERED,
    FILE_READ_DATA);

inline constexpr ULONG kIoctlGetStatistics = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionGetStatistics,
    METHOD_BUFFERED,
    FILE_READ_DATA);

inline constexpr ULONG kIoctlGetConfiguration = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionGetConfiguration,
    METHOD_BUFFERED,
    FILE_READ_DATA);

inline constexpr ULONG kIoctlSetConfiguration = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionSetConfiguration,
    METHOD_BUFFERED,
    FILE_WRITE_DATA);

inline constexpr ULONG kIoctlEcho = CTL_CODE(
    FILE_DEVICE_UNKNOWN,
    kFunctionEcho,
    METHOD_BUFFERED,
    FILE_READ_DATA | FILE_WRITE_DATA);

enum Capability : ULONGLONG {
    CapabilityNone = 0,
    CapabilityPing = 1ull << 0,
    CapabilitySystemInformation = 1ull << 1,
    CapabilityStatistics = 1ull << 2,
    CapabilityConfiguration = 1ull << 3,
    CapabilityEcho = 1ull << 4,
};

inline constexpr ULONGLONG kCapabilities =
    CapabilityPing |
    CapabilitySystemInformation |
    CapabilityStatistics |
    CapabilityConfiguration |
    CapabilityEcho;

enum class SystemArchitecture : ULONG {
    Unknown = 0,
    X86 = 1,
    X64 = 2,
    Arm64 = 3,
};

enum class LogLevel : ULONG {
    Disabled = 0,
    Error = 1,
    Information = 2,
    Verbose = 3,
};

enum ConfigurationFlag : ULONG {
    ConfigurationFlagNone = 0,
    ConfigurationFlagDebugLogging = 1u << 0,
};

inline constexpr ULONG kKnownConfigurationFlags =
    ConfigurationFlagDebugLogging;
inline constexpr ULONG kMaximumEchoBytes = 256;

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

struct SystemInformationResponse {
    ULONG              size;
    ULONG              processorCount;
    ULONG              pageSize;
    SystemArchitecture architecture;
    ULONGLONG          systemTime100ns;
    ULONGLONG          interruptTime100ns;
};

struct StatisticsResponse {
    ULONG     size;
    ULONG     activeHandles;
    ULONGLONG totalRequests;
    ULONGLONG successfulRequests;
    ULONGLONG failedRequests;
    ULONGLONG bytesReturned;
    ULONGLONG uptime100ns;
};

struct Configuration {
    ULONG    size;
    LogLevel logLevel;
    ULONG    flags;
    ULONG    reserved;
};

struct EchoBuffer {
    ULONG size;
    ULONG dataLength;
    UCHAR data[kMaximumEchoBytes];
};

[[nodiscard]] constexpr bool IsValidConfiguration(
    const Configuration& configuration) noexcept {
    return configuration.size == sizeof(Configuration) &&
           static_cast<ULONG>(configuration.logLevel) <=
               static_cast<ULONG>(LogLevel::Verbose) &&
           (configuration.flags & ~kKnownConfigurationFlags) == 0 &&
           configuration.reserved == 0;
}

static_assert(sizeof(VersionResponse) == 24);
static_assert(sizeof(PingRequest) == 8);
static_assert(sizeof(PingResponse) == 16);
static_assert(sizeof(SystemInformationResponse) == 32);
static_assert(sizeof(StatisticsResponse) == 48);
static_assert(sizeof(Configuration) == 16);
static_assert(sizeof(EchoBuffer) == 264);

} // namespace KKore::Protocol
