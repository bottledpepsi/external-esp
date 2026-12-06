#include "EspOverlay.h"
#include "DpiInfo.h"
#include "WindowTracker.h"
#include "Clipboard.h"
#include "DiagnosticsApp.h"
#include "Version.h"
#include "FriendList.h"
#include "Logger.h"
#include "Presets.h"
#include "ProfileManager.h"
#include "CliSpec.h"
#include "ExitCodes.h"
#include "Hud.h"
#include "Shutdown.h"
#include "SingleInstance.h"
#include "Tunables.h"
#include "SkinCache.h"
#include <dwmapi.h>
#include <algorithm>
#include <cstdio>
#include <timeapi.h>

using namespace std::chrono_literals;

#ifndef WS_EX_NOREDIRECTIONBITMAP
#define WS_EX_NOREDIRECTIONBITMAP 0x00200000L
#endif

namespace
{
    constexpr wchar_t kClass[] = L"ExternalEspOverlay";
    constexpr auto kExitHold = 3s;
} // namespace

EspOverlay::EspOverlay(const AppOptions& opt)
    : opt_(opt),
      ui_(settings_),
      udp_(opt.port),
      injector_(InjectorConfig{opt.jarPath, opt.javaPath, opt.port, opt.agentHz, opt.verbose, opt.token, opt.exportDir, opt.agentExtraOptions()}),
      sup_(opt_, udp_, injector_)
{
}

EspOverlay::~EspOverlay()
{
    if (hwnd_&& IsWindow(hwnd_)) DestroyWindow(hwnd_);
}

// ------------------------------------------------------------------------------------------------ window

bool EspOverlay::CreateOverlayWindow()
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = &EspOverlay::WndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */);
    wc.lpszClassName = kClass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        LOG_ERROR("RegisterClassEx failed (%lu)", static_cast<unsigned long>(GetLastError()));
        return false;
    }
    // WS_EX_LAYERED     : per-pixel alpha via UpdateLayeredWindow
    // WS_EX_TRANSPARENT : mouse clicks fall through to the game (removed while the config window is open)
    // WS_EX_TOPMOST     : stays above the game
    // WS_EX_TOOLWINDOW  : no taskbar button / Alt-Tab entry
    // WS_EX_NOACTIVATE  : never steals keyboard focus from the game (removed while the config window is open)
    // WS_EX_NOREDIRECTIONBITMAP : (GPU renderer only) no GDI redirection surface - the window's pixels come from the
    //                             DirectComposition swap chain instead of UpdateLayeredWindow
    DWORD exStyle = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (gfx_.IsGpu()) exStyle |= WS_EX_NOREDIRECTIONBITMAP;
    hwnd_ = CreateWindowExW(exStyle, kClass, SingleInstance::WindowTitle(opt_.port).c_str(), WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, wc.hInstance,
                            this);
    if (!hwnd_)
    {
        LOG_ERROR("CreateWindowEx failed (%lu)", static_cast<unsigned long>(GetLastError()));
        return false;
    }
    clickThrough_ = true;
    return true;
}

LRESULT CALLBACK EspOverlay::WndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    EspOverlay * self = nullptr;
    if (m == WM_NCCREATE)
    {
        self = static_cast<EspOverlay*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    else
    {
        self = reinterpret_cast<EspOverlay*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return self ? self->OnMessage(h, m, w, l) : DefWindowProcW(h, m, w, l);
}

LRESULT EspOverlay::OnMessage(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEACTIVATE: return configOpen_ ? MA_ACTIVATE : MA_NOACTIVATE;
    case WM_SETCURSOR:
        if (configOpen_)
        {
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
            return TRUE;
        }
        break;
    case WM_MOUSEMOVE:
        pend_.mx = static_cast<float>(static_cast<short>(LOWORD(l)));
        pend_.my = static_cast<float>(static_cast<short>(HIWORD(l)));
        return 0;
    case WM_LBUTTONDOWN:
        SetCapture(h); // keep receiving moves while dragging the panel
        pend_.down = true;
        pend_.pressed = true;
        return 0;
    case WM_LBUTTONUP:
        ReleaseCapture();
        pend_.down = false;
        pend_.released = true;
        return 0;
    case 0x02E0: // WM_DPICHANGED: the window sits where the game is, in physical pixels, and is placed from the game's rectangle every frame -
                 // the rectangle Windows suggests for the new scale is NOT applied; the next Present places the window again
        LOG_INFO("WM_DPICHANGED: overlay window now at %u dpi (placement is taken from the game window, not from the suggestion).", static_cast<unsigned>(LOWORD(w)));
        gfx_.InvalidatePlacement();
        return 0;
    case WM_DISPLAYCHANGE: // resolution, orientation or monitor layout changed
        LOG_INFO("WM_DISPLAYCHANGE: %s", dpi::DescribeMonitors().c_str());
        gfx_.InvalidatePlacement();
        return DefWindowProcW(h, m, w, l);
    case WM_RBUTTONDOWN: pend_.rpressed = true;
        return 0;
    case WM_MOUSEWHEEL: pend_.wheel += static_cast<float>(GET_WHEEL_DELTA_WPARAM(w)) / static_cast<float>(WHEEL_DELTA);
        return 0;
    case WM_CHAR:
        if (configOpen_&& w>= 32 && w < 127) pend_.chars.push_back(static_cast<char>(w));
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (configOpen_) pend_.keys.push_back(static_cast<int>(w));
        return 0;
    case WM_HOTKEY: // a registered system hotkey (HotkeyRegistry); w = the action index
        if (hotkeyEvents_.size() < 16) hotkeyEvents_.push_back(static_cast<int>(w));
        return 0;
    case WM_CLOSE: DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        exitflow::Global().Request(exitflow::Reason::WindowClosed);
        if (!suppressQuit_)
        {
            quit_ = true;
            PostQuitMessage(0);
        }
        return 0;
    default: break;
    }
    return DefWindowProcW(h, m, w, l);
}

void EspOverlay::SetClickThrough(bool on)
{
    if (!hwnd_ || on == clickThrough_) return;
    LONG_PTR ex = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    if (on) ex |= (WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
    else ex &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, ex);
    SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    clickThrough_ = on;
}

// SetForegroundWindow is restricted for background processes; briefly attaching to the foreground
// thread's input queue is the standard workaround.
void EspOverlay::ForceForeground(HWND h)
{
    HWND fg = GetForegroundWindow();
    const DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0, me = GetCurrentThreadId();
    if (fgThread && fgThread != me) AttachThreadInput(me, fgThread, TRUE);
    SetForegroundWindow(h);
    SetFocus(h);
    if (fgThread && fgThread != me) AttachThreadInput(me, fgThread, FALSE);
}

void EspOverlay::SetShown(bool show)
{
    if (show == shown_ || !hwnd_) return;
    if (show)
    {
        ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
        SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    else
    {
        ShowWindow(hwnd_, SW_HIDE);
    }
    shown_ = show;
}

void EspOverlay::OpenConfig()
{
    configOpen_ = true;
    configOpenedAt_ = Clock::now();
    pend_ = UiInput{};
    ui_.ResetFocus();
    ProfileManager::Refresh();
    SetShown(true);
    SetClickThrough(false); // the window now receives the mouse
    ForceForeground(hwnd_); // ...and keyboard focus (text fields, rebinding)
}

void EspOverlay::CloseConfig()
{
    configOpen_ = false;
    settings_.Flush(); // changes made in the window are on the disk by the time it closes
    ui_.ResetFocus();
    SetClickThrough(true);
    pend_ = UiInput{};
    HWND mc = sup_.GameWindow();
    if (mc && IsWindow(mc)) SetForegroundWindow(mc); // hand focus back to the game
}

// ------------------------------------------------------------------------------------------------ input

bool EspOverlay::KeyEdge(int vk)
{
    const bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool& prev = prevKeys_[vk];
    const bool edge = down && !prev;
    prev = down;
    return edge;
}

// --replay only: F6 pause/resume, F7 step one datagram (while paused), F8 half speed, F9 double speed.
std::string EspOverlay::CopyDiagnostics()
{
    diag::AppContext ctx;
    ctx.version = EspVersionText();
    ctx.agentLog = opt_.exportDir / "esp_agent.log";
    ctx.token = opt_.token;
    ctx.renderer = gfx_.IsGpu() ? "GPU (D3D11 flip swap chain + DirectComposition + Direct2D device context)" : "legacy (DIB + UpdateLayeredWindow)";
    ctx.hudStatus = lastStatus_;
    char b[512];
    std::snprintf(b, sizeof b, "port = %d\nagent hz = %d\ntoken check = %s\nmode = %s\nmotion smoothing = %s\nvsync = %s\nfps cap index = %d\nverbose = %s\n", static_cast<int>(opt_.port),
                  opt_.agentHz, opt_.requireAuth ? "on" : "OFF", replayMode_ ? "replay" : (opt_.demo ? "demo" : "agent"), settings_.smoothing ? "on" : "off",
                  settings_.vsync ? "on" : "off", settings_.fpsCap, opt_.verbose ? "on" : "off");
    ctx.settings = b;
    {
        const auto link = Src().Link();
        char sb[400], seen[32], bad[32];
        if (Src().AcceptedVersion() != 0) std::snprintf(seen, sizeof seen, "v%d", Src().AcceptedVersion()); else std::snprintf(seen, sizeof seen, "none");
        if (Src().UnsupportedVersionSeen() != 0) std::snprintf(bad, sizeof bad, "v%d", Src().UnsupportedVersionSeen()); else std::snprintf(bad, sizeof bad, "none");
        std::snprintf(sb, sizeof sb, "published %llu, rejected %llu (auth %llu), numbered %llu, lost %llu, reordered %llu, duplicate %llu\nagent protocol seen: %s (unsupported seen: %s)",
                      static_cast<unsigned long long>(Src().PacketCount()), static_cast<unsigned long long>(Src().RejectedCount()), static_cast<unsigned long long>(Src().AuthFailures()),
                      static_cast<unsigned long long>(link.numbered), static_cast<unsigned long long>(link.lost), static_cast<unsigned long long>(link.reordered),
                      static_cast<unsigned long long>(link.duplicates), seen, bad);
        ctx.streamStats = sb;
    }
    if (snap_.localValid) ctx.localName = snap_.local.name;
    for (const auto& p : snap_.players) ctx.playerNames.push_back(p.name);
    const std::string report = diag::Collect(ctx);
    if (!clipboard::SetText(report)) return "Could not open the clipboard (another program holds it?). Try again, or run: mcesp --diagnostics report.txt";
    LOG_INFO("Diagnostics report copied to the clipboard (%llu bytes).", static_cast<unsigned long long>(report.size()));
    char note[96];
    std::snprintf(note, sizeof note, "Copied %llu KB to the clipboard (redacted).", static_cast<unsigned long long>((report.size() + 1023) / 1024));
    return note;
}

void EspOverlay::HandleReplayKeys()
{
    if (KeyEdge(VK_F6)) replayDriver_.TogglePause();
    if (KeyEdge(VK_F7)) replayDriver_.RequestStep();
    if (KeyEdge(VK_F8)) replayDriver_.SetSpeed(replayDriver_.Speed() * 0.5);
    if (KeyEdge(VK_F9)) replayDriver_.SetSpeed(replayDriver_.Speed() * 2.0);
    // seeking: [ and ] jump 10 s back / forward (Shift: a minute); , and . go to the previous / next bookmark; B marks the current place
    const bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    if (KeyEdge(VK_OEM_4)) replayDriver_.RequestSeekRelative(shift ? -60.0 : -10.0);
    if (KeyEdge(VK_OEM_6)) replayDriver_.RequestSeekRelative(shift ? 60.0 : 10.0);
    const size_t pos = replayDriver_.Position(); // records published so far: the one on screen is pos - 1
    const size_t cur = pos > 0 ? pos - 1 : 0;
    if (KeyEdge(VK_OEM_COMMA))
        if (const Bookmarks::Mark* m = bookmarks_.Prev(cur)) replayDriver_.RequestSeekIndex(m->index);
    if (KeyEdge(VK_OEM_PERIOD))
        if (const Bookmarks::Mark* m = bookmarks_.Next(cur)) replayDriver_.RequestSeekIndex(m->index);
    if (KeyEdge('B'))
    {
        const std::string label = "mark " + std::to_string(bookmarks_.Size() + 1);
        if (bookmarks_.Add(cur, label))
        {
            std::string err;
            if (!bookmarks_.Save(Bookmarks::PathFor(opt_.replayPath), &err)) LOG_WARN("Replay: bookmarks not saved: %s", err.c_str());
            else LOG_INFO("Replay: bookmark at record %zu", cur);
        }
    }
}

namespace
{
    unsigned HeldMods()
    {
        auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
        return (down(VK_CONTROL) ? hotkeys::kCtrl : 0u) | (down(VK_SHIFT) ? hotkeys::kShift : 0u) | (down(VK_MENU) ? hotkeys::kAlt : 0u) |
            ((down(VK_LWIN) || down(VK_RWIN)) ? hotkeys::kWin : 0u);
    }
    // the key is down and exactly the binding's modifiers are held (Ctrl+Delete is not "Delete")
    bool BindingDown(const hotkeys::Binding& b) { return b.Bound() && (GetAsyncKeyState(b.vk) & 0x8000) != 0 && HeldMods() == b.mods; }
} // namespace

int EspOverlay::Win32Registrar::Register(int id, const hotkeys::Binding& b)
{
    if (!hwnd) return ERROR_INVALID_WINDOW_HANDLE;
    // MOD_NOREPEAT: holding the key fires once. The hotkeys:: modifier bits are the Win32 MOD_* values.
    if (RegisterHotKey(hwnd, id, b.mods | MOD_NOREPEAT, static_cast<UINT>(b.vk))) return 0;
    const DWORD e = GetLastError();
    return e ? static_cast<int>(e) : ERROR_INVALID_PARAMETER;
}

void EspOverlay::Win32Registrar::Unregister(int id)
{
    if (hwnd) UnregisterHotKey(hwnd, id);
}

void EspOverlay::Perform(hotkeys::Action a)
{
    using hotkeys::Action;
    switch (a)
    {
    case Action::ToggleOverlay:
        visible_ = !visible_;
        LOG_INFO("ESP %s", visible_ ? "shown" : "hidden");
        break;
    case Action::OpenConfig:
        if (configOpen_) CloseConfig();
        else OpenConfig();
        break;
    case Action::TogglePlayers: settings_.showPlayers = !settings_.showPlayers; LOG_INFO("Players %s (hotkey)", settings_.showPlayers ? "on" : "off"); settings_.RequestSave(); break;
    case Action::ToggleItems: settings_.showItems = !settings_.showItems; LOG_INFO("Items %s (hotkey)", settings_.showItems ? "on" : "off"); settings_.RequestSave(); break;
    case Action::ToggleTracers: settings_.showTracers = !settings_.showTracers; LOG_INFO("Tracers %s (hotkey)", settings_.showTracers ? "on" : "off"); settings_.RequestSave(); break;
    case Action::ToggleMinimap: settings_.showMinimap = !settings_.showMinimap; LOG_INFO("Minimap %s (hotkey)", settings_.showMinimap ? "on" : "off"); settings_.RequestSave(); break;
    case Action::NextProfile:
    {
        ProfileManager::Refresh();
        const std::string next = ProfileManager::CycleName(ProfileManager::ProfileNames(), ProfileManager::Active(), +1);
        if (!next.empty() && ProfileManager::Activate(next, settings_)) LOG_INFO("Profile '%s' (hotkey)", next.c_str());
        break;
    }
    case Action::CycleHud:
        settings_.hudMode = static_cast<int>(hud::Next(static_cast<hud::Mode>(std::clamp(settings_.hudMode, 0, 2))));
        LOG_INFO("Status text: %s (hotkey)", hud::Name(static_cast<hud::Mode>(settings_.hudMode)));
        settings_.RequestSave();
        break;
    case Action::ToggleGraphs: settings_.showGraphs = !settings_.showGraphs; LOG_INFO("Performance graphs %s (hotkey)", settings_.showGraphs ? "on" : "off"); settings_.RequestSave(); break;
    case Action::ToggleInspector:
        if (replayMode_) LOG_INFO("Inspector: not available while replaying (there is no agent)");
        else if (inspectMode_ == InspectMode::Entity) SetInspect(InspectMode::Off, 0);
        else inspectPick_ = true;
        break;
    case Action::InspectAgent:
        if (replayMode_) LOG_INFO("Inspector: not available while replaying (there is no agent)");
        else SetInspect(inspectMode_ == InspectMode::Agent ? InspectMode::Off : InspectMode::Agent, 0);
        break;
    case Action::ClearDeathMarker: death_.Clear(); LOG_INFO("Death marker cleared (hotkey)"); break;
    case Action::ToggleEntities: settings_.showEntities = !settings_.showEntities; LOG_INFO("Entities %s (hotkey)", settings_.showEntities ? "on" : "off"); settings_.RequestSave(); break;
    case Action::ToggleHostile: ToggleEntityKind(EntityKind::Hostile); break;
    case Action::TogglePassive: ToggleEntityKind(EntityKind::Passive); break;
    case Action::ToggleNeutral: ToggleEntityKind(EntityKind::Neutral); break;
    case Action::ToggleProjectiles: ToggleEntityKind(EntityKind::Projectile); break;
    case Action::ToggleXp: ToggleEntityKind(EntityKind::Xp); break;
    case Action::CycleView:
        settings_.viewMode = (std::clamp(settings_.viewMode, 0, 2) + 1) % 3;
        LOG_INFO("View: %s (hotkey)", settings_.viewMode == 1 ? "Raw" : settings_.viewMode == 2 ? "Both" : "Smoothed");
        settings_.RequestSave();
        break;
    default: break;
    }
}

// A category's own hotkey: flips that category; turning one on while the master switch is off switches it on too (pressing "hostile" means "show me hostiles").
void EspOverlay::ToggleEntityKind(EntityKind k)
{
    bool& on = settings_.entShow[static_cast<int>(k)];
    on = !on;
    if (on) settings_.showEntities = true;
    LOG_INFO("Entities: %s %s (hotkey)", EntityKeysFor(static_cast<int>(k)).show, on ? "on" : "off");
    settings_.RequestSave();
}

EspRenderer::MinimapExtras EspOverlay::MinimapExtrasFor(const std::vector<EntityState>* ents, bool death) const
{
    EspRenderer::MinimapExtras x;
    x.entities = ents;
    x.hasDeath = death;
    if (death) x.death = death_.Marker();
    return x;
}

void EspOverlay::WriteInspectRequest(const std::string& text)
{
    std::string err;
    if (!controlfile::Write(ConfigDir() / controlfile::kFileName, text, &err)) LOG_WARN("Inspector: the control file could not be written: %s", err.c_str());
    inspectWrittenAt_ = Clock::now();
}

void EspOverlay::SetInspect(InspectMode m, uint32_t id)
{
    inspectMode_ = m;
    inspectId_ = id;
    WriteInspectRequest(m == InspectMode::Entity ? controlfile::RequestEntity(id) : m == InspectMode::Agent ? controlfile::RequestAgent() : controlfile::RequestOff());
}

void EspOverlay::ProbeJitter(const Camera& cam, const WorldSnapshot& snap)
{
    double x = 0, y = 0;
    if (renderer_.ProbeNearestPlayer(settings_, cam, snap, x, y)) perfHist_.jitter.Push(x, y);
    else perfHist_.jitter.PushMissing();
}

void EspOverlay::HandleHotkeys(bool focused)
{
    using hotkeys::Action;
    // System hotkeys exist only while the game or the overlay has focus and no key rebind is waiting: a registered key is taken from every
    // program, so it is released the moment focus goes (HotkeyRegistry.h).
    const bool active = focused && !ui_.CapturingKeys();
    hkRegistry_.Sync(settings_.hotkey, active, Clock::now());
    for (const auto& f : hkRegistry_.TakeNewFailures()) LOG_WARN("Hotkey \"%s\": %s", hotkeys::Def(f.action).label, f.text.c_str());
    std::vector<int> events;
    events.swap(hotkeyEvents_);
    if (active)
        for (int id : events)
            if (id >= 0 && id < hotkeys::kActionCount) Perform(hotkeys::ActionAt(id));

    if (!active)
    {
        // nothing acts while unfocused
        exitHolding_ = false;
        // keep edge state fresh so a key held while unfocused does not fire on return
        for (int i = 0; i < hotkeys::kActionCount; ++i) prevDown_[static_cast<size_t>(i)] = BindingDown(settings_.hotkey[static_cast<size_t>(i)]);
        return;
    }
    if (replayMode_) HandleReplayKeys();
    for (int i = 0; i < hotkeys::kActionCount; ++i)
    {
        const hotkeys::ActionDef& d = hotkeys::Def(hotkeys::ActionAt(i));
        if (d.hold) continue;
        if (!hkRegistry_.NeedsPolling(settings_.hotkey, hotkeys::ActionAt(i))) continue; // registered: WM_HOTKEY delivers it
        const bool down = BindingDown(settings_.hotkey[static_cast<size_t>(i)]);
        const bool edge = down && !prevDown_[static_cast<size_t>(i)];
        prevDown_[static_cast<size_t>(i)] = down;
        if (edge) Perform(hotkeys::ActionAt(i));
    }

    const bool exitDown = BindingDown(settings_.hotkey[static_cast<size_t>(Action::HoldExit)]);
    if (exitDown)
    {
        if (!exitHolding_)
        {
            exitHolding_ = true;
            exitHoldStart_ = Clock::now();
        }
        else if (Clock::now() - exitHoldStart_ >= kExitHold)
        {
            LOG_INFO("Exit hotkey held - shutting down.");
            exitflow::Global().Request(exitflow::Reason::Hotkey);
            quit_ = true;
        }
    }
    else
    {
        exitHolding_ = false;
    }
}

// ------------------------------------------------------------------------------------------------ geometry / pacing

bool EspOverlay::GameGeometry(RECT& r) const
{
    if (opt_.demo || opt_.screenOverlay)
    {
        r = RECT{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
        return true;
    }
    HWND mc = sup_.GameWindow();
    if (!mc || !IsWindow(mc) || IsIconic(mc)) return false;
    RECT rc{};
    GetClientRect(mc, &rc);
    POINT p{0, 0};
    ClientToScreen(mc, &p); // client origin in screen space (excludes title bar / borders)
    r = RECT{p.x, p.y, p.x + rc.right, p.y + rc.bottom};
    return rc.right > 16 && rc.bottom > 16;
}

void EspOverlay::Pace(Clock::time_point frameStart)
{
    int cap = presets::FpsCaps[settings_.fpsCap];
    if (cap == 0 && !settings_.vsync) cap = 240; // never spin a core flat out
    if (cap <= 0) return; // unlimited + VSync: DwmFlush already paces us
    const auto target = frameStart + std::chrono::microseconds(1'000'000 / cap);
    for (;;)
    {
        const auto now = Clock::now();
        if (now >= target) break;
        if (target - now > 2ms) Sleep(1);
        else SwitchToThread();
    }
}

// ------------------------------------------------------------------------------------------------ main loop

int EspOverlay::Run()
{
    settings_.Load();
    if (!opt_.profile.empty())
    {
        const std::string name = ProfileManager::Find(opt_.profile);
        if (!name.empty() && ProfileManager::Activate(name, settings_)) LOG_INFO("Started with profile '%s' (--profile).", name.c_str());
        else LOG_WARN("--profile '%s' could not be loaded: %s", opt_.profile.c_str(), ProfileManager::LastError().c_str());
    }
    // the agent rate: the setting (a profile may have changed it) unless --hz was given; what the next injection asks for
    if (!opt_.agentHzFromCli) injector_.SetHz(settings_.agentHz);
    rate_.SetRunning(injector_.Hz());
    lastSeenHz_ = settings_.agentHz;
    gfx_.SetAdapterPreference(opt_.adapter);
    Gfx::SetPreferredFont(settings_.fontFamily); // a theme's font; the fonts are created in Init()
    if (!gfx_.Init(!opt_.legacyGfx))
    {
        LOG_ERROR("Direct2D/DirectWrite initialisation failed.");
        return 1;
    }
    if (!CreateOverlayWindow()) return 1;
    if (gfx_.IsGpu() && !gfx_.Attach(hwnd_))
    {
        // The window was created for the GPU renderer (no redirection bitmap); the legacy one needs a normal
        // layered window, so build it again.
        LOG_WARN("DirectComposition attach failed - falling back to the legacy layered-window renderer.");
        suppressQuit_ = true;
        DestroyWindow(hwnd_);
        suppressQuit_ = false;
        hwnd_ = nullptr;
        if (!gfx_.ForceLegacy() || !CreateOverlayWindow())
        {
            LOG_ERROR("Legacy renderer initialisation failed.");
            return 1;
        }
    }
    LOG_INFO("Renderer: %s", gfx_.IsGpu()
                                 ? "GPU (D3D11 flip swap chain + DirectComposition + Direct2D device context)"
                                 : "legacy (DIB + UpdateLayeredWindow)");
    if (!opt_.recordPath.empty())
    {
        std::string err;
        if (!recorder_.Start(opt_.recordPath, &err))
        {
            LOG_ERROR("--record: %s", err.c_str());
            return 1;
        }
        udp_.SetTap(&recorder_);
    }
    replayMode_ = !opt_.replayPath.empty();
    ui_.SetDiagnosticsHandler([this] { return CopyDiagnostics(); });
    nextLinkLog_ = Clock::now() + std::chrono::seconds(10); // no log line about the link in the first seconds: the counts mean nothing yet
    if (replayMode_)
    {
        std::string err;
        if (!replayPlayer_.Load(opt_.replayPath, &err))
        {
            LOG_ERROR("--replay: %s", err.c_str());
            std::fprintf(stderr, "--replay: %s\n", err.c_str());
            return 1;
        }
        replayPlayer_.SetSpeed(opt_.replaySpeed > 0 ? opt_.replaySpeed : 1.0);
        replayPlayer_.SetLoop(opt_.replayLoop);
        replayIngest_.SetSeqCheck(false); // a looping recording restarts its datagram numbers
        {
            std::vector<std::string> warn;
            if (!bookmarks_.Load(Bookmarks::PathFor(opt_.replayPath), replayPlayer_.Count(), &warn)) LOG_WARN("Replay: the bookmarks file could not be read - starting with none");
            for (const std::string& w : warn) LOG_WARN("Replay bookmarks: %s", w.c_str());
            if (bookmarks_.Size()) LOG_INFO("Replay: %zu bookmark(s)", bookmarks_.Size());
        }
        replayDriver_.Start();
    }
    else if (!opt_.demo)
    {
        udp_.Ingest().SetAuth(opt_.requireAuth, opt_.token);
        if (!opt_.allowVersionMismatch) udp_.Ingest().SetExpectedVersion(kEspVersion);
        else LOG_WARN("Agent version check is OFF (--allow-version-mismatch).");
        if (!opt_.requireAuth) LOG_WARN("Session token check is OFF (--no-auth): any program that can reach 127.0.0.1:%d can feed this overlay.", static_cast<int>(opt_.port));
        if (!udp_.Start())
        {
            // nothing can reach the overlay without its port: stop with the reason and what to do, instead of running blind
            const std::string why = cli::DescribePortError(opt_.port, udp_.LastError());
            LOG_ERROR("Agent data cannot be received: %s", why.c_str());
            std::fprintf(stderr, "%s\n", why.c_str());
            return exitcode::kPortInUse;
        }
    }
    SkinCache::Start(); // friend avatars (background downloads)
    timeBeginPeriod(1); // 1 ms sleep granularity for the frame limiter
    LOG_INFO("Overlay running. Insert = config, Delete = toggle, hold End = exit. %s", opt_.demo ? "(DEMO)" : "");

    while (!quit_)
    {
        if (exitflow::Global().Requested()) // Ctrl+C / console closed / log-off (the handler runs on another thread)
        {
            LOG_INFO("Exiting: %s.", exitflow::Name(exitflow::Global().Why()));
            break;
        }
        const auto frameStart = Clock::now();
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) quit_ = true;
            TranslateMessage(&msg); // generates WM_CHAR for the text fields
            DispatchMessageW(&msg);
        }
        if (quit_) break;

        if (!replayMode_) sup_.Tick();
        CheckSession();
        if (opt_.simulateLoss != 0 && gfx_.IsGpu())
        {
            const bool down = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
            if (down && !f10Down_) gfx_.SimulateLoss(opt_.simulateLoss == 2);
            f10Down_ = down;
        }
        if (gfx_.IsGpu() && gfx_.WantsLegacy()) SwitchToLegacy();
        if (quit_) break;

        RECT r{};
        const bool haveGame = GameGeometry(r);
        const HWND fg = GetForegroundWindow();
        const HWND mc = (opt_.demo || opt_.screenOverlay) ? nullptr : sup_.GameWindow();
        const bool gameFocused = opt_.demo || opt_.screenOverlay || (mc && fg == mc);
        const bool overlayFocused = fg == hwnd_;
        if (closeConfigPending_)
        {
            closeConfigPending_ = false;
            if (configOpen_) CloseConfig();
        }
        HandleHotkeys(gameFocused || overlayFocused);
        settings_.SaveIfDue(frameStart); // debounced: a burst of UI changes is one write

        // User clicked away from the config window (e.g. back into the game): close it so the overlay
        // does not keep swallowing the mouse.
        if (configOpen_ && !overlayFocused && Clock::now() - configOpenedAt_ > 400ms && !opt_.demo && !opt_.
            screenOverlay) CloseConfig();

        const bool active = haveGame && (gameFocused || overlayFocused || configOpen_);
        if (!active)
        {
            SetShown(false);
            TrackGameWindow(false);
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT); // idle cheaply while the game is not visible
            continue;
        }
        SetShown(true);
        TrackGameWindow(true);
        if (opt_.openConfig && !openedAtStart_)
        {
            openedAtStart_ = true;
            OpenConfig();
        }
        RenderFrame(r, gameFocused);
        Pace(frameStart);
    }
    // ---- leaving: one fixed order (Shutdown.h kOrder), each step guarded and timed, so a slow or failing one cannot keep the rest from running ----
    exitflow::Global().Request(exitflow::Reason::WindowClosed); // no-op when a reason was already given
    exitflow::Sequence seq;
    seq.Add("hotkeys", [this] { hkRegistry_.Shutdown(); }); // the keys go back to the system first
    seq.Add("settings", [this] { settings_.Flush(); });
    seq.Add("agent", [this] { sup_.PauseAgent(std::chrono::milliseconds(3000)); }, std::chrono::milliseconds(3500));
    seq.Add("producers", [this]
    {
        replayDriver_.Stop();
        if (!replayMode_)
            if (const std::string link = Src().LinkSummary(); !link.empty()) LOG_INFO("Session end - %s", link.c_str());
        udp_.Stop(); // the producer first, then the recorder (it drains and closes the file)
    });
    seq.Add("recorder", [this] { recorder_.Stop(); });
    seq.Add("skins", [] { SkinCache::Stop(); });
    seq.Add("timer", [] { timeEndPeriod(1); });
    const auto steps = seq.Run();
    LOG_INFO("Shutdown (%s): %s", exitflow::Name(exitflow::Global().Why()), exitflow::Sequence::Summary(steps).c_str());
    LOG_INFO("Overlay stopped.");
    exitflow::Global().MarkDone(); // releases a console-close handler that is waiting for us
    return 0;
}

// ------------------------------------------------------------------------------------------------ frame

// Every loop iteration, drawn frame or not: a different game (closed, restarted, another client) or a restarted agent means nothing from before may be
// drawn or extrapolated, and a hidden overlay must not keep the old world either.
void EspOverlay::CheckSession()
{
    if (opt_.demo || replayMode_) return;
    if (sup_.Generation() != lastGeneration_)
    {
        lastGeneration_ = sup_.Generation();
        ResetSession("the Minecraft process changed");
        rate_.SetRunning(injector_.Hz()); // a new game is injected with the current rate
    }
    const uint64_t sessions = Src().Link().sessions;
    if (sessions != lastSessions_) { lastSessions_ = sessions; ResetSession("the agent restarted"); }
}

// The GPU renderer was lost and could not be recovered (GpuRecovery gave up). The window was made for it (no redirection bitmap), so it has to be built
// again for the legacy layered-window renderer - the same step the start-up fallback takes.
// Every 250 ms while a game window exists: what state it is in (logged when it changes; exclusive fullscreen gets advice, since the overlay may then be
// invisible), and - while the overlay is shown - whether it is still above the game. A topmost game window (GLFW fullscreen) that was re-activated ends up
// above our topmost overlay; re-asserting TOPMOST puts the overlay back on top.
void EspOverlay::TrackGameWindow(bool shown)
{
    if (opt_.demo || opt_.screenOverlay) return;
    const HWND mc = sup_.GameWindow();
    if (!mc) { windowKind_ = -1; return; }
    const auto now = Clock::now();
    if (now - lastWindowCheck_ < 250ms) return;
    lastWindowCheck_ = now;
    const winstate::Facts f = wintrack::Gather(mc);
    const winstate::Kind k = winstate::Classify(f);
    if (static_cast<int>(k) != windowKind_)
    {
        windowKind_ = static_cast<int>(k);
        LOG_INFO("Game window is now: %s (client %dx%d at %d,%d; monitor %dx%d%s%s).", winstate::Name(k), f.client.W(), f.client.H(), f.client.l, f.client.t, f.monitor.W(), f.monitor.H(),
                 f.displayModeChanged ? "; display mode switched" : "", f.notificationState == 3 ? "; Windows reports a D3D full-screen app" : "");
        const std::string advice = winstate::Advice(k);
        if (!advice.empty()) LOG_WARN("%s", advice.c_str());
    }
    if (shown && hwnd_ && winstate::ShouldRaise(true, wintrack::OverlayAbove(hwnd_, mc), now, lastRaise_))
    {
        lastRaise_ = now;
        wintrack::Raise(hwnd_);
        if (++raiseCount_ == 1 || raiseCount_ % 100 == 0)
            LOG_INFO("Overlay was below the game window in the z-order; raised it (%u time(s) so far).", raiseCount_);
    }
}

void EspOverlay::SwitchToLegacy()
{
    LOG_WARN("Switching to the legacy renderer while running: %s", gfx_.LossSummary().c_str());
    const bool wasClickThrough = clickThrough_;
    suppressQuit_ = true;
    DestroyWindow(hwnd_);
    suppressQuit_ = false;
    hwnd_ = nullptr;
    shown_ = false;
    if (!gfx_.ForceLegacy() || !CreateOverlayWindow())
    {
        LOG_ERROR("Legacy renderer initialisation failed after the GPU was lost - exiting.");
        quit_ = true;
        return;
    }
    if (!wasClickThrough) SetClickThrough(false);   // the config window was open
    LOG_INFO("Renderer: legacy (DIB + UpdateLayeredWindow), after a GPU device loss.");
}

// The AgentHz setting changed while the game runs: wait until the slider rests, then re-attach with the new rate (RateApply.h).
void EspOverlay::UpdateAgentRate(Clock::time_point now, bool agentLive)
{
    if (opt_.demo || replayMode_) return;
    if (settings_.agentHz != lastSeenHz_)
    {
        lastSeenHz_ = settings_.agentHz;
        injector_.SetHz(lastSeenHz_); // any injection from now on uses it
        if (agentLive) rate_.Want(lastSeenHz_, now); // a running agent has to be told
        else rate_.SetRunning(lastSeenHz_); // none is running: the next attach asks for it
    }
    switch (sup_.PollRateApply())
    {
    case AgentSupervisor::RateResult::Done:
        rate_.Finished(true, now);
        rate_.MarkShown();
        break;
    case AgentSupervisor::RateResult::Failed: rate_.Finished(false, now); break;
    default: break;
    }
    RateApplier::Query q;
    q.now = now;
    q.canApply = sup_.CanApplyRate() && agentLive;
    q.busy = sup_.Busy();
    if (const int hz = rate_.Poll(q); hz > 0 && sup_.ApplyRate(hz)) rate_.Started(hz);

    char buf[96];
    bool warn = false;
    RateApplier::Describe(rate_.CurrentNote(sup_.CanApplyRate()), rate_.Wanted(), buf, sizeof buf, &warn);
    ui_.SetRateNote(buf, warn);
}

void EspOverlay::ResetSession(const char* why)
{
    LOG_INFO("Session reset (%s): smoothing, snapshot and item state dropped.", why);
    smoother_ = Smoother{};
    snap_ = WorldSnapshot{};
    lastSeq_ = 0;
}

void EspOverlay::RenderFrame(const RECT& r, bool /*gameFocused*/)
{
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (!gfx_.Resize(w, h))
    {
        Sleep(8); // a lost device is retried by GpuRecovery on its own schedule; without this the loop spins at 100% CPU while it waits
        return;
    }
    gfx_.WaitFrame(); // GPU renderer: pace to the compositor here, before sampling any state for this frame
    const auto now = Clock::now();
    const auto cpuStart = now;

    // the ADVANCED tab's smoothing numbers (a session reset builds a new Smoother, so this is checked every frame; it only compares four doubles)
    if (const SmootherTuning tu = tunables::ToSmoother(settings_); !(tu == smoother_.Tuning())) smoother_.SetTuning(tu);

    // ---- 1. newest data -> smoother (the UDP thread only ever swaps a pointer; we never block on it) ----
    if (opt_.demo)
    {
        if (now - lastDemoPush_ >= 50ms)
        {
            lastDemoPush_ = now;
            WorldSnapshot d = demo_.Tick();
            d.seq = ++demoSeq_;
            d.arrived = now;
            smoother_.Push(d);
        }
    }
    else if (auto sp = Src().Latest(); sp && sp->seq != lastSeq_)
    {
        lastSeq_ = sp->seq;
        smoother_.Push(*sp);
    }
    WorldSnapshot& snap = snap_;
    if (smoother_.HasData()) smoother_.PredictInto(now, settings_.smoothing, snap);
    else snap = WorldSnapshot{};
    // a replay that is paused or has finished is not "stale": the data is simply not moving on purpose
    const bool stale = !opt_.demo && !(replayMode_ && (replayDriver_.Paused() || replayDriver_.Finished())) &&
        (Src().LastPacketTime() == Clock::time_point{} || now - Src().LastPacketTime() > 1500ms);

    // ---- 2. camera ----
    // Preferred: the game's own camera as read by the agent - exact position (first or third person), exact
    // angles and the exact current FOV (sprint / speed / underwater effects included).
    // Fallback: reconstructed from the local player's eye + angles with the FOV from the config (see Camera.h).
    Camera cam;
    bool haveCam = false, exactCam = false;
    std::string camInfo = "Camera: waiting for data";
    static const char* const kModes[] = {"", "first person", "third person (behind)", "third person (in front)"};
    if (!stale && snap.camera.valid)
    {
        const CameraState& c = snap.camera;
        cam.eye = c.pos;
        cam.yawDeg = c.yawDeg;
        cam.pitchDeg = c.pitchDeg;
        cam.fovYDeg = c.fovValid ? c.fovDeg : presets::Fovs[settings_.fovIdx];
        haveCam = exactCam = true;
        char b[160];
        if (c.fovValid) std::snprintf(b, sizeof b, "Camera: exact from the game - FOV %.1f, %s", c.fovDeg,
                                      kModes[c.mode]);
        else std::snprintf(b, sizeof b, "Camera: exact pose from the game, FOV from config (%d) - %s",
                           presets::Fovs[settings_.fovIdx], kModes[c.mode]);
        camInfo = b;
    }
    else if (!stale && snap.localValid && snap.local.yawValid && snap.local.pitchValid)
    {
        cam.eye = {snap.local.pos.x, snap.local.pos.y + Camera::kEyeHeight, snap.local.pos.z};
        cam.yawDeg = snap.local.yawDeg;
        cam.pitchDeg = snap.local.pitchDeg;
        cam.fovYDeg = presets::Fovs[settings_.fovIdx];
        haveCam = true;
        camInfo =
            "Camera: reconstructed (player pose + config FOV). Turn your head so the agent finds the game camera.";
    }
    if (haveCam)
    {
        cam.w = w;
        cam.h = h;
        cam.Update();
    }
    ui_.SetCameraInfo(camInfo);
    ui_.SetLive(smoother_.Stats(), h, cam.fovYDeg);
    ui_.SetHotkeyRegistry(&hkRegistry_);
    UpdateAgentRate(now, !stale);

    // ---- 3. draw into the off-screen surface ----
    // While the config window is open the whole surface is given alpha 1/255: invisible, but hit-testable,
    // so clicks outside the panel do not leak through into the game.
    gfx_.SetOpacity(presets::OverlayOpacity[settings_.overlayOpacityIdx]);
    gfx_.SetVSync(settings_.vsync);
    gfx_.Begin(configOpen_ ? Col{0, 0, 0, 1.f / 255.f} : Col{0, 0, 0, 0});
    // the local player's death (DeathTracker.h): watched every frame so a marker set while the option was off is there when it is switched on
    if (visible_)
    {
        const auto secsNow = std::chrono::duration<double>(now.time_since_epoch()).count();
        death_.Update(secsNow, snap.localValid && snap.local.healthValid, snap.local.health, snap.localValid, snap.local.pos);
    }
    const bool showDeath = settings_.showDeath && death_.HasMarker();

    // performance graphs: one value per frame while on, nothing at all while off (the history is dropped when they are switched off)
    const bool graphs = settings_.showGraphs;
    if (graphs)
    {
        if (lastFrameT_ != Clock::time_point{})
            perfHist_.frameMs.Push(std::min(500.f, std::chrono::duration<float, std::milli>(now - lastFrameT_).count()));
        if (smoother_.Stats().samples > 0) perfHist_.ageMs.Push(static_cast<float>(smoother_.Stats().ageNowMs));
    }
    else if (graphsWereOn_) perfHist_.Clear();
    graphsWereOn_ = graphs;
    lastFrameT_ = now;
    if (visible_ && haveCam)
    {
        // View: the smoothed picture (default), the agent's samples as they arrive (Raw, with a camera of their own), or both (the raw ones as
        // magenta outlines under the smoothed picture). Raw falls back to the smoothed picture when the sample has no camera.
        const int view = std::clamp(settings_.viewMode, 0, 2);
        bool haveRaw = false;
        Camera rawCam;
        if (view != 0 && smoother_.HasData())
        {
            rawSnap_ = smoother_.Newest();
            haveRaw = CameraFromSnapshot(rawSnap_, presets::Fovs[settings_.fovIdx], w, h, rawCam);
        }
        if (view == 1 && haveRaw)
        {
            renderer_.DrawWorld(gfx_, settings_, rawCam, rawSnap_);
            renderer_.DrawEntities(gfx_, settings_, rawCam, rawSnap_.entities); // raw: the lists as they came
            if (showDeath) renderer_.DrawDeathMarker(gfx_, settings_, rawCam, death_.Marker(), w, h);
            if (settings_.showMinimap) renderer_.DrawMinimap(gfx_, settings_, rawCam, rawSnap_, w, h, MinimapExtrasFor(&rawSnap_.entities, showDeath));
            if (graphs) ProbeJitter(rawCam, rawSnap_);
        }
        else
        {
            if (view == 2 && haveRaw) renderer_.DrawGhosts(gfx_, settings_, rawCam, rawSnap_);
            renderer_.DrawWorld(gfx_, settings_, cam, snap);
            if (settings_.showEntities)
            {
                // mobs arrive about 10 times a second: followed by id and moved a little ahead of the newest sample (EntityTracker.h)
                const auto secs = [](Clock::time_point t) { return std::chrono::duration<double>(t.time_since_epoch()).count(); };
                entTracker_.Update(snap.listSeq, snap.entities, secs(smoother_.ListArrived()));
                entTracker_.Predict(secs(now), entPredicted_);
                renderer_.DrawEntities(gfx_, settings_, cam, entPredicted_);
            }
            else renderer_.DrawEntities(gfx_, settings_, cam, snap.entities); // off: counts only
            if (showDeath) renderer_.DrawDeathMarker(gfx_, settings_, cam, death_.Marker(), w, h);
            if (settings_.showMinimap)
                renderer_.DrawMinimap(gfx_, settings_, cam, snap, w, h, MinimapExtrasFor(settings_.showEntities ? &entPredicted_ : nullptr, showDeath));
            if (graphs) ProbeJitter(cam, snap);
        }
            {
                // the entity inspector: choose, keep the request alive, show the answer
                const bool rawView = view == 1 && haveRaw;
                const Camera& icam = rawView ? rawCam : cam;
                const std::vector<EntityState>& shownEnts = rawView ? rawSnap_.entities : settings_.showEntities ? entPredicted_ : snap.entities;
                if (inspectPick_)
                {
                    inspectPick_ = false;
                    if (const EntityState* e = renderer_.PickNearestCrosshair(settings_, icam, shownEnts)) SetInspect(InspectMode::Entity, e->id);
                    else LOG_INFO("Inspector: no entity near the crosshair (is \"Show entities\" on, and the category shown?)");
                }
                if (inspectMode_ != InspectMode::Off)
                {
                    if (std::chrono::duration<double>(now - inspectWrittenAt_).count() >= controlfile::kRenewSeconds)
                        WriteInspectRequest(inspectMode_ == InspectMode::Entity ? controlfile::RequestEntity(inspectId_) : controlfile::RequestAgent());
                    EspRenderer::InspectView v;
                    const bool answered = snap.inspect.valid && snap.inspect.id == (inspectMode_ == InspectMode::Entity ? inspectId_ : 0u);
                    if (inspectMode_ == InspectMode::Entity)
                    {
                        for (const EntityState& e : shownEnts)
                            if (e.id == inspectId_) { v.entity = &e; break; }
                        v.title = "Inspect: " + (v.entity && !v.entity->label.empty() ? v.entity->label : std::string("entity")) + "  #" + std::to_string(inspectId_);
                    }
                    else v.title = "Inspect: how the agent found things";
                    v.note = "waiting for the agent (needs wire 6 and the control file option)";
                    if (answered) v.rows = &snap.inspect.rows;
                    renderer_.DrawInspector(gfx_, settings_, icam, w, h, v);
                }
            }
    }

    // HUD (top-left). The text is rebuilt four times a second (ten while the exit key is held), not every frame: the draw calls get the same
    // strings again and again, so Gfx's text-layout cache hits and nothing is allocated per frame (Hud.h).
    ++fpsFrames_;
    if (now - fpsWindowStart_ >= 500ms)
    {
        fps_ = fpsFrames_ / std::chrono::duration<float>(now - fpsWindowStart_).count();
        cpuMs_ = fpsFrames_ > 0 ? cpuAccumMs_ / static_cast<float>(fpsFrames_) : 0.f;
        cpuAccumMs_ = 0;
        fpsFrames_ = 0;
        fpsWindowStart_ = now;
    }
    const hud::Mode hudMode = static_cast<hud::Mode>(std::clamp(settings_.hudMode, 0, 2));
    if (now >= nextHud_ || hudMode != lastHudMode_)
    {
        nextHud_ = now + (exitHolding_ ? 100ms : 250ms);
        lastHudMode_ = hudMode;

        // rates over the time since the last rebuild
        const float winS = std::chrono::duration<float>(now - hudWinStart_).count();
        const auto link = Src().Link();
        if (winS >= 0.2f)
        {
            const uint64_t pk = Src().PacketCount();
            sampleHz_ = static_cast<float>(pk - hudPackets_) / winS;
            const uint64_t dn = link.numbered - hudNumbered_, dl = link.lost - hudLost_;
            lossPct_ = (dn + dl) > 0 ? 100.f * static_cast<float>(dl) / static_cast<float>(dn + dl) : 0.f;
            hudPackets_ = pk;
            hudNumbered_ = link.numbered;
            hudLost_ = link.lost;
            hudWinStart_ = now;
        }

        std::string status = sup_.Status();
        if (const std::string prob = Src().ProtocolProblem(now); !prob.empty() && !replayMode_) status = prob;
        if (elog::Enabled(elog::Level::Debug) && now >= nextDebugLog_)
        {
            nextDebugLog_ = now + std::chrono::seconds(5);
            LOG_DEBUG("stream: %llu snapshots published, %llu datagrams rejected (%llu auth), numbered %llu / lost %llu / late %llu / dup %llu",
                      static_cast<unsigned long long>(Src().PacketCount()), static_cast<unsigned long long>(Src().RejectedCount()), static_cast<unsigned long long>(Src().AuthFailures()),
                      static_cast<unsigned long long>(link.numbered), static_cast<unsigned long long>(link.lost), static_cast<unsigned long long>(link.reordered),
                      static_cast<unsigned long long>(link.duplicates));
        }
        std::string linkText;
        if (!replayMode_)
        {
            linkText = Src().LinkSummary();
            if (!linkText.empty() && now >= nextLinkLog_ && linkText != lastLinkLog_)
            {
                LOG_WARN("%s", linkText.c_str());
                lastLinkLog_ = linkText;
                nextLinkLog_ = now + std::chrono::seconds(10);
            }
        }
        char replayText[160] = "";
        if (replayMode_)
        {
            std::snprintf(replayText, sizeof replayText, "REPLAY %llu/%llu  %.2gx%s", static_cast<unsigned long long>(replayDriver_.Position()),
                          static_cast<unsigned long long>(replayPlayer_.Count()), replayDriver_.Speed(),
                          replayDriver_.Paused() ? "  PAUSED (F7 step)" : (replayDriver_.Finished() ? "  END" : ""));
        }

        const SmootherStats& st = smoother_.Stats();
        hud::Facts f;
        f.visible = visible_;
        f.demo = opt_.demo;
        f.version = kEspVersion;
        f.replay = replayMode_;
        f.view = std::clamp(settings_.viewMode, 0, 2);
        f.gpu = gfx_.IsGpu();
        f.fps = fps_;
        f.cpuMs = cpuMs_;
        f.exiting = exitHolding_;
        f.exitLeftS = 3.f - std::chrono::duration<float>(now - exitHoldStart_).count();
        f.agentLive = !stale || replayMode_;
        f.haveCam = haveCam;
        f.sampleHz = sampleHz_;
        f.ageMs = st.samples > 0 || st.ageMs > 0 ? static_cast<float>(st.ageMs) : -1.f;
        f.jitterMs = snap.hasSampleTime && st.jitterMs > 0 ? static_cast<float>(st.jitterMs) : -1.f;
        f.lossPct = lossPct_;
        f.lostTotal = link.lost;
        f.reorderedTotal = link.reordered;
        f.predictionErrPx = st.samples >= 5 ? static_cast<float>(tunables::AngleToPx(st.camAngErrDeg, h, cam.fovYDeg)) : -1.f;
        f.cam = !haveCam ? hud::Cam::None : !exactCam ? hud::Cam::Reconstructed : snap.camera.mode == 1 ? hud::Cam::Exact : hud::Cam::ExactThirdPerson;
        f.status = replayMode_ ? std::string_view(replayText) : std::string_view(status);
        f.link = linkText;
        f.snapStatus = snap.status;
        f.recording = recorder_.Active();
        f.recorded = recorder_.Recorded();
        f.dropped = recorder_.Dropped();
        {
            const perf::CacheCounters& cc = gfx_.TextCache();
            f.perfValid = true;
            f.cacheHitPct = perf::HitRatePct(cachePrev_, cc);
            f.cacheClears = cc.clears;
            f.labelsDropped = renderer_.LabelsDropped();
            f.itemsShown = renderer_.ItemsShown();
            f.entShown = settings_.showEntities ? renderer_.EntitiesShown() : -1;
            f.entSeen = renderer_.EntitiesSeen();
            f.itemsFiltered = renderer_.ItemsFiltered();
            cachePrev_ = cc;
        }
        hudText_.Build(hudMode, f);
        if (graphs)
        {
            const uint64_t bytes = Src().BytesTotal(), count = Src().PacketCount();
            if (lastWireT_ != Clock::time_point{} && bytes >= lastWireBytes_ && count >= lastWireCount_)
                perfHist_.PushWire(std::chrono::duration<double>(now - lastWireT_).count(), bytes - lastWireBytes_, count - lastWireCount_);
            lastWireT_ = now;
            lastWireBytes_ = bytes;
            lastWireCount_ = count;
            for (int k = 0; k < kEntityKindCount; ++k) perfHist_.entKind[k] = renderer_.EntityKindShown(k);
            perfHist_.entSeen = renderer_.EntitiesSeen();
            perfHist_.Refresh();
        }
        else lastWireT_ = Clock::time_point{};        lastStatus_ = status + (linkText.empty() ? std::string() : "  |  " + linkText); // for the diagnostics report
    }
    static const Col kHudMain{0.80f, 0.85f, 1.f, 0.95f}, kHudDim{0.62f, 0.67f, 0.80f, 0.9f}, kHudAlert{1.f, 0.6f, 0.4f, 1.f};
    for (int i = 0; i < hudText_.Lines(); ++i)
    {
        if (exitHolding_ && i == 0) gfx_.Text(hudText_.Line(i), 10, 8, Font::Ui, Col{1.f, 0.45f, 0.35f, 1.f}, true);
        else if (i == 0) gfx_.Text(hudText_.Line(i), 10, 8, Font::Ui, kHudMain, true);
        else gfx_.Text(hudText_.Line(i), 10, 8.f + 18.f * static_cast<float>(i), Font::UiSmall, hudText_.Alert(i) ? kHudAlert : kHudDim, true);
    }
    if (hudMode != hud::Mode::Off)
    {
        static const std::string kNoCamera = "camera unavailable: the agent could not find the look-vector method (see esp_layout.json)";
        static const std::string kNoPlayers = "no other players in range";
        const float extraY = 8.f + 18.f * static_cast<float>(std::max(hudText_.Lines(), 1));
        if (!opt_.demo && !stale && snap.localValid && !haveCam) gfx_.Text(kNoCamera, 10, extraY, Font::UiSmall, Col{1.f, 0.6f, 0.4f, 1.f}, true);
        if (haveCam && visible_ && snap.players.empty() && !opt_.demo) gfx_.Text(kNoPlayers, 10, extraY, Font::UiSmall, Col{0.55f, 0.6f, 0.72f, 0.8f}, true);
    }

    if (graphs && !(visible_ && haveCam)) perfHist_.jitter.PushMissing(); // nothing was drawn: the chain of frames is broken
    if (graphs && visible_) renderer_.DrawPerfPanel(gfx_, h, perfHist_, &settings_);
    if (replayMode_ && visible_ && replayPlayer_.Count() > 0)
    {
        float marks[Bookmarks::kMax];
        const int nMarks = static_cast<int>(std::min<size_t>(bookmarks_.Size(), Bookmarks::kMax));
        const double total = static_cast<double>(replayPlayer_.DurationNs());
        for (int i = 0; i < nMarks; ++i) marks[i] = total > 0 ? static_cast<float>(static_cast<double>(replayPlayer_.TimeNsOf(bookmarks_.At(static_cast<size_t>(i)).index)) / total) : 0.f;
        EspRenderer::ReplayBar bar;
        bar.elapsedSec = replayDriver_.PlayheadNs() / 1e9;
        bar.totalSec = total / 1e9;
        bar.speed = replayDriver_.Speed();
        bar.paused = replayDriver_.Paused();
        bar.marks = marks;
        bar.nMarks = nMarks;
        renderer_.DrawReplayBar(gfx_, w, h, bar);
    }

    if (configOpen_)
    {
        UiInput in = pend_;
        in.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        in.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        in.alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
        in.win = ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000) != 0;
        pend_.pressed = pend_.released = pend_.rpressed = false; // edges are one-frame events
        pend_.wheel = 0;
        pend_.chars.clear();
        pend_.keys.clear();
        ui_.Draw(gfx_, in, w, h);
        if (ui_.TakeCloseRequest()) closeConfigPending_ = true; // Esc with nothing waiting for input; closed at the top of the next loop pass
    }

    if (!gfx_.End()) return; // render target lost; Resize() rebuilds it next frame
    gfx_.Present(hwnd_, r.left, r.top, presets::OverlayOpacity[settings_.overlayOpacityIdx]);
    const float cpuThis = std::chrono::duration<float, std::milli>(Clock::now() - cpuStart).count();
    cpuAccumMs_ += cpuThis;
    if (graphs) perfHist_.cpuMs.Push(cpuThis);
    // Legacy renderer: UpdateLayeredWindow has no swap interval, so wait for the compositor's next pass. The GPU
    // renderer is paced by Present() + the swap chain's frame-latency waitable object (Gfx::WaitFrame).
    if (settings_.vsync && !gfx_.IsGpu()) DwmFlush();
}
