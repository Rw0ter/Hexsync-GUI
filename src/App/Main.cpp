#include "Backdrop.h"
#include "UI/Menu.h"
#include "UI/WatermarkPreview.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <chrono>
#include <filesystem>
namespace fs = std::filesystem;
namespace Ui = ImGui;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
static constexpr wchar_t WindowClassName[] = L"HexsyncWin32";

static LRESULT CALLBACK Message(HWND window, UINT msg, WPARAM w, LPARAM l)
{
    if (ImGui_ImplWin32_WndProcHandler(window, msg, w, l)) return TRUE;
    switch (msg)
    {
    case WM_ERASEBKGND:
        return TRUE;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO *>(l)->ptMinTrackSize = {820, 640};
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    case WM_DPICHANGED: {
        auto r = reinterpret_cast<RECT *>(l);
        SetWindowPos(window, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((w & 0xfff0) == SC_KEYMENU) return 0;
        break;
    }
    return DefWindowProcW(window, msg, w, l);
}

struct RuntimeCleanup
{
    HINSTANCE instance = nullptr;
    HWND window = nullptr;
    CMenu *menu = nullptr;
    CConfig *config = nullptr;
    bool context = false;
    bool windowBackend = false;
    bool dx11Backend = false;
    bool classRegistered = false;

    ~RuntimeCleanup() noexcept
    {
        if (menu)
            menu->ExitPreview();
        if (config)
        {
            try
            {
                config->Flush();
            }
            catch (...)
            {
            }
        }
        if (dx11Backend) ImGui_ImplDX11_Shutdown();
        if (windowBackend) ImGui_ImplWin32_Shutdown();
        if (context) Ui::DestroyContext();
        if (window) DestroyWindow(window);
        if (classRegistered) UnregisterClassW(WindowClassName, instance);
    }
};

static int Run(HINSTANCE instance, const fs::path &dir)
{
    auto menu = CMenu::Mark();
    auto cfg = CConfig::Mark();
    RuntimeCleanup cleanup{instance, nullptr, menu.get(), cfg.get()};
    auto graphics = std::make_shared<CGraphics>();
    cfg->Load(dir / "Hexsync.dat");
    RECT area{};
    Ui::CreateContext();
    cleanup.context = true;
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = Message;
    wc.lpszClassName = WindowClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    if (!RegisterClassW(&wc)) throw std::runtime_error("Window registration failed");
    cleanup.classRegistered = true;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int width = std::min(1936L, area.right - area.left);
    int height = std::min(1119L, area.bottom - area.top);
    int x = (area.right + area.left - width) / 2, y = (area.bottom + area.top - height) / 2;
    HWND window = CreateWindowExW(0, WindowClassName, L"Hexsync", WS_OVERLAPPEDWINDOW, x, y, width, height, nullptr, nullptr, instance, nullptr);
    if (!window) throw std::runtime_error("Window creation failed");
    cleanup.window = window;
    if (!ImGui_ImplWin32_Init(window)) throw std::runtime_error("Win32 backend initialization failed");
    cleanup.windowBackend = true;
    auto &io = Ui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigWindowsMoveFromTitleBarOnly = true;
    graphics->Init(window);
    if (!ImGui_ImplDX11_Init(graphics->pDevice.Get(), graphics->pContext.Get()))
        throw std::runtime_error("D3D11 backend initialization failed");
    cleanup.dx11Backend = true;
    menu->Init(graphics);
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    auto last = std::chrono::steady_clock::now();
    bool quit = false;
    while (!quit)
    {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) quit = true;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (quit) break;
        if (IsIconic(window))
        {
            WaitMessage();
            continue;
        }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        graphics->Resize((int)io.DisplaySize.x, (int)io.DisplaySize.y);
        Ui::NewFrame();
        auto scale = std::min({menu->Scale(float(GetDpiForWindow(window))), io.DisplaySize.x / 1310, io.DisplaySize.y / 862});
        DrawBackdrop(*graphics, io.DisplaySize);
        menu->Render(scale, GetFocus() == window);
        Ui::Render();
        graphics->Draw();
        graphics->Present();
        auto now = std::chrono::steady_clock::now();
        if (now - last > std::chrono::milliseconds(1500))
        {
            cfg->Flush();
            last = now;
        }
        if (GetFocus() != window) MsgWaitForMultipleObjectsEx(0, nullptr, 72, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR arguments, int)
{
    const std::wstring_view scenario(arguments ? arguments : L"");
    if (scenario == L"--preview-lobby") WatermarkPreview::demo = WatermarkPreview::Lobby;
    if (scenario == L"--preview-server") WatermarkPreview::demo = WatermarkPreview::Server;
    if (scenario == L"--preview-alerts") WatermarkPreview::demo = WatermarkPreview::All;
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
