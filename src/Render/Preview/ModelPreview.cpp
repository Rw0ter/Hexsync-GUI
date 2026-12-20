#include "Render/Graphics.h"
#include "Render/Preview/PreviewPass.h"
#include "Render/Device/RenderSupport.h"

void CGraphics::DrawPart(const SPart &oPart)
{
    auto pDeviceContext = pContext.Get();
    UINT uStride = CRenderSupport::uVertexStride, uOffset = 0;

    pDeviceContext->IASetVertexBuffers(0, 1, oPart.pVertices.GetAddressOf(), &uStride, &uOffset);
    pDeviceContext->IASetIndexBuffer(oPart.pIndices.Get(), DXGI_FORMAT_R32_UINT, 0);
    pDeviceContext->DrawIndexed(oPart.uCount, 0, 0);
}

void CGraphics::BeginScene(const SSurface &oSubject, bool bAgent)
{
    auto pDeviceContext = pContext.Get();
    float arrClearColor[4]{};

    pDeviceContext->OMSetRenderTargets(1, pSceneView.GetAddressOf(), pDepth.Get());
    pDeviceContext->OMSetDepthStencilState(nullptr, 0);
    pDeviceContext->OMSetBlendState(nullptr, nullptr, ~0u);
    pDeviceContext->ClearRenderTargetView(pSceneView.Get(), arrClearColor);
    pDeviceContext->ClearDepthStencilView(pDepth.Get(), D3D11_CLEAR_DEPTH, 1, 0);

    D3D11_VIEWPORT oViewport{0, 0, float(uSceneWidth), float(uSceneWidth * 2 / 3), 0, 1};

    pDeviceContext->RSSetViewports(1, &oViewport);
    pDeviceContext->RSSetState(pRaster.Get());
    pDeviceContext->IASetInputLayout(pLayout.Get());
    pDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pDeviceContext->VSSetShader(pVs.Get(), nullptr, 0);
    pDeviceContext->PSSetShader(pPs.Get(), nullptr, 0);
    pDeviceContext->PSSetSamplers(0, 1, pSampler.GetAddressOf());

    pDeviceContext->VSSetConstantBuffers(0, 1, pUniform.GetAddressOf());
    pDeviceContext->PSSetConstantBuffers(0, 1, pUniform.GetAddressOf());

    float fYaw = oSubject.fYaw, fPitch = oSubject.fPitch;
    const bool bHands = CCatalog::Hands(oSubject.iModel);

    if (bHands || bAgent)
    {
        SUniform oShadowUniform{};

        oShadowUniform.vShape.z = bHands ? 5.f : 2.f;
        oShadowUniform.vRegion.w = 1;
        oShadowUniform.vTurn = {cosf(fYaw), sinf(fYaw), cosf(fPitch), sinf(fPitch)};

        D3D11_VIEWPORT oLightViewport{0, 0, 1024, 1024, 0, 1};
        ID3D11ShaderResourceView *pNullView = nullptr;

        pDeviceContext->PSSetShaderResources(27, 1, &pNullView);
        pDeviceContext->OMSetRenderTargets(0, nullptr, pSilhouette.Get());
        pDeviceContext->ClearDepthStencilView(pSilhouette.Get(), D3D11_CLEAR_DEPTH, 1, 0);
        pDeviceContext->VSSetConstantBuffers(1, 1, pSkin.GetAddressOf());
        pDeviceContext->UpdateSubresource(pUniform.Get(), 0, nullptr, &oShadowUniform, 0, 0);
        pDeviceContext->RSSetViewports(1, &oLightViewport);
        pDeviceContext->PSSetShader(nullptr, nullptr, 0);

        for (const auto &oPart : vParts)
            DrawPart(oPart);

        pDeviceContext->OMSetRenderTargets(1, pSceneView.GetAddressOf(), pDepth.Get());
        pDeviceContext->RSSetViewports(1, &oViewport);
        pDeviceContext->PSSetShader(pPs.Get(), nullptr, 0);
        pDeviceContext->PSSetShaderResources(27, 1, pShadow.GetAddressOf());
        pDeviceContext->PSSetSamplers(1, 1, pCompare.GetAddressOf());
    }
}

float CGraphics::FitObject(const SSurface &oItem, SUniform &oUniform, bool bHands)
{
    float fPerspective = fHeight < .46f ? .49f : fDefaultPerspective;

    if (bHands)
    {
        fPerspective = oItem.bLarge ? .315f : .8f;
        oUniform.vEffect.x = oItem.bLarge ? 1.326f : 400.f / (480 * .75f);
    }

    float fExtent = 0;

    for (const auto &arrPosition : bHands ? vPosed : vPositions)
    {
        float fYawX = arrPosition[0] * oUniform.vTurn.x + arrPosition[2] * oUniform.vTurn.y,
              fYawZ = arrPosition[2] * oUniform.vTurn.x - arrPosition[0] * oUniform.vTurn.y;
        float fPitchY = arrPosition[1] * oUniform.vTurn.z - fYawZ * oUniform.vTurn.w,
              fPitchZ = fYawZ * oUniform.vTurn.z + arrPosition[1] * oUniform.vTurn.w;
        float fLimit = std::max(fabsf(fYawX) / oItem.fLimitX, 1.5f * fabsf(fPitchY) / oItem.fLimitY);

        fExtent = std::max(fExtent, fLimit / (1 + fPerspective * fPitchZ));
    }

    if (fExtent > 0)
        oUniform.vEffect.x = std::min(oUniform.vEffect.x, .966f / fExtent);

    return fPerspective;
}

void CGraphics::DrawSurface(const SSurface &oItem, const SPreviewPass &oPass, ELayer eLayer)
{
    auto pDeviceContext = pContext.Get();
    const bool bAttached = eLayer != ELayer::Subject, bGlove = eLayer == ELayer::Gloves;
    const bool bHands = oPass.bHands;
    float fYaw = oPass.fYaw, fPitch = oPass.fPitch;
    const bool bAgent = CCatalog::Agent(oItem.iModel);
    auto &oFinish = pCatalog->vItems.at(oItem.iModel).at(oItem.iSkin);
    auto &arrStickerIds = oItem.arrStickers;
    SUniform oUniform{};

    oUniform.vTurn = {cosf(fYaw), sinf(fYaw), cosf(fPitch), sinf(fPitch)};

    auto vTint = ImGui::ColorConvertU32ToFloat4(oItem.uColor);

    oUniform.vTint = {vTint.x, vTint.y, vTint.z, vTint.w};
    pDeviceContext->VSSetConstantBuffers(1, 1, pSkin.GetAddressOf());

    float fZoom = std::min(1.87f, 1.24f / std::max(.01f, fHeight));

    oUniform.vEffect = {fZoom, float(oItem.iSkin), oItem.fSeed, oItem.fWear};

    float fPerspective = bAgent || bAttached ? fDefaultPerspective : FitObject(oItem, oUniform, bHands);

    oUniform.vMarks = {float(arrStickerIds[0]), float(arrStickerIds[1]), float(arrStickerIds[2]), float(arrStickerIds[3])};
    oUniform.vExtra = {float(arrStickerIds[4]), 0, float(oFinish.sPattern != "-"), 0};
    oUniform.vShape = {fWidth, fHeight, bAgent ? 2.f : 0.f, 0};

    if (bAttached)
        oUniform.vShape = {vHeldBounds.x, vHeldBounds.y, 3.f, 0};

    if (bGlove)
        oUniform.vShape = {1.f, 1.f, 4.f, 0};

    if (bHands)
        oUniform.vShape = {1.f, 1.f, 5.f, 0};

    const auto oMaterial = BindMaterial(oItem, oFinish, oUniform);
    size_t nFirstPart = bGlove ? iGloveStart : bAttached ? iPropStart : 0;
    size_t nPartEnd = vParts.size();

    if (bGlove)
        nPartEnd = iPropStart;
    else if (bAgent && iGloveStart != iPropStart)
        nPartEnd = iGloveStart;
    else if (!bAttached && oPass.bAttachment)
        nPartEnd = iPropStart;

    for (size_t nPart = nFirstPart; nPart < nPartEnd; ++nPart)
    {
        auto &oPart = vParts[nPart];

        if (bAgent && nPart >= iPropStart)
        {
            oUniform.vDetails.w = 0;
            oUniform.vTint = {};
            oUniform.vStyle = {};
        }

        bool bSkipFinish = oMaterial.bExclude && nPart != nFirstPart;
        bool bCoat = oMaterial.bPearl && !bSkipFinish;

        oUniform.vRegion.x = 0;

        string sOutfitPath;

        if (bAgent && oItem.iModel == 110 && nPart < 3)
        {
            sOutfitPath = string("porcelain/110/") + (nPart == 1 ? "body/" : nPart == 2 ? "legs/" : "");
            oUniform.vRegion.x = float(nPart + 1);
        }

        oUniform.vDetails.x = float(oPart.sNormal != "-");
        oUniform.vDetails.y = float(oMaterial.bOverrideMask || oPart.sMask != "-");
        oUniform.vShape.w = oPart.sAo != "-" ? 1.f : 0.f;

        auto pFabric = bAgent ? TextureFor("rough-" + oPart.sNormal) : nullptr;

        if (bAgent)
            oUniform.vDetails.y = float(pFabric != nullptr);

        if (oUniform.vRegion.x == 1)
            pFabric = TextureFor(sOutfitPath + "rough");

        pDeviceContext->PSSetShaderResources(17, 1, &pFabric);

        auto pFace = sOutfitPath.empty() ? nullptr : TextureFor(sOutfitPath + "face");

        pDeviceContext->PSSetShaderResources(26, 1, &pFace);

        auto pUnpaintedMask = oMaterial.bHighResolution || bCoat ? nullptr : TextureFor(oPart.sUnpainted);

        pDeviceContext->PSSetShaderResources(16, 1, &pUnpaintedMask);
        oUniform.vInputs =
            {bSkipFinish ? -1.f : oPart.fUvSize, float(pUnpaintedMask != nullptr), float(oPart.sRough != "-"), fPerspective};

        ID3D11ShaderResourceView *arrTextures[5]{};

        arrTextures[0] = TextureFor(oPart.sBase);
        arrTextures[1] = TextureFor(oMaterial.bHighResolution ? "fullColor" : oFinish.sPattern);
        arrTextures[2] = TextureFor(oMaterial.bHighResolution && !bSkipFinish ? "fullAo" : oPart.sAo);
        arrTextures[3] = TextureFor(oPart.sNormal);
        arrTextures[4] = TextureFor(oMaterial.bOverrideMask ? "fadeMask" : oPart.sMask);

        if (!sOutfitPath.empty())
        {
            arrTextures[0] = TextureFor(sOutfitPath + "color");
            arrTextures[2] = TextureFor(sOutfitPath + "ao");
            arrTextures[3] = TextureFor(sOutfitPath + "normal");
            oUniform.vShape.w = 1;
            oUniform.vDetails.x = 1;
            oUniform.vInputs.z = 1;
        }

        if (bCoat)
            arrTextures[1] = TextureFor(oMaterial.sPrint + "color");

        if (oUniform.vRegion.z)
            arrTextures[1] = TextureFor("finish/rubber/pattern");

        if (oItem.iModel == 18 && oFinish.bLegacy && pCatalog->mFiles.contains("model18L"))
        {
            oUniform.vInputs.y = 2;
            arrTextures[2] = TextureFor("finish/rubber/coverage");
            oUniform.vShape.w = 1;
        }

        if (bHands && oPart.fUvSize < 0)
        {
            arrTextures[0] = TextureFor("arm/skin");
            arrTextures[3] = TextureFor("arm/layers");
            oUniform.vDetails.x = 1;
            oUniform.vShape.w = 0;
        }

        if (oMaterial.pObjectNormal && oPart.fUvSize >= 0)
        {
            arrTextures[3] = oMaterial.pObjectNormal;
            oUniform.vDetails.x = 1;
        }

        pDeviceContext->UpdateSubresource(pUniform.Get(), 0, nullptr, &oUniform, 0, 0);

        auto pRoughnessMap = TextureFor(sOutfitPath.empty() ? oPart.sRough : sOutfitPath + "metal");

        pDeviceContext->PSSetShaderResources(10, 1, &pRoughnessMap);
        pDeviceContext->PSSetShaderResources(0, 5, arrTextures);
        DrawPart(oPart);
    }
}

bool SSurface::SameFrame(const SSurface &oOther) const
{
    if (iModel != oOther.iModel || iSkin != oOther.iSkin || bLarge != oOther.bLarge)
        return false;

    if (fYaw != oOther.fYaw || fPitch != oOther.fPitch)
        return false;

    if (fLimitY != oOther.fLimitY || fLimitX != oOther.fLimitX)
        return false;

    if (fSeed != oOther.fSeed || fWear != oOther.fWear || arrColors != oOther.arrColors || uColor != oOther.uColor)
        return false;

    if (iModelStyle != oOther.iModelStyle || iOverlayStyle != oOther.iOverlayStyle || uOverlay != oOther.uOverlay)
        return false;

    auto fnSamePosition = [](ImVec2 vLeft, ImVec2 vRight)
    {
        return vLeft.x == vRight.x && vLeft.y == vRight.y;
    };

    return arrStickers == oOther.arrStickers && std::ranges::equal(arrDecals, oOther.arrDecals, fnSamePosition);
}

ImTextureID CGraphics::Preview(const SSurface &oSubject)
{
    auto &oFinish = pCatalog->vItems.at(oSubject.iModel).at(oSubject.iSkin);
    const bool bHands = CCatalog::Hands(oSubject.iModel);
    const char *pszMeshType = bHands ? (oSubject.bLarge ? "gloveView" : "glove") : "model";
    string sMesh = pszMeshType + std::to_string(oSubject.iModel);

    if (oFinish.bLegacy && pCatalog->mFiles.contains(sMesh + "L"))
        sMesh += "L";

    if (!pCatalog->mFiles.contains(sMesh))
        return Image(oFinish.sIcon);

    const bool bAgent = CCatalog::Agent(oSubject.iModel);

    // The glove panel already downsamples the 1536x1024 surface into a 720x480 view.
    ResizeScene(oSubject.bLarge && iWidth > 1660 ? 2304 : 1536, bHands && !oSubject.bLarge);

    if (!bAgent && !bHands && bRendered && oPrevious.SameFrame(oSubject))
        return (ImTextureID)pPreview.Get();

    oPrevious = oSubject;
    bRendered = true;

    int iPose = -1;

    if (bAgent)
    {
        bool bTeam = pCatalog->vItems[oSubject.iModel][0].sKey.starts_with("tm_");

        iPose = oSubject.iPose >= 0 ? oSubject.iPose : (bTeam ? 2 : 34);
    }

    string sAttachment;

    if (bAgent && oSubject.iHeld >= 0)
    {
        sAttachment = "model" + std::to_string(oSubject.iHeld);

        const auto &oHeldFinish = pCatalog->vItems.at(oSubject.iHeld).at(oSubject.iFinish);

        if (oHeldFinish.bLegacy && pCatalog->mFiles.contains(sAttachment + "L"))
            sAttachment += "L";
    }

    Mesh(sMesh, iPose, sAttachment);

    if (bAgent)
        Animate(iPose, oSubject.fTime, sAttachment);

    if (bHands)
        GloveAnimation(oSubject.fTime, oSubject.bLarge);

    BeginScene(oSubject, bAgent);

    SPreviewPass oPass{oSubject.fYaw, oSubject.fPitch, bHands, !sAttachment.empty()};

    if (sAttachment.empty() && iGloveStart == iPropStart)
        DrawSurface(oSubject, oPass, ELayer::Subject);
    else
    {
        SSurface oBody = oSubject;

        oBody.uColor = 0;
        oBody.arrStickers = {};
        oBody.fWear = 0;
        DrawSurface(oBody, oPass, ELayer::Subject);
    }

    if (iGloveStart != iPropStart)
    {
        SSurface oGloves{oSubject.iGlove, oSubject.iGloveSkin};

        oGloves.uColor = oSubject.uGloveColor;
        oGloves.arrColors = oSubject.arrGloveColors;
        oGloves.fSeed = oSubject.fGloveSeed;
        oGloves.fWear = oSubject.fGloveWear;
        DrawSurface(oGloves, oPass, ELayer::Gloves);
    }

    if (!sAttachment.empty() || iGloveStart != iPropStart)
    {
        SSurface oHeld = oSubject;
        CRenderSupport::CReader oPoseHeader{pCatalog->mFiles.at("pose" + std::to_string(iPose))};

        oHeld.iModel = sAttachment.empty() ? oPoseHeader.Next<int>() : oSubject.iHeld;
        oHeld.iSkin = sAttachment.empty() ? 0 : oSubject.iFinish;
        DrawSurface(oHeld, oPass, ELayer::Held);
    }

    auto pDeviceContext = pContext.Get();

    pDeviceContext->OMSetRenderTargets(0, nullptr, nullptr);

    if (pSamples)
        pDeviceContext->ResolveSubresource(pScene.Get(), 0, pSamples.Get(), 0, DXGI_FORMAT_R8G8B8A8_UNORM);

    if (mTextures.size() > 110)
    {
        const auto fnExpired = [](auto &oEntry)
        {
            return oEntry.second.iFrame + 2 < ImGui::GetFrameCount();
        };

        std::erase_if(mTextures, fnExpired);
    }

    return (ImTextureID)pPreview.Get();
}
