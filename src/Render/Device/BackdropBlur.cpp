#include "Render/Device/BackdropBlur.h"
#include "Render/Device/RenderSupport.h"
#include "imgui_impl_dx11.h"
#include <algorithm>
#include <cmath>
#include <cstring>

void CBackdropBlur::STarget::Create(ID3D11Device &oDevice, const D3D11_TEXTURE2D_DESC &oDesc)
{
    ComPtr<ID3D11Texture2D> pTexture;

    CRenderSupport::Check(oDevice.CreateTexture2D(&oDesc, nullptr, &pTexture));
    CRenderSupport::Check(oDevice.CreateRenderTargetView(pTexture.Get(), nullptr, pTarget.ReleaseAndGetAddressOf()));
    CRenderSupport::Check(oDevice.CreateShaderResourceView(pTexture.Get(), nullptr, pSource.ReleaseAndGetAddressOf()));
}

void CBackdropBlur::SFilter::Normalize(float fSigma)
{
    const float fDecay = -.5f / (fSigma * fSigma);
    float fSum = 1;

    for (int iOffset = 1; iOffset <= int(arrWeights.size()); ++iOffset)
    {
        float &fWeight = arrWeights[iOffset - 1];

        fWeight = std::exp(fDecay * iOffset * iOffset);
        fSum += 2 * fWeight;
    }

    fCenter = 1 / fSum;

    for (float &fWeight : arrWeights)
        fWeight *= fCenter;
}

void CBackdropBlur::Init(ID3D11Device &oDevice, ID3D11VertexShader *pVertex, ID3D11SamplerState *pSampler)
{
    pQuad = pVertex;
    pLinear = pSampler;

    const auto vCrop = CRenderSupport::Resource(126), vBlur = CRenderSupport::Resource(127);

    CRenderSupport::Check(oDevice.CreatePixelShader(vCrop.data(), vCrop.size(), nullptr, pDownsample.ReleaseAndGetAddressOf()));
    CRenderSupport::Check(oDevice.CreatePixelShader(vBlur.data(), vBlur.size(), nullptr, pGaussian.ReleaseAndGetAddressOf()));

    static_assert(sizeof(SFilter) == 64);
    D3D11_BUFFER_DESC oDesc{};

    oDesc.ByteWidth = sizeof(SFilter);
    oDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    CRenderSupport::Check(oDevice.CreateBuffer(&oDesc, nullptr, pParams.ReleaseAndGetAddressOf()));
}

void CBackdropBlur::Resize(ID3D11Device &oDevice, ID3D11Texture2D &oFrame)
{
    D3D11_TEXTURE2D_DESC oDesc{};

    oFrame.GetDesc(&oDesc);
    oDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    oDesc.MiscFlags = 0;
    CRenderSupport::Check(oDevice.CreateTexture2D(&oDesc, nullptr, pCopy.ReleaseAndGetAddressOf()));
    CRenderSupport::Check(oDevice.CreateShaderResourceView(pCopy.Get(), nullptr, pSource.ReleaseAndGetAddressOf()));

    iWidth = int(oDesc.Width);
    iHeight = int(oDesc.Height);
    oDesc.Width /= 2;
    oDesc.Height /= 2;
    oDesc.BindFlags |= D3D11_BIND_RENDER_TARGET;
    oIntermediate.Create(oDevice, oDesc);
    oWindow.Create(oDevice, oDesc);
    oHud.Create(oDevice, oDesc);

    iLastRequest = iStaticFrame = -1;
    hCaptured = hStaticImage = 0;
}

void CBackdropBlur::UseStaticImage(ImTextureID hImage)
{
    hStaticImage = hImage;
    iStaticFrame = ImGui::GetFrameCount();
}

void CBackdropBlur::Queue(ImDrawList &oList, SRequest oRequest)
{
    auto fnCapture = [](const ImDrawList *, const ImDrawCmd *pCommand)
    {
        auto *pState = static_cast<ImGui_ImplDX11_RenderState *>(ImGui::GetPlatformIO().Renderer_RenderState);
        SRequest oPass;

        // ImGui stores callback payloads consecutively in a byte buffer.
        std::memcpy(&oPass, pCommand->UserCallbackData, sizeof(oPass));
        oPass.pOwner->Filter(*pState->DeviceContext, oPass);
    };

    oList.AddCallback(fnCapture, &oRequest, sizeof(oRequest));
    oList.AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
}

ImTextureID CBackdropBlur::Hud()
{
    if (!oHud.pSource)
        return 0;

    const int iFrame = ImGui::GetFrameCount();
    const ImTextureID hImage = iStaticFrame == iFrame ? hStaticImage : 0;

    if (iLastRequest != iFrame && (!hImage || hCaptured != hImage))
    {
        Queue(*ImGui::GetBackgroundDrawList(), {this, {}, {float(iWidth), float(iHeight)}, 5, true, hImage});
        iLastRequest = iFrame;
    }

    return (ImTextureID)oHud.pSource.Get();
}

ImTextureID CBackdropBlur::Window(ImDrawList &oList, ImVec2 vStart, ImVec2 vEnd, float fScale)
{
    if (!oWindow.pSource || fScale <= 0 || vEnd.x <= vStart.x || vEnd.y <= vStart.y)
        return 0;

    if (vEnd.x <= 0 || vEnd.y <= 0 || vStart.x >= iWidth || vStart.y >= iHeight)
        return 0;

    // Keep this capture next to its image. A child popup must see all the
    // text and controls that have already been drawn by its parent.
    Queue(oList, {this, vStart, vEnd, 5 * fScale, false, 0});

    return (ImTextureID)oWindow.pSource.Get();
}

void CBackdropBlur::Filter(ID3D11DeviceContext &oContext, const SRequest &oRequest)
{
    ComPtr<ID3D11RenderTargetView> pOutput;
    ComPtr<ID3D11DepthStencilView> pDepth;
    ComPtr<ID3D11Resource> pFrame;
    ComPtr<ID3D11Buffer> pPrevious;

    oContext.OMGetRenderTargets(1, &pOutput, &pDepth);

    if (!pOutput)
        return;

    pOutput->GetResource(&pFrame);
    oContext.PSGetConstantBuffers(0, 1, &pPrevious);
    oContext.OMSetRenderTargets(0, nullptr, nullptr);

    ID3D11ShaderResourceView *pEmpty = nullptr;
    const auto vMin = oRequest.vStart, vMax = oRequest.vEnd;

    // A linear sample at either edge may read one texel outside the panel.
    const D3D11_BOX rcCopy{
        UINT(std::max(0, int(std::floor(vMin.x)) - 1)),
        UINT(std::max(0, int(std::floor(vMin.y)) - 1)),
        0,
        UINT(std::min(iWidth, int(std::ceil(vMax.x)) + 1)),
        UINT(std::min(iHeight, int(std::ceil(vMax.y)) + 1)),
        1
    };

    oContext.PSSetShaderResources(0, 1, &pEmpty);
    oContext.CopySubresourceRegion(pCopy.Get(), 0, rcCopy.left, rcCopy.top, 0, pFrame.Get(), 0, &rcCopy);

    const int iHalfWidth = iWidth / 2, iHalfHeight = iHeight / 2;
    const float fStepX = 1.f / iHalfWidth, fStepY = 1.f / iHalfHeight;
    const D3D11_VIEWPORT oViewport{0, 0, float(iHalfWidth), float(iHalfHeight), 0, 1};
    SFilter oFilter{};

    oFilter.vBounds = {vMin.x / iWidth, vMin.y / iHeight, vMax.x / iWidth, vMax.y / iHeight};
    oFilter.Normalize(oRequest.fSigma);

    oContext.RSSetViewports(1, &oViewport);
    oContext.IASetInputLayout(nullptr);
    oContext.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    oContext.OMSetBlendState(nullptr, nullptr, ~0u);
    oContext.VSSetShader(pQuad.Get(), nullptr, 0);
    oContext.PSSetSamplers(0, 1, pLinear.GetAddressOf());
    oContext.PSSetConstantBuffers(0, 1, pParams.GetAddressOf());

    auto fnPass = [&](ID3D11ShaderResourceView *pInput, STarget &oTarget, ID3D11PixelShader *pShader, int iPadX, int iPadY)
    {
        const auto vBox = oFilter.vBounds;
        const D3D11_RECT rcClip{
            std::max(0, int(std::floor(vBox.x * iHalfWidth)) - iPadX),
            std::max(0, int(std::floor(vBox.y * iHalfHeight)) - iPadY),
            std::min(iHalfWidth, int(std::ceil(vBox.z * iHalfWidth)) + iPadX),
            std::min(iHalfHeight, int(std::ceil(vBox.w * iHalfHeight)) + iPadY)
        };

        oContext.UpdateSubresource(pParams.Get(), 0, nullptr, &oFilter, 0, 0);
        oContext.RSSetScissorRects(1, &rcClip);
        oContext.OMSetRenderTargets(1, oTarget.pTarget.GetAddressOf(), nullptr);
        oContext.PSSetShader(pShader, nullptr, 0);
        oContext.PSSetShaderResources(0, 1, &pInput);
        oContext.Draw(3, 0);
        oContext.PSSetShaderResources(0, 1, &pEmpty);
    };

    // The crop needs eight filter taps plus a two-texel margin for the
    // antialiased outline. Keep the HUD result separate across window passes.
    if (!oRequest.bHud)
        fnPass(pSource.Get(), oWindow, pDownsample.Get(), 10, 10);

    oFilter.vStep = {oRequest.bHud ? 2.f / iWidth : fStepX, 0};
    fnPass(oRequest.bHud ? pSource.Get() : oWindow.pSource.Get(), oIntermediate, pGaussian.Get(), 2, 10);

    oFilter.vStep = {0, fStepY};
    fnPass(oIntermediate.pSource.Get(), oRequest.bHud ? oHud : oWindow, pGaussian.Get(), 2, 2);
    oContext.OMSetRenderTargets(1, pOutput.GetAddressOf(), pDepth.Get());
    oContext.PSSetConstantBuffers(0, 1, pPrevious.GetAddressOf());

    if (oRequest.bHud)
        hCaptured = oRequest.hImage;
}
