#include "Render/Graphics.h"
#include "Render/RenderSupport.h"
#include "imgui_impl_dx11.h"
#include <filesystem>

using RenderSupport::Check;
using RenderSupport::Resource;

void LoadFonts(ImFont *&normal, ImFont *&bold, ImFont *&icon)
{
    auto fonts = ImGui::GetIO().Fonts;
    auto add = [&](int id, float size) {
        ImFontConfig c;
        c.FontDataOwnedByAtlas = false;
        c.OversampleH = 2;
        c.OversampleV = 2;
        auto data = Resource(id);
        return fonts->AddFontFromMemoryTTF(data.data(), (int)data.size(), size, &c);
    };
    normal = add(102, 22);
    ImFontConfig c;
    c.MergeMode = true;
    c.SizePixels = 21;
    c.GlyphOffset = {0, -1};
    wchar_t dir[MAX_PATH];
    GetWindowsDirectoryW(dir, MAX_PATH);
    for (auto name : {"msyh.ttc", "simsun.ttc", "NotoSansSC-VF.ttf"})
    {
        auto path = std::filesystem::path(dir) / "Fonts" / name;
        if (std::filesystem::exists(path))
        {
            fonts->AddFontFromFileTTF(path.string().c_str(), 21, &c);
            break;
        }
    }
    bold = add(103, 23);
    icon = add(104, 18);
}

void CGraphics::ExchangeTarget(CGraphics &g)
{
    using std::swap;
    swap(pComposition, g.pComposition);
    swap(pTarget, g.pTarget);
    swap(pVisual, g.pVisual);
    swap(pChain, g.pChain);
    swap(pFrame, g.pFrame);
    swap(pBlur, g.pBlur);
    swap(pView, g.pView);
    swap(pMips, g.pMips);
    swap(pSoft, g.pSoft);
    swap(iWidth, g.iWidth);
    swap(iHeight, g.iHeight);
}

void CGraphics::Init(HWND hwnd, CGraphics *shared)
{
    if (shared)
    {
        pDevice = shared->pDevice;
        pContext = shared->pContext;
    }
    else
    {
        auto create = [&](D3D_DRIVER_TYPE driver) {
            UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
            return D3D11CreateDevice(nullptr, driver, nullptr, flags, nullptr, 0, D3D11_SDK_VERSION, &pDevice, nullptr, &pContext);
        };
        if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE))) Check(create(D3D_DRIVER_TYPE_WARP));
    }
    ComPtr<IDXGIDevice> dx;
    Check(pDevice.As(&dx));
    ComPtr<IDXGIAdapter> adapter;
    Check(dx->GetAdapter(&adapter));
    ComPtr<IDXGIFactory2> factory;
    Check(adapter->GetParent(IID_PPV_ARGS(&factory)));
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.Width = 32;
    desc.Height = 32;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    Check(factory->CreateSwapChainForComposition(pDevice.Get(), &desc, nullptr, &pChain));
    Check(DCompositionCreateDevice(dx.Get(), IID_PPV_ARGS(&pComposition)));
    Check(pComposition->CreateTargetForHwnd(hwnd, TRUE, &pTarget));
    Check(pComposition->CreateVisual(&pVisual));
    Check(pVisual->SetContent(pChain.Get()));
    Check(pTarget->SetRoot(pVisual.Get()));
    Check(pComposition->Commit());
    if (!shared) InitScene();
}

void CGraphics::Resize(int w, int h)
{
    if (w < 1 || h < 1 || (w == iWidth && h == iHeight)) return;
    iWidth = w;
    iHeight = h;
    pContext->OMSetRenderTargets(0, nullptr, nullptr);
    pView.Reset();
    pFrame.Reset();
    Check(pChain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0));
    Check(pChain->GetBuffer(0, IID_PPV_ARGS(&pFrame)));
    Check(pDevice->CreateRenderTargetView(pFrame.Get(), nullptr, &pView));
    D3D11_TEXTURE2D_DESC d{};
    pFrame->GetDesc(&d);
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    d.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    d.MipLevels = 5;
    Check(pDevice->CreateTexture2D(&d, nullptr, pBlur.ReleaseAndGetAddressOf()));
    Check(pDevice->CreateShaderResourceView(pBlur.Get(), nullptr, pMips.ReleaseAndGetAddressOf()));
    D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
    sd.Format = d.Format;
    sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    sd.Texture2D = {4, 1};
    Check(pDevice->CreateShaderResourceView(pBlur.Get(), &sd, pSoft.ReleaseAndGetAddressOf()));
}

void CGraphics::Blur(ImDrawList *list, ImVec2 a, ImVec2 b, float r, float alpha)
{
    auto blur = [](const ImDrawList *, const ImDrawCmd *cmd) {
        auto g = static_cast<CGraphics *>(cmd->UserCallbackData);
        auto ctx = g->pContext.Get();
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
        ID3D11ShaderResourceView *none = nullptr;
        ctx->PSSetShaderResources(0, 1, &none);
        ctx->CopySubresourceRegion(g->pBlur.Get(), 0, 0, 0, 0, g->pFrame.Get(), 0, nullptr);
        ctx->GenerateMips(g->pMips.Get());
        ctx->OMSetRenderTargets(1, g->pView.GetAddressOf(), nullptr);
    };
    list->AddCallback(blur, this);
    ImVec2 uv0{a.x / iWidth, a.y / iHeight}, uv1{b.x / iWidth, b.y / iHeight};
    list->AddImageRounded((ImTextureID)pSoft.Get(), a, b, uv0, uv1, IM_COL32(255, 255, 255, int(255 * alpha)), r);
}

void CGraphics::Draw(ImDrawData *data)
{
    if (Textures.size() > 110) std::erase_if(Textures, [](auto &e) { return e.second.iFrame + 3 < ImGui::GetFrameCount(); });
    float clear[4]{};
    pContext->OMSetRenderTargets(1, pView.GetAddressOf(), nullptr);
    pContext->ClearRenderTargetView(pView.Get(), clear);
    ImGui_ImplDX11_RenderDrawData(data ? data : ImGui::GetDrawData());
}

void CGraphics::Present(UINT interval)
{
    Check(pChain->Present(interval, 0));
}
