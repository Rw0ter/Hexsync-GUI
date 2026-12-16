#include "Render/Graphics.h"
#include "Render/PreviewPass.h"
#include "Render/RenderSupport.h"

using RenderSupport::Check;
using RenderSupport::Reader;
using RenderSupport::Resource;

void CGraphics::InitProbes()
{
    Reader studio{Resource(107)};
    for (auto &probe : Probes)
    {
        D3D11_TEXTURE2D_DESC hdr{};
        hdr.Width = studio.Next<UINT>();
        hdr.Height = studio.Next<UINT>();
        hdr.ArraySize = 1;
        hdr.SampleDesc.Count = 1;
        hdr.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        hdr.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        hdr.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
        auto data = studio.Block();
        if (data.size() != hdr.Width * hdr.Height * 8) throw std::runtime_error("Invalid environment");
        ComPtr<ID3D11Texture2D> texture;
        Check(pDevice->CreateTexture2D(&hdr, nullptr, &texture));
        pContext->UpdateSubresource(texture.Get(), 0, nullptr, data.data(), hdr.Width * 8, 0);
        Check(pDevice->CreateShaderResourceView(texture.Get(), nullptr, &probe));
        pContext->GenerateMips(probe.Get());
    }
}

void CGraphics::InitShadowMap()
{
    D3D11_TEXTURE2D_DESC depth{};
    depth.Width = depth.Height = 1024;
    depth.MipLevels = depth.ArraySize = depth.SampleDesc.Count = 1;
    depth.Format = DXGI_FORMAT_R32_TYPELESS;
    depth.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> shadow;
    Check(pDevice->CreateTexture2D(&depth, nullptr, &shadow));
    D3D11_DEPTH_STENCIL_VIEW_DESC writer{};
    writer.Format = DXGI_FORMAT_D32_FLOAT;
    writer.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    Check(pDevice->CreateDepthStencilView(shadow.Get(), &writer, &pSilhouette));
    D3D11_SHADER_RESOURCE_VIEW_DESC reader{};
    reader.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    reader.Format = DXGI_FORMAT_R32_FLOAT;
    reader.Texture2D.MipLevels = 1;
    Check(pDevice->CreateShaderResourceView(shadow.Get(), &reader, &pShadow));
    D3D11_SAMPLER_DESC compare{};
    compare.AddressU = compare.AddressV = compare.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    compare.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    compare.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    Check(pDevice->CreateSamplerState(&compare, &pCompare));
}

void CGraphics::InitGlow(D3D11_SAMPLER_DESC sampler)
{
    auto quad = Resource(112);
    Check(pDevice->CreateVertexShader(quad.data(), quad.size(), nullptr, &pQuad));
    sampler.AddressU = sampler.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    Check(pDevice->CreateSamplerState(&sampler, &pLinear));
    for (int i = 0; i < 2; i++)
    {
        auto bytes = Resource(113 + i);
        Check(pDevice->CreatePixelShader(bytes.data(), bytes.size(), nullptr, &GlowShader[i]));
        D3D11_TEXTURE2D_DESC d{};
        d.Width = 480;
        d.Height = 320;
        d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        ComPtr<ID3D11Texture2D> surface;
        Check(pDevice->CreateTexture2D(&d, nullptr, &surface));
        Check(pDevice->CreateRenderTargetView(surface.Get(), nullptr, &GlowTarget[i]));
        Check(pDevice->CreateShaderResourceView(surface.Get(), nullptr, &GlowSource[i]));
    }
}

void CGraphics::InitScene()
{
    InitProbes();
    if (pCatalog->Files.empty()) pCatalog->Read();
    auto vs = Resource(105), ps = Resource(106);
    Check(pDevice->CreateVertexShader(vs.data(), vs.size(), nullptr, &pVs));
    Check(pDevice->CreatePixelShader(ps.data(), ps.size(), nullptr, &pPs));
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, RenderSupport::JointOffset, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, RenderSupport::WeightOffset, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    Check(pDevice->CreateInputLayout(layout, 5, vs.data(), vs.size(), &pLayout));
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(Uniform);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    Check(pDevice->CreateBuffer(&bd, nullptr, &pUniform));
    bd.ByteWidth = sizeof(RenderSupport::SkinMatrices);
    Check(pDevice->CreateBuffer(&bd, nullptr, &pSkin));
    D3D11_RASTERIZER_DESC rast{};
    rast.CullMode = D3D11_CULL_NONE;
    rast.FillMode = D3D11_FILL_SOLID;
    rast.DepthClipEnable = true;
    rast.MultisampleEnable = true;
    Check(pDevice->CreateRasterizerState(&rast, &pRaster));
    D3D11_SAMPLER_DESC sd{};
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.Filter = D3D11_FILTER_ANISOTROPIC;
    sd.MaxAnisotropy = 8;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    Check(pDevice->CreateSamplerState(&sd, &pSampler));
    InitShadowMap();
    InitGlow(sd);
    ResizeScene(1536);
}

ImTextureID CGraphics::Glow()
{
    auto ctx = pContext.Get();
    D3D11_VIEWPORT viewport{0, 0, 480, 320, 0, 1};
    ctx->RSSetViewports(1, &viewport);
    ctx->RSSetState(pRaster.Get());
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->IASetInputLayout(nullptr);
    ctx->OMSetBlendState(nullptr, nullptr, ~0u);
    ctx->VSSetShader(pQuad.Get(), nullptr, 0);
    ctx->PSSetSamplers(0, 1, pLinear.GetAddressOf());
    for (int i = 0; i < 2; i++)
    {
        ctx->OMSetRenderTargets(1, GlowTarget[i].GetAddressOf(), nullptr);
        ctx->PSSetShaderResources(0, 1, i ? GlowSource[0].GetAddressOf() : pPreview.GetAddressOf());
        ctx->PSSetShader(GlowShader[i].Get(), nullptr, 0);
        ctx->Draw(3, 0);
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    ID3D11ShaderResourceView *none = nullptr;
    ctx->PSSetShaderResources(0, 1, &none);
    return (ImTextureID)GlowSource[1].Get();
}

void CGraphics::ResizeScene(UINT width, bool singleSample)
{
    if (uSceneWidth == width && bSingleSample == singleSample) return;
    uSceneWidth = width;
    bSingleSample = singleSample;
    pSceneView.Reset();
    pPreview.Reset();
    pSamples.Reset();
    pDepth.Reset();
    pScene.Reset();
    bRendered = false;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = width;
    d.Height = width * 2 / 3;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    Check(pDevice->CreateTexture2D(&d, nullptr, &pScene));
    Check(pDevice->CreateShaderResourceView(pScene.Get(), nullptr, &pPreview));
    UINT colorQuality = 0, depthQuality = 0;
    pDevice->CheckMultisampleQualityLevels(d.Format, 4, &colorQuality);
    pDevice->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT, 4, &depthQuality);
    if (!singleSample && colorQuality && depthQuality)
    {
        d.SampleDesc.Count = 4;
        d.BindFlags = D3D11_BIND_RENDER_TARGET;
        Check(pDevice->CreateTexture2D(&d, nullptr, &pSamples));
    }
    Check(pDevice->CreateRenderTargetView(pSamples ? pSamples.Get() : pScene.Get(), nullptr, &pSceneView));
    d.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    d.Format = DXGI_FORMAT_D32_FLOAT;
    ComPtr<ID3D11Texture2D> depth;
    Check(pDevice->CreateTexture2D(&d, nullptr, &depth));
    Check(pDevice->CreateDepthStencilView(depth.Get(), nullptr, &pDepth));
}
