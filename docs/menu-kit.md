# MenuKit

KKore menus belong in the user-mode controller. A Windows kernel driver does
not render UI. `KKore::UI::MenuHost` provides a Win32/D3D11 control-panel
window, while `MenuKit` supplies pages, navigation, themes, and widgets.

```cpp
KKore::Client client;
client.ConnectWithWait(std::chrono::seconds(5));
auto snapshot = client.Snapshot();

KKore::UI::MenuKit menu;
KKore::UI::MenuHost host;

menu.SetTitle("KKore driver control");
menu.ApplyTheme(KKore::UI::ThemePreset::Midnight);
menu.AddPage({
    "driver",
    "Driver",
    "Version, connection, and health information.",
    {"status", "telemetry"},
    [&] {
        KKore::UI::Widgets::Metric(
            "Connected", client.Connected() ? "Yes" : "No");
        if (snapshot) {
            KKore::UI::Widgets::Metric(
                "Active handles",
                std::to_string(snapshot->statistics.activeHandles));
        }
    },
});

return host.Run([&] {
    menu.Draw();
});
```

## Included capabilities

- resizable, centered, DPI-aware Windows 10/11 D3D11 host with configurable
  topmost/maximized behavior and optional WARP fallback
- searchable sidebar/tab pages and Ctrl+P command palette
- themes, hotkeys, notifications, custom header/footer content, custom
  `ImGuiStyle`, window flags, position, constraints, and lifecycle callbacks
- buttons, text input, toggles, sliders, drag controls, combos, colors,
  progress bars, badges, metrics, keybinds, and raw ImGui page callbacks
- clean separation between untrusted UI code and validated driver IOCTLs

Dear ImGui v1.92.9 and its Win32/D3D11 backends are bundled with KKore. Use
`MenuHostOptions::configureImGui` to register fonts or adjust `ImGuiIO`.

Do not perform blocking driver requests every frame. Poll at a controlled rate
and display a cached snapshot.
