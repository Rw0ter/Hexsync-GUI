#pragma once

#include "UI/Menu/Menu.h"
#include <chrono>
#include <memory>
#include <string_view>
#include <windows.h>

// The host owns the current ImGui context and platform backends. Keep its
// AssetProviderScope alive through destruction of the renderer and font atlas.
class CPreviewSession final
{
    friend class CApplication;
    ImGuiContext *const pContext;
    const std::shared_ptr<CConfig> pConfig;
    const std::shared_ptr<CGraphics> pGraphics;
    CMenu oMenu;
    std::chrono::steady_clock::time_point tLastFlush;
    bool bClosed = false;
    bool bSaved = false;

    CPreviewSession(std::shared_ptr<CConfig> pSettings, std::shared_ptr<CGraphics> pRenderer);

  public:
    CPreviewSession(const CPreviewSession &) = delete;
    CPreviewSession &operator=(const CPreviewSession &) = delete;
    CPreviewSession(CPreviewSession &&) = delete;
    CPreviewSession &operator=(CPreviewSession &&) = delete;
    ~CPreviewSession() noexcept;

    [[nodiscard]] CMenu &Menu() noexcept
    {
        return oMenu;
    }

    [[nodiscard]] CItems &Controls() noexcept
    {
        return oMenu.Controls();
    }

    // Call after the platform and renderer NewFrame hooks. A tiny surface
    // returns false without starting an ImGui frame or touching the swap chain.
    [[nodiscard]] bool Frame(float fDpi, bool bFocused);
    // Idempotent. Finishes pending edits before the final flush.
    [[nodiscard]] bool Close() noexcept;
};

class CApplication final
{
    CApplication() = default;
    static LRESULT CALLBACK Message(HWND hWindow, UINT uMessage, WPARAM wParam, LPARAM lParam);
    static void RunFrames(HWND hWindow, CPreviewSession &oSession);
    int RunWindow(HINSTANCE hInstance) const;

  public:
    [[nodiscard]] static const CApplication *Mark() noexcept
    {
        static const CApplication oApplication;

        return &oApplication;
    }

    [[nodiscard]] CPreviewSession CreateSession(std::shared_ptr<CConfig> pSettings, std::shared_ptr<CGraphics> pRenderer) const;
    [[nodiscard]] int Run(HINSTANCE hInstance, std::wstring_view wsArguments = {}) const noexcept;
};
