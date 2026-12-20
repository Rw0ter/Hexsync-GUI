#include "UI/Menu/Menu.h"
#include "UI/Hud/HudSymbol.h"
#include "UI/Hud/HudAppearance.h"
#include "UI/Motion/HudTransitions.h"
#include "UI/Controls/Palette/PaletteStyle.h"

struct CMenu::SIndicatorHud
{
    // Logical pixels at the reference Windows Scale. The anchor uses the full viewport.
    struct SLayout
    {
        float fLeft = 21, fTop = .6f, fWidth = 113, fHeight = 45, fGap = 7;
        float fReferenceWidth = 2560, fReferenceHeight = 1440, fMinScale = .68f, fScale1080 = .82f;
        float fSymbolX = 27.5f, fLabelX = 76, fFont = 36, fLabelStretch = 1.075f, fValueFont = 29;
        float fBackground = .505f, fLineHeight = 34;
    };

    static const SLayout oLayout;

    static float ClientScale(ImVec2 vClient)
    {
        // Fit the reference aspect inside the client. Extra ultrawide space should
        // not enlarge the HUD. Preserve legibility below the 1080p calibration.
        const float fFit = std::min(vClient.x / oLayout.fReferenceWidth, vClient.y / oLayout.fReferenceHeight);

        return clamp(1.f - (1.f - fFit) * (1.f - oLayout.fScale1080) / .25f, oLayout.fMinScale, 1.f);
    }

    enum EIndex
    {
        Chance,
        Damage,
        DoubleTap,
        Duck,
        Slow,
        Jump,
        Count
    };

    struct SDescription
    {
        const char *pszOption, *pszLabel;
        ImWchar uGlyph;
    };

    static constexpr SDescription arrEntries[Count] = {
        {"Hit Chance Override", "HC", 0xf05b},
        {"Min Damage Override", "MD", 0xf54c},
        {"Double Tap", "DT", 0xf0e7},
        {"Duck Peek Assist", "DP", 0xe538},
        {"Slowdown", "SD", 0xe097},
        {"Jump Bug", "JB", 0xe539}
    };

    struct SRow
    {
        CHudCubicFade oVisibility;
        CHudScalar oTop, oExtra;
        float fAlpha = 0;
        bool bOccupied = false;
        string sValue;
    };

    // The three unlabeled chips are neutral, warning and ready in the offline examples.
    enum ETone
    {
        Neutral,
        Warning,
        Ready,
        ToneCount
    };

    // Integrate the soft edge of the black plate as nested contours. Each
    // contour adds only the opacity not already supplied by the wider ones.
    static void Plate(CItems &oItems, SBox rcBox, float fUnit, float fOpacity)
    {
        if (fOpacity <= 0)
            return;

        rcBox.fX -= .5f * fUnit;
        rcBox.fY -= 1.2f * fUnit;
        rcBox.fWidth += fUnit;
        rcBox.fHeight += 1.4f * fUnit;

        float fPrevious = 0;

        for (int iIndex = 5; iIndex >= -5; --iIndex)
        {
            const float fAlpha = fOpacity * .5f * std::erfc((iIndex - .5f) / 2.65f);
            const int iStep = int(roundf(255 * (fAlpha - fPrevious) / (1 - fPrevious)));

            if (iStep)
                oItems.Fill(rcBox.In(-iIndex * fUnit), CColor::Rgb(0, iStep), (21 + iIndex) * fUnit);

            fPrevious = fAlpha;
        }
    }

    static void Highlight(CItems &oItems, SBox rcBox, float fUnit, Color clrColor, float fOpacity)
    {
        if (fOpacity <= 0)
            return;

        const float fX = rcBox.fX + fUnit, fCenterY = rcBox.Cy() - .4f * fUnit;
        const float fHalf = oLayout.fLineHeight * .5f * fUnit;

        auto fnStripe = [&](float fLeft, float fWidth, float fStrength)
        {
            const Color clrPeak = CColor::Alpha(clrColor, fOpacity * fStrength);

            oItems.Gradient({fLeft, fCenterY - fHalf, fWidth, fHalf}, CColor::Alpha(clrColor, 0), clrPeak, 0, true);
            oItems.Gradient({fLeft, fCenterY, fWidth, fHalf}, clrPeak, CColor::Alpha(clrColor, 0), 0, true);
        };

        // The halo and the narrow core taper together along the vertical axis.
        for (int iIndex = -10; iIndex < 10; ++iIndex)
        {
            const float fU = (iIndex + .5f) / 4.3f;

            fnStripe(fX + iIndex * fUnit, fUnit, .315f * expf(-fU * fU));
        }

        for (int iIndex = -2; iIndex < 2; ++iIndex)
            fnStripe(fX + iIndex * fUnit, fUnit, .78f * (1.16f - fabsf(iIndex + .5f) / 2.15f));
    }

    static void DamageSymbol(CItems &oItems, float fCenterX, float fCenterY, float fHudScale, Color clrInk)
    {
        CHudSymbol::Outline(
            oItems,
            fCenterX - .2f * fHudScale,
            fCenterY + .05f * fHudScale,
            clrInk,
            13,
            13,
            [](float fU, float fY)
            {
                const float fX = fabsf(fU), fAbsY = fabsf(fY);
                const float fRing = fabsf(hypotf(fX, fY) - 11.14f) - 1.3f;
                const float fTick = hypotf(std::min(fX, fAbsY), std::max(0.f, 9.f - std::max(fX, fAbsY))) - 1.19f;
                const float fRim = std::max(fX, fAbsY) < 11 ? std::min(fRing, fTick) : fRing;
                const float fCrown = fY < -1.6f ? CHudSymbol::Rounded(fX - 5.68f, -fY - 6.44f, 4.83f)
                                                : CHudSymbol::Rounded(fX - 5.68f, fY - 5.63f, 2.64f);
                const float fEye = CHudSymbol::Rounded(fabsf(fX - 2.83f) - 1.98f, fabsf(fY - .79f) - 2.02f, 1.72f);
                const float fNose = CHudSymbol::Rounded(fX - .95f + (3.3f - fY) * .28f, fabsf(fY - 3.3f) - 1.86f, .46f);
                const float fJaw = CHudSymbol::Rounded(fX - 2.96f, fabsf(fY - 5.37f) - 1.08f, .63f);
                const float fTeeth = CHudSymbol::Rounded(fabsf(fX - 2.15f) - .71f, fabsf(fY - 6.92f) - 1, .45f);

                return std::min(fRim, std::max(std::min({fCrown, fJaw, fTeeth}), -std::min(fEye, fNose)));
            },
            fHudScale);
    }

    // Compact two-letter badge. The M has straight stems and the D has an
    // elliptical bowl. Keep the apertures open over a translucent plate.
    static void DamageLabel(CItems &oItems, float fCenterX, float fCenterY, float fHudScale, Color clrInk)
    {
        CHudSymbol::Outline(
            oItems,
            fCenterX,
            fCenterY,
            clrInk,
            22,
            10,
            [](float fX, float fY)
            {
                const float fU = fabsf(fX + 9.93f);
                const float fStem = CHudSymbol::Rounded(fabsf(fU - 9.2f) - 1.78f, fabsf(fY) - 9.42f, .75f);
                const float fDiagonal = 6.72f - (fY + 9.42f) * .36f;
                const float fVee = CHudSymbol::Rounded((fabsf(fU - fDiagonal) - 1.74f) * .94f, fabsf(fY) - 9.42f, .55f);
                const float fBowl = hypotf(std::max(0.f, fX - 12.68f) / 8.39f, fY / 9.43f) - 1;
                const float fHole = hypotf(std::max(0.f, fX - 11.64f) / 5.51f, (fY + .09f) / 6.48f) - 1;
                const float fLetter = std::max(std::max(9.43f * fBowl, 5.29f - fX), -std::max(6.48f * fHole, 9.02f - fX));

                return std::min({fStem, fVee, fLetter});
            },
            fHudScale);
    }

    static void Symbol(
        CItems &oItems,
        ImDrawList *pDraw,
        ImFont *pIcons,
        int iIndex,
        float fX,
        float fY,
        float fHudScale,
        float fScale,
        Color clrInk,
        float fAlpha)
    {
        auto vCenter = oItems.Pos(fX, fY);
        const float fSize = 23 * fHudScale * fScale;
        const auto uCode = arrEntries[iIndex].uGlyph;
        auto *pFont = pIcons->GetFontBaked(fSize);

        if (auto *pGraphics = pFont->FindGlyphNoFallback(uCode))
        {
            const float fHalf = fSize * .5f / pFont->Size;

            vCenter.x = roundf(vCenter.x - (pGraphics->X0 + pGraphics->X1) * fHalf);
            vCenter.y = roundf(vCenter.y - (pGraphics->Y0 + pGraphics->Y1) * fHalf);
            pIcons->RenderChar(pDraw, fSize, vCenter, CColor::Alpha(clrInk, fAlpha), uCode);
        }
    }

    ImGuiContext *pContext = nullptr;
    string sPreset;
    double dLast = 0;
    float fViewportHeight = 0;
    SRow arrRows[Count];
    CHudColorTrack arrTones[ToneCount];
    CHudScalar oBackground, oLine;
};

inline constexpr CMenu::SIndicatorHud::SLayout CMenu::SIndicatorHud::oLayout{};

void CMenu::DrawIndicators(float fHudScale)
{
    using enum SIndicatorHud::EIndex;
    using enum SIndicatorHud::ETone;
    const auto &oLayout = SIndicatorHud::oLayout;
    const auto &arrEntries = SIndicatorHud::arrEntries;

    if (fHudScale <= 0 || vPopupLimit.x <= 0 || vPopupLimit.y <= 0)
        return;

    const double dNow = ImGui::GetTime();

    // Every preview owns its transitions, including when two previews alternate
    // on a single thread. Keep no pointers into the editable binding table.
    if (!pIndicatorHud)
        pIndicatorHud = std::make_shared<SIndicatorHud>();

    auto &oHud = *pIndicatorHud;
    const bool bFresh = oHud.pContext != ImGui::GetCurrentContext() || dNow < oHud.dLast || oHud.sPreset != pConfig->sPreset;

    if (bFresh)
        oHud = {ImGui::GetCurrentContext(), pConfig->sPreset};

    oHud.dLast = dNow;

    const string sWin = "3//MISCELLANEOUS/Windows/";
    const auto itSelected = pConfig->mText.find("weapon");
    const string sWeapon = "0/" + (itSelected == pConfig->mText.end() ? string("Global") : itSelected->second) + "/";
    const string sChance = sWeapon + "SELECTION/Hit Chance", sDamage = sWeapon + "SELECTION/Min Damage";
    const auto fnBoundOn = [&](const string &sKey)
    {
        return mActive.contains(sKey) && Effective(sKey) != 0;
    };

    // Match the offline preview in Hotkeys. Merely enabling a Windows option or
    // a base feature does not count as an active local override.
    const bool bPreview = PreviewHotkey();
    const bool bRestricted = !Effective(sWeapon + "MAIN/Enabled", 1);

    const bool arrPresent[Count] = {
        mActive.contains(sChance),
        bPreview || mActive.contains(sDamage),
        fnBoundOn(sWeapon + "OTHER/Double Tap") && (!Effective(sWin + "Double Tap/Hide If Restricted") || !bRestricted),
        fnBoundOn(sWeapon + "OTHER/Duck Peek Assist"),
        fnBoundOn("5//MOVEMENT/Slow Walk"),
        // The local UI has no jump failure event to display in fail-only mode.
        fnBoundOn("5//MOVEMENT/Jump Bug") && !Effective(sWin + "Jump Bug/Show Only on Fail")
    };

    int iCount = 0;
    const bool bImmediate = bFresh && bPreview;

    for (int iIndex = 0; iIndex < Count; ++iIndex)
    {
        auto &oRow = oHud.arrRows[iIndex];
        const bool bOn = arrPresent[iIndex] && Effective(sWin + arrEntries[iIndex].pszOption);

        oRow.fAlpha = oRow.oVisibility.Update(bOn, dNow, bImmediate);
        oRow.bOccupied = bOn || oRow.fAlpha > 0;

        if (!oRow.bOccupied)
        {
            oRow = {};
            continue;
        }

        // Preserve the last displayed override during release, including a zero value.
        if (bOn && iIndex == Chance)
            oRow.sValue = to_string(clamp(Effective(sChance), 0, 100)) + "%";

        if (bOn && iIndex == Damage && Effective(sWin + "Min Damage Override/Display Value"))
            oRow.sValue = to_string(clamp(Effective(sDamage, 10), 0, 100));

        ++iCount;
    }

    if (!iCount)
    {
        for (auto &oTrack : oHud.arrTones)
            oTrack.Reset();

        oHud.oBackground.Reset();
        oHud.oLine.Reset();

        return;
    }

    auto fnOpacity = [&](const char *pszKey)
    {
        return clamp(Effective(sWin + pszKey, 100), 0, 100) * .01f;
    };

    const float fBackground = oHud.oBackground.Update(fnOpacity("Background"), dNow);
    const float fLine = oHud.oLine.Update(fnOpacity("Line Opacity"), dNow);
    static const auto oPalette = SPaletteStyle::For({sWin + "Color", "Color", Swatch});
    constexpr const char *arrKeys[ToneCount] = {"Color", "Color1", "Color2"};
    Color arrColors[ToneCount];

    for (int iIndex = 0; iIndex < ToneCount; ++iIndex)
        arrColors[iIndex] = oHud.arrTones[iIndex].Update(Effective(sWin + arrKeys[iIndex], oPalette.arrColors[iIndex]), dNow);

    const SIndicatorHud::ETone arrTones[Count] = {Neutral, Neutral, bRestricted ? Warning : Ready, Neutral, Warning, Ready};
    const float fCurrentPitch = oLayout.fHeight + oLayout.fGap;
    const float fHeight = iCount * fCurrentPitch - oLayout.fGap;

    // The default tier may already have been squeezed to fit beside the menu.
    // This screen-edge stack has its own client fit, applied once to every tier.
    if (Effective("$Windows Scale", 2) == 2)
        fHudScale = 1.f / fScale;

    const float fSpacing = std::min(
        {fHudScale * SIndicatorHud::ClientScale(ImGui::GetIO().DisplaySize),
            vPopupLimit.y / (fHeight + 8),
            vPopupLimit.x / (oLayout.fWidth + oLayout.fLeft + 84)});

    const float fViewportHeight = vPopupLimit.y / fSpacing;
    const bool bResized = oHud.fViewportHeight != fViewportHeight;

    oHud.fViewportHeight = fViewportHeight;

    float fTargetY = std::min(fViewportHeight * oLayout.fTop, fViewportHeight - fHeight - 4);

    for (int iIndex = 0; iIndex < Count; ++iIndex)
    {
        auto &oRow = oHud.arrRows[iIndex];

        if (!oRow.bOccupied)
            continue;

        const float fCurrentAlpha = oRow.fAlpha;

        // Animate the whole offset so removing rows on a short screen doesn't
        // jump the stack to its new anchor before the remaining slots move.
        const float fTop = oRow.oTop.Update(fTargetY, dNow, bResized ? 0.f : .12f);

        fTargetY += fCurrentPitch;

        if (fCurrentAlpha <= 0)
            continue;

        const bool bNumber = iIndex == Chance || (iIndex == Damage && Effective(sWin + "Min Damage Override/Display Value"));
        const float fPixels = fHudScale * fScale;
        float fNumberWidth = 0;

        if (!oRow.sValue.empty())
            fNumberWidth = 10 + pBold->CalcTextSizeA(oLayout.fValueFont * fPixels, FLT_MAX, 0, oRow.sValue.c_str()).x / fPixels;

        const float fExtra = oRow.oExtra.Update(bNumber ? fNumberWidth : 0, dNow, .12f);
        const float fUnit = fSpacing;
        const float fCenterY = (fTop + oLayout.fHeight * .5f) * fUnit;
        SBox rcBox{oLayout.fLeft * fUnit, fTop * fUnit, (oLayout.fWidth + fExtra) * fUnit, oLayout.fHeight * fUnit};

        SIndicatorHud::Plate(oItems, rcBox, fUnit, oLayout.fBackground * fBackground * fCurrentAlpha);
        SIndicatorHud::Highlight(oItems, rcBox, fUnit, arrColors[arrTones[iIndex]], fLine * fCurrentAlpha);

        const auto vCurrentOrigin = oItems.Pos(rcBox.fX, fCenterY);
        const float fContentScale = fUnit / fHudScale;

        for (bool bShadow : {true, false})
        {
            const float fOffset = bShadow ? 1.f : 0.f;
            const Color clrInk = CColor::Alpha(bShadow ? CColor::Rgb(0, 132) : CColor::Rgb(0xe0dfe2), fCurrentAlpha);

            // Sample vector outlines at the final client scale. Only the
            // font-backed entries need the fixed Windows tier below.
            if (iIndex == Damage)
            {
                SIndicatorHud::DamageSymbol(
                    oItems,
                    rcBox.fX + (oLayout.fSymbolX + fOffset) * fUnit,
                    fCenterY + fOffset * fUnit,
                    fUnit,
                    clrInk);
                SIndicatorHud::DamageLabel(
                    oItems,
                    rcBox.fX + (oLayout.fLabelX + fOffset) * fUnit,
                    fCenterY + fOffset * fUnit,
                    fUnit,
                    clrInk);
            }

            const int iFirst = pDraw->VtxBuffer.Size;
            const float fCurrentX = rcBox.fX + fOffset * fHudScale, fCurrentY = fCenterY + fOffset * fHudScale;

            if (iIndex != Damage)
            {
                SIndicatorHud::Symbol(
                    oItems,
                    pDraw,
                    pIcons,
                    iIndex,
                    fCurrentX + oLayout.fSymbolX * fHudScale,
                    fCurrentY,
                    fHudScale,
                    fScale,
                    clrInk,
                    fAlpha);

                const int iLabel = pDraw->VtxBuffer.Size;
                const float fCenter = oItems.Pos(fCurrentX + oLayout.fLabelX * fHudScale, fCurrentY).x;

                oItems.Literal(
                    fCurrentX + oLayout.fLabelX * fHudScale,
                    fCurrentY - 2 * fHudScale,
                    arrEntries[iIndex].pszLabel,
                    clrInk,
                    oLayout.fFont * fHudScale,
                    .5f,
                    pBold);

                for (int iColumn = iLabel; iColumn < pDraw->VtxBuffer.Size; ++iColumn)
                {
                    auto &vValue = pDraw->VtxBuffer[iColumn].pos;

                    vValue.x = fCenter + (vValue.x - fCenter) * oLayout.fLabelStretch - .5f * fPixels;
                }
            }

            if (fExtra > 0 && fNumberWidth > 0)
            {
                std::optional<CItems::CClipScope> optValueClip;

                if (fExtra < fNumberWidth)
                    optValueClip.emplace(oItems, rcBox);

                oItems.Literal(
                    fCurrentX + (oLayout.fWidth - 8) * fHudScale,
                    fCurrentY - fHudScale,
                    oRow.sValue,
                    CColor::Alpha(clrInk, fExtra / fNumberWidth),
                    oLayout.fValueFont * fHudScale,
                    0,
                    pBold);
            }

            for (int iColumn = iFirst; fContentScale != 1 && iColumn < pDraw->VtxBuffer.Size; ++iColumn)
            {
                auto &vValue = pDraw->VtxBuffer[iColumn].pos;

                vValue = {
                    vCurrentOrigin.x + (vValue.x - vCurrentOrigin.x) * fContentScale,
                    vCurrentOrigin.y + (vValue.y - vCurrentOrigin.y) * fContentScale
                };
            }
        }
    }
}
