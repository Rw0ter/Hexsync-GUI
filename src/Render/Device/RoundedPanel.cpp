#include "Render/Device/RoundedPanel.h"
#include "Render/Device/RenderSupport.h"
#include "imgui_impl_dx11.h"
#include <algorithm>
#include <cmath>
#include <cstring>

void CRoundedPanel::Init(ID3D11Device &oDevice)
{
    const auto vCode = CRenderSupport::Resource(128);

    CRenderSupport::Check(oDevice.CreatePixelShader(vCode.data(), vCode.size(), nullptr, pShader.ReleaseAndGetAddressOf()));

    static_assert(sizeof(SParams) == 96);
    D3D11_BUFFER_DESC oDesc{};

    oDesc.ByteWidth = sizeof(SParams);
    oDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    CRenderSupport::Check(oDevice.CreateBuffer(&oDesc, nullptr, pBuffer.ReleaseAndGetAddressOf()));
}

void CRoundedPanel::Begin(const ImDrawList *, const ImDrawCmd *pCommand)
{
    auto *pContext = static_cast<ImGui_ImplDX11_RenderState *>(ImGui::GetPlatformIO().Renderer_RenderState)->DeviceContext;
    SRequest oRequest;

    std::memcpy(&oRequest, pCommand->UserCallbackData, sizeof(oRequest));
    auto &oPanel = *oRequest.pOwner;

    pContext->PSGetShader(&oPanel.pSavedShader, nullptr, nullptr);
    pContext->PSGetConstantBuffers(0, 1, &oPanel.pSavedBuffer);
    pContext->UpdateSubresource(oPanel.pBuffer.Get(), 0, nullptr, &oRequest.oParams, 0, 0);
    pContext->PSSetShader(oPanel.pShader.Get(), nullptr, 0);
    pContext->PSSetConstantBuffers(0, 1, oPanel.pBuffer.GetAddressOf());
}

void CRoundedPanel::End(const ImDrawList *, const ImDrawCmd *pCommand)
{
    auto *pContext = static_cast<ImGui_ImplDX11_RenderState *>(ImGui::GetPlatformIO().Renderer_RenderState)->DeviceContext;
    auto &oPanel = *static_cast<CRoundedPanel *>(pCommand->UserCallbackData);

    pContext->PSSetShader(oPanel.pSavedShader.Get(), nullptr, 0);
    pContext->PSSetConstantBuffers(0, 1, oPanel.pSavedBuffer.GetAddressOf());
    oPanel.pSavedBuffer.Reset();
    oPanel.pSavedShader.Reset();
}

void CRoundedPanel::Draw(ImDrawList &oList, ImVec2 vStart, ImVec2 vEnd, ImTextureID hImage, const SPanelPaint &oPaint)
{
    const float fOpacity = std::clamp(oPaint.fOpacity, 0.f, 1.f);

    if (fOpacity <= 0 || vStart.x >= vEnd.x || vStart.y >= vEnd.y)
        return;

    if (!pShader)
    {
        const ImU32 clrFill = (oPaint.clrFill & 0xffffff) | (ImU32(std::lround((oPaint.clrFill >> 24) * fOpacity)) << 24);

        oList.AddRectFilled(vStart, vEnd, clrFill, oPaint.fRadius);

        return;
    }

    const ImVec2 vHalf{(vEnd.x - vStart.x) * .5f, (vEnd.y - vStart.y) * .5f};
    const float fRadius = std::clamp(oPaint.fRadius, 0.f, std::min(vHalf.x, vHalf.y));
    const float fMargin = 2 + oPaint.fReach + std::max(std::abs(oPaint.vOffset.x), std::abs(oPaint.vOffset.y));
    const ImVec2 vMin{vStart.x - fMargin, vStart.y - fMargin}, vMax{vEnd.x + fMargin, vEnd.y + fMargin};
    const ImU32 clrOpacity = IM_COL32(255, 255, 255, int(std::lround(255 * fOpacity)));

    SRequest oRequest{this, {}};
    auto &oParams = oRequest.oParams;

    oParams.vBox = {vStart.x + vHalf.x, vStart.y + vHalf.y, vHalf.x, vHalf.y};
    oParams.vFill = ImGui::ColorConvertU32ToFloat4(oPaint.clrFill);
    oParams.vShadow = ImGui::ColorConvertU32ToFloat4(oPaint.clrShadow);
    oParams.vEdge = ImGui::ColorConvertU32ToFloat4(oPaint.clrEdge);
    oParams.vShape = {fRadius, oPaint.fReach, oPaint.fBorder, hImage ? oPaint.fBlur : 0.f};
    oParams.vEffect = {float(oPaint.eLayer), oPaint.vOffset.x, oPaint.vOffset.y, 0};

    oList.AddCallback(Begin, &oRequest, sizeof(oRequest));

    if (hImage)
    {
        const auto vScreen = ImGui::GetIO().DisplaySize;

        oList.AddImage(
            hImage,
            vMin,
            vMax,
            {vMin.x / vScreen.x, vMin.y / vScreen.y},
            {vMax.x / vScreen.x, vMax.y / vScreen.y},
            clrOpacity);
    }
    else
        oList.AddRectFilled(vMin, vMax, clrOpacity);

    oList.AddCallback(End, this);
}
