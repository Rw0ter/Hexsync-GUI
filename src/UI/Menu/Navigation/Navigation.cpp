#include "UI/Menu/Navigation/ExtensionIcon.h"
#include "UI/Menu/Navigation/ProfileIcons.h"
#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include "UI/Core/Scope.h"
#include "imgui_internal.h"

void CMenu::Avatar(float fPositionX, float fPositionY, float fRadius)
{
    auto hTexture = pGraphics->Image("avatar/" + to_string(int(roundf(fRadius * 2 * fScale))));
    auto vStart = oItems.Pos(fPositionX - fRadius, fPositionY - fRadius);
    auto vEnd = oItems.Pos(fPositionX + fRadius, fPositionY + fRadius);

    pDraw->AddImageRounded(hTexture, vStart, vEnd, {0, 0}, {1, 1}, CColor::Alpha(0xffffffff, fAlpha), fRadius * fScale);
    pDraw->AddCircle(oItems.Pos(fPositionX, fPositionY), fRadius * fScale, CTheme::clrLine, 64, 1);
}

void CMenu::ProfilePane(SPopup &oPopup)
{
    auto rcBounds = oPopup.rcBounds;
    auto &oConfig = *pConfig;
    float fCurrentX = rcBounds.fX, fCurrentY = rcBounds.fY;

    Avatar(fCurrentX + 49, fCurrentY + 42, 25);
    oItems.Text(fCurrentX + 86, fCurrentY + 29, CMenuDefaults::szProfileName, CTheme::clrWhite, 22);
    oItems.Text(fCurrentX + 86, fCurrentY + 51, "Till: 36500 Days Left", CTheme::clrInk, 21);

    SBox rcRenew{fCurrentX + 84, fCurrentY + 62, 67, 22};

    oItems.Text(fCurrentX + 86, fCurrentY + 73, "Renew", CColor::Alpha(CTheme::clrAccent, oItems.Hover(rcRenew) ? 1.f : .62f), 21);

    if (oItems.Click(rcRenew))
        Open({Info, {rcBounds.Right(), fCurrentY + 42, 282, 122}});

    oItems.Rule(fCurrentX + 16, fCurrentY + 95, rcBounds.fWidth - 32);

    auto fnOption = [&](int iAt, int iGlyph, string sName, string sValues, int iInitial = 0)
    {
        auto oSetting = CControls::Mark()->Combo(sName, sValues, iInitial);

        oSetting.sKey = "$" + sName;

        SBox rcArea{fCurrentX + 8, fCurrentY + iAt - 19.5f, rcBounds.fWidth - 16, 39};

        if (oItems.Hover(rcArea))
            oItems.Fill(rcArea, CTheme::clrField, 9);

        if (iGlyph)
            oItems.Icon(fCurrentX + 35, rcArea.Cy(), iGlyph);
        else
            CProfileIcons::Draw(
                pDraw,
                oItems.Pos(fCurrentX + 35, rcArea.Cy()),
                fScale,
                CColor::Alpha(CTheme::clrInk, fAlpha),
                sName);

        oItems.Text(fCurrentX + 63, rcArea.Cy(), sName, CTheme::clrInk, 21.5f);
        oItems.Text(rcBounds.Right() - 40, rcArea.Cy(), oItems.Display(oSetting, oItems.Value(oSetting)), CTheme::clrInk, 21, 1);
        oItems.Icon(rcBounds.Right() - 29, rcArea.Cy(), 0xf054, CTheme::clrInk, 13);
        RightClick(rcArea, oSetting);

        float fHeight = 14 + 39.f * oSetting.vChoices.size();

        if (oItems.Click(rcArea))
            Open(
                {List,
                    {rcBounds.Right(), rcArea.Cy() - fHeight * .25f - 1, 175, fHeight},
                    oSetting,
                    sName,
                    oSetting.sKey,
                    "",
                    {},
                    39});
    };

    fnOption(121, 0xf0ac, "Language", "English|简体中文");
    fnOption(160, 0, "Menu Scale", "Auto|75%|100%|125%|150%|175%|200%", 3);
    fnOption(199, 0, "ESP Scale", "Auto|100%|125%|150%|175%|200%");
    fnOption(238, 0, "Windows Scale", "75%|100%|125%|150%|175%|200%", 2);
    fnOption(277, 0, "Units", "Auto|Metric|Imperial");

    oItems.Icon(fCurrentX + 35, fCurrentY + 316, 0xf576);
    oItems.Text(fCurrentX + 63, fCurrentY + 316, "Style");

    SBox rcTheme{fCurrentX + 205, fCurrentY + 301, 30, 30};

    RightClick(rcTheme, {"$Light", "Light Mode", Switch, 0});

    if (oItems.Button(rcTheme, "themeSwitch"))
        oConfig.ValuesFor("$Light").EditNumber("$Light") ^= 1;

    oItems.Icon(rcTheme.Mid(), rcTheme.Cy(), 0xf185, CColor::Alpha(CTheme::clrInk, 1 - CTheme::fThemeLevel));
    oItems.Icon(rcTheme.Mid(), rcTheme.Cy(), 0xf186, CColor::Alpha(CTheme::clrInk, CTheme::fThemeLevel));
    oItems.SwatchAt({fCurrentX + 239, fCurrentY + 305, 20, 20}, {"$Accent", "Accent", Swatch, (int)CColor::Rgb(0x96a4ff)});
    oItems.Rule(fCurrentX + 16, fCurrentY + 338, rcBounds.fWidth - 32);

    fnOption(362, 0, "Safe Mode", "Disabled|Automatic|Forced on", 1);

    auto fnToggle = [&](float fCenterY, string sName, int iInitial)
    {
        auto oSetting = CControls::Mark()->Toggle(sName, iInitial);

        oSetting.sKey = "$" + sName;

        SBox rcRow{fCurrentX + 8, fCurrentY + fCenterY - 19.5f, rcBounds.fWidth - 16, 39};

        if (oItems.Hover(rcRow))
            oItems.Fill(rcRow, CTheme::clrField, 10);

        CProfileIcons::Draw(pDraw, oItems.Pos(fCurrentX + 35, rcRow.Cy()), fScale, CColor::Alpha(CTheme::clrInk, fAlpha), sName);
        oItems.Text(fCurrentX + 63, rcRow.Cy(), sName, CTheme::clrInk, 21.5f);
        oItems.SwitchAt({rcBounds.Right() - 64, rcRow.Cy() - 12.5f, 40, 25}, oSetting.sKey, oItems.Value(oSetting) != 0);
        RightClick(rcRow, oSetting);

        if (oItems.Click(rcRow))
            oItems.Base(oSetting) = !oItems.Value(oSetting);
    };

    fnToggle(400, "Synchronization", 1);
    fnToggle(439, "Developer Mode", 0);
    oItems.Rule(fCurrentX + 16, fCurrentY + 462, rcBounds.fWidth - 32);

    auto fnAction = [&](float fCenterY, int iIcon, const string &sName)
    {
        SBox rcArea{fCurrentX + 8, fCurrentY + fCenterY - 19.5f, rcBounds.fWidth - 16, 39};

        if (oItems.Hover(rcArea))
            oItems.Fill(rcArea, CTheme::clrField, 10);

        oItems.Icon(fCurrentX + 35, rcArea.Cy(), iIcon);
        oItems.Text(fCurrentX + 63, rcArea.Cy(), sName, CTheme::clrInk, 21.5f);

        return oItems.Click(rcArea);
    };

    if (fnAction(487, 0xf1f9, "About"))
        Open({Info, {rcBounds.Right(), fCurrentY + 389, 282, 122}});

    if (fnAction(526, 0xf086, "Chat"))
        Open({Info, {rcBounds.Right() + 2, fCurrentY + 466, 282, 122}, {}, "Chat"});
}

void CMenu::Sidebar()
{
    const CScopedValue oTextFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);

    oItems.Fill({21.75f, 17, 42, 42}, CColor::Rgb(0x050c16), 10);
    oItems.Monogram(43, 38);
    oItems.Text(
        73.42f,
        30.83f,
        "Hexsync",
        CColor::Rgb(0xf2f2f2),
        oBrand.pTitle ? 20.8f : 25.f,
        0,
        oBrand.pTitle ? oBrand.pTitle : pBold);
    oItems.Text(74.44f, 47.68f, "Counter-Strike 2", CTheme::clrMuted, oBrand.pSubtitle ? 11.45f : 13.4f, 0, oBrand.pSubtitle);
    oItems.Fill({12.5f, 68.75f, 187.5f, 1.25f}, CMenuStyle::CardLine());
    oItems.Rule(13, 697, 187);

    auto fnNav = [&](int iInputPage, string sLabel, int iIcon, float fPositionY, bool bChild = false)
    {
        float fCurrentX = bChild ? 31.f : 12.f;
        SBox rcArea{fCurrentX, fPositionY - 20, 200 - fCurrentX, 40};
        bool bSelected = iPage == iInputPage;
        float fFactor = oItems.Ease("nav" + sLabel, float(bSelected), float(bSelected));
        float fHeight = oItems.Ease("roll" + sLabel, float(oItems.Hover(rcArea)));

        oItems.Fill(
            rcArea,
            CColor::Themed(
                CColor::Rgb(0xe8e8fa, int(32 * fFactor + 11 * fHeight)),
                CColor::Rgb(0x22222a, int(16 * fFactor + 11 * fHeight))),
            10);

        auto clrTint = CColor::Mix(CTheme::clrMuted, CTheme::clrAccent, fFactor);

        if (iInputPage == Extensions)
            CNavigationIcons::Extension(pDraw, oItems.Pos(fCurrentX + 15, fPositionY - 6), fScale, CColor::Alpha(clrTint, fAlpha));
        else if (iInputPage == Misc)
            CNavigationIcons::Misc(pDraw, oItems.Pos(fCurrentX + 21, fPositionY), fScale, CColor::Alpha(clrTint, fAlpha));
        else
            oItems.Icon(
                fCurrentX + (iInputPage == Players || iInputPage == Legit ? 21.3f : 22.35f),
                fPositionY - .1f,
                iIcon,
                clrTint,
                17);

        oItems.Text(
            fCurrentX + (bChild ? 44.19f : 44.445f),
            fPositionY + .265f,
            sLabel,
            CColor::Mix(CTheme::clrMuted, CTheme::clrWhite, std::max(fFactor, fHeight * .62f)),
            22.13f,
            0,
            pMedium);

        if (oItems.Click(rcArea))
        {
            if (iInputPage == -1)
            {
                if (bExpanded)
                    bExpanded = false;
                else
                    Go(iSub, true);
            }
            else
                Go(iInputPage, true);
        }
    };

    // All expandable navigation rows use the same pitch, including partial
    // expansion frames. Only the two entries below Visuals are clipped.
    constexpr float fCurrentPitch = 46.25f;
    constexpr float fVisualsY = 260.38f;
    const auto fnCategory = [&](float fPositionY, const char *pszLabel)
    {
        oItems.Text(25.24f, fPositionY, pszLabel, CTheme::clrDim, 17);
    };

    fnCategory(90.83f, "AIMBOT");
    fnNav(Rage, "Rage", 0xf05b, 125.38f);
    fnNav(Legit, "Legit", 0xf8cc, 125.38f + fCurrentPitch);
    fnCategory(224.66f, "COMMON");
    fnNav(-1, "Visuals", 0xf03e, fVisualsY);
    fNav = oItems.Ease("visuals", float(bExpanded), fNav);

    if (fNav > .01f)
    {
        const CItems::CClipScope oClip(oItems, {0, 281, 212, 93 * fNav});

        fnNav(Players, "Players", 0xf007, fVisualsY + fCurrentPitch, true);
        fnNav(World, "World", 0xf7a2, fVisualsY + 2 * fCurrentPitch, true);
    }

    const float fDistance = 2 * fCurrentPitch * fNav;

    fnNav(Inventory, "Inventory", 0xf5fd, fVisualsY + fCurrentPitch + fDistance);
    fnNav(Misc, "Miscellaneous", 0, fVisualsY + 2 * fCurrentPitch + fDistance);
    fnCategory(405.84f + fDistance, "EXTENSIONS");
    fnNav(Extensions, "Extensions", 0, 440.38f + fDistance);

    SBox rcArea{11, 700, 190, 60};

    if (oItems.Hover(rcArea))
        oItems.Fill(rcArea, CColor::Rgb(0xffffff, 9), 10);

    Avatar(41, 732, 22);
    oItems.Text(75.18f, 721.9f, CMenuDefaults::szProfileName, CTheme::clrWhite, 22.15f);
    oItems.Text(75.12f, 742.6f, "36500 days left", CTheme::clrDim, 18.75f);
    oItems.Icon(187.4f, 731.8f, 0xf054, CTheme::clrInk, 14.65f);

    if (oItems.Click(rcArea))
        Open({Profile, rcProfileBox});
}

void CMenu::Header()
{
    auto &oConfig = *pConfig;

    oItems.Rule(226, 69, 760);

    if (!bSearch)
    {
        const CScopedValue oTextFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);
        constexpr float fPresetSize = CMenuMetrics::fLabel;
        float fWidth;
        {
            const CScopedValue oLiteral(oItems.bLiteral, true);

            fWidth = clamp(roundf(oItems.Width(oConfig.sPreset, fPresetSize)) + 104, 122.f, 226.f);
        }
        oItems.Panel({226, 17, fWidth, 37}, 7, CColor::Themed(CColor::Rgb(0x111219, 58), CColor::Rgb(0xe5e5e6, 120)));
        oItems.Fill({270, 17, 1, 37}, CTheme::clrLine);

        if (oItems.Tool(247.65f, 35.28f, fTime < fSavedUntil ? 0xf00c : 0xf0c7, "Save preset"))
        {
            oConfig.Save(oConfig.sPreset);
            oConfig.Flush();

            if (!oConfig.bFailed)
                fSavedUntil = fTime + 1.2f;
        }

        SBox rcName{270, 17, fWidth - 44, 37};
        {
            const CScopedValue oLiteral(oItems.bLiteral, true);

            oItems.ChoicePreview(
                {286.43f, 17.69f, fWidth - 88, 36},
                "header/preset",
                oConfig.sPreset,
                CTheme::clrInk,
                fPresetSize,
                oItems.Hover(rcName));
        }
        oItems.Icon(226 + fWidth - 21, 35, 0xf078, CTheme::clrInk, 12.45f);

        if (oItems.Click(rcName))
            Open({Presets, {rcName.Mid() - 193.5f, -2, 387, 200}});

        fHeaderEnd = 226 + fWidth;

        if (oPages.iCurrent <= Legit)
        {
            const CScopedValue oActive(bInput, bInput && oPages.iCurrent == iPage);
            const CDrawPass oOpacity(*pDraw, fPage);

            WeaponHeader(fHeaderEnd + 19);
        }

        if (oItems.Tool(967.46f, 35.31f, 0xf002, "Search", CColor::Themed(CColor::Rgb(0xb0b0b4), CColor::Rgb(0x28282a))))
        {
            bSearch = bFocus = true;
            fSearch = 0;
        }
    }
    else
    {
        fSearch = std::min(1.f, fSearch + fDelta * 7);

        float fOff = 400 * (1 - fSearch) * (1 - fSearch);
        SBox rcBar{226.25f + fOff, 14.375f, 760 - fOff, 45};

        // The edited query determines the height of this same frame's window.
        // Put its input and results above a single background capture.
        ImDrawListSplitter oLayers;

        oLayers.Split(pDraw, 2);
        oLayers.SetCurrentChannel(pDraw, 1);
        oItems.Input({rcBar.fX + 5, rcBar.fY, rcBar.fWidth - 54, 45}, "search", sSearch, "Search", bFocus);
        bFocus = false;

        if (oItems.Tool(960, 36, 0xf00d, "Close search", CTheme::clrMuted))
        {
            sSearch.clear();
            bSearch = false;
        }

        if (bSearch && !sSearch.empty())
        {
            CollectResults();
            rcBar.fHeight += std::min(562.5f, oResults.fHeight);
        }
        else
            oResults.sQuery.clear();

        oLayers.SetCurrentChannel(pDraw, 0);
        oItems.Window(rcBar, CItems::EWindow::Search);
        oLayers.Merge(pDraw);

        if (bSearch && !sSearch.empty())
            SearchResults({rcBar.fX, rcBar.fY + 45, rcBar.fWidth, rcBar.fHeight - 45});
    }
}

void CMenu::Content()
{
    const bool bEnabled = bInput;

    if (bSearch && bEnabled && !bUsed && (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1)))
    {
        float fHeight = sSearch.empty() ? 45.f : 45.f + std::min(562.5f, oResults.fHeight);

        if (!SBox{226.25f, 14.375f, 760, fHeight}.Has(fX, fY))
        {
            oItems.FinishNumber(false);
            bSearch = bFocus = false;
            sSearch.clear();
            bUsed = true;

            ImGui::ClearActiveID();
        }
    }

    const bool bSearching = bSearch;

    if (!bSearching)
        Header();

    {
        const float fDown = (1 - fPage) * CMenuMetrics::fPageOffset;
        const CScopedValue oActive(bInput, bEnabled && !bSearch && !bUsed && oPages.iCurrent == iPage && fPage > 0);
        const CScopedValue oCurrent(iPage, oPages.iCurrent);
        const CScopedValue oCursor(fY, fY - fDown);
        const CDrawPass oOpacity(*pDraw, fPage, fScale * fDown);

        if (iPage == Inventory)
            Loadout();
        else if (iPage != Extensions)
            PageGrid();
    }

    if (bSearching)
        Header();
}
