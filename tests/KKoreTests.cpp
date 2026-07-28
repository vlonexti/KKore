#include <KKore/KKore.hpp>

#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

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

#if defined(KKORE_MENU)
    UI::MenuHost host;
    Check(!host.Running() && host.Window() == nullptr,
          "menu host initial state");
    UI::MenuKit menu;
    menu.ApplyTheme(UI::ThemePreset::Midnight);
    Check(menu.AddPage({
              "driver",
              "Driver",
              "Driver control and telemetry",
              {"status", "configuration"},
              [] {}}),
          "menu page registration");
    Check(!menu.AddPage({
              "driver",
              "Duplicate",
              {},
              {},
              [] {}}),
          "duplicate menu page rejected");
    Check(menu.PageCount() == 1 &&
              menu.ActivePage() == "driver" &&
              menu.SetActivePage("driver") &&
              !menu.SetActivePage("missing"),
          "menu navigation model");
    UI::MenuHostOptions hostOptions;
    hostOptions.title = L"KKore automated menu test";
    hostOptions.width = 360;
    hostOptions.height = 260;
    hostOptions.resizable = false;
    hostOptions.vsync = false;
    hostOptions.dpiAware = true;
    bool configured = false;
    bool windowReady = false;
    hostOptions.windowReady = [&](HWND window) {
        windowReady = window != nullptr;
    };
    hostOptions.configureImGui = [&] {
        configured = ImGui::GetCurrentContext() != nullptr;
    };
    const int hostResult = host.Run([&] {
        menu.Draw();
        host.RequestClose();
    }, hostOptions);
    Check(hostResult == 0 && !host.Running() &&
              configured && windowReady,
          "menu host frame and shutdown");
#endif

    Check(Protocol::kAbiVersion == 1, "protocol ABI version");
    Check(sizeof(Protocol::VersionResponse) == 24,
          "version response ABI size");
    Check(sizeof(Protocol::PingResponse) == 16,
          "ping response ABI size");
    Check(sizeof(Protocol::SystemInformationResponse) == 32,
          "system information ABI size");
    Check(sizeof(Protocol::StatisticsResponse) == 48,
          "statistics ABI size");
    Check(sizeof(Protocol::Configuration) == 16,
          "configuration ABI size");
    Check(sizeof(Protocol::EchoBuffer) == 264,
          "echo ABI size");
    Check((Protocol::kIoctlGetVersion & 3u) == METHOD_BUFFERED,
          "version IOCTL uses buffered I/O");
    Check((Protocol::kIoctlPing & 3u) == METHOD_BUFFERED,
          "ping IOCTL uses buffered I/O");
    Check((Protocol::kIoctlGetSystemInformation & 3u) ==
              METHOD_BUFFERED,
          "system information IOCTL uses buffered I/O");
    Check((Protocol::kIoctlGetStatistics & 3u) == METHOD_BUFFERED,
          "statistics IOCTL uses buffered I/O");
    Check((Protocol::kIoctlGetConfiguration & 3u) ==
              METHOD_BUFFERED,
          "get configuration IOCTL uses buffered I/O");
    Check((Protocol::kIoctlSetConfiguration & 3u) ==
              METHOD_BUFFERED,
          "set configuration IOCTL uses buffered I/O");
    Check((Protocol::kIoctlEcho & 3u) == METHOD_BUFFERED,
          "echo IOCTL uses buffered I/O");

    const Protocol::Configuration validConfiguration{
        sizeof(Protocol::Configuration),
        Protocol::LogLevel::Information,
        Protocol::ConfigurationFlagDebugLogging,
        0,
    };
    Check(Protocol::IsValidConfiguration(validConfiguration),
          "valid configuration accepted");

    auto invalidConfiguration = validConfiguration;
    invalidConfiguration.flags = 0x80000000u;
    Check(!Protocol::IsValidConfiguration(invalidConfiguration),
          "unknown configuration flags rejected");
    invalidConfiguration = validConfiguration;
    invalidConfiguration.logLevel =
        static_cast<Protocol::LogLevel>(99);
    Check(!Protocol::IsValidConfiguration(invalidConfiguration),
          "unknown log level rejected");

    Client missing;
    Check(!missing.Connect(L"\\\\.\\KKore-DefinitelyMissing"),
          "missing device connection fails");
    Check(missing.LastError() != ERROR_SUCCESS,
          "connection preserves Win32 error");
    Check(!missing.Version().has_value(),
          "version rejects disconnected client");
    Check(missing.LastError() == ERROR_INVALID_HANDLE,
          "disconnected version error");
    Check(!missing.SystemInformation().has_value(),
          "system information rejects disconnected client");
    Check(!missing.Statistics().has_value(),
          "statistics rejects disconnected client");
    Check(!missing.GetConfiguration().has_value(),
          "configuration rejects disconnected client");
    Check(!missing.Snapshot().has_value(),
          "snapshot rejects disconnected client");
    Check(!missing.Supports(Protocol::CapabilityStatistics),
          "capability query rejects disconnected client");
    Check(!missing.SetConfiguration(Protocol::LogLevel::Error),
          "set configuration rejects disconnected client");

    std::vector<std::byte> oversized(
        Protocol::kMaximumEchoBytes + 1);
    Check(!missing.Echo(oversized).has_value(),
          "oversized echo rejected");
    Check(missing.LastError() == ERROR_INSUFFICIENT_BUFFER,
          "oversized echo error");

    Client moved(std::move(missing));
    Check(!moved.Connected(), "move preserves invalid state");

    if (g_failures != 0) {
        std::cerr << g_failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "All KKore user-mode tests passed\n";
    return 0;
}
