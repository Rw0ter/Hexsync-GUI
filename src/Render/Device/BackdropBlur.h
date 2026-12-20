#pragma once

#include "imgui.h"
#include <array>
#include <d3d11.h>
#include <wrl/client.h>

class CBackdropBlur final
{
    template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

    struct STarget
    {
        ComPtr<ID3D11RenderTargetView> pTarget;
        ComPtr<ID3D11ShaderResourceView> pSource;

        void Create(ID3D11Device &oDevice, const D3D11_TEXTURE2D_DESC &oDesc);
    };

    struct SFilter
    {
        ImVec4 vBounds;
        ImVec2 vStep;
        float fCenter = 0, fPadding = 0;
        std::array<float, 8> arrWeights{};

        void Normalize(float fSigma);
    };

    struct SRequest
    {
        CBackdropBlur *pOwner;
        ImVec2 vStart, vEnd;
        float fSigma;
        bool bHud;
        ImTextureID hImage;
    };

    ComPtr<ID3D11VertexShader> pQuad;
    ComPtr<ID3D11PixelShader> pDownsample, pGaussian;
    ComPtr<ID3D11SamplerState> pLinear;
    ComPtr<ID3D11Buffer> pParams;
    ComPtr<ID3D11Texture2D> pCopy;
    ComPtr<ID3D11ShaderResourceView> pSource;
    STarget oIntermediate, oWindow, oHud;
    int iWidth = 0, iHeight = 0;
    int iLastRequest = -1, iStaticFrame = -1;
    ImTextureID hStaticImage = 0, hCaptured = 0;

    static void Queue(ImDrawList &oList, SRequest oRequest);
    void Filter(ID3D11DeviceContext &oContext, const SRequest &oRequest);

  public:
    void Init(ID3D11Device &oDevice, ID3D11VertexShader *pVertex, ID3D11SamplerState *pSampler);
    void Resize(ID3D11Device &oDevice, ID3D11Texture2D &oFrame);

    // The desktop preview can reuse an unchanging background. Other hosts
    // automatically capture their background draw list once per frame.
    void UseStaticImage(ImTextureID hImage);
    ImTextureID Hud();
    ImTextureID Window(ImDrawList &oList, ImVec2 vStart, ImVec2 vEnd, float fScale);
};
