#include <KKore/Client.hpp>

#include <algorithm>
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

std::optional<Protocol::VersionResponse> Client::Version() const {
    if (!Connected()) {
        SetError(ERROR_INVALID_HANDLE);
        return std::nullopt;
    }

    Protocol::VersionResponse response{};
    DWORD returned = 0;
    if (!::DeviceIoControl(
            m_device,
            Protocol::kIoctlGetVersion,
            nullptr,
            0,
            &response,
            sizeof(response),
            &returned,
            nullptr)) {
        SetError(::GetLastError());
        return std::nullopt;
    }

    if (returned != sizeof(response) ||
        response.size != sizeof(response)) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }

    SetError(ERROR_SUCCESS);
    return response;
}

std::optional<Protocol::PingResponse> Client::Ping(
    ULONGLONG nonce) const {
    if (!Connected()) {
        SetError(ERROR_INVALID_HANDLE);
        return std::nullopt;
    }

    Protocol::PingRequest request{nonce};
    Protocol::PingResponse response{};
    DWORD returned = 0;
    if (!::DeviceIoControl(
            m_device,
            Protocol::kIoctlPing,
            &request,
            sizeof(request),
            &response,
            sizeof(response),
            &returned,
            nullptr)) {
        SetError(::GetLastError());
        return std::nullopt;
    }

    if (returned != sizeof(response) || response.nonce != nonce) {
        SetError(ERROR_INVALID_DATA);
        return std::nullopt;
    }

    SetError(ERROR_SUCCESS);
    return response;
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
