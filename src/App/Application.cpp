#include "Application.h"
#include "OnExit.h"
#include "Render/Resources/AssetProvider.h"
#include "UI/Hud/Watermark/WatermarkPreview.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <algorithm>
#include <filesystem>
#include <iterator>
#include <stdexcept>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

LRESULT CALLBACK CApplication::Message(HWND hWindow, UINT uMessage, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWindow, uMessage, wParam, lParam))
        return TRUE;

    switch (uMessage)
    {
    case WM_ERASEBKGND:
        return TRUE;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize = {820, 640};

        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);

        return 0;
    case WM_DPICHANGED:
    {
        auto pBounds = reinterpret_cast<RECT *>(lParam);

        SetWindowPos(hWindow, nullptr, pBounds->left, pBounds->top, pBounds->right - pBounds->left, pBounds->bottom - pBounds->top, SWP_NOZORDER | SWP_NOACTIVATE);

        return 0;
    }
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;

        break;
    }

    return DefWindowProcW(hWindow, uMessage, wParam, lParam);
}

void CApplication::RunFrames(HWND hWindow, CPreviewSession &oSession)
{
    for (;;)
    {
        MSG oMessage{};

        while (PeekMessageW(&oMessage, nullptr, 0, 0, PM_REMOVE))
        {
            if (oMessage.message == WM_QUIT)
                return;

            TranslateMessage(&oMessage);
            DispatchMessageW(&oMessage);
        }

        if (IsIconic(hWindow))
        {
            WaitMessage();
            continue;
        }

        ImGui_ImplDX11_NewFrame();

        // Win32 reads the last frame's cursor before ImGui::NewFrame resets it.
        // Keep the system arrow over buttons and drag handles, and the I-beam over text.
        const bool bFocused = GetFocus() == hWindow;

        if (!bFocused || ImGui::GetMouseCursor() != ImGuiMouseCursor_TextInput)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Arrow);

        ImGui_ImplWin32_NewFrame();

        if (!oSession.Frame(static_cast<float>(GetDpiForWindow(hWindow)), bFocused) || GetFocus() != hWindow)
            MsgWaitForMultipleObjectsEx(0, nullptr, 72, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
}

int CApplication::RunWindow(HINSTANCE hInstance) const
{
    wchar_t wszExecutablePath[32768]{};
    const DWORD dwPathLength = GetModuleFileNameW(nullptr, wszExecutablePath, std::size(wszExecutablePath));

    if (!dwPathLength || dwPathLength >= std::size(wszExecutablePath))
        throw std::runtime_error("Application path unavailable");

    auto pConfig = std::make_shared<CConfig>();

    pConfig->Load(std::filesystem::path(wszExecutablePath).parent_path() / "Hexsync.dat");

    // Both the renderer's catalog and ImGui's font atlas borrow provider bytes.
    // Keep the provider fixed until both have been destroyed.
    const CAssetProviderScope oAssets;

    IMGUI_CHECKVERSION();

    auto *pPreviousContext = ImGui::GetCurrentContext();
    auto *pContext = ImGui::CreateContext();

    ImGui::SetCurrentContext(pContext);

    const auto fnRestoreContext = [=]
    {
        ImGui::DestroyContext(pContext);
        ImGui::SetCurrentContext(pPreviousContext);
    };

    const COnExit oRestoreContext(fnRestoreContext);

    ImGui_ImplWin32_EnableDpiAwareness();

    static constexpr wchar_t wszWindowClass[] = L"HexsyncWin32";
    WNDCLASSW oWindowClass{};

    oWindowClass.hInstance = hInstance;
    oWindowClass.lpfnWndProc = Message;
    oWindowClass.lpszClassName = wszWindowClass;
    oWindowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    oWindowClass.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(1));

    if (!RegisterClassW(&oWindowClass))
        throw std::runtime_error("Window registration failed");

    const auto fnUnregisterClass = [hInstance]
    {
        UnregisterClassW(wszWindowClass, hInstance);
    };

    const COnExit oUnregisterClass(fnUnregisterClass);

    RECT oWorkArea{};

    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &oWorkArea, 0))
        throw std::runtime_error("Window work area unavailable");

    int iWidth = std::min(1936L, oWorkArea.right - oWorkArea.left);
    int iHeight = std::min(1119L, oWorkArea.bottom - oWorkArea.top);
    int iX = (oWorkArea.right + oWorkArea.left - iWidth) / 2, iY = (oWorkArea.bottom + oWorkArea.top - iHeight) / 2;

    HWND hWindow = CreateWindowExW(0, wszWindowClass, L"Hexsync", WS_OVERLAPPEDWINDOW, iX, iY, iWidth, iHeight, nullptr, nullptr, hInstance, nullptr);

    if (!hWindow)
        throw std::runtime_error("Window creation failed");

    const auto fnDestroyWindow = [hWindow]
    {
        DestroyWindow(hWindow);
    };

    const COnExit oDestroyWindow(fnDestroyWindow);

    if (!ImGui_ImplWin32_Init(hWindow))
        throw std::runtime_error("Win32 backend initialization failed");

    const auto fnShutdownPlatform = []
    {
        ImGui_ImplWin32_Shutdown();
    };

    const COnExit oShutdownPlatform(fnShutdownPlatform);

    auto &oImGuiIO = ImGui::GetIO();

    // Use Windows pointer assets from the user's cursor scheme.
    oImGuiIO.MouseDrawCursor = false;
    oImGuiIO.IniFilename = nullptr;
    oImGuiIO.LogFilename = nullptr;
    oImGuiIO.ConfigWindowsMoveFromTitleBarOnly = true;

    auto pGraphics = std::make_shared<CGraphics>();

    pGraphics->Init(hWindow);

    if (!ImGui_ImplDX11_Init(pGraphics->pDevice.Get(), pGraphics->pContext.Get()))
        throw std::runtime_error("D3D11 backend initialization failed");

    const auto fnShutdownRenderer = []
    {
        ImGui_ImplDX11_Shutdown();
    };

    const COnExit oShutdownRenderer(fnShutdownRenderer);

    // The session closes and releases the menu before the renderer, platform
    // backend, window, ImGui context, provider scope and COM are unwound.
    auto oSession = CreateSession(pConfig, pGraphics);

    ShowWindow(hWindow, SW_SHOW);
    UpdateWindow(hWindow);
    RunFrames(hWindow, oSession);

    if (!oSession.Close())
    {
        const bool bChinese = pConfig->Number("$Language") != 0;
        const wchar_t *pSaveWarning =
            bChinese ? L"未能保存全部设置到 Hexsync.dat。" : L"Could not save all settings to Hexsync.dat.";

        if (pConfig->ReadOnly())
            pSaveWarning = bChinese ? L"无法读取 Hexsync.dat，已保留原文件。更改未保存。"
                                    : L"Hexsync.dat could not be read. The original file was preserved. Changes were not saved.";

        MessageBoxW(hWindow, pSaveWarning, L"Hexsync", MB_ICONWARNING);

        return 1;
    }

    return 0;
}

int CApplication::Run(HINSTANCE hInstance, std::wstring_view wsArguments) const noexcept
{
    const auto ePreviousScene = CWatermarkPreview::eDemo;

    const auto fnRestoreScene = [ePreviousScene]
    {
        CWatermarkPreview::eDemo = ePreviousScene;
    };

    const COnExit oRestoreScene(fnRestoreScene);

    if (wsArguments == L"--preview-lobby")
        CWatermarkPreview::eDemo = CWatermarkPreview::Lobby;

    if (wsArguments == L"--preview-server")
        CWatermarkPreview::eDemo = CWatermarkPreview::Server;

    if (wsArguments == L"--preview-alerts")
        CWatermarkPreview::eDemo = CWatermarkPreview::All;

    try
    {
        if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
            throw std::runtime_error("Could not initialize COM");

        const auto fnUninitializeCom = []
        {
            CoUninitialize();
        };

        const COnExit oUninitializeCom(fnUninitializeCom);

        return RunWindow(hInstance);
    }
    catch (const std::exception &oError)
    {
        MessageBoxA(nullptr, oError.what(), "Hexsync", MB_ICONERROR);
    }
    catch (...)
    {
        MessageBoxW(nullptr, L"Unexpected preview error", L"Hexsync", MB_ICONERROR);
    }

    return 1;
}
