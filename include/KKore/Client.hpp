#pragma once

#include <KKore/Protocol.hpp>

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace KKore {

/// RAII user-mode connection to a KKore driver device.
class Client {
public:
    Client() = default;
    ~Client();

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    Client(Client&& other) noexcept;
    Client& operator=(Client&& other) noexcept;

    bool Connect(std::wstring_view path = Protocol::kUserDevicePath);
    bool ConnectWithWait(
        std::chrono::milliseconds timeout,
        std::chrono::milliseconds pollInterval =
            std::chrono::milliseconds(100),
        std::wstring_view path = Protocol::kUserDevicePath);
    void Close();

    [[nodiscard]] bool Connected() const {
        return m_device != INVALID_HANDLE_VALUE;
    }
    [[nodiscard]] explicit operator bool() const { return Connected(); }
    [[nodiscard]] HANDLE Handle() const { return m_device; }

    [[nodiscard]] std::optional<Protocol::VersionResponse> Version() const;
    [[nodiscard]] std::optional<Protocol::PingResponse> Ping(
        ULONGLONG nonce) const;
    [[nodiscard]] bool Compatible() const;

    [[nodiscard]] DWORD LastError() const { return m_lastError; }
    [[nodiscard]] std::string LastErrorMessage() const;

private:
    void SetError(DWORD error) const { m_lastError = error; }

    HANDLE        m_device = INVALID_HANDLE_VALUE;
    mutable DWORD m_lastError = ERROR_SUCCESS;
};

} // namespace KKore

