#include "Render/Graphics.h"
#include "Render/Preview/PreviewPass.h"
#include "Render/Device/RenderSupport.h"

void CGraphics::InitProbes()
{
    CRenderSupport::CReader oProbeReader{CRenderSupport::Resource(107)};

    for (auto &pProbe : arrProbes)
    {
        D3D11_TEXTURE2D_DESC oTextureDesc{};

        oTextureDesc.Width = oProbeReader.Next<UINT>();
        oTextureDesc.Height = oProbeReader.Next<UINT>();
        oTextureDesc.ArraySize = 1;
        oTextureDesc.SampleDesc.Count = 1;
        oTextureDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        oTextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        oTextureDesc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

        auto vPixels = oProbeReader.Block();

        if (vPixels.size() != oTextureDesc.Width * oTextureDesc.Height * 8)
            throw std::runtime_error("Invalid environment");

        ComPtr<ID3D11Texture2D> pTexture;

        CRenderSupport::Check(pDevice->CreateTexture2D(&oTextureDesc, nullptr, &pTexture));
        pContext->UpdateSubresource(pTexture.Get(), 0, nullptr, vPixels.data(), oTextureDesc.Width * 8, 0);
        CRenderSupport::Check(pDevice->CreateShaderResourceView(pTexture.Get(), nullptr, &pProbe));
        pContext->GenerateMips(pProbe.Get());
    }
}

void CGraphics::InitShadowMap()
{
    D3D11_TEXTURE2D_DESC oShadowDesc{};

    oShadowDesc.Width = oShadowDesc.Height = 1024;
    oShadowDesc.MipLevels = oShadowDesc.ArraySize = oShadowDesc.SampleDesc.Count = 1;
    oShadowDesc.Format = DXGI_FORMAT_R32_TYPELESS;
    oShadowDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;

    ComPtr<ID3D11Texture2D> pShadowTexture;

    CRenderSupport::Check(pDevice->CreateTexture2D(&oShadowDesc, nullptr, &pShadowTexture));

    D3D11_DEPTH_STENCIL_VIEW_DESC oDepthViewDesc{};

    oDepthViewDesc.Format = DXGI_FORMAT_D32_FLOAT;
    oDepthViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    CRenderSupport::Check(pDevice->CreateDepthStencilView(pShadowTexture.Get(), &oDepthViewDesc, &pSilhouette));

    D3D11_SHADER_RESOURCE_VIEW_DESC oShaderViewDesc{};

    oShaderViewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    oShaderViewDesc.Format = DXGI_FORMAT_R32_FLOAT;
    oShaderViewDesc.Texture2D.MipLevels = 1;
    CRenderSupport::Check(pDevice->CreateShaderResourceView(pShadowTexture.Get(), &oShaderViewDesc, &pShadow));

    D3D11_SAMPLER_DESC oComparisonSamplerDesc{};

    oComparisonSamplerDesc.AddressU = oComparisonSamplerDesc.AddressV = oComparisonSamplerDesc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;
    oComparisonSamplerDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    oComparisonSamplerDesc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    CRenderSupport::Check(pDevice->CreateSamplerState(&oComparisonSamplerDesc, &pCompare));
}

void CGraphics::InitGlow(D3D11_SAMPLER_DESC oSampler)
{
    auto vQuadShader = CRenderSupport::Resource(112);

    CRenderSupport::Check(pDevice->CreateVertexShader(vQuadShader.data(), vQuadShader.size(), nullptr, &pQuad));
    oSampler.AddressU = oSampler.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    oSampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    CRenderSupport::Check(pDevice->CreateSamplerState(&oSampler, &pLinear));

    for (int iPass = 0; iPass < 2; iPass++)
    {
        auto vPixelShader = CRenderSupport::Resource(113 + iPass);

        CRenderSupport::Check(pDevice->CreatePixelShader(vPixelShader.data(), vPixelShader.size(), nullptr, &arrGlowShader[iPass]));

        D3D11_TEXTURE2D_DESC oGlowDesc{};

        oGlowDesc.Width = 480;
        oGlowDesc.Height = 320;
        oGlowDesc.MipLevels = oGlowDesc.ArraySize = oGlowDesc.SampleDesc.Count = 1;
        oGlowDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        oGlowDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

        ComPtr<ID3D11Texture2D> pGlowTexture;

        CRenderSupport::Check(pDevice->CreateTexture2D(&oGlowDesc, nullptr, &pGlowTexture));
        CRenderSupport::Check(pDevice->CreateRenderTargetView(pGlowTexture.Get(), nullptr, &arrGlowTarget[iPass]));
        CRenderSupport::Check(pDevice->CreateShaderResourceView(pGlowTexture.Get(), nullptr, &arrGlowSource[iPass]));
    }
}

void CGraphics::InitScene()
{
    InitProbes();

    if (pCatalog->mFiles.empty())
        pCatalog->Read();

    auto vVertexShader = CRenderSupport::Resource(105), vPixelShader = CRenderSupport::Resource(106);

    CRenderSupport::Check(pDevice->CreateVertexShader(vVertexShader.data(), vVertexShader.size(), nullptr, &pVs));
    CRenderSupport::Check(pDevice->CreatePixelShader(vPixelShader.data(), vPixelShader.size(), nullptr, &pPs));

    D3D11_INPUT_ELEMENT_DESC arrLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, CRenderSupport::uJointOffset, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, CRenderSupport::uWeightOffset, D3D11_INPUT_PER_VERTEX_DATA, 0}
    };

    CRenderSupport::Check(pDevice->CreateInputLayout(arrLayout, 5, vVertexShader.data(), vVertexShader.size(), &pLayout));

    D3D11_BUFFER_DESC oBufferDesc{};

    oBufferDesc.ByteWidth = sizeof(SUniform);
    oBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    CRenderSupport::Check(pDevice->CreateBuffer(&oBufferDesc, nullptr, &pUniform));
    oBufferDesc.ByteWidth = sizeof(CRenderSupport::SkinMatrices);

    CRenderSupport::Check(pDevice->CreateBuffer(&oBufferDesc, nullptr, &pSkin));

    D3D11_RASTERIZER_DESC oRasterizerDesc{};

    oRasterizerDesc.CullMode = D3D11_CULL_NONE;
    oRasterizerDesc.FillMode = D3D11_FILL_SOLID;
    oRasterizerDesc.DepthClipEnable = true;
    oRasterizerDesc.MultisampleEnable = true;

    CRenderSupport::Check(pDevice->CreateRasterizerState(&oRasterizerDesc, &pRaster));

    D3D11_SAMPLER_DESC oSamplerDesc{};

    oSamplerDesc.AddressU = oSamplerDesc.AddressV = oSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    oSamplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
    oSamplerDesc.MaxAnisotropy = 8;
    oSamplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    CRenderSupport::Check(pDevice->CreateSamplerState(&oSamplerDesc, &pSampler));
    InitShadowMap();
    InitGlow(oSamplerDesc);
    ResizeScene(1536);
}

ImTextureID CGraphics::Glow()
{
    auto pDeviceContext = pContext.Get();
    D3D11_VIEWPORT oViewport{0, 0, 480, 320, 0, 1};

    pDeviceContext->RSSetViewports(1, &oViewport);
    pDeviceContext->RSSetState(pRaster.Get());
    pDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pDeviceContext->IASetInputLayout(nullptr);
    pDeviceContext->OMSetBlendState(nullptr, nullptr, ~0u);
    pDeviceContext->VSSetShader(pQuad.Get(), nullptr, 0);
    pDeviceContext->PSSetSamplers(0, 1, pLinear.GetAddressOf());

    for (int iPass = 0; iPass < 2; iPass++)
    {
        pDeviceContext->OMSetRenderTargets(1, arrGlowTarget[iPass].GetAddressOf(), nullptr);
        pDeviceContext->PSSetShaderResources(0, 1, iPass ? arrGlowSource[0].GetAddressOf() : pPreview.GetAddressOf());
        pDeviceContext->PSSetShader(arrGlowShader[iPass].Get(), nullptr, 0);
        pDeviceContext->Draw(3, 0);
        pDeviceContext->OMSetRenderTargets(0, nullptr, nullptr);
    }

    ID3D11ShaderResourceView *pNullView = nullptr;

    pDeviceContext->PSSetShaderResources(0, 1, &pNullView);

    return (ImTextureID)arrGlowSource[1].Get();
}

void CGraphics::ResizeScene(UINT uWidth, bool bUseSingleSample)
{
    if (uSceneWidth == uWidth && bSingleSample == bUseSingleSample)
        return;

    uSceneWidth = uWidth;
    bSingleSample = bUseSingleSample;
    pSceneView.Reset();
    pPreview.Reset();

    pSamples.Reset();
    pDepth.Reset();
    pScene.Reset();
    bRendered = false;

    D3D11_TEXTURE2D_DESC oTextureDesc{};

    oTextureDesc.Width = uWidth;
    oTextureDesc.Height = uWidth * 2 / 3;
    oTextureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    oTextureDesc.MipLevels = 1;
    oTextureDesc.ArraySize = 1;
    oTextureDesc.SampleDesc.Count = 1;
    oTextureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

    CRenderSupport::Check(pDevice->CreateTexture2D(&oTextureDesc, nullptr, &pScene));
    CRenderSupport::Check(pDevice->CreateShaderResourceView(pScene.Get(), nullptr, &pPreview));

    UINT uColorQualityLevels = 0, uDepthQualityLevels = 0;

    pDevice->CheckMultisampleQualityLevels(oTextureDesc.Format, 4, &uColorQualityLevels);
    pDevice->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT, 4, &uDepthQualityLevels);

    if (!bUseSingleSample && uColorQualityLevels && uDepthQualityLevels)
    {
        oTextureDesc.SampleDesc.Count = 4;
        oTextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET;
        CRenderSupport::Check(pDevice->CreateTexture2D(&oTextureDesc, nullptr, &pSamples));
    }

    CRenderSupport::Check(pDevice->CreateRenderTargetView(pSamples ? pSamples.Get() : pScene.Get(), nullptr, &pSceneView));
    oTextureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    oTextureDesc.Format = DXGI_FORMAT_D32_FLOAT;

    ComPtr<ID3D11Texture2D> pDepthTexture;

    CRenderSupport::Check(pDevice->CreateTexture2D(&oTextureDesc, nullptr, &pDepthTexture));
    CRenderSupport::Check(pDevice->CreateDepthStencilView(pDepthTexture.Get(), nullptr, &pDepth));
}
