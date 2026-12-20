#include "UI/Menu/Menu.h"
#include "UI/Hud/HudAppearance.h"
#include "UI/Motion/HudTransitions.h"

struct CMenu::SHotkeyHud
{
    struct SRow
    {
        string sId, sLabel, sValue;
        SSetting oSetting;
        int iActive = 0;
        bool bPresent = false;
        double dHighlightUntil = 0;
        CHudCubicFade oVisibility;
        float fProgress = 0;
        CHudScalar oLabelSize, oStatusSize, oToggle, oHighlight;
        CHudColorTrack oStatusColor;
        float fStatusWidth = 0, fWidth = 0, fOffset = 0;
    };

    string sPreset;
    std::map<string, SRow> mRows;
    bool bHadRows = false;
    CHudScalar oHeaderSize, oValueAlpha;
    CHudCubicFade oHeaderAlpha;
    CHudColorTrack oBackground, oAccent;
    ImVec2 vDragSize{};

    SBox Position(CMenu &oMenu, SBox rcBounds, bool bRightAligned)
    {
        auto &oUi = oMenu.pConfig->oUi;
        const float fCanvasScale = oMenu.fScale;
        const bool bDragging =
            oMenu.bInput && oMenu.sDrag == "hud/hotkeys" && ImGui::IsMouseDragging(0, 1.f) && ImGui::IsMousePosValid();

        // HudPosition stores a fraction of the travel available at drag time.
        // Reconstruct that original rectangle in pixels, then grow away from
        // the aligned edge. The legacy x/y fractions still pin all four edges.
        if (vDragSize.x == 0)
        {
            auto fnSaved = [&](const char *pszKey, float fLength)
            {
                auto itEntry = oUi.mNumbers.find(pszKey);

                return itEntry == oUi.mNumbers.end() || itEntry->second <= 0 ? fLength * fCanvasScale : itEntry->second * .001f;
            };

            vDragSize = {fnSaved("hud/hotkeys/w", rcBounds.fWidth), fnSaved("hud/hotkeys/h", rcBounds.fHeight)};
        }

        auto fnDelta = [&](const char *pszKey, float fViewport, float fLength, float fOriginal, bool bTrailing)
        {
            auto itEntry = oUi.mNumbers.find(pszKey);

            if (bDragging || itEntry == oUi.mNumbers.end() || itEntry->second <= 0 || itEntry->second >= 100000)
                return 0.f;

            const float fFraction = itEntry->second * .00001f;
            const float fLimit = std::max(0.f, fViewport - fLength);
            const float fInitial = roundf(fFraction * (fViewport * fCanvasScale - fOriginal)) / fCanvasScale;
            const float fTarget = fInitial + (bTrailing ? fOriginal / fCanvasScale - fLength : 0.f);

            return clamp(fTarget, 0.f, fLimit) - clamp(roundf(fFraction * fLimit * fCanvasScale) / fCanvasScale, 0.f, fLimit);
        };

        const float fDeltaX = fnDelta("hud/hotkeys/x", oMenu.vPopupLimit.x, rcBounds.fWidth, vDragSize.x, bRightAligned);
        const float fDeltaY = fnDelta("hud/hotkeys/y", oMenu.vPopupLimit.y, rcBounds.fHeight, vDragSize.y, false);

        // Apply the same translation to ImGui hit testing and logical input.
        SBox rcPanel;
        {
            const CStateRestore oViewport(oMenu.vOrigin, oMenu.fX, oMenu.fY);

            oMenu.vOrigin.x += fDeltaX;
            oMenu.vOrigin.y += fDeltaY;
            oMenu.fX -= fDeltaX;
            oMenu.fY -= fDeltaY;
            rcPanel = oMenu.HudPosition("hotkeys", rcBounds);
        }
        rcPanel.fX += fDeltaX;
        rcPanel.fY += fDeltaY;

        if (bDragging)
        {
            // An overflowing list has no vertical travel. As with HudPosition,
            // retain its previous vertical anchor for when it fits again.
            if (rcBounds.fWidth < oMenu.vPopupLimit.x)
            {
                vDragSize.x = rcBounds.fWidth * fCanvasScale;
                oUi.EditNumber("hud/hotkeys/w") = int(roundf(vDragSize.x * 1000));
            }

            if (rcBounds.fHeight < oMenu.vPopupLimit.y)
            {
                vDragSize.y = rcBounds.fHeight * fCanvasScale;
                oUi.EditNumber("hud/hotkeys/h") = int(roundf(vDragSize.y * 1000));
            }
        }

        return rcPanel;
    }
};

void CMenu::DrawHotkeys(float fHudScale)
{
    const string sWin = "3//MISCELLANEOUS/Windows/";

    if (!Effective(sWin + "Hotkeys", 1))
    {
        pHotkeyHud.reset();

        return;
    }

    const double dNow = ImGui::GetTime();
    const bool bFirstFrame = !pHotkeyHud || pHotkeyHud->sPreset != pConfig->sPreset;

    if (bFirstFrame)
    {
        mScroll["indicators"] = mMotion["scrollindicators"] = 0;
        pHotkeyHud = std::make_shared<SHotkeyHud>();
        pHotkeyHud->sPreset = pConfig->sPreset;
    }

    auto &oHud = *pHotkeyHud;

    const string sHotkeys = sWin + "Hotkeys/";
    bool bInvert = Effective(sHotkeys + "Style") != 0, bAlign = Effective(sHotkeys + "Right-Aligned") != 0;
    bool bDynamic = Effective(sHotkeys + "Dynamic Header", 1) != 0;
    bool bTitle = Effective(sHotkeys + "Header", 1) != 0, bShow = Effective(sHotkeys + "Show Value", 1) != 0;
    const float fValueAlpha = oHud.oValueAlpha.Update(bShow ? 1.f : 0.f, dNow);
    bool bKey = Effective(sHotkeys + "Show Key") != 0;
    float fPanelOpacity = clamp(Effective(sHotkeys + "Opacity", 100), 0, 100) * .01f;
    float fRounding = float(clamp(Effective(sHotkeys + "Appearance/Roundness", 16), 0, 17));
    const string sBackgroundKey = sHotkeys + "Appearance/Background.rgb";
    const bool bCustomBackground = mActive.contains(sBackgroundKey) || pConfig->mNumbers.contains(sBackgroundKey);
    Color clrBackground = Effective(sHotkeys + "Appearance/Background", 1) ? Effective(sBackgroundKey, CHudTitle::Background()) : 0;
    const string sTintKey = sHotkeys + "Appearance/Accent.rgb";
    bool bCustom =
        Effective(sHotkeys + "Appearance/Accent", 1) && (mActive.contains(sTintKey) || pConfig->mNumbers.contains(sTintKey));

    // The theme already interpolates Accent. Track only an explicit local override.
    Color clrMarker = oHud.oAccent.Update(bCustom ? Color(Effective(sTintKey)) : CTheme::clrAccent, dNow, bCustom ? .15f : 0.f);

    clrBackground = oHud.oBackground.Update(clrBackground, dNow, bCustomBackground ? .15f : 0.f);

    // Retain the label during release. A new binding for the same setting
    // takes over the existing row, including any fade already in progress.
    for (auto &[sUnusedKey, oRow] : oHud.mRows)
        oRow.bPresent = false;

    auto fnPut = [&](const string &sTarget, const string &sId, string sLabel, string sValue, SSetting oSetting, int iActive)
    {
        auto [itEntry, bFresh] = oHud.mRows.try_emplace(sTarget);
        auto &oRow = itEntry->second;

        if (!bFresh && oRow.iActive != iActive)
            oRow.dHighlightUntil = dNow + .10;

        oRow.sId = sId;
        oRow.sLabel = std::move(sLabel);
        oRow.sValue = std::move(sValue);
        oRow.oSetting = std::move(oSetting);
        oRow.iActive = iActive;
        oRow.bPresent = true;
    };

    auto fnShowBinding = [&](const string &sTarget, const string &sId, int iActive)
    {
        if (!pConfig->Number(sId + "visible"))
            return;

        auto oCurrentSetting = HotkeyBindings().Describe(sId);
        string sLabel = Effective("$Language")                   ? CLanguage::Text(oCurrentSetting.sLabel)
                        : oCurrentSetting.sLabel == "Min Damage" ? "min damage"
                                                                 : oCurrentSetting.sLabel;

        if (sTarget.starts_with("2/0/"))
            sLabel = "E · " + sLabel;

        if (sTarget.starts_with("2/1/"))
            sLabel = "T · " + sLabel;

        if (bKey)
            sLabel = HotkeyName(pConfig->Number(sId + "key")) + "  " + sLabel;

        string sValue =
            oCurrentSetting.eType != Switch && oCurrentSetting.eType != Swatch ? oItems.Display(oCurrentSetting, iActive) : "";
        const string sRowKey = oCurrentSetting.iItemMask ? sTarget + "/#" + to_string(oCurrentSetting.iItemMask) : sTarget;

        fnPut(sRowKey, sId, std::move(sLabel), std::move(sValue), std::move(oCurrentSetting), iActive);
    };

    for (const auto &[sTarget, sId] : mWinners)
        fnShowBinding(sTarget, sId, mActive.at(sTarget));

    for (const auto &[sTarget, mItems] : mItemWinners)
        for (const auto &[iBit, sId] : mItems)
            fnShowBinding(sTarget, sId, pConfig->Number(sId + "value"));

    // A fresh offline profile previews the layout without creating a real binding.
    if (PreviewHotkey())
    {
        auto sTarget = "0/" + pConfig->EditText("weapon", "Global") + "/SELECTION/Min Damage";
        const auto iValue = Effective(sTarget, 10);

        fnPut(
            sTarget,
            "",
            Effective("$Language") ? CLanguage::Text("Min Damage") : "min damage",
            to_string(iValue),
            CControls::Mark()->Range("Min Damage", 10, 100),
            iValue);
    }

    constexpr float fMinimum = 118, fValueGap = 6.25f;
    const float fTypeSize = 20.4f * fHudScale;
    float fDesired = fMinimum * fHudScale, fExtent = 0, fContentWidth = 0;
    bool bAny = false;

    for (auto &[sUnusedKey, oRow] : oHud.mRows)
    {
        oRow.fProgress = oRow.oVisibility.Update(oRow.bPresent, dNow, bFirstFrame);
        oRow.fOffset = fExtent;
        fExtent += oRow.fProgress * 34 * fHudScale;

        bool bNumber = oRow.sValue.find_first_not_of("0123456789") == string::npos;

        // Tabular advances at 125% give 24, 33 and 42 px value chips.
        float fTextWidth = bNumber ? (1.f + 9.f * float(oRow.sValue.size())) * fHudScale : oItems.Width(oRow.sValue, fTypeSize);
        float fStatus = oRow.sValue.empty() ? 35 * fHudScale : clamp(fTextWidth + 14 * fHudScale, 24 * fHudScale, 128 * fHudScale);
        float fLabelWidth = std::min(220.f, roundf(oItems.Width(oRow.sLabel, fTypeSize) / fHudScale) + 15) * fHudScale;

        oRow.fStatusWidth = oRow.oStatusSize.Update(fStatus / fHudScale, dNow) * fHudScale;
        oRow.fWidth = oRow.oLabelSize.Update(fLabelWidth / fHudScale, dNow) * fHudScale;

        if (oRow.bPresent)
        {
            oRow.fWidth += fValueAlpha * (oRow.fStatusWidth + fValueGap * fHudScale);
            bAny = true;
            fDesired = std::max(fDesired, fLabelWidth + (bShow ? fStatus + roundf(fValueGap) * fHudScale : 0));
        }

        fContentWidth = std::max(fContentWidth, oRow.fWidth);
    }

    std::erase_if(
        oHud.mRows,
        [](const auto &oItem)
        {
            return !oItem.second.bPresent && oItem.second.fProgress <= 0;
        });

    // The first shortcut shows the whole caption at once. Releasing the
    // last one restores the short caption before its opacity decays.
    float fWidth = oHud.oHeaderSize.Update(fDesired / fHudScale, dNow, bAny == oHud.bHadRows ? .15f : 0.f) * fHudScale;

    oHud.bHadRows = bAny;

    float fHeader = oHud.oHeaderAlpha.Update(bTitle && (bAny || !bDynamic || !bHidden), dNow, bFirstFrame);
    float fExpansion = std::min(1.f, fExtent / (34 * fHudScale));
    const float fTitleHeight = CHudTitle::Measure(fHudScale, fRounding).fHeight;
    float fTop = bTitle ? std::lerp(fTitleHeight, 41 * fHudScale, fExpansion) : 0;
    float fTotal = fExtent - 6 * fHudScale * fExpansion;
    float fHeight = std::min(fTotal, std::max(0.f, vPopupLimit.y - fTop));
    float fGutter = fHeight < fTotal && fHeight > 36 ? 10.f : 0.f;

    if (!fGutter)
        mScroll["indicators"] = mMotion["scrollindicators"] = 0;

    if (oHud.mRows.empty() && fHeader <= 0)
        return;

    float fCurrentX =
        std::min(vPopupLimit.x * (590.f / 2560), std::max(0.f, (vPopupLimit.x - 1000) * .5f - fWidth - 20 * fHudScale));

    // Reserve the scrollbar at the right edge without making it part of the drag handle.
    SBox rcPanel;
    {
        const CScopedValue oLimit(vPopupLimit.x, vPopupLimit.x - fGutter);

        rcPanel = oHud.Position(*this, {fCurrentX, vPopupLimit.y * (447.f / 1440), fWidth, fTop + fHeight}, bAlign);
    }

    if (bTitle && fHeader > 0)
    {
        const CScopedValue oFade(fAlpha, fAlpha * fHeader);

        // The empty title keeps its left-hand icon even when anchored at the right.
        const bool bMirror = bAlign && bAny;
        float fCurrentWidth = bDynamic && bAny ? fWidth : fMinimum * fHudScale;
        SBox rcHeader{bAlign ? rcPanel.Right() - fCurrentWidth : rcPanel.fX, rcPanel.fY, fCurrentWidth, fTitleHeight};

        HudTitle(
            rcHeader,
            bMirror ? EHudHeading::RightHotkeys : EHudHeading::Hotkeys,
            fHudScale,
            clrMarker,
            fRounding,
            clrBackground,
            fPanelOpacity);

        if (oItems.Click(rcHeader, 1))
            Open({Bindings});
    }

    if (fHeight <= 0)
        return;

    // Keep a one-unit inset for floating chips. At a docked edge the
    // viewport itself supplies the clip, so the row can sit flush.
    const float fInset = clamp(bAlign ? vPopupLimit.x - rcPanel.Right() : rcPanel.fX, 0.f, fHudScale);
    SBox rcView{rcPanel.fX, rcPanel.fY + (bTitle ? 40 * fHudScale + fInset : 0), rcPanel.fWidth, fHeight};
    float fCurrentY = rcView.fY;

    if (fGutter)
    {
        SBox rcTrack = rcView;

        rcTrack.fWidth += fGutter;
        fCurrentY -= oItems.Scroller("indicators", rcTrack, fTotal);
    }

    // A leaving label can outlive a wide header. Preserve its full text and
    // clip the slide only along the anchored edge.
    const float fClipWidth = std::max(rcView.fWidth, fContentWidth);
    const CItems::CClipScope oClip(
        oItems,
        {bAlign ? rcView.Right() - fClipWidth : rcView.fX, rcView.fY, fClipWidth, fHeight + 28 * fHudScale});
    const CHudBackdrop oBackdrop(*pDraw, pGraphics->Image("backdrop"));

    for (auto &[sUnusedKey, oRow] : oHud.mRows)
    {
        // The value and name share a short horizontal slide. Only the name
        // remains on release, and it fades faster than the title.
        const float fRowAlpha = oRow.fProgress * clamp((oRow.fProgress - .30f) / .60f, 0.f, 1.f);
        const float fUnit = fHudScale;
        const float fSlide = (bAlign ? 10.f : -10.f) * (1.f - oRow.fProgress) * fUnit;
        const float fLeft = bAlign ? rcPanel.Right() - oRow.fWidth : rcPanel.fX;
        SBox rcArea{fLeft + fSlide, fCurrentY + oRow.fOffset, oRow.fWidth, 28 * fUnit};

        if (rcArea.Bottom() <= rcView.fY || rcArea.fY >= vPopupLimit.y || fRowAlpha <= 0)
            continue;

        SBox rcName = rcArea;
        const Color clrInk = CColor::Themed(CColor::Rgb(0xd2d2d7), CColor::Rgb(0x333333));

        auto fnChip = [&](SBox rcBounds, float fWeight)
        {
            if (rcBounds.fWidth <= 0 || rcBounds.fHeight <= 0)
                return;

            const float fRadius = std::min(fRounding, 10.f) * fUnit;
            const float fShade = .9f * fPanelOpacity * fRowAlpha * fWeight;
            const float fBlur = fShade * (clrBackground >> 24) / 255.f * fAlpha;

            oBackdrop.Blur(
                oItems.Pos(rcBounds.fX, rcBounds.fY),
                oItems.Pos(rcBounds.Right(), rcBounds.Bottom()),
                fRadius * fScale,
                fBlur,
                4.5f * fUnit * fScale,
                true);
            oItems.Fill(rcBounds, CColor::Alpha(clrBackground, .28f * fShade), fRadius);
        };

        if (oRow.bPresent && fValueAlpha > 0)
        {
            float fCurrentWidth = oRow.fStatusWidth * fValueAlpha;
            float fGap = fValueGap * fUnit * fValueAlpha;
            SBox rcStatus{bInvert ? rcArea.Right() - fCurrentWidth : rcArea.fX, rcArea.fY, fCurrentWidth, rcArea.fHeight};

            rcName.fWidth -= rcStatus.fWidth + fGap;

            if (!bInvert)
                rcName.fX = rcStatus.Right() + fGap;

            rcStatus.fX += (bInvert ? -fInset : fInset);
            fnChip(rcStatus, fValueAlpha);

            float fOpacity = fRowAlpha * fValueAlpha;
            std::optional<CItems::CClipScope> optValueClip;

            if (fValueAlpha < 1)
                optValueClip.emplace(oItems, rcStatus);

            if (oRow.oSetting.eType == Switch)
            {
                float fOn = oRow.oToggle.Update(oRow.iActive ? 1.f : 0.f, dNow, .12f);
                Color clrTint = CColor::Alpha(CColor::Mix(CColor::Rgb(0xff8896), clrMarker, fOn), fOpacity);

                if (fOn < 1)
                    oItems.Icon(rcStatus.Mid(), rcArea.Cy(), 0xf204, CColor::Alpha(clrTint, 1 - fOn), 15 * fHudScale);

                if (fOn > 0)
                    oItems.Icon(rcStatus.Mid(), rcArea.Cy(), 0xf205, CColor::Alpha(clrTint, fOn), 15 * fHudScale);
            }
            else if (oRow.oSetting.eType == Swatch)
                oItems.Fill(
                    rcStatus.In(6 * fUnit),
                    CColor::Alpha(oRow.oStatusColor.Update(oRow.iActive, dNow, .10f), fOpacity),
                    6 * fUnit);
            else if (rcStatus.fWidth > 8 * fUnit)
            {
                float fPulse = oRow.oHighlight.Update(dNow < oRow.dHighlightUntil ? 1.f : 0.f, dNow, .10f);

                // Fade the whole value before the shrinking bubble could display
                // a truncated number, such as the first digit of a two-digit value.
                float fText = std::min(oItems.Width(oRow.sValue, fTypeSize), 120 * fHudScale);
                float fFit = clamp((rcStatus.fWidth - fText - 2 * fUnit) / (6 * fUnit), 0.f, 1.f);
                Color clrTint = CColor::Alpha(CColor::Mix(clrInk, clrMarker, fPulse), fOpacity * fFit);

                if (fFit > 0)
                    oItems.Text(
                        rcStatus.Mid() - .625f * fUnit,
                        rcArea.Cy() - fUnit,
                        oRow.sValue,
                        clrTint,
                        fTypeSize,
                        .5f,
                        nullptr,
                        fText);
            }
        }

        if (!bInvert)
            rcName.fX += fInset;

        rcName.fWidth -= fInset;
        fnChip(rcName, 1);
        oItems.Literal(
            bAlign ? rcName.Right() - 7 * fUnit : rcName.fX + 7 * fUnit,
            rcArea.Cy() - fUnit,
            oRow.sLabel,
            CColor::Alpha(clrInk, fRowAlpha),
            fTypeSize,
            bAlign ? 1.f : 0.f,
            nullptr,
            rcName.fWidth - 13 * fUnit);

        if (oRow.bPresent && oItems.Click(rcArea, 1))
        {
            if (oRow.sId.empty())
                Open({Bindings});
            else
                Open({Bind, {354, 269, 292, 228}, oRow.oSetting, oRow.oSetting.sLabel, oRow.sId});
        }
    }
}
