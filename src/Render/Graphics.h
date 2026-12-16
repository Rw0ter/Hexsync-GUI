#pragma once
#include "imgui.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <d3d11.h>
#include <dcomp.h>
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

struct Finish
{
    int iRank;
    string sName, sKey, sIcon, sPattern;
    bool bLegacy;
    string sCollection, sEmblem;
};

class CCatalog
{
  public:
    vector<vector<Finish>> Items = vector<vector<Finish>>(88);
    static bool Agent(int i) { return (i >= 24 && i < 44) || i >= 88; }
    static bool Hands(int i) { return i >= 77 && i <= 85; }
    static bool Mesh(int i) { return i != 86 && i != 87; }
    std::unordered_map<string, std::span<BYTE>> Files;
    int iDecals = 0;
    void Read();
    static shared_ptr<CCatalog> Mark();
};

struct Surface
{
    int iModel = 0, iSkin = 0;
    float fYaw = 0, fPitch = 0, fSeed = 0, fWear = 0;
    unsigned uColor = 0;
    bool bLarge = false;
    std::array<int, 5> Stickers{};
    std::array<ImVec2, 5> Decals{};
    int iModelStyle = 0, iOverlayStyle = 0;
    float fTime = 0;
    float fLimitY = 1, fLimitX = 1;
    unsigned uOverlay = 0;
    int iPose = -1;
    int iHeld = -1, iFinish = 0, iGlove = 85, iGloveSkin = 0;
    float fGloveSeed = 0, fGloveWear = 0;
    unsigned uGloveColor = 0;
    std::array<unsigned, 8> Colors{}, GloveColors{};
};

class CGraphics
{

    ComPtr<IDCompositionDevice> pComposition;
    ComPtr<IDCompositionTarget> pTarget;
    ComPtr<IDCompositionVisual> pVisual;
    ComPtr<IDXGISwapChain1> pChain;
    ComPtr<ID3D11Texture2D> pFrame, pBlur, pScene, pSamples;
    ComPtr<ID3D11RenderTargetView> pView, pSceneView;
    ComPtr<ID3D11DepthStencilView> pDepth, pSilhouette;
    ComPtr<ID3D11ShaderResourceView> pShadow;
    ComPtr<ID3D11SamplerState> pCompare;
    ComPtr<ID3D11ShaderResourceView> pMips, pSoft, pPreview;
    std::array<ComPtr<ID3D11ShaderResourceView>, 3> Probes;

    ComPtr<ID3D11VertexShader> pVs;
    ComPtr<ID3D11PixelShader> pPs;
    ComPtr<ID3D11VertexShader> pQuad;
    ComPtr<ID3D11PixelShader> GlowShader[2];
    ComPtr<ID3D11RenderTargetView> GlowTarget[2];
    ComPtr<ID3D11ShaderResourceView> GlowSource[2];
    ComPtr<ID3D11SamplerState> pLinear;
    ComPtr<ID3D11InputLayout> pLayout;
    ComPtr<ID3D11RasterizerState> pRaster;
    ComPtr<ID3D11SamplerState> pSampler;
    ComPtr<ID3D11Buffer> pUniform, pSkin;

    struct Part
    {
        ComPtr<ID3D11Buffer> pVertices, pIndices;
        string sBase, sAo, sNormal, sMask, sRough, sUnpainted;
        float fUvSize = 1;
        UINT uCount;
    };

    struct Texture
    {
        ComPtr<ID3D11ShaderResourceView> pView;
        int iFrame;
        ImVec4 Art{0, 0, 1, 1};
        ImVec2 Span{1, 1};
        void FindBounds(const vector<unsigned> &pixels, UINT width, UINT height);
    };

    std::unordered_map<string, Texture> Textures;
    vector<Part> Parts;
    vector<std::array<float, 3>> Positions, Posed;
    vector<std::array<BYTE, 8>> Influences;
    string sLast;
    Surface Previous;
    bool bRendered = false, bSingleSample = false;
    float fWidth = 0, fHeight = 0;
    shared_ptr<CCatalog> pCatalog = CCatalog::Mark();
    size_t iPropStart = 0, iGloveStart = 0;
    ImVec2 HeldBounds;
    UINT uSceneWidth = 0;

    struct Uniform;
    struct Material;
    struct PreviewPass;
    enum class Layer
    {
        Subject,
        Gloves,
        Held
    };

    void InitProbes();
    void InitShadowMap();
    void InitGlow(D3D11_SAMPLER_DESC sampler);
    void InitScene();
    void ResizeScene(UINT width, bool singleSample = false);
    ID3D11ShaderResourceView *TextureFor(const string &key);

    void GatherPositions(std::span<const BYTE> vertices, std::span<const BYTE> indices, bool hands);
    void LoadMesh(const string &id, int pose, int socket = -1);
    void Mesh(const string &key, int pose, const string &attachment);
    void Animate(int pose, float seconds, const string &attachment);
    void GloveAnimation(float seconds, bool large);

    void BeginScene(const Surface &subject, bool agent);
    float FitObject(const Surface &item, Uniform &u, bool hands);
    void DrawPart(const Part &part);
    void DrawSurface(const Surface &item, const PreviewPass &pass, Layer layer);
    void SetPalette(const Surface &item, const string &key, Uniform &u, bool blade, bool overrideMask);
    Material BindMaterial(const Surface &item, const Finish &finish, Uniform &u);
    ID3D11ShaderResourceView *BindTextile(const Finish &finish, Uniform &u);

  public:
    ComPtr<ID3D11Device> pDevice;
    ComPtr<ID3D11DeviceContext> pContext;

    ImTextureID Image(const string &key) { return (ImTextureID)TextureFor(key); }
    auto ArtBounds(const string &key) const
    {
        auto &t = Textures.at(key);
        return std::pair{t.Art, t.Span};
    }
    std::array<ImVec2, 23> Landmarks{};
    int iWidth = 0, iHeight = 0;
    void Init(HWND hWnd, CGraphics *shared = nullptr);
    void ExchangeTarget(CGraphics &other);
    void Resize(int w, int h);
    void Blur(ImDrawList *list, ImVec2 a, ImVec2 b, float r, float alpha);
    ImTextureID Image(const string &key, float height) { return Image(key + "@" + std::to_string(clamp(int(std::lround(height)), 6, 128))); }
    ImTextureID Glow();
    ImTextureID Preview(const Surface &item);
    void Draw(ImDrawData *data = nullptr);
    void Present(UINT interval = 1);
};

void LoadFonts(ImFont *&normal, ImFont *&bold, ImFont *&icon);
