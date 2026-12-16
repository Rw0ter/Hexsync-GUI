#include "Backdrop.h"
#include "UI/Menu.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <chrono>
#include <filesystem>
#include <windowsx.h>
namespace fs = std::filesystem;
namespace Ui = ImGui;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
static HWND InspectorWindow = nullptr, CardWindow = nullptr;
static constexpr wchar_t WindowClassName[] = L"HexsyncWin32";

static HWND CreateHexsyncPopup(HINSTANCE instance, HWND owner, const wchar_t *title, DWORD flags, POINT origin = {}, SIZE size = {428, 123})
{
    DWORD style = WS_EX_NOREDIRECTIONBITMAP | flags;
    return CreateWindowExW(style, WindowClassName, title, WS_POPUP, origin.x, origin.y, size.cx, size.cy, owner, nullptr, instance, nullptr);
}

static float MenuScale(const CMenu &menu, UINT dpi, const RECT &area)
{
    float width = (area.right - area.left) / 1040.f;
    float height = (area.bottom - area.top) / 806.f;
    return std::min({menu.Scale(float(dpi)), width, height});
}

class CPopupArea
{
    vector<RECT> Last;

  public:
    void Adjust(HWND hwnd, const shared_ptr<CMenu> &menu, float scale, RECT area)
    {
        RECT current{};
        GetWindowRect(hwnd, &current);
        LONG width = lroundf(1040 * scale), height = lroundf(806 * scale);
        float maxWidth = (area.right - current.left) / scale - 26;
        float maxHeight = (area.bottom - current.top) / scale - 26;
        menu->PopupLimit = {std::max(1000.f, maxWidth), std::max(766.f, maxHeight)};
        auto next = menu->PopupRegion();
        if (Last.empty() && next.empty()) return;
        next.insert(next.begin(), RECT{0, 0, width, height});
        auto sameBounds = [](const RECT &a, const RECT &b) { return EqualRect(&a, &b) != 0; };
        if (Last.size() == next.size() && std::ranges::equal(Last, next, sameBounds)) return;
        HRGN region = CreateRectRgn(0, 0, width, height);
        for (auto &b : next)
        {
            auto part = CreateRectRgnIndirect(&b);
            CombineRgn(region, region, part, RGN_OR);
            DeleteObject(part);
            width = std::max(width, b.right);
            height = std::max(height, b.bottom);
        }
        SetWindowPos(hwnd, nullptr, 0, 0, width, height, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
        if (next.size() == 1)
        {
            DeleteObject(region);
            SetWindowRgn(hwnd, nullptr, TRUE);
            Last.clear();
        }
        else
        {
            if (!SetWindowRgn(hwnd, region, TRUE)) DeleteObject(region);
            Last = std::move(next);
        }
    }
};
static LRESULT CALLBACK Message(HWND window, UINT msg, WPARAM w, LPARAM l)
{
    if (window == CardWindow)
    {
        if (msg == WM_NCHITTEST) return HTTRANSPARENT;
        if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        return DefWindowProcW(window, msg, w, l);
    }
    if (ImGui_ImplWin32_WndProcHandler(window, msg, w, l)) return TRUE;
    switch (msg)
    {
    case WM_ERASEBKGND:
        return TRUE;
    case WM_NCHITTEST: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(window, &p);
        if (CMenu::Mark()->CanMove(p.x, p.y)) return HTCAPTION;
        break;
    }
    case WM_CLOSE:
        if (window == InspectorWindow)
        {
            CMenu::Mark()->ExitPreview();
            return 0;
        }
        PostQuitMessage(0);
        return 0;
    case WM_DPICHANGED: {
        auto area = reinterpret_cast<RECT *>(l);
        SetWindowPos(window, nullptr, area->left, area->top, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER);
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((w & 0xfff0) == SC_KEYMENU) return 0;
        break;
    }
    return DefWindowProcW(window, msg, w, l);
}
static void Position(HWND hwnd, bool bSmall, float scale, const RECT &area, RECT &saved)
{
    int w = int(std::round((bSmall ? 428 : 1040) * scale)), h = int(std::round((bSmall ? 123 : 806) * scale));
    int x = bSmall ? area.right - w - 6 : saved.left, y = bSmall ? area.top + 5 : saved.top;
    SetWindowPos(hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}
static void DrawCard(CGraphics &card, const CMenu &menu)
{
    card.Resize(int(menu.CardSize.x), int(menu.CardSize.y));
    ImDrawData data;
    data.Valid = true;
    data.DisplaySize = menu.CardSize;
    data.FramebufferScale = {1, 1};
    data.AddDrawList(menu.ItemDraw.get());
    card.Draw(&data);
}

static int Run(HINSTANCE instance, const fs::path &dir)
{
    auto menu = CMenu::Mark();
    auto cfg = CConfig::Mark();
    auto graphics = std::make_shared<CGraphics>();
    cfg->Load(dir / "Hexsync.dat");
    RECT area{}, saved{};
    Ui::CreateContext();
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = Message;
    wc.lpszClassName = WindowClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    if (!RegisterClassW(&wc)) throw std::runtime_error("Window registration failed");
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    float scale = MenuScale(*menu, GetDpiForSystem(), area);
    saved.left = (area.right + area.left - int(1040 * scale)) / 2;
    saved.top = (area.bottom + area.top - int(806 * scale)) / 2;
    HWND window = CreateHexsyncPopup(instance, nullptr, L"Hexsync", WS_EX_APPWINDOW, {saved.left, saved.top});
    if (!window) throw std::runtime_error("Window creation failed");
    Position(window, true, scale, area, saved);
    ImGui_ImplWin32_Init(window);
    auto &io = Ui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigWindowsMoveFromTitleBarOnly = true;
    graphics->Init(window);
    ImGui_ImplDX11_Init(graphics->pDevice.Get(), graphics->pContext.Get());
    menu->Init(graphics);
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    CGraphics second, card;
    CPopupArea popups;
    auto updateCard = [&]() {
        if (!menu->CardSize.x)
        {
            if (CardWindow && IsWindowVisible(CardWindow)) ShowWindow(CardWindow, SW_HIDE);
            return;
        }
        if (!CardWindow)
        {
            constexpr DWORD flags = WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT;
            CardWindow = CreateHexsyncPopup(instance, window, L"Hexsync Item", flags, {}, {10, 10});
            if (!CardWindow) throw std::runtime_error("Item card window");
            card.Init(CardWindow, graphics.get());
        }
        POINT origin{};
        ClientToScreen(window, &origin);
        auto pos = menu->CardPosition(origin, area);
        DrawCard(card, *menu);
        card.Present(0);
        SetWindowPos(CardWindow, HWND_TOP, pos.left, pos.top, card.iWidth, card.iHeight, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    };
    CBackdrop backdrop;
    bool large = false;
    float zoom = scale;
    auto display = [&](bool open) {
        if (!InspectorWindow)
        {
            InspectorWindow = CreateHexsyncPopup(instance, window, L"Hexsync Preview", 0);
            if (!InspectorWindow) throw std::runtime_error("Could not open preview window");
            second.Init(InspectorWindow, graphics.get());
        }
        ImGui_ImplWin32_Shutdown();
        graphics->ExchangeTarget(second);
        menu->SetInspectorOpen(open);
        HWND target = open ? InspectorWindow : window;
        ImGui_ImplWin32_Init(target);
        if (open)
        {
            MONITORINFO screen{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &screen);
            auto r = screen.rcMonitor;
            int w = r.right - r.left - 80, h = r.bottom - r.top - 80;
            zoom = std::min({1.f, w / 1040.f, h / 806.f});
            SetWindowPos(target, HWND_TOP, r.left + 40, r.top + 40, w, h, SWP_SHOWWINDOW);
            EnableWindow(window, FALSE);
        }
        else
        {
            EnableWindow(window, TRUE);
            ShowWindow(InspectorWindow, SW_HIDE);
        }
        SetForegroundWindow(target);
        SetFocus(target);
        large = open;
    };
    auto start = std::chrono::steady_clock::now();
    float last = 0;
    bool bSmall = true;
    while (!menu->bQuit)
    {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) menu->bQuit = true;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (menu->bQuit) break;
        if (large != (menu->CurrentLayer() == Inspector)) display(!large);
        auto active = large ? InspectorWindow : window;
        if (IsIconic(active))
        {
            WaitMessage();
            continue;
        }
        float now = std::chrono::duration<float>(std::chrono::steady_clock::now() - start).count();
        bool splash = now < 1.9f;
        if (!large && !bSmall)
        {
            MONITORINFO monitor{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor);
            area = monitor.rcWork;
            float next = MenuScale(*menu, GetDpiForWindow(window), area);
            if (fabsf(next - scale) > .0001f)
            {
                GetWindowRect(window, &saved);
                int w = int(roundf(1040 * next)), h = int(roundf(806 * next));
                saved.left = clamp((saved.left + saved.right - w) / 2, area.left, area.right - w);
                saved.top = clamp((saved.top + saved.bottom - h) / 2, area.top, area.bottom - h);
                scale = next;
                Position(window, false, scale, area, saved);
            }
        }
        if (!large && !bSmall) popups.Adjust(window, menu, scale, area);
        if (!large && bSmall != (splash || menu->bHidden))
        {
            if (!bSmall) GetWindowRect(window, &saved);
            bSmall = !bSmall;
            Position(window, bSmall, scale, area, saved);
        }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        graphics->Resize((int)io.DisplaySize.x, (int)io.DisplaySize.y);
        if (!large)
        {
            int width = bSmall ? graphics->iWidth : int(roundf(1040 * scale));
            int height = bSmall ? graphics->iHeight : int(roundf(806 * scale));
            backdrop.Update(window, width, height, scale, bSmall);
        }
        Ui::NewFrame();
        menu->Render(large ? zoom : scale, GetFocus() == active, splash ? std::min(10.f, floorf(now * 6)) : -1);
        Ui::Render();
        graphics->Draw();
        graphics->Present();
        updateCard();
        if (menu->bMinimize)
        {
            ShowWindow(window, SW_MINIMIZE);
            menu->bMinimize = false;
        }
        if (now - last > 1.5f)
        {
            cfg->Flush();
            last = now;
        }
        if (GetFocus() != active) MsgWaitForMultipleObjectsEx(0, nullptr, 72, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
    menu->ExitPreview();
    cfg->Flush();
    menu->ItemDraw.reset();
    if (CardWindow) DestroyWindow(CardWindow);
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    Ui::DestroyContext();
    if (InspectorWindow) DestroyWindow(InspectorWindow);
    DestroyWindow(window);
    return 0;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int)
{
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int result = 1;
    try
    {
        if (FAILED(initialized)) throw std::runtime_error("Could not initialize COM");
        wchar_t file[32768]{};
        if (!GetModuleFileNameW(nullptr, file, 32768)) throw std::runtime_error("Application path unavailable");
        result = Run(instance, fs::path(file).parent_path());
    }
    catch (const std::exception &e)
    {
        MessageBoxA(nullptr, e.what(), "Hexsync", MB_ICONERROR);
    }
    if (SUCCEEDED(initialized)) CoUninitialize();
    return result;
}
