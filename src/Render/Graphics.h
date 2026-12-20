#pragma once

#include "imgui.h"
#include "Render/Device/BackdropBlur.h"
#include "Render/Device/RoundedPanel.h"
#include <cstddef>
#include <algorithm>
#include <array>
#include <cmath>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <windows.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;
using std::clamp;
using std::shared_ptr;
using std::string;
using std::vector;

struct SFinish
{
    int iRank;
    string sName, sKey, sIcon, sPattern;
    bool bLegacy;
    string sCollection, sEmblem;
};

class CCatalog
{
  public:
    vector<vector<SFinish>> vItems = vector<vector<SFinish>>(88);

    static bool Agent(int iIndex)
    {
        return (iIndex >= 24 && iIndex < 44) || iIndex >= 88;
    }

    static bool Hands(int iIndex)
    {
        return iIndex >= 77 && iIndex <= 85;
    }

    static bool Mesh(int iIndex)
    {
        return iIndex != 86 && iIndex != 87;
    }

    std::unordered_map<string, std::span<BYTE>> mFiles;
    int iDecals = 0;
    void Read();
    static shared_ptr<CCatalog> Mark();
};

struct SSurface
{
    int iModel = 0, iSkin = 0;
    float fYaw = 0, fPitch = 0, fSeed = 0, fWear = 0;
    unsigned uColor = 0;
    bool bLarge = false;
    std::array<int, 5> arrStickers{};
    std::array<ImVec2, 5> arrDecals{};
    int iModelStyle = 0, iOverlayStyle = 0;
    float fTime = 0;
    float fLimitY = 1, fLimitX = 1;
    unsigned uOverlay = 0;
    int iPose = -1;
    int iHeld = -1, iFinish = 0, iGlove = 85, iGloveSkin = 0;
    float fGloveSeed = 0, fGloveWear = 0;
    unsigned uGloveColor = 0;
    std::array<unsigned, 8> arrColors{}, arrGloveColors{};

    bool SameFrame(const SSurface &oOther) const;
};

class CGraphics
{
    ComPtr<IDXGISwapChain1> pChain;
    ComPtr<ID3D11Texture2D> pFrame, pScene, pSamples;
    ComPtr<ID3D11RenderTargetView> pView, pSceneView;
    ComPtr<ID3D11DepthStencilView> pDepth, pSilhouette;
    ComPtr<ID3D11ShaderResourceView> pShadow;
    ComPtr<ID3D11SamplerState> pCompare;
    ComPtr<ID3D11ShaderResourceView> pPreview;
    CBackdropBlur oBackdrop;
    CRoundedPanel oPanel;
    std::array<ComPtr<ID3D11ShaderResourceView>, 3> arrProbes;

    ComPtr<ID3D11VertexShader> pVs;
    ComPtr<ID3D11PixelShader> pPs;
    ComPtr<ID3D11VertexShader> pQuad;
    ComPtr<ID3D11PixelShader> arrGlowShader[2];
    ComPtr<ID3D11RenderTargetView> arrGlowTarget[2];
    ComPtr<ID3D11ShaderResourceView> arrGlowSource[2];
    ComPtr<ID3D11SamplerState> pLinear;
    ComPtr<ID3D11InputLayout> pLayout;
    ComPtr<ID3D11RasterizerState> pRaster;
    ComPtr<ID3D11SamplerState> pSampler;
    ComPtr<ID3D11Buffer> pUniform, pSkin;

    struct SPart
    {
        ComPtr<ID3D11Buffer> pVertices, pIndices;
        string sBase, sAo, sNormal, sMask, sRough, sUnpainted;
        float fUvSize = 1;
        UINT uCount;
    };

    struct STexture
    {
        ComPtr<ID3D11ShaderResourceView> pView;
        int iFrame;
        ImVec4 vArt{0, 0, 1, 1};
        ImVec2 vSpan{1, 1};
        static void InvertBadge(vector<unsigned> &vPixels, UINT uWidth, UINT uHeight);
        void FindBounds(const vector<unsigned> &vPixels, UINT uWidth, UINT uHeight);
    };

    std::unordered_map<string, STexture> mTextures;
    vector<SPart> vParts;
    vector<std::array<float, 3>> vPositions, vPosed;
    vector<std::array<BYTE, 8>> vInfluences;
    string sLast;
    SSurface oPrevious;
    bool bRendered = false, bSingleSample = false;
    float fWidth = 0, fHeight = 0;

    // Share one catalog with this renderer's menu. Partial reads and borrowed
    // views stay local to the preview that loaded them.
    shared_ptr<CCatalog> pCatalog = std::make_shared<CCatalog>();

    size_t iPropStart = 0, iGloveStart = 0;
    ImVec2 vHeldBounds;
    UINT uSceneWidth = 0;

    static constexpr float fDefaultPerspective = .22f;
    struct SUniform;
    struct SMaterial;
    struct SPreviewPass;
    enum class ELayer
    {
        Subject,
        Gloves,
        Held
    };

    void InitProbes();
    void InitShadowMap();
    void InitGlow(D3D11_SAMPLER_DESC oSampler);
    void InitScene();
    void ResizeScene(UINT uWidth, bool bUseSingleSample = false);
    ID3D11ShaderResourceView *TextureFor(const string &sKey);

    ComPtr<ID3D11Buffer> ImmutableBuffer(UINT uFlags, std::span<const BYTE> vBytes) const;
    void GatherPositions(std::span<const BYTE> vVertices, std::span<const BYTE> vIndices, bool bHands);
    void LoadMesh(const string &sId, int iPose, int iSocket = -1);
    void Mesh(const string &sKey, int iPose, const string &sAttachment);
    void Animate(int iPose, float fSeconds, const string &sAttachment);
    void GloveAnimation(float fSeconds, bool bLarge);

    void BeginScene(const SSurface &oSubject, bool bAgent);
    float FitObject(const SSurface &oItem, SUniform &oUniform, bool bHands);
    void DrawPart(const SPart &oPart);
    void DrawSurface(const SSurface &oItem, const SPreviewPass &oPass, ELayer eLayer);
    void SetPalette(const SSurface &oItem, const string &sKey, SUniform &oUniform, bool bBlade, bool bOverrideMask);
    SMaterial BindMaterial(const SSurface &oItem, const SFinish &oFinish, SUniform &oUniform);
    ID3D11ShaderResourceView *BindTextile(const SFinish &oFinish, SUniform &oUniform);

  public:
    ComPtr<ID3D11Device> pDevice;
    ComPtr<ID3D11DeviceContext> pContext;

    const shared_ptr<CCatalog> &Catalog() const
    {
        return pCatalog;
    }

    ImTextureID Image(const string &sKey)
    {
        return (ImTextureID)TextureFor(sKey);
    }

    auto ArtBounds(const string &sKey) const
    {
        auto &oTexture = mTextures.at(sKey);

        return std::pair{oTexture.vArt, oTexture.vSpan};
    }

    std::array<ImVec2, 23> arrLandmarks{};
    int iWidth = 0, iHeight = 0;
    void Init(HWND hWindow);
    void Resize(int iClientWidth, int iClientHeight);

    CBackdropBlur &Backdrop() noexcept
    {
        return oBackdrop;
    }

    CRoundedPanel &Panel() noexcept
    {
        return oPanel;
    }

    ImTextureID Image(const string &sKey, float fIconHeight)
    {
        return Image(sKey + "@" + std::to_string(clamp(int(std::lround(fIconHeight)), 6, 128)));
    }

    ImTextureID Glow();
    ImTextureID Preview(const SSurface &oSubject);
    void Draw(ImDrawData *pData = nullptr);
    void Present(UINT uInterval = 1);
    static void LoadFonts(ImFont *&pNormal, ImFont *&pBold, ImFont *&pIcon, ImFont **pMedium = nullptr);
};
