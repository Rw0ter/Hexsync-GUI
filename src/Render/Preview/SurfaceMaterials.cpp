#include "Render/Graphics.h"
#include "Render/Preview/PreviewPass.h"
#include "Render/Device/RenderSupport.h"

ID3D11ShaderResourceView *CGraphics::BindTextile(const SFinish &oFinish, SUniform &oUniform)
{
    auto pDeviceContext = pContext.Get();
    ID3D11ShaderResourceView *arrClothTextures[7]{}, *arrFiberTextures[8]{}, *pObjectMap{}, *pObjectNormal{};

    if (auto itWeave = pCatalog->mFiles.find("weave/" + oFinish.sKey); itWeave != pCatalog->mFiles.end())
    {
        CRenderSupport::CReader oWeaveReader{itWeave->second};

        for (auto &vEntry : oUniform.vWeave)
            vEntry = oWeaveReader.Next<DirectX::XMFLOAT4>();

        for (int iTexture = 0; iTexture < 7; iTexture++)
        {
            string sKey = oWeaveReader.Text();

            if (iTexture >= 3)
                arrClothTextures[iTexture] = TextureFor(sKey);
        }

        auto itTextile = pCatalog->mFiles.find("textile/" + oFinish.sKey);

        if (itTextile == pCatalog->mFiles.end())
            throw std::runtime_error("Missing textile: " + oFinish.sKey);

        CRenderSupport::CReader oLayerReader{itTextile->second};

        for (int iLayer = 0; iLayer < 12; iLayer++)
            oUniform.vTextile[iLayer] = oLayerReader.Next<DirectX::XMFLOAT4>();

        auto fnReadTexture = [&]()
        {
            string sKey = oLayerReader.Text();
            auto pTexture = TextureFor(sKey);

            if (!pTexture)
                throw std::runtime_error("Incomplete textile: " + oFinish.sKey + " " + sKey);

            return pTexture;
        };

        pObjectMap = fnReadTexture();
        arrClothTextures[2] = fnReadTexture();
        pObjectNormal = fnReadTexture();

        for (auto &pFiberTexture : arrFiberTextures)
            pFiberTexture = fnReadTexture();

        oUniform.vTextile[12] = oLayerReader.Next<DirectX::XMFLOAT4>();
        arrClothTextures[0] = fnReadTexture();
        arrClothTextures[1] = fnReadTexture();
    }

    pDeviceContext->PSSetShaderResources(19, 7, arrClothTextures);
    pDeviceContext->PSSetShaderResources(28, 8, arrFiberTextures);
    pDeviceContext->PSSetShaderResources(36, 1, &pObjectMap);

    return pObjectNormal;
}

void CGraphics::SetPalette(const SSurface &oItem, const string &sKey, SUniform &oUniform, bool bBlade, bool bOverrideMask)
{
    auto itPalette = pCatalog->mFiles.find("paint/" + sKey);

    oUniform.vDetails.z = oUniform.vBounds.w;

    bool bGamma = sKey.contains("gamma_doppler") || sKey.contains("emerald_marbleized");
    bool bFade = sKey.starts_with("aa_fade") || sKey == "aa_awp_fade";
    bool bGem = sKey.contains("marbleized") || sKey.starts_with("am_doppler") || sKey.contains("marble_fade");

    oUniform.vExtra.y = bGamma ? 1.f : 0.f;

    if (bGamma)
        oUniform.vExtra.w = float(sKey.contains("emerald"));
    else if (bFade)
        oUniform.vExtra.w = 3.f;
    else
        oUniform.vExtra.w = bGem ? 2.f : 0.f;

    if (itPalette != pCatalog->mFiles.end())
    {
        auto vPaletteBytes = itPalette->second;

        oUniform.vDetails.z = vPaletteBytes[0];

        for (int iColor = 0; iColor < 4; iColor++)
            oUniform.vColors[iColor] = {
                vPaletteBytes[iColor * 3 + 1] / 255.f,
                vPaletteBytes[iColor * 3 + 2] / 255.f,
                vPaletteBytes[iColor * 3 + 3] / 255.f,
                1
            };
    }

    for (int iColor = 0; iColor < 8; ++iColor)
    {
        if (!oItem.arrColors[iColor])
            continue;

        auto vColor = ImGui::ColorConvertU32ToFloat4(oItem.arrColors[iColor]);

        if (oUniform.vWeave[13].x > 0)
        {
            oUniform.vWeave[iColor].x = vColor.x;
            oUniform.vWeave[iColor].y = vColor.y;
            oUniform.vWeave[iColor].z = vColor.z;
        }
        else if (iColor < 4)
            oUniform.vColors[iColor] = {vColor.x, vColor.y, vColor.z, 1};
    }

    if (bFade)
    {
        bool bReverse = sKey.starts_with("aa_fade_metallic") || sKey == "aa_fade_red_blue" || bBlade;

        oUniform.vBounds.z = bReverse ? -1.f : bOverrideMask ? 2.f : 1.f;

        if (sKey == "aa_fade_red_blue")
            oUniform.vBounds.z = -2;

        oUniform.vDetails.z = 5;
    }
}

CGraphics::SMaterial CGraphics::BindMaterial(const SSurface &oItem, const SFinish &oFinish, SUniform &oUniform)
{
    auto pDeviceContext = pContext.Get();
    const bool bAgent = CCatalog::Agent(oItem.iModel);
    const auto &sKey = oFinish.sKey;
    const auto &arrStickerIds = oItem.arrStickers;
    ID3D11ShaderResourceView *arrMaterialMaps[4]{};
    auto itParams = pCatalog->mFiles.find("params/" + sKey);

    if (itParams != pCatalog->mFiles.end())
    {
        CRenderSupport::CReader oReader{itParams->second};

        oUniform.vPaint = oReader.Next<DirectX::XMFLOAT4>();
        oUniform.vPattern = oReader.Next<DirectX::XMFLOAT4>();
        oUniform.vBounds = oReader.Next<DirectX::XMFLOAT4>();

        for (auto &pSlot : arrMaterialMaps)
            pSlot = TextureFor(oReader.Text());

        oUniform.vMaps = {
            float(arrMaterialMaps[0] != nullptr),
            float(arrMaterialMaps[1] != nullptr),
            float(arrMaterialMaps[2] != nullptr),
            float(arrMaterialMaps[3] != nullptr)
        };
    }

    if (sKey == "cu_ak47_rubber")
    {
        oUniform.vRegion.z = 1;
        oUniform.vMaps = {};
        arrMaterialMaps[0] = TextureFor("finish/rubber/rough");
        arrMaterialMaps[1] = TextureFor("finish/rubber/wear");
    }

    bool bHighResolution = sKey == "cu_ssg08_scorpion";

    if (bHighResolution)
    {
        arrMaterialMaps[2] = TextureFor("fullNormal");
        arrMaterialMaps[3] = nullptr;
        oUniform.vMaps.z = 1;
        oUniform.vMaps.w = 0;
    }

    string sPrint = "porcelain/" + sKey + "/";
    bool bPearl = pCatalog->mFiles.contains(sPrint + "color");

    if (bPearl)
    {
        arrMaterialMaps[0] = TextureFor(sPrint + "rough");
        arrMaterialMaps[1] = nullptr;
        arrMaterialMaps[2] = TextureFor(sPrint + "normal");
        arrMaterialMaps[3] = TextureFor(sPrint + "mask");
        oUniform.vMaps = {float(arrMaterialMaps[0] != nullptr), 0, 1, 0};
        oUniform.vRegion.y = sKey == "awp_printstream" ? 2.f : 1.f;
    }

    auto pObjectNormal = BindTextile(oFinish, oUniform);

    pDeviceContext->PSSetShaderResources(12, 4, arrMaterialMaps);

    bool bBlade = oItem.iModel == 22 || (oItem.iModel >= 56 && oItem.iModel <= 76);
    bool bOverrideMask = sKey == "aa_fade_m4a1s";

    SetPalette(oItem, sKey, oUniform, bBlade, bOverrideMask);
    oUniform.vDetails.w = float(oItem.iModelStyle);

    if (bAgent && oItem.iModelStyle == 6)
        oUniform.vEffect.z = oItem.fTime;

    auto vOverlay = ImGui::ColorConvertU32ToFloat4(oItem.uOverlay);

    oUniform.vStyle = {vOverlay.x, vOverlay.y, vOverlay.z, float(oItem.iOverlayStyle)};

    ID3D11ShaderResourceView *arrDecalTextures[5]{};

    for (int iDecal = 0; iDecal < 5; iDecal++)
    {
        oUniform.vDecals[iDecal] = {oItem.arrDecals[iDecal].x, oItem.arrDecals[iDecal].y, 0, 0};

        if (arrStickerIds[iDecal] > 0)
            arrDecalTextures[iDecal] = TextureFor("decal" + std::to_string(arrStickerIds[iDecal] - 1));
    }

    pDeviceContext->PSSetShaderResources(5, 5, arrDecalTextures);

    int iProbe = bAgent ? 1 : (CCatalog::Hands(oItem.iModel) ? 2 : 0);

    pDeviceContext->PSSetShaderResources(11, 1, arrProbes[iProbe].GetAddressOf());

    auto pSatin = bBlade ? TextureFor("satin" + std::to_string(oItem.iModel)) : nullptr;

    pDeviceContext->PSSetShaderResources(18, 1, &pSatin);
    oUniform.vStage = {float(bBlade), float(pSatin != nullptr), float(bHighResolution), float(sKey.contains("sapphire"))};

    bool bExclude = oFinish.bLegacy && pCatalog->mFiles.contains("exclude/" + sKey);

    return {bHighResolution, bPearl, bOverrideMask, bExclude, sPrint, pObjectNormal};
}
