#include "Backdrop.h"
#include <DispatcherQueue.h>
#include <dwmapi.h>
#include <windows.ui.composition.interop.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <winrt/Windows.UI.Composition.h>
#pragma comment(lib, "windowsapp.lib")
#pragma comment(lib, "CoreMessaging.lib")

namespace Composition = winrt::Windows::UI::Composition;
namespace System = winrt::Windows::System;
namespace Desktop = ABI::Windows::UI::Composition::Desktop;

struct CBackdrop::Impl
{
    System::DispatcherQueueController Controller{nullptr};
    Composition::Compositor Compositor{nullptr};
    Composition::Desktop::DesktopWindowTarget Target{nullptr};
    Composition::CompositionRoundedRectangleGeometry Shape{nullptr};
    Composition::SpriteVisual Sprite{nullptr};
    int iWidth = 0, iHeight = 0;
    float fScale = 0;
    bool bTried = false;
    void Attach(HWND window)
    {
        BOOL enabled = TRUE;
        winrt::check_hresult(DwmSetWindowAttribute(window, DWMWA_USE_HOSTBACKDROPBRUSH, &enabled, sizeof(enabled)));
        if (!System::DispatcherQueue::GetForCurrentThread())
        {
            DispatcherQueueOptions options{sizeof(DispatcherQueueOptions), DQTYPE_THREAD_CURRENT, DQTAT_COM_STA};
            auto queue = reinterpret_cast<ABI::Windows::System::IDispatcherQueueController **>(winrt::put_abi(Controller));
            winrt::check_hresult(CreateDispatcherQueueController(options, queue));
        }
        Compositor = Composition::Compositor();
        auto bridge = Compositor.as<Desktop::ICompositorDesktopInterop>();
        auto target = reinterpret_cast<Desktop::IDesktopWindowTarget **>(winrt::put_abi(Target));
        winrt::check_hresult(bridge->CreateDesktopWindowTarget(window, FALSE, target));
        Shape = Compositor.CreateRoundedRectangleGeometry();
        Sprite = Compositor.CreateSpriteVisual();
        Sprite.Brush(Compositor.CreateHostBackdropBrush());
        Sprite.Clip(Compositor.CreateGeometricClip(Shape));
        Target.Root(Sprite);
    }
};
CBackdrop::CBackdrop() : pState(std::make_unique<Impl>()) {}
CBackdrop::~CBackdrop() = default;
void CBackdrop::Update(HWND window, int width, int height, float scale, bool compact)
{
    if (!pState) return;
    auto &s = *pState;
    try
    {
        if (!s.bTried)
        {
            s.bTried = true;
            s.Attach(window);
        }
        if (s.iWidth == width && s.iHeight == height && s.fScale == scale) return;
        s.iWidth = width;
        s.iHeight = height;
        s.fScale = scale;
        float margin = scale * 20, r = scale * (compact ? 31 : 20);
        s.Sprite.Offset({margin, margin, 0});
        s.Sprite.Size({width - margin * 2, height - margin * 2});
        s.Shape.Size(s.Sprite.Size());
        s.Shape.CornerRadius({r, r});
    }
    catch (const winrt::hresult_error &)
    {
        pState.reset();
    }
}
