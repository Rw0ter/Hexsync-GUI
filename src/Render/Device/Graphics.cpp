#include "Render/Graphics.h"
#include "Render/Device/RenderSupport.h"
#include "imgui_impl_dx11.h"
#include <filesystem>

void CGraphics::LoadFonts(ImFont *&pNormal, ImFont *&pBold, ImFont *&pIcon, ImFont **pMedium)
{
    auto pFonts = ImGui::GetIO().Fonts;

    auto fnAddEmbeddedFont = [&](int iResourceId, float fPixelSize)
    {
        ImFontConfig oFaceConfig;

        oFaceConfig.FontDataOwnedByAtlas = false;
        oFaceConfig.OversampleH = 2;

        // The body is positioned on a fractional logical grid. Preserve its
        // vertical strokes. Icons and the heavier headings keep 2x2 filtering.
        oFaceConfig.OversampleV = iResourceId == 102 || iResourceId == 125 ? 1 : 2;

        auto vFontBytes = CRenderSupport::Resource(iResourceId);

        return pFonts->AddFontFromMemoryTTF(vFontBytes.data(), (int)vFontBytes.size(), fPixelSize, &oFaceConfig);
    };

    pNormal = fnAddEmbeddedFont(102, 22);

    ImFontConfig oMergeConfig;

    oMergeConfig.MergeMode = true;
    oMergeConfig.SizePixels = 21;
    oMergeConfig.GlyphOffset = {0, -1};

    wchar_t wszWindowsDirectory[MAX_PATH];

    GetWindowsDirectoryW(wszWindowsDirectory, MAX_PATH);

    for (auto pszFileName : {"msyh.ttc", "simsun.ttc", "NotoSansSC-VF.ttf"})
    {
        auto oFontPath = std::filesystem::path(wszWindowsDirectory) / "Fonts" / pszFileName;

        if (std::filesystem::exists(oFontPath))
        {
            pFonts->AddFontFromFileTTF(oFontPath.string().c_str(), 21, &oMergeConfig);
            break;
        }
    }

    pBold = fnAddEmbeddedFont(103, 23);
    pIcon = fnAddEmbeddedFont(104, 18);

    if (pMedium)
        *pMedium = fnAddEmbeddedFont(125, 22.13f);
}

void CGraphics::Init(HWND hWindow)
{
    auto fnCreateDevice = [&](D3D_DRIVER_TYPE eDriver)
    {
        UINT uFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

        return D3D11CreateDevice(nullptr, eDriver, nullptr, uFlags, nullptr, 0, D3D11_SDK_VERSION, &pDevice, nullptr, &pContext);
    };

    if (FAILED(fnCreateDevice(D3D_DRIVER_TYPE_HARDWARE)))
        CRenderSupport::Check(fnCreateDevice(D3D_DRIVER_TYPE_WARP));

    ComPtr<IDXGIDevice> pDxgiDevice;

    CRenderSupport::Check(pDevice.As(&pDxgiDevice));

    ComPtr<IDXGIAdapter> pAdapter;

    CRenderSupport::Check(pDxgiDevice->GetAdapter(&pAdapter));

    ComPtr<IDXGIFactory2> pFactory;

    CRenderSupport::Check(pAdapter->GetParent(IID_PPV_ARGS(&pFactory)));

    DXGI_SWAP_CHAIN_DESC1 oSwapChainDesc{};

    oSwapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    oSwapChainDesc.SampleDesc.Count = 1;
    oSwapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    oSwapChainDesc.BufferCount = 2;
    oSwapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    oSwapChainDesc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

    CRenderSupport::Check(pFactory->CreateSwapChainForHwnd(pDevice.Get(), hWindow, &oSwapChainDesc, nullptr, nullptr, &pChain));
    CRenderSupport::Check(pFactory->MakeWindowAssociation(hWindow, DXGI_MWA_NO_ALT_ENTER));
    InitScene();
    oBackdrop.Init(*pDevice.Get(), pQuad.Get(), pLinear.Get());
    oPanel.Init(*pDevice.Get());
    pCatalog->mFiles.emplace("backdrop", CRenderSupport::Resource(124));
}

void CGraphics::Resize(int iClientWidth, int iClientHeight)
{
    if (iClientWidth < 16 || iClientHeight < 16 || (iClientWidth == iWidth && iClientHeight == iHeight))
        return;

    iWidth = iClientWidth;
    iHeight = iClientHeight;
    pContext->OMSetRenderTargets(0, nullptr, nullptr);
    pView.Reset();

    pFrame.Reset();
    CRenderSupport::Check(pChain->ResizeBuffers(0, iClientWidth, iClientHeight, DXGI_FORMAT_UNKNOWN, 0));
    CRenderSupport::Check(pChain->GetBuffer(0, IID_PPV_ARGS(&pFrame)));
    CRenderSupport::Check(pDevice->CreateRenderTargetView(pFrame.Get(), nullptr, &pView));

    oBackdrop.Resize(*pDevice.Get(), *pFrame.Get());
}

void CGraphics::Draw(ImDrawData *pData)
{
    if (mTextures.size() > 110)
    {
        const auto fnExpired = [](auto &oEntry)
        {
            return oEntry.second.iFrame + 3 < ImGui::GetFrameCount();
        };

        std::erase_if(mTextures, fnExpired);
    }

    float arrClearColor[4]{};

    pContext->OMSetRenderTargets(1, pView.GetAddressOf(), nullptr);
    pContext->ClearRenderTargetView(pView.Get(), arrClearColor);
    ImGui_ImplDX11_RenderDrawData(pData ? pData : ImGui::GetDrawData());
}

void CGraphics::Present(UINT uInterval)
{
    CRenderSupport::Check(pChain->Present(uInterval, 0));
}
