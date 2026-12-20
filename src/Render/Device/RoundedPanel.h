#pragma once

#include "imgui.h"
#include <d3d11.h>
#include <wrl/client.h>

// Distances are in framebuffer pixels. Opacity on the draw vertices lets
// existing ImGui transitions fade the image, shadow, fill and border together.
struct SPanelPaint
{
    enum class ELayer
    {
        Window,
        Hud,
        Stripe,
        Entrance
    };

    ELayer eLayer = ELayer::Window;
    ImU32 clrFill = 0, clrShadow = 0, clrEdge = 0;
    float fRadius = 0, fReach = 0, fBorder = 0;
    float fBlur = 1, fOpacity = 1;
    ImVec2 vOffset{};
};

class CRoundedPanel final
{
    template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

    struct SParams
    {
        ImVec4 vBox, vFill, vShadow, vEdge, vShape, vEffect;
    };

    struct SRequest
    {
        CRoundedPanel *pOwner;
        SParams oParams;
    };

    ComPtr<ID3D11PixelShader> pShader, pSavedShader;
    ComPtr<ID3D11Buffer> pBuffer, pSavedBuffer;

    static void Begin(const ImDrawList *, const ImDrawCmd *pCommand);
    static void End(const ImDrawList *, const ImDrawCmd *pCommand);

  public:
    void Init(ID3D11Device &oDevice);
    void Draw(ImDrawList &oList, ImVec2 vStart, ImVec2 vEnd, ImTextureID hImage, const SPanelPaint &oPaint);
};
