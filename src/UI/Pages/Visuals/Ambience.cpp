#include "UI/Pages/Catalog/PageCatalog.h"
#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"

void CMenu::WorldView()
{
    const auto pItems = CItems::Mark(*this);
    const CScopedValue oTextFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);
    auto &oCfg = *pConfig;
    int &iMap = oCfg.EditNumber("map");
    int &iMapMask = oCfg.EditNumber("maps", 1);

    iMapMask |= 1;

    const auto pPages = CPageCatalog::Mark();
    const auto vMapNames = pPages->MapNames();
    const int iMapCount = int(vMapNames.size());
    const auto &oEffects = pPages->AmbienceGroup();

    if (iMap < 0 || iMap >= iMapCount || !(iMapMask & (1 << iMap)))
        iMap = 0;

    pItems->Text(249, 52.125f, "Map Selection", CTheme::clrDim, 17);

    auto fnActions = [&](int iIndex, float fPositionY, bool bHeader)
    {
        const auto sId = to_string(iIndex);
        const bool bPaste = !sMapSource.empty() && sMapSource != sId;
        const int iCount = 1 + int(bPaste) + (bHeader ? 0 : 1 + int(iIndex != 0));
        const SBox rcBounds{bHeader ? 940.f : 542.f, fPositionY, bHeader ? 126.f : 129.f, 17.f + iCount * 39};

        Open({Action, rcBounds, {}, bHeader ? "Map Copy" : "Map", sId});
    };

    auto fnPanorama = [&](SBox rcPanorama, int iIndex, float fOpacity)
    {
        auto hImage = pGraphics->Image("mapArt" + to_string(std::max(2, iIndex)));

        if (!hImage)
            return;

        Color clrTint = CColor::Rgb(0xffffff);

        if ((iMapMask & (1 << iIndex)) && Effective("map" + to_string(iIndex) + "/Enabled", 1))
        {
            const auto sPrefix = "map" + to_string(iIndex) + "/" + oEffects.sName + "/";

            auto fnGrade = [&](string_view sEffect, float fAmount)
            {
                const auto itEffect = std::ranges::find(oEffects.vRows, sEffect, &SSetting::sLabel);

                if (itEffect == oEffects.vRows.end())
                    return;

                const auto sKey = sPrefix + itEffect->sLabel;

                if (!Effective(sKey, itEffect->iDefault))
                    return;

                const Color clrEffect = Effective(sKey + ".rgb", CColor::Rgb(itEffect->iColor));

                clrTint = CColor::Mix(clrTint, clrEffect | IM_COL32_A_MASK, fAmount * float(clrEffect >> IM_COL32_A_SHIFT) / 255.f);
            };

            if (!Effective(sPrefix + "Removals/2D Skybox"))
                fnGrade("Sky", .32f);

            if (!Effective(sPrefix + "Removals/Sunlight"))
                fnGrade("Sunlight", .12f);

            fnGrade("Nightmode", .43f);

            if (Effective(sPrefix + "Fullbright"))
                fOpacity *= 1.13f;
        }

        auto iFirstVertex = pDraw->VtxBuffer.Size;
        auto vTopLeft = pItems->Pos(rcPanorama.fX, rcPanorama.fY);
        auto vBottomRight = pItems->Pos(rcPanorama.Right(), rcPanorama.Bottom());

        pDraw->AddImageRounded(
            hImage,
            vTopLeft,
            vBottomRight,
            {0, .32f},
            {1, .58f},
            CColor::Alpha(clrTint, fOpacity * fAlpha),
            15 * fScale);

        for (int iVertex = iFirstVertex; iVertex < pDraw->VtxBuffer.Size; ++iVertex)
        {
            auto &oVertex = pDraw->VtxBuffer[iVertex];
            float fFade = (oVertex.pos.x - vTopLeft.x) / (rcPanorama.fWidth * fScale);

            oVertex.col = CColor::Alpha(oVertex.col, fFade * fFade);
        }
    };

    const Color clrLeft = CColor::Themed(CColor::Rgb(0x151620), CColor::Rgb(0xf1f1f1, 142));
    const Color clrRight = CColor::Themed(CColor::Rgb(0x191922), CColor::Rgb(0xcfcfd1, 175));
    const Color clrSelected = CColor::Themed(CColor::Rgb(0x535c88), CColor::Rgb(0x7981ba));
    constexpr float fMapLeft = 250.5f, fMapWidth = 302.5f, fMapPitch = 56.25f;
    const auto fnMapLabel = [&](float fTop, const string &sName, Color clrLabel)
    {
        pItems->Text(fMapLeft + 14.69f, fTop + 22.44f, sName, clrLabel, SControlText::fPreview);
    };

    float fRowY = 80.75f;

    for (int iMapIndex = 0; iMapIndex < iMapCount; ++iMapIndex)
    {
        if (!(iMapMask & (1 << iMapIndex)))
            continue;

        SBox rcArea{fMapLeft, fRowY, fMapWidth, 44};
        float fSelection = pItems->Animate("map/" + to_string(iMapIndex), float(iMapIndex == iMap), 22, float(iMapIndex == iMap));

        pItems->Gradient(rcArea, clrLeft, clrRight, 15);
        fnPanorama(rcArea, iMapIndex, iMapIndex < 2 ? .11f : .25f);

        auto sId = to_string(iMapIndex);
        auto oToggle = CControls::Mark()->Toggle(vMapNames[iMapIndex], true, {.sKey = "map" + sId + "/Enabled"});
        float fReveal = pItems->Animate("map/hover" + sId, pItems->Hover(rcArea) || !pItems->Value(oToggle) ? 1.f : 0.f, 22);

        if (pItems->Hover(rcArea))
            pItems->Fill(rcArea, CColor::Alpha(CTheme::clrAccent, .05f), 15);

        pItems->Border(rcArea, 15, CColor::Mix(CTheme::clrLine, clrSelected, fSelection));
        fnMapLabel(fRowY, vMapNames[iMapIndex], CTheme::clrInk);

        if (fReveal > .01f)
        {
            SBox rcToggle{476, fRowY + 12, 32, 20};

            mFields[oToggle.sKey] = oToggle;

            float fToggleState =
                pItems->Animate("active/" + oToggle.sKey, float(pItems->Value(oToggle)), 22, float(pItems->Value(oToggle)));

            pItems->Fill(rcToggle, CColor::Alpha(CColor::Mix(CTheme::clrField, CTheme::clrAccent, fToggleState), fReveal), 10);
            pItems->Dot(rcToggle.fX + 10 + 12 * fToggleState, rcToggle.Cy(), 8, CColor::Alpha(CColor::Rgb(0xf5f6ff), fReveal));
            RightClick(rcToggle.In(-3), oToggle);

            if (pItems->Click(rcToggle.In(-3)))
                pItems->Base(oToggle) = !pItems->Value(oToggle);
        }

        if (pItems->Tool(525, fRowY + 22, 0xf141, "Map actions"))
            fnActions(iMapIndex, fRowY + 31, false);

        if (pItems->Click(rcArea))
            iMap = iMapIndex;

        fRowY += fMapPitch;
    }

    int iNext = 1;

    while (iNext < iMapCount && (iMapMask & (1 << iNext)))
        ++iNext;

    if (iNext < iMapCount)
    {
        SBox rcAdd{fMapLeft, fRowY, fMapWidth, 44};

        pItems->Panel(rcAdd, 14);
        fnPanorama(rcAdd, iNext, .13f);

        Color clrText = pItems->Hover(rcAdd) ? CTheme::clrWhite : CColor::Mix(CTheme::clrMuted, CTheme::clrInk, .48f);

        if (pItems->Hover(rcAdd))
            pItems->Fill(rcAdd, CColor::Alpha(CTheme::clrAccent, .06f), 14);

        fnMapLabel(fRowY, vMapNames[iNext], clrText);

        for (int iDash = 0; iDash < 3; ++iDash)
        {
            float fOffset = 5.f * iDash;

            pItems->Fill({468 + fOffset, fRowY + 15, 3.5f, 1.5f}, clrText, .6f);
            pItems->Fill({467, fRowY + 16 + fOffset, 1.5f, 3.5f}, clrText, .6f);

            if (iDash < 2)
            {
                pItems->Fill({468 + fOffset, fRowY + 28, 3.5f, 1.5f}, clrText, .6f);
                pItems->Fill({480, fRowY + 16 + fOffset, 1.5f, 3.5f}, clrText, .6f);
            }
        }

        pItems->Icon(481, fRowY + 26, 0xf055, clrText, 10);
        pItems->Text(497.86f, fRowY + 22.44f, "Add", clrText, SControlText::fPreview, 0, pMedium ? pMedium : pFont);

        if (pItems->Click(rcAdd))
            Open({Maps, {428, fRowY + 40, 230, 11.f + 37.f * iMapCount}});
    }

    if (pItems->Tool(923, 30, 0xf141, "Map actions"))
        fnActions(iMap, 40, true);

    if (pItems->Tool(960, 30, 0xf00d, "Close"))
        Back();

    pItems->GroupBox({572, 68.125f, 407, 0}, oEffects, "map" + to_string(iMap));
}
