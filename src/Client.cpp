#include <KKore/Client.hpp>

#include <algorithm>
#include <cstring>
#include <thread>

namespace KKore {

Client::~Client() {
    Close();
}

Client::Client(Client&& other) noexcept
    : m_device(other.m_device),
      m_lastError(other.m_lastError) {
    other.m_device = INVALID_HANDLE_VALUE;
    other.m_lastError = ERROR_SUCCESS;
}

Client& Client::operator=(Client&& other) noexcept {
    if (this == &other)
        return *this;

    Close();
    m_device = other.m_device;
    m_lastError = other.m_lastError;
    other.m_device = INVALID_HANDLE_VALUE;
    other.m_lastError = ERROR_SUCCESS;
    return *this;
}

bool Client::Connect(std::wstring_view path) {
    Close();
    if (path.empty()) {
        SetError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const std::wstring owned(path);
    m_device = ::CreateFileW(
        owned.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);

    if (m_device == INVALID_HANDLE_VALUE) {
        SetError(::GetLastError());
        return false;
    }

    SetError(ERROR_SUCCESS);
    return true;
}

bool Client::ConnectWithWait(
    std::chrono::milliseconds timeout,
    std::chrono::milliseconds pollInterval,
    std::wstring_view path) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    do {
        if (Connect(path))
            return true;
        if (timeout.count() == 0)
            break;
        std::this_thread::sleep_for(
            std::max(pollInterval, std::chrono::milliseconds(1)));
    } while (std::chrono::steady_clock::now() < deadline);
    return false;
}

void Client::Close() {
    if (m_device != INVALID_HANDLE_VALUE)
        ::CloseHandle(m_device);
    m_device = INVALID_HANDLE_VALUE;
}

bool Client::Control(
    ULONG code,
    const void* input,
    DWORD inputSize,
    void* output,
    DWORD outputSize,
    DWORD expectedOutputSize) const {
    if (!Connected()) {
        SetError(ERROR_INVALID_HANDLE);
        return false;
    }
    if ((inputSize != 0 && !input) ||
        (outputSize != 0 && !output) ||
        expectedOutputSize > outputSize) {
        SetError(ERROR_INVALID_PARAMETER);
        return false;
    }

    DWORD returned = 0;
    if (!::DeviceIoControl(
            m_device,
            code,
            const_cast<void*>(input),
            inputSize,
            output,
            outputSize,
            &returned,
            nullptr)) {
        SetError(::GetLastError());
        return false;
    }
    if (returned != expectedOutputSize) {
        SetError(ERROR_INVALID_DATA);
        return false;
    }

    SetError(ERROR_SUCCESS);
    return true;
}

std::optional<Protocol::VersionResponse> Client::Version() const {
    Protocol::VersionResponse response{};
    if (!Control(
            Protocol::kIoctlGetVersion,
            nullptr,
            0,
            &response,
            sizeof(response),
            sizeof(response))) {
        return std::nullopt;
    }

    if (response.size != sizeof(response)) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }

    SetError(ERROR_SUCCESS);
    return response;
}

std::optional<Protocol::PingResponse> Client::Ping(
    ULONGLONG nonce) const {
    Protocol::PingRequest request{nonce};
    Protocol::PingResponse response{};
    if (!Control(
            Protocol::kIoctlPing,
            &request,
            sizeof(request),
            &response,
            sizeof(response),
            sizeof(response))) {
        return std::nullopt;
    }

    if (response.nonce != nonce) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }

    SetError(ERROR_SUCCESS);
    return response;
}

std::optional<Protocol::SystemInformationResponse>
Client::SystemInformation() const {
    Protocol::SystemInformationResponse response{};
    if (!Control(
            Protocol::kIoctlGetSystemInformation,
            nullptr,
            0,
            &response,
            sizeof(response),
            sizeof(response))) {
        return std::nullopt;
    }
    if (response.size != sizeof(response) ||
        response.processorCount == 0 ||
        response.pageSize == 0) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }
    return response;
}

std::optional<Protocol::StatisticsResponse>
Client::Statistics() const {
    Protocol::StatisticsResponse response{};
    if (!Control(
            Protocol::kIoctlGetStatistics,
            nullptr,
            0,
            &response,
            sizeof(response),
            sizeof(response))) {
        return std::nullopt;
    }
    if (response.size != sizeof(response)) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }
    return response;
}

std::optional<Protocol::Configuration>
Client::GetConfiguration() const {
    Protocol::Configuration response{};
    if (!Control(
            Protocol::kIoctlGetConfiguration,
            nullptr,
            0,
            &response,
            sizeof(response),
            sizeof(response))) {
        return std::nullopt;
    }
    if (!Protocol::IsValidConfiguration(response)) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }
    return response;
}

bool Client::SetConfiguration(
    Protocol::LogLevel logLevel,
    ULONG flags) const {
    const Protocol::Configuration request{
        sizeof(Protocol::Configuration),
        logLevel,
        flags,
        0,
    };
    if (!Protocol::IsValidConfiguration(request)) {
        SetError(ERROR_INVALID_PARAMETER);
        return false;
    }
    return Control(
        Protocol::kIoctlSetConfiguration,
        &request,
        sizeof(request),
        nullptr,
        0,
        0);
}

std::optional<std::vector<std::byte>> Client::Echo(
    std::span<const std::byte> data) const {
    if (data.size() > Protocol::kMaximumEchoBytes) {
        SetError(ERROR_INSUFFICIENT_BUFFER);
        return std::nullopt;
    }

    Protocol::EchoBuffer buffer{};
    buffer.size = sizeof(buffer);
    buffer.dataLength = static_cast<ULONG>(data.size());
    if (!data.empty())
        std::memcpy(buffer.data, data.data(), data.size());

    if (!Control(
            Protocol::kIoctlEcho,
            &buffer,
            sizeof(buffer),
            &buffer,
            sizeof(buffer),
            sizeof(buffer))) {
        return std::nullopt;
    }
    if (buffer.size != sizeof(buffer) ||
        buffer.dataLength != data.size()) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }

    std::vector<std::byte> result(buffer.dataLength);
    if (!result.empty())
        std::memcpy(result.data(), buffer.data, result.size());
    return result;
}

std::optional<DriverSnapshot> Client::Snapshot() const {
    const auto version = Version();
    if (!version)
        return std::nullopt;
    const auto system = SystemInformation();
    if (!system)
        return std::nullopt;
    const auto statistics = Statistics();
    if (!statistics)
        return std::nullopt;
    const auto configuration = GetConfiguration();
    if (!configuration)
        return std::nullopt;

    return DriverSnapshot{
        *version,
        *system,
        *statistics,
        *configuration,
    };
}

bool Client::Supports(ULONGLONG capability) const {
    const auto version = Version();
    return version &&
           (version->capabilities & capability) == capability;
}

bool Client::Compatible() const {
    const auto version = Version();
    return version &&
           version->abiVersion == Protocol::kAbiVersion;
}

std::string Client::LastErrorMessage() const {
    if (m_lastError == ERROR_SUCCESS)
        return {};

    char* raw = nullptr;
    const DWORD length = ::FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        m_lastError,
        0,
        reinterpret_cast<char*>(&raw),
        0,
        nullptr);

    if (length == 0 || !raw)
        return "Win32 error " + std::to_string(m_lastError);

    std::string message(raw, length);
    ::LocalFree(raw);
    while (!message.empty() &&
           (message.back() == '\r' || message.back() == '\n' ||
            message.back() == ' ')) {
        message.pop_back();
    }
    return message;
}

} // namespace KKore
