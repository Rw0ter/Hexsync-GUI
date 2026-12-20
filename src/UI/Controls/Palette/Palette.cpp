#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include "UI/Controls/Palette/PaletteStyle.h"
#include "UI/Controls/Palette/PaletteFields.h"
#include <cstdlib>

struct SPaletteView
{
    float fHue, fSaturation, fValue, fAlpha, fThumb;
    Color clrPreview;
    void Advance(std::map<string, float> &mMotion, const SPopup &oPopup, float fDelta, bool bSwitched, bool bEditing);
};

void SPaletteView::Advance(std::map<string, float> &mMotion, const SPopup &oPopup, float fDelta, bool bSwitched, bool bEditing)
{
    const auto sPrefix = "palette/view/" + oPopup.sKey + "/";
    auto &fOpened = mMotion[sPrefix + "opened"];
    auto &fRemaining = mMotion[sPrefix + "remaining"];

    if (bEditing || fOpened != oPopup.fStart)
        fRemaining = 0;
    else if (bSwitched)
        fRemaining = 1;

    fOpened = oPopup.fStart;

    // A reversal continues from the current frame. Only the displayed sample ever interpolates.
    const float fDecay = fRemaining ? expf(-27.73f * fDelta) : 0.f;

    fRemaining *= fDecay;

    if (fRemaining < .001f)
        fRemaining = 0;

    auto fnAdvance = [&](const char *pszName, float fGoal, bool bCircular = false)
    {
        auto &fShown = mMotion.try_emplace(sPrefix + pszName, fGoal).first->second;

        if (!fRemaining)
            return fShown = fGoal;

        float fDistance = fGoal - fShown;

        if (bCircular)
            fDistance = std::remainder(fDistance, 1.f);

        fShown += (1 - fDecay) * fDistance;

        if (bCircular)
            fShown -= floorf(fShown);

        return fShown;
    };

    // The thumb travels along a finite strip. The color takes the short route across the red seam.
    fThumb = fnAdvance("thumb", fThumb);
    fHue = fnAdvance("hue", fHue, true);
    fSaturation = fnAdvance("saturation", fSaturation);
    fValue = fnAdvance("value", fValue);
    fAlpha = fnAdvance("alpha", fAlpha);

    if (fRemaining)
        clrPreview = ImColor::HSV(fHue, fSaturation, fValue, fAlpha);
}

void CItems::Skybox(SPopup &oPopup)
{
    const auto rcBounds = oPopup.rcBounds;
    auto oField = CPaletteFields::Mark()->Skybox(oPopup.sKey);

    oHost.mFields[oField.sKey] = oField;

    auto sKey = "sky/" + oField.sKey;

    Rule(rcBounds.fX + 2, rcBounds.fY + 485, rcBounds.fWidth - 4);

    const auto clrForeground = CMenuStyle::ItemText();

    Icon(rcBounds.fX + 37.5f, rcBounds.fY + 510, 0xf64f, clrForeground, 16.25f);
    Text(rcBounds.fX + 64, rcBounds.fY + 510.5f, "Skybox", clrForeground, SControlText::fLabel);

    if (Tool(rcBounds.Right() - 84, rcBounds.fY + 509, 0xf021, "Refresh", clrForeground))
        oHost.mScroll[sKey] = 0;

    if (Tool(rcBounds.Right() - 47, rcBounds.fY + 509, 0xf07c, "Skybox", clrForeground))
        oHost.mScroll[sKey] = clamp(Value(oField) * 50.f - 58, 0.f, 534.f);

    oHost.RightClick({rcBounds.fX + 12, rcBounds.fY + 490, 205, 40}, oField);

    SBox rcView{rcBounds.fX + 12.5f, rcBounds.fY + 538, 307.5f, 159};
    float fTop = rcView.fY - Scroller(sKey, rcView, 693);
    const CClipScope oClip(*this, rcView);

    for (int iIndex = 0; iIndex < int(oField.vChoices.size()); iIndex++)
    {
        SBox rcArea{rcView.fX, fTop + iIndex * 50, 299, 43};

        if (rcArea.Bottom() < rcView.fY || rcArea.fY > rcView.Bottom())
            continue;

        bool bHot = Hover(rcView) && Hover(rcArea), bSelected = Value(oField) == iIndex;

        Fill(rcArea, bHot ? CTheme::clrField : CTheme::clrCard, 13);

        auto iFirstVertex = oHost.pDraw->VtxBuffer.Size;
        auto hTexture = oHost.pGraphics->Image("sky/" + to_string(iIndex));
        Color clrTint = CColor::Alpha(0xffffffff, oHost.fAlpha);

        if (hTexture)
            oHost.pDraw->AddImageRounded(
                hTexture,
                Pos(rcArea.fX, rcArea.fY),
                Pos(rcArea.Right(), rcArea.Bottom()),
                {0, 0},
                {1, 1},
                clrTint,
                13 * oHost.fScale);

        for (int iVertex = iFirstVertex; iVertex < oHost.pDraw->VtxBuffer.Size; ++iVertex)
        {
            auto &oVertex = oHost.pDraw->VtxBuffer[iVertex];
            float fProgress = clamp((oVertex.pos.x - Pos(rcArea.fX, rcArea.fY).x) / (rcArea.fWidth * oHost.fScale), 0.f, 1.f);

            oVertex.col = CColor::Alpha(oVertex.col, fProgress * fProgress * (bHot ? .8f : .62f));
        }

        Border(
            rcArea,
            13,
            bSelected ? CColor::Alpha(CTheme::clrAccent, .6f)
            : bHot    ? CColor::Alpha(CTheme::clrMuted, .4f)
                      : CMenuStyle::CardBorder());
        Text(
            rcArea.fX + 15,
            rcArea.Cy(),
            oField.vChoices[iIndex],
            bSelected ? CTheme::clrWhite : CTheme::clrInk,
            SControlText::fPreview);

        if (bHot && Click(rcArea))
            Base(oField) = iIndex;
    }
}

void CItems::Palette(SPopup &oPopup)
{
    SBox rcBounds = oPopup.rcBounds;
    const int iPreviousTab = oPopup.iIndex;
    const auto oStyle = SPaletteStyle::For(oPopup.oValue, oHost.HotkeyBindings());
    const bool bScope = oStyle.eHeader == SPaletteStyle::EHeader::Mode;
    const bool bSky = oPopup.sKey.ends_with("/EFFECTS/Sky.rgb");
    const bool bPlainChips = oStyle.eHeader == SPaletteStyle::EHeader::Chips;
    const bool bWatermark = oPopup.sKey.contains("/Watermark/");
    const bool bWindows = oPopup.sKey.ends_with("/Windows/Color");
    vector<string> vNames;
    std::array<Color, 8> arrDefaults{};

    for (int iIndex = 0; iIndex < oStyle.iCount; ++iIndex)
    {
        vNames.emplace_back(oStyle.iCount == 1 ? string_view(oPopup.sTitle) : oStyle.arrNames[iIndex]);
        arrDefaults[iIndex] = oStyle.arrColors[iIndex];
    }

    auto fnKey = [&](int iIndex)
    {
        return oPopup.sKey + (iIndex ? to_string(iIndex) : "");
    };

    auto &oValues = oHost.pConfig->ValuesFor(oPopup.sKey);
    bool bItemColors = oPopup.sKey.starts_with("loadout/") && oPopup.sKey.ends_with("/Colors");

    if (bItemColors)
    {
        int iModel = oHost.Model(oHost.iSlot), iSkin = oHost.Skin(iModel);

        vNames.clear();

        for (int iIndex = 0; iIndex < 8; ++iIndex)
        {
            arrDefaults[iIndex] = oHost.ItemColor(iModel, iSkin, iIndex);
            vNames.push_back((oHost.Effective("$Language") ? "颜色 " : "Color ") + to_string(iIndex + 1));

            SSetting oItem{fnKey(iIndex), vNames.back(), Swatch, 0};
            SBox rcTab{rcBounds.Mid() + 41.f * (iIndex - 3.5f) - 15, rcBounds.fY + 12, 30, 30};
            auto iSaved = oHost.Effective(oItem.sKey);

            float fFactor = Animate(
                "item-tab/" + oItem.sKey,
                oPopup.iIndex == iIndex ? 1.f
                : Hover(rcTab)          ? .5f
                                        : 0.f,
                24,
                float(oPopup.iIndex == iIndex));

            Fill(rcTab, CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff, 15), CColor::Rgb(0x142555, 15)), fFactor), 9);
            PaintChip(rcTab.In(6), iSaved ? Color(iSaved) : arrDefaults[iIndex], 5);
            oHost.mFields[oItem.sKey] = oItem;
            oHost.RightClick(rcTab, oItem);

            if (Click(rcTab))
            {
                oPopup.iIndex = iIndex;

                if (oPopup.sFilter != "rgb:" && oPopup.sFilter != "hsv:")
                    oPopup.sFilter.clear();
            }
        }
    }

    bool bEsp = oPopup.sKey.contains("/ESP Items/");

    if (bEsp && oPopup.sTitle == "Hitboxes")
    {
        vNames = {"Available", "Selected"};
        arrDefaults[1] = CColor::Rgb(0xff3250, 210);
    }

    const bool bModeRow = (bEsp || bScope) && oPopup.vRows.size() > 1 && oPopup.vRows[1].sLabel == "Mode";
    const bool bBar = bModeRow && oPopup.vRows[1].vChoices.size() == 3;
    const bool bArmor = bModeRow && oPopup.vRows[1].vChoices.back() == "Separate";

    if (bModeRow)
    {
        auto &oMode = oPopup.vRows[1];

        oHost.mFields[oMode.sKey] = oMode;

        const SBox rcDrop{rcBounds.fX + (bScope ? 13 : 12), rcBounds.fY + 12, bScope ? 106.f : 95.f, 30};

        oHost.RightClick(rcDrop, oMode);
        Drop(rcDrop, oMode);

        if ((bBar && Value(oMode) != 1) || (!bBar && Value(oMode) == 1))
        {
            if (!bScope)
            {
                if (bArmor)
                    vNames[0] = "No Armor";

                vNames.push_back(bArmor ? "No Helmet" : "Secondary");
                arrDefaults[1] = bBar ? CColor::Rgb(0x64ff64, 200) : CColor::Rgb(0xffb432, 210);
            }

            if (oPopup.sTitle == "Delay")
            {
                vNames.push_back("Highlight");
                arrDefaults[2] = CColor::Rgb(0xffffff, 210);
            }

            int iCount = int(vNames.size());

            for (int iIndex = 0; !bArmor && iIndex < iCount; ++iIndex)
            {
                SBox rcChip{rcBounds.fX + 293 + (iIndex - iCount + 1) * 41, rcBounds.fY + 18, 18, 18};
                SSetting oItem{fnKey(iIndex), vNames[iIndex], Swatch, int(arrDefaults[iIndex])};

                oHost.mFields[oItem.sKey] = oItem;

                const auto rcTab = rcChip.In(-7);
                const float fSelected = float(oPopup.iIndex == iIndex);
                float fPhase = Animate("tab/" + fnKey(iIndex), fSelected, 27.73f, fSelected);
                float fHover = Animate("tab-hover/" + fnKey(iIndex), float(Hover(rcTab)), 24);

                Fill(
                    rcTab,
                    CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff, 13), CColor::Rgb(0x142555, 13)), std::max(fPhase, fHover)),
                    10);
                PaintChip(rcChip, Value(oItem), 5);
                oHost.RightClick(rcTab, oItem);

                if (Click(rcTab))
                {
                    oPopup.iIndex = iIndex;

                    if (oPopup.sFilter.starts_with('#'))
                        oPopup.sFilter.clear();
                }
            }
        }
        else
            vNames.resize(1);
    }
    else if (vNames.size() == 1)
        rcBounds.fY -= 48;

    oPopup.iIndex = clamp(oPopup.iIndex, 0, int(vNames.size()) - 1);

    if (!bItemColors && vNames.size() > 1 && (!bModeRow || bArmor))
    {
        float arrWidths[5]{}, arrWeights[5]{};
        const float fGap = bPlainChips ? 9.f : 8.f;
        const float fLabelRoom = rcBounds.fWidth - 16.f - vNames.size() * (33.f + fGap) + fGap;
        float fTotal = -fGap;

        for (int iIndex = 0; iIndex < (int)vNames.size(); ++iIndex)
        {
            float fSelected = float(iIndex == oPopup.iIndex);

            arrWeights[iIndex] = Animate("tab/" + fnKey(iIndex), fSelected, 27.73f, fSelected);
            arrWidths[iIndex] =
                (bPlainChips ? 32 : 33) +
                (bPlainChips ? 0 : std::min(fLabelRoom, Width(vNames[iIndex], SControlText::fPreview) + 9) * arrWeights[iIndex]);
            fTotal += arrWidths[iIndex] + fGap;
        }

        float fX = bArmor ? rcBounds.Right() - 12 - fTotal : rcBounds.Mid() - fTotal * .5f;

        for (int iIndex = 0; iIndex < (int)vNames.size(); ++iIndex)
        {
            SBox rcArea{fX, rcBounds.fY + (bPlainChips ? 11 : 12), arrWidths[iIndex], bPlainChips ? 32.f : 30.f};
            float fHover = Animate("tab-hover/" + fnKey(iIndex), Hover(rcArea) ? 1.f : 0.f, 24);

            Fill(
                rcArea,
                CColor::Alpha(
                    CColor::Themed(CColor::Rgb(0xffffff, 13), CColor::Rgb(0x142555, 13)),
                    std::max(fHover, arrWeights[iIndex])),
                10);

            SSetting oItem{fnKey(iIndex), vNames[iIndex], Swatch, (int)arrDefaults[iIndex]};

            if (iIndex)
                oHost.mFields[oItem.sKey] = oItem;

            SBox rcChip{fX + (bPlainChips ? 7 : 8), rcArea.Cy() - 9, 18, 18};

            PaintChip(rcChip, Value(oItem), 5);

            if (rcArea.fWidth > 36)
            {
                const float fSize = SControlText::fPreview *
                                    std::min(1.f, (fLabelRoom - 3) / std::max(1.f, Width(vNames[iIndex], SControlText::fPreview)));

                Text(
                    fX + 33,
                    rcArea.Cy() + .5f,
                    vNames[iIndex],
                    CColor::Alpha(CTheme::clrAccent, arrWeights[iIndex]),
                    fSize,
                    0,
                    nullptr,
                    rcArea.fWidth - 34);
            }

            oHost.RightClick(rcArea, oItem);

            if (Click(rcArea))
            {
                oPopup.iIndex = iIndex;

                if (oPopup.sTitle == "Log Events")
                    oHost.pConfig->oUi.EditNumber("LogTab") = iIndex;

                if (!oPopup.sFilter.starts_with("rgb:") && !oPopup.sFilter.starts_with("hsv:"))
                    oPopup.sFilter.clear();
            }

            fX += rcArea.fWidth + fGap;
        }
    }

    if (vNames.size() > 1 || bModeRow)
        Rule(rcBounds.fX + 2, rcBounds.fY + 49, rcBounds.fWidth - 4);

    if (oPopup.iIndex != iPreviousTab)
    {
        if (sNumberKey.starts_with("channel/" + oPopup.sKey))
            sNumberKey.clear();

        if (oPopup.sFilter != "rgb:" && oPopup.sFilter != "hsv:")
            oPopup.sFilter.clear();
    }

    const auto sId = fnKey(oPopup.iIndex);
    const int iFallback = int(arrDefaults[oPopup.iIndex]);
    const int iInitial = bItemColors && !oValues.Number(sId) ? iFallback : oValues.Number(sId, iFallback);
    int iColor = iInitial;
    float fHue, fSaturation, fBrightness;

    auto fnReadColor = [&]
    {
        auto vRgba = ImGui::ColorConvertU32ToFloat4(iColor);

        ImGui::ColorConvertRGBtoHSV(vRgba.x, vRgba.y, vRgba.z, fHue, fSaturation, fBrightness);

        if (!fSaturation || (fHue == 0 && oHost.mMotion["hue" + sId] > .99f))
            fHue = oHost.mMotion["hue" + sId];

        if (!fBrightness)
            fSaturation = oHost.mMotion["sat" + sId];

        return vRgba.w;
    };

    bool bModelColor = oPopup.sKey.starts_with("2/") && oPopup.sKey.contains(" MODEL/") && vNames.size() == 1;
    const bool bHasAlpha = oStyle.bAlpha;
    const bool bWide = bModelColor || rcBounds.fWidth >= 331;

    SBox rcSaturationValue{
        rcBounds.fX + (bWide ? 13 : 12),
        rcBounds.fY + (bModelColor ? 61 : 60),
        bItemColors || bWide ? 305.f : 306.f,
        bModelColor ? 305.f : 306.f
    },
        rcHue{rcSaturationValue.fX, rcBounds.fY + (bWide && bHasAlpha ? 381.5f : 381.f), rcSaturationValue.fWidth, 10};

    bool bDirty = false;
    float fAlpha = fnReadColor();
    SBox rcOpacity{rcHue.fX, rcHue.fY + 25, rcHue.fWidth, rcHue.fHeight};

    if (bHasAlpha && Drag(rcOpacity.In(-7), "opacity"))
    {
        fAlpha = clamp((oHost.fX - rcOpacity.fX) / rcOpacity.fWidth, 0.f, 1.f);
        bDirty = true;
    }

    if (Drag(rcSaturationValue, "sv"))
    {
        fSaturation = clamp((oHost.fX - rcSaturationValue.fX) / rcSaturationValue.fWidth, 0.f, 1.f);
        fBrightness = 1 - clamp((oHost.fY - rcSaturationValue.fY) / rcSaturationValue.fHeight, 0.f, 1.f);
        bDirty = true;
    }

    if (Drag(rcHue.In(-7), "hue"))
    {
        fHue = clamp((oHost.fX - rcHue.fX) / rcHue.fWidth, 0.f, .9999f);
        bDirty = true;
    }

    oHost.mMotion["hue" + sId] = fHue;
    oHost.mMotion["sat" + sId] = fSaturation;

    if (bDirty)
    {
        iColor = ImColor::HSV(fHue, fSaturation, fBrightness, fAlpha);

        if (!oPopup.sFilter.starts_with("rgb:") && !oPopup.sFilter.starts_with("hsv:"))
            oPopup.sFilter.clear();
    }

    const int iBeforeInput = iColor;
    SBox rcHexChip;
    float fInputY = rcBounds.fY + (bHasAlpha ? 451.5f : bWatermark ? 428.f : 426.f);
    bool bHsv = oPopup.sFilter == "hsv:", bChannels = bHsv || oPopup.sFilter == "rgb:";
    auto pszFormatName = bHsv ? "HSV" : bChannels ? "RGB" : "HEX";

    if (Button({rcBounds.fX + 6, fInputY - 15, 77, 31}, "format", pszFormatName))
    {
        auto oSetting = CControls::Mark()->Combo("Format", "HEX|RGB|HSV", bHsv ? 2 : int(bChannels));

        oSetting.sKey = "$Palette Format";

        SBox rcMenu{rcBounds.fX + 6, fInputY - 65, bModelColor ? 78.f : 77.f, 131};

        oHost.Open({List, rcMenu, oSetting, oSetting.sLabel, oSetting.sKey, "", {}, 39});
    }

    Icon(rcBounds.fX + 60, fInputY, 0xf078, CTheme::clrInk, 11);

    auto fnChannel = [&](int iIndex, SBox rcArea, int iValue, int iMaximum, auto fnSetChannel)
    {
        string sChannelKey = "channel/" + sId + "/" + to_string(iIndex);

        FieldBox(rcArea);

        if (oHost.bInput && sNumberKey == sChannelKey)
        {
            bool bFocus = std::exchange(bNumberFocus, false);

            Input(rcArea, sChannelKey, sNumber, "", bFocus, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_AutoSelectAll);

            bool bCancel = ImGui::IsKeyPressed(ImGuiKey_Escape);

            if (!bFocus && (ImGui::IsItemDeactivated() || ImGui::IsKeyPressed(ImGuiKey_Enter) || bCancel))
            {
                if (!bCancel && !sNumber.empty())
                    fnSetChannel(clamp(int(strtol(sNumber.c_str(), nullptr, 10)), 0, iMaximum));

                sNumberKey.clear();
            }

            return;
        }

        if (Hover(rcArea) && ImGui::IsMouseDoubleClicked(0))
        {
            sNumberKey = sChannelKey;
            sNumber = to_string(iValue);
            bNumberFocus = oHost.bUsed = true;
        }

        if (Drag(rcArea, sChannelKey))
        {
            iValue = clamp(int((oHost.fX - rcArea.fX) / rcArea.fWidth * iMaximum), 0, iMaximum);
            fnSetChannel(iValue);
        }

        if (iIndex == 3 && !bChannels)
            Text(rcArea.fX + 8, fInputY, to_string(iValue) + "%", CTheme::clrInk, 20.5f);
        else
            Text(rcArea.Mid(), fInputY, to_string(iValue), CTheme::clrInk, 18, .5f);
    };

    if (bChannels)
    {
        for (int iIndex = 0; iIndex < (bHasAlpha ? 4 : 3); iIndex++)
        {
            int iMaximum = 255;

            int iValue = bHsv && iIndex < 3 ? int(roundf(
                                                  (iIndex == 0      ? fHue
                                                      : iIndex == 1 ? fSaturation
                                                                    : fBrightness) *
                                                  iMaximum))
                                            : (iColor >> (8 * iIndex)) & 255;

            SBox rcArea = bHasAlpha ? SBox{rcBounds.fX + 112 + iIndex * 45, fInputY - 14, 41, 29}
                                    : SBox{rcBounds.fX + 108 + 58 * iIndex, fInputY - 15, 54, 30};

            auto fnWriteComponent = [&](int iChannelValue)
            {
                if (!bHsv || iIndex == 3)
                    iColor = (iColor & ~(255u << (8 * iIndex))) | (Color(iChannelValue) << (8 * iIndex));
                else
                {
                    (iIndex == 0 ? fHue : iIndex == 1 ? fSaturation : fBrightness) = float(iChannelValue) / iMaximum;
                    iColor = ImColor::HSV(fHue, fSaturation, fBrightness, fAlpha);
                    oHost.mMotion["hue" + sId] = fHue;
                    oHost.mMotion["sat" + sId] = fSaturation;
                }
            };

            fnChannel(iIndex, rcArea, iValue, iMaximum, fnWriteComponent);
        }
    }
    else
    {
        auto fnHexText = [&]
        {
            string sText = Display({sId, "", Swatch}, iColor);

            if (bHasAlpha)
                sText += format("{:02X}", Color(iColor) >> 24);

            return sText;
        };

        const auto sHexValue = fnHexText();
        const float fHexWidth = roundf(Width(sHexValue, 20.f)) + (bHasAlpha ? 38.f : 41.f);
        const float fRight = rcBounds.Right() - (bHasAlpha ? 104.f : 43.f);
        const SBox rcField{fRight - fHexWidth, fInputY - 14, fHexWidth, 28};

        FieldBox(rcField);
        rcHexChip = {rcField.fX + 7, fInputY - 7.5f, 15, 15};

        if (oPopup.sFilter.empty() && !oHost.bActive)
            oPopup.sFilter = sHexValue;

        // Keep the prefix dimmed and outside the editable digits. Pasting a
        // complete #RRGGBBAA string is supported by the hexadecimal filter.
        Literal(rcField.fX + 29.5f, fInputY, "#", CTheme::clrDim, 20.f);

        SBox rcInput{rcField.fX + 36.5f, rcField.fY, rcField.fWidth - 37.5f, 28};
        string sDigits = oPopup.sFilter.substr(oPopup.sFilter.starts_with('#') ? 1 : 0);
        const bool bFocus = Click({rcField.fX + 25.f, rcField.fY, 11.5f, rcField.fHeight});

        if (Input(
                rcInput,
                "hex" + sId,
                sDigits,
                bHasAlpha ? "RRGGBBAA" : "RRGGBB",
                bFocus,
                ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_CharsUppercase))
        {
            oPopup.sFilter = "#" + sDigits;

            if ((sDigits.size() == 6 || (bHasAlpha && sDigits.size() == 8)) &&
                sDigits.find_first_not_of("ABCDEF0123456789") == string::npos)
            {
                int iOpacityByte = sDigits.size() == 8 ? std::stoi(sDigits.substr(6), nullptr, 16) : int(Color(iColor) >> 24);

                iColor = CColor::Rgb(std::stoi(sDigits.substr(0, 6), nullptr, 16), iOpacityByte);
            }
        }

        if (!ImGui::IsItemActive() && oHost.bInput && !bDirty)
            oPopup.sFilter = fnHexText();
    }

    if (bHasAlpha && !bChannels)
    {
        auto fnWriteOpacity = [&](int iPercent)
        {
            iColor = (iColor & 0xffffff) | (Color(roundf(iPercent * 2.55f)) << 24);
            oPopup.sFilter.clear();
        };

        fnChannel(3, {rcBounds.Right() - 100, fInputY - 14, 57, 28}, int(roundf(fAlpha * 100)), 100, fnWriteOpacity);
    }

    if (iColor != iBeforeInput)
        fAlpha = fnReadColor();

    SPaletteView oView{fHue, fSaturation, fBrightness, fAlpha, fHue, Color(iColor)};

    if (vNames.size() > 1 || bModeRow)
    {
        const bool bEditing = bDirty || iColor != iBeforeInput || oHost.sDrag.starts_with("channel/" + sId + "/");

        oView.Advance(oHost.mMotion, oPopup, oHost.fDelta, oPopup.iIndex != iPreviousTab, bEditing);
    }

    Gradient(rcSaturationValue, 0xffffffff, ImColor::HSV(oView.fHue, 1, 1), 11);
    Gradient(rcSaturationValue, 0, 0xff000000, 11, true);

    float fMarkerX = clamp(
        rcSaturationValue.fX + rcSaturationValue.fWidth * oView.fSaturation,
        rcSaturationValue.fX + 3,
        rcSaturationValue.Right() - 3);

    float fMarkerY = clamp(
        rcSaturationValue.fY + rcSaturationValue.fHeight * (1 - oView.fValue),
        rcSaturationValue.fY + 3,
        rcSaturationValue.Bottom() - 3);

    for (int iIndex = 0; iIndex < 5; iIndex++)
        Dot(fMarkerX + 1, fMarkerY + 3, 14.f - iIndex, CColor::Rgb(0, 22));

    Dot(fMarkerX, fMarkerY, 10, CColor::Rgb(0xffffff));
    Dot(fMarkerX, fMarkerY, 7.5f, oView.clrPreview | 0xff000000);
    Dot(rcHue.fX + 5, rcHue.Cy(), 5, CColor::Rgb(0xff0010));
    Dot(rcHue.Right() - 5, rcHue.Cy(), 5, CColor::Rgb(0xff0010));

    for (int iIndex = 0; iIndex < 6; iIndex++)
    {
        float fLeftInset = iIndex == 0 ? 5.f : 0.f;
        const float fSegmentWidth = rcHue.fWidth / 6;

        SBox rcStrip{
            rcHue.fX + fSegmentWidth * iIndex + fLeftInset,
            rcHue.fY,
            fSegmentWidth - fLeftInset - (iIndex == 5 ? 5.f : 0.f),
            rcHue.fHeight
        };

        Gradient(rcStrip, ImColor::HSV(iIndex / 6.f, 1, 1), ImColor::HSV((iIndex + 1) / 6.f, 1, 1));
    }

    fMarkerX = rcHue.fX + rcHue.fWidth * oView.fThumb;
    Fill({fMarkerX - 7.5f, rcHue.fY - 7.5f, 15, 25}, CColor::Rgb(0xffffff), 7.5f);
    Fill({fMarkerX - 3.5f, rcHue.fY - 3.5f, 7, 17}, ImColor::HSV(oView.fHue, 1, 1), 3.5f);

    if (bHasAlpha)
    {
        Gradient(rcOpacity, CColor::Rgb(0xe0e0e0), oView.clrPreview | 0xff000000, 5);

        float fOpacityX = clamp(rcOpacity.fX + oView.fAlpha * rcOpacity.fWidth, rcOpacity.fX + 2.5f, rcOpacity.Right() - 2.5f);

        Dot(fOpacityX, rcOpacity.Cy() + 1, 10, CColor::Rgb(0, 76));
        Dot(fOpacityX, rcOpacity.Cy(), 8.5f, CColor::Rgb(0xffffff));
        Dot(fOpacityX, rcOpacity.Cy(), 5.5f, oView.clrPreview);
        Rule(rcBounds.fX + 2, rcOpacity.Cy() + 15, rcBounds.fWidth - 4);
    }

    if (rcHexChip.fWidth)
        PaintChip(rcHexChip, oView.clrPreview, 4);

    SBox rcLibrary{rcBounds.Right() - 37, fInputY - 15, 30, 30};

    for (int iIndex = 0; iIndex < 4; ++iIndex)
    {
        float fTileX = rcLibrary.fX + 3 + iIndex % 2 * 8, fTileY = fInputY - 7 + iIndex / 2 * 8;
        Color clrTint = Hover(rcLibrary) ? CTheme::clrAccent : CColor::Mix(CTheme::clrInk, CTheme::clrMuted, .31f);

        if (iIndex == 3)
            Icon(fTileX + 3, fTileY + 3, 0xf067, clrTint, 8);
        else
            Fill({fTileX, fTileY, 6, 6}, clrTint, 2);
    }

    if (Click(rcLibrary))
        oHost.Open({Favorites, {rcLibrary.Right() + 5, fInputY - 106, 242, 155}, {sId, vNames[oPopup.iIndex], Swatch, iColor}});

    if (iColor != iInitial)
    {
        if (bItemColors && Color(iColor) == arrDefaults[oPopup.iIndex])
            iColor = 0;

        if (bWatermark || bWindows)
            iColor = int(Color(iColor) | 0xff000000);

        oValues.EditNumber(sId) = iColor;
    }

    oHost.RightClick(rcSaturationValue, {sId, vNames[oPopup.iIndex], Swatch, bItemColors ? 0 : iFallback});

    if (bSky)
        Skybox(oPopup);

    if (bEsp || !oPopup.vRows.empty())
    {
        const SPaletteRows oLayout(*this, oPopup, oHost.sDrag);
        const bool bAmbience = oPopup.sKey.contains("/EFFECTS/");
        const bool bNarrow = oLayout.bTight || bAmbience;
        float fRowY = fInputY + 59 - (oLayout.bSunlight ? 1.125f : oPopup.sKey.ends_with("/EFFECTS/Nightmode.rgb") ? 1.875f : 0.f);

        if (oPopup.vRows.size() > 1)
            Rule(rcBounds.fX + 2, fRowY - (bNarrow ? 34 : 24), rcBounds.fWidth - 4);

        for (int iIndex = bModeRow ? 2 : 1; iIndex < int(oPopup.vRows.size()); ++iIndex)
        {
            if (!oLayout.Visible(iIndex))
                continue;

            auto &oSetting = oPopup.vRows[iIndex];
            bool bIcon = oPopup.sKey.ends_with("/Weapon/Icon/Color");

            if ((bEsp && ((bBar && iIndex == 4) || (!bModeRow && iIndex == (bIcon ? 2 : 3)))) || oLayout.Divider(iIndex))
            {
                const float fMargin = bScope ? 27.f : 2.f;

                Rule(rcBounds.fX + fMargin, fRowY - 16, rcBounds.fWidth - 2 * fMargin);
                fRowY += oLayout.Gap();
            }

            const float fLeft = bAmbience ? 4.5f : bNarrow ? 5.f : 9.f;
            const float fRight = bNarrow ? 5.f : 9.f;
            const float fStep = bAmbience ? 39.5f : oLayout.Step();
            const SBox rcRow{rcBounds.fX + fLeft, fRowY - fStep / 2, rcBounds.fWidth - fLeft - fRight, fStep};

            if (oLayout.iToggle == iIndex && Hover(rcRow) && ImGui::IsMouseClicked(0))
                oPopup.sReveal.clear();

            Row(rcRow, oSetting, true);
            fRowY += fStep;
        }

        if (!oPopup.vRows.empty())
            oHost.RightClick(oPopup.rcBounds, oPopup.vRows[0]);
    }
}

void CItems::FavoritesPane(SPopup &oPopup)
{
    auto rcBounds = oPopup.rcBounds;
    auto &oUi = oHost.pConfig->oUi;
    const bool bHasAlpha =
        oHost.iDepth > 0 && SPaletteStyle::For(oHost.vPopups[oHost.iDepth - 1].oValue, oHost.HotkeyBindings()).bAlpha;
    const int iColor = oPopup.oValue.iDefault;

    Text(rcBounds.fX + 15, rcBounds.fY + 20, "Saved colors", CTheme::clrWhite, 20, 0, oHost.pBold);

    for (int iIndex = 0; iIndex < 12; ++iIndex)
    {
        SBox rcBox{rcBounds.fX + 16 + 36 * (iIndex % 6), rcBounds.fY + 40 + 34 * (iIndex / 6), 28, 28};
        string sKey = "palette/" + to_string(iIndex);
        const int iSlot = oUi.Number(sKey);
        const bool bSaved = iSlot != 0 || oUi.mNumbers.contains(sKey + "/zero");

        if (bSaved)
            PaintChip(rcBox, iSlot, 6);
        else
        {
            Fill(rcBox, CTheme::clrField, 6);
            Icon(rcBox.Mid(), rcBox.Cy(), 0xf067, CTheme::clrMuted, 11);
        }

        if (Hover(rcBox))
            Border(rcBox, 6, CTheme::clrAccent);

        if (Click(rcBox))
        {
            if (!bSaved)
            {
                oUi.EditNumber(sKey) = iColor;

                if (!iColor)
                    oUi.EditNumber(sKey + "/zero") = 1;
            }
            else
            {
                Base(oPopup.oValue) = bHasAlpha ? iSlot : int(Color(iSlot) | 0xff000000);

                if (oHost.iDepth && !oHost.vPopups[oHost.iDepth - 1].sFilter.starts_with("rgb:") &&
                    !oHost.vPopups[oHost.iDepth - 1].sFilter.starts_with("hsv:"))
                    oHost.vPopups[oHost.iDepth - 1].sFilter.clear();

                oHost.Close();
            }
        }

        if (Click(rcBox, 1))
        {
            oUi.mNumbers.erase(sKey);
            oUi.mNumbers.erase(sKey + "/zero");
        }
    }

    if (Button({rcBounds.fX + 12, rcBounds.fY + 109, 218, 32}, "copy", "Copy HEX", 0xf0c5))
    {
        auto sHex = Display(oPopup.oValue, iColor);

        if (bHasAlpha)
            sHex += format("{:02X}", Color(iColor) >> 24);

        ImGui::SetClipboardText(sHex.c_str());
        oHost.Toast("Color copied");
        oHost.Close();
    }
}
