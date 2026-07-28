#include <KKore/KKore.hpp>

#include <iostream>
#include <utility>

namespace {

int g_failures = 0;

void Check(bool condition, const char* message) {
    if (condition)
        return;
    ++g_failures;
    std::cerr << "FAIL: " << message << '\n';
}

} // namespace

int main() {
    using namespace KKore;

    Check(Protocol::kAbiVersion == 1, "protocol ABI version");
    Check(sizeof(Protocol::VersionResponse) == 24,
          "version response ABI size");
    Check(sizeof(Protocol::PingResponse) == 16,
          "ping response ABI size");
    Check((Protocol::kIoctlGetVersion & 3u) == METHOD_BUFFERED,
          "version IOCTL uses buffered I/O");
    Check((Protocol::kIoctlPing & 3u) == METHOD_BUFFERED,
          "ping IOCTL uses buffered I/O");

    Client missing;
    Check(!missing.Connect(L"\\\\.\\KKore-DefinitelyMissing"),
          "missing device connection fails");
    Check(missing.LastError() != ERROR_SUCCESS,
          "connection preserves Win32 error");
    Check(!missing.Version().has_value(),
          "version rejects disconnected client");
    Check(missing.LastError() == ERROR_INVALID_HANDLE,
          "disconnected version error");

    Client moved(std::move(missing));
    Check(!moved.Connected(), "move preserves invalid state");

    if (g_failures != 0) {
        std::cerr << g_failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All KKore user-mode tests passed\n";
    return 0;
}
