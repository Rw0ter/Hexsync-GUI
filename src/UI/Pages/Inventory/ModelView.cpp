#include "UI/Pages/Inventory/ItemData.h"
#include "UI/Menu/Menu.h"

class CModelPreview
{
  public:
    static int HoldingPose(int iId, int iTeam)
    {
        switch (iId)
        {
        case 0:
        case 9:
        case 12:
        case 15:
        case 19:
        case 23:
        case 46:
        case 47:
        case 51:
            return iTeam ? 2 : 7;
        case 1:
        case 17:
            return iTeam ? 1 : 13;
        case 2:
            return 17;
        case 3:
            return 30 + iTeam;
        case 4:
            return 12;
        case 6:
            return 10 + iTeam;
        case 7:
        case 13:
            return 18;
        case 8:
            return iTeam ? 6 : 3;
        case 10:
        case 21:
        case 49:
            return 20 + iTeam;
        case 14:
            return iTeam ? 6 : 0;
        case 16:
            return 6;
        case 20:
            return 14;
        case 44:
            return 16;
        case 45:
            return 19;
        case 48:
            return 24 + iTeam;
        case 50:
            return 26 + iTeam;
        case 52:
            return 22 + iTeam;
        case 53:
            return 4;
        case 55:
            return iTeam ? 5 : 8;
        case 71:
            return 32 + iTeam;
        default:
            if (iId == 22 || iId >= 56)
                return 28 + iTeam;

            return iTeam ? 9 : 15;
        }
    }

    static float ModelHeight(SBox rcArea, int iId, bool bLarge)
    {
        if (CCatalog::Agent(iId))
            return rcArea.fHeight * 1.023f;

        if (CCatalog::Hands(iId))
            return std::min(rcArea.fWidth / 1.5f, bLarge ? rcArea.fHeight * 1.54f : 480.f);

        constexpr int arrCompact[] = {0, 3, 6, 9, 12, 15, 19, 23, 46, 47, 51};
        const float fNominal = bLarge ? std::min(709.f, rcArea.fHeight) : 254.f;
        const float fHeight = std::min(fNominal, rcArea.fWidth / 1.5f);

        if (std::ranges::find(arrCompact, iId) != std::end(arrCompact))
            return fHeight * .747f;

        if (iId < 77)
            return std::min(rcArea.fWidth / 1.5f, fHeight * (bLarge ? 1.49f : 1.42f));

        return fHeight;
    }
};

void CMenu::DrawModel(SBox rcArea, int iModel, int iSkin, const string &sPrefix, bool bInteractive)
{
    auto &oConfig = *pConfig;
    const bool bAgent = CCatalog::Agent(iModel);
    const bool bGloves = CCatalog::Hands(iModel);

    bInteractive = bInteractive && !bAgent && !bGloves && CCatalog::Mesh(iModel);

    if (bInteractive && oItems.Hover(rcArea) && ImGui::IsMouseDoubleClicked(0))
        fPitch = fYaw = 0;

    const auto vDelta = ImGui::GetIO().MouseDelta;

    if (bInteractive && oConfig.Number(sPrefix + "move"))
    {
        const auto sKey = CItemData::StickerKey(sPrefix, iSticker);

        if (oConfig.Number(sKey) && oItems.Drag(rcArea, "decal/" + sKey + "/" + oConfig.sPreset))
        {
            int &iStickerX = oConfig.EditNumber(sKey + "x");
            int &iStickerY = oConfig.EditNumber(sKey + "y");

            iStickerX = clamp(iStickerX + int(vDelta.x * 2), -650, 650);
            iStickerY = clamp(iStickerY + int(vDelta.y * 4), -120, 800);
        }
    }

    bool bDragging = bInteractive && oItems.Drag(rcArea, "model");

    if (bDragging)
    {
        fYaw -= vDelta.x * .014f / fScale;
        fPitch = clamp(fPitch + vDelta.y * .012f / fScale, -1.55f, 1.55f);
    }

    SSurface oInfo{iModel, iSkin};

    oInfo.bLarge = bLargeWindow;

    auto fnColors = [&](int iId, int iFinish, const string &sBase, auto &arrChannels, unsigned &uTint)
    {
        bool bFabric = pCatalog->mFiles.contains("weave/" + pCatalog->vItems[iId][iFinish].sKey);

        for (int iIndex = 0; iIndex < (bFabric ? 8 : 4); ++iIndex)
        {
            Color clrChannel = Effective(sBase + "Colors" + (iIndex ? to_string(iIndex) : ""));

            if (clrChannel && clrChannel != ItemColor(iId, iFinish, iIndex))
                arrChannels[iIndex] = clrChannel;
        }

        uTint = bFabric ? 0 : arrChannels[0];
    };

    oInfo.fYaw = bGloves ? 0 : fYaw;
    oInfo.fPitch = bGloves ? 0 : fPitch;

    if (bAgent)
    {
        if (iLastModel != iModel)
        {
            iLastModel = iModel;
            fAgentStart = fTime;
        }

        oInfo.fTime = std::max(0.f, fTime - fAgentStart);
        oInfo.fPitch = 0;
        oInfo.fYaw = .17f;

        if (sPrefix == "player")
            oInfo.iPose = 3;
        else if (int iGlove = Model(19); iGlove >= 77 && iGlove < 85)
        {
            auto sKey = ItemKey(iGlove);

            oInfo.iGlove = iGlove;
            oInfo.iGloveSkin = Skin(iGlove);
            oInfo.fGloveSeed = float(Effective(sKey + "Seed"));
            oInfo.fGloveWear = Effective(sKey + "Wear") * .01f;
            fnColors(iGlove, oInfo.iGloveSkin, sKey, oInfo.arrGloveColors, oInfo.uGloveColor);
        }
    }
    else
    {
        iLastModel = -1;

        if (bGloves)
            oInfo.fTime = std::max(0.f, fTime - fGloveStart);
        else
        {
            if (bDragging)
            {
                fYaw += fSwing;
                fSwing = 0;
                fRest = fTime + 1.25f;
                fIdle = 0;
            }
            else if (fTime > fRest)
            {
                fIdle += fDelta;

                float fEase = std::min(1.f, fIdle / 1.1f);

                fSwing = .329f * sinf(fIdle * .72f) * fEase * fEase * (3 - 2 * fEase);
            }

            oInfo.fYaw = fYaw + fSwing;
        }
    }

    oInfo.fSeed = float(Effective(sPrefix + "Seed"));
    oInfo.fWear = Effective(sPrefix + "Wear") * .01f;

    if (!bAgent)
        fnColors(iModel, iSkin, sPrefix, oInfo.arrColors, oInfo.uColor);

    oInfo.iModelStyle = Effective(sPrefix + "Model0");
    oInfo.iOverlayStyle = Effective(sPrefix + "Overlay1");
    oInfo.uOverlay = Effective(sPrefix + "Overlay1.rgb", CColor::Rgb(0x303652));

    if (oInfo.iModelStyle)
        oInfo.uColor = Effective(sPrefix + "Model0.rgb", CColor::Rgb(0x303652));

    const bool bPlayer = sPrefix == "player";
    bool bHideModel = false;
    string sGlow = sPrefix + "Glow";

    if (bPlayer)
    {
        string sGroup = Prefix() + (oConfig.oUi.EditNumber("side") ? "/TEAMMATE MODEL/" : "/ENEMY MODEL/");

        bHideModel = Effective(sGroup + "Disable Model Rendering") != 0;

        string sName = sGroup + "Player";

        sGlow = sGroup + "Glow";
        oInfo.iModelStyle = Effective(sName);

        if (oInfo.iModelStyle)
            oInfo.uColor = Effective(sName + ".rgb", CColor::Rgb(oConfig.oUi.EditNumber("side") ? 0xd7dcff : 0x95acff));
    }

    auto fnDecals = [&](const string &sBase, auto fnRead)
    {
        for (int iStickerIndex = 0; iStickerIndex < 5; ++iStickerIndex)
        {
            auto sKey = CItemData::StickerKey(sBase, iStickerIndex);

            oInfo.arrStickers[iStickerIndex] = fnRead(sKey);
            oInfo.arrDecals[iStickerIndex] = {fnRead(sKey + "x") * .001f, fnRead(sKey + "y") * .001f};
        }
    };

    fnDecals(
        sPrefix,
        [&](const string &sKey)
        {
            return oConfig.Number(sKey);
        });

    if (sPrefix == "portrait" && iHolding >= 0)
    {
        const int iId = iHolding;
        const int iSide = Team();
        const auto sKey = ItemKey(iId);

        oInfo.iHeld = iId;
        oInfo.iFinish = Skin(iId);
        oInfo.iPose = CModelPreview::HoldingPose(iId, iSide);

        if (iId == 14)
            oInfo.fYaw = iSide ? .59f : .23f;

        oInfo.fTime += 12;
        oInfo.fSeed = float(Effective(sKey + "Seed"));
        oInfo.fWear = Effective(sKey + "Wear") * .01f;
        fnColors(iId, oInfo.iFinish, sKey, oInfo.arrColors, oInfo.uColor);
        fnDecals(
            sKey,
            [&](const string &sName)
            {
                return Effective(sName);
            });
    }

    float fHeight = CModelPreview::ModelHeight(rcArea, iModel, bLargeWindow);

    if (iModel == 18 && bLargeWindow)
        fHeight = std::min(rcArea.fWidth / 1.5f, fHeight * 1.082f);

    if (bLargeWindow && bInspectCloser && bInteractive)
        fHeight = std::min(rcArea.fWidth / 1.5f, fHeight * 1.13f);

    if (!CCatalog::Mesh(iModel))
    {
        oItems.Picture(
            pCatalog->vItems[iModel][iSkin].sIcon,
            {rcArea.Mid() - fHeight / 2, rcArea.Cy() - fHeight / 2, fHeight, fHeight});

        return;
    }

    oInfo.fLimitY = bAgent ? 1.f : std::min(1.f, rcArea.fHeight / fHeight);
    oInfo.fLimitX = bAgent ? 1.f : std::min(1.f, rcArea.fWidth / (1.5f * fHeight));

    auto hTexture = pGraphics->Preview(oInfo);

    if (bHideModel)
        return;

    SBox rcView{rcArea.Mid() - .75f * fHeight, rcArea.Cy() - .5f * fHeight, 1.5f * fHeight, fHeight};

    if (bAgent && !bLargeWindow && sPrefix != "player")
    {
        if (oInfo.iHeld < 0 && !Team())
            rcView.fX += sPrefix == "portrait" ? 5.f : 16.f;

        if (oInfo.iHeld == 8 && Team())
            rcView.fX -= 8.f;
    }

    oItems.Clip(sPrefix == "portrait" ? SBox{214, rcArea.fY, 286, rcArea.fHeight} : rcArea);

    auto fnStamp = [&](ImTextureID hImage, Color clrTint, float fDeltaX = 0, float fDeltaY = 0)
    {
        const auto vTopLeft = oItems.Pos(rcView.fX + fDeltaX, rcView.fY + fDeltaY);
        const auto vBottomRight = oItems.Pos(rcView.Right() + fDeltaX, rcView.Bottom() + fDeltaY);

        pDraw->AddImage(hImage, vTopLeft, vBottomRight, {0, 0}, {1, 1}, clrTint);
    };

    const bool bTeammate = bPlayer && oConfig.oUi.EditNumber("side");

    if (Effective(sGlow, bTeammate))
    {
        const Color clrFallback = CColor::Rgb(bPlayer ? (bTeammate ? 0xceced6 : 0xc9c2e7) : 0xecebf0);
        const Color clrGlow = Effective(sGlow + ".rgb", clrFallback);

        fnStamp(pGraphics->Glow(), CColor::Alpha(clrGlow, fAlpha * .72f));
    }

    if (bAgent && Effective("Preview settings/Shadow", 1))
    {
        const auto clrShadow = CColor::Alpha(CColor::Rgb(0, 13), fAlpha);

        for (int iShadowLayer = 0; iShadowLayer < 6; iShadowLayer++)
            fnStamp(hTexture, clrShadow, -3 - iShadowLayer, 4 + iShadowLayer);

        const auto vCenter = oItems.Pos(rcView.Mid(), rcView.Bottom() - fHeight * .047f);
        const auto clrShade = CColor::Alpha(CColor::Rgb(0, 5), fAlpha);

        for (int iIndex = 1; iIndex <= 15; iIndex++)
        {
            float fRadius = (.09f + iIndex * .014f) * fHeight;

            pDraw->AddEllipseFilled(vCenter, {fRadius * fScale, fRadius * .106f * fScale}, clrShade, 0, 48);
        }
    }

    fnStamp(hTexture, CColor::Alpha(0xffffffff, fAlpha));

    if (Effective(sPrefix + "StatTrak") > 0)
    {
        SBox rcBounds{rcArea.fX + 10, rcArea.fY + 9, 113, 26};

        oItems.Fill(rcBounds, CColor::Rgb(0x181621, 219), 7);

        Color clrTint = CColor::Rgb(0xffa04b);

        if (Effective(sPrefix + "Colorize StatTrak"))
            clrTint = Effective(sPrefix + "Colorize StatTrak.rgb", CColor::Rgb(0xffffff));

        oItems.Text(
            rcBounds.fX + 9,
            rcBounds.Cy(),
            "ST   " + CItemData::CounterText(oConfig, sPrefix + "value"),
            clrTint,
            18,
            0,
            nullptr,
            97);
    }

    oItems.EndClip();
}
