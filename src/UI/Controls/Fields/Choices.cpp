#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include "UI/Hud/Watermark/WatermarkIcons.h"

float SControlText::ChoiceSize(const SSetting &oField)
{
    if (oField.sKey.ends_with("/Watermark/Items"))
        return CWatermarkIcons::fLabelSize;

    return SControlText::fPreview;
}

void CItems::Marquee(SBox rcArea, const string &sText, Color clrTint, float fSize, float fSeconds)
{
    float fWidth = Width(sText, fSize);

    if (fWidth <= rcArea.fWidth)
    {
        Text(rcArea.fX, rcArea.Cy(), sText, clrTint, fSize);

        return;
    }

    ScrollText(rcArea, sText, clrTint, fSize, fWidth, std::max(0.f, fSeconds - .35f) * 46.f);
}

void CItems::ScrollText(SBox rcArea, const string &sText, Color clrTint, float fSize, float fWidth, float fOffset, float fStretch)
{
    const float fTravel = fWidth + 25;

    fOffset = fmodf(fOffset, fTravel);

    const CClipScope oClip(*this, rcArea);

    // The binding menu stretches text about the preview's left edge. Keep the clip and scroll speed in screen space.
    Text(rcArea.fX - fOffset / fStretch, rcArea.Cy(), sText, clrTint, fSize);

    if (fOffset + rcArea.fWidth > fTravel)
        Text(rcArea.fX + (fTravel - fOffset) / fStretch, rcArea.Cy(), sText, clrTint, fSize);
}

void CItems::ChoicePreview(
    SBox rcArea, const string &sKey, const string &sText, Color clrTint, float fSize, bool bHovered, float fAlign, float fStretch)
{
    const float fWidth = Width(sText, fSize) * fStretch;

    if (fWidth <= rcArea.fWidth)
    {
        mPreviews.erase(sKey);
        Text(rcArea.fX + rcArea.fWidth * fAlign, rcArea.Cy(), sText, clrTint, fSize, fAlign);

        return;
    }

    // Only the preview (including its chevron) scrolls. A label tooltip can
    // stay visible while the value glides back to the beginning.
    constexpr float fDelay = .30f, fSpeed = 50.f;
    const int iFrame = ImGui::GetFrameCount();

    if (bHovered && ImGui::IsMouseClicked(0))
    {
        mPreviews.erase(sKey);
        bHovered = false;
    }

    auto itEntry = mPreviews.find(sKey);

    if (bHovered && itEntry == mPreviews.end())
    {
        std::erase_if(
            mPreviews,
            [iFrame](const auto &oEntry)
            {
                return oEntry.second.iFrame < iFrame - 1;
            });
        itEntry = mPreviews.try_emplace(sKey).first;
    }

    float fOffset = 0;

    if (itEntry != mPreviews.end())
    {
        auto &oTrack = itEntry->second;

        if (oTrack.iFrame < iFrame - 1 || oTrack.sText != sText)
            oTrack = {sText};

        if (oTrack.iFrame != iFrame && bHovered)
        {
            oTrack.fReturned = 0;
            oTrack.fSeconds += oHost.fDelta;

            if (oTrack.fSeconds > fDelay && ++oTrack.iDraws >= 5)
                oTrack.fOffset = fmodf(oTrack.fOffset + oHost.fDelta * fSpeed, fWidth + 25);
        }
        else if (oTrack.iFrame != iFrame)
        {
            if (!oTrack.fReturned)
                oTrack.fRetreat = oTrack.fOffset;

            oTrack.iDraws = 0;
            oTrack.fSeconds = 0;
            oTrack.fReturned += oHost.fDelta;
            oTrack.fOffset = oTrack.fRetreat * (1 - CTween::EaseOut(oTrack.fReturned / .25f));
        }

        oTrack.iFrame = iFrame;
        fOffset = oTrack.fOffset;

        if (!bHovered && !fOffset)
            mPreviews.erase(itEntry);
    }

    ScrollText(rcArea, sText, clrTint, fSize, fWidth, fOffset, fStretch);
}

float CItems::Drop(SBox rcArea, const SSetting &oSetting, bool bMain)
{
    SBox rcField = rcArea;

    if (bMain)
    {
        rcField.fX += 1;
        rcField.fY += .375f;
        rcField.fHeight -= .75f;
    }

    const bool bHovered = Hover(rcField);
    float fPreviousHover = 0;
    const float fHover = Ease("drop-hover/" + oSetting.sKey, float(bHovered), 0, .2f, &fPreviousHover);

    FieldBox(rcField, fHover);

    const float fTextWidth = rcArea.fWidth - (bMain ? 36.25f : rcArea.fWidth <= 108 ? 29.f : 37.f);
    const bool bBinding = oSetting.sKey.starts_with('@');
    const float fInset = bMain ? 8.5f : bBinding ? 7.5f : 8.f;

    ChoicePreview(
        {rcArea.fX + fInset, rcArea.fY + (bMain ? .325f : 0.f), fTextWidth, rcArea.fHeight},
        oSetting.sKey,
        Display(oSetting, Value(oSetting)),
        CTheme::clrInk,
        SControlText::fPreview,
        bHovered);
    Icon(
        rcArea.Right() - (bMain ? 13.f : 14.f),
        rcArea.Cy() - (bMain ? .635f : 0.f),
        0xf078,
        CTheme::clrInk,
        bMain ? 12.45f : 12.f);

    if (Click(rcField))
    {
        if (bMain)
            rcField.fY += .75f;

        OpenChoices(rcField, oSetting, false);
    }

    return fPreviousHover;
}

void CItems::OpenChoices(SBox rcAnchor, const SSetting &oSetting, bool bCompact)
{
    const auto &sKey = oSetting.sKey;
    const auto nCount = oSetting.vChoices.size();
    const bool bMultiple = oSetting.eType == Multi;
    const bool bWatermark = bMultiple && sKey.ends_with("/Watermark/Items");
    float fHeight = std::min(403.f, (nCount == 2 || nCount == 3 || nCount == 5 ? 14.f : 13.f) + 39.f * nCount);
    float fWidth = bCompact ? 175.f : rcAnchor.fWidth;

    for (const auto &sName : oSetting.vChoices)
        fWidth = std::max(fWidth, Width(sName, SControlText::ChoiceSize(oSetting)) + (bMultiple ? 65.f : 37.f));

    float fOffsetX = 1;

    if (bCompact)
    {
        if (sKey.starts_with("@"))
            fOffsetX = 0;
        else if (sKey.starts_with("3//MISCELLANEOUS/Windows/"))
        {
            fOffsetX = 2;
            fWidth = bWatermark ? CWatermarkIcons::ItemsWidth(*this, oSetting, Value(oSetting)) : 175.f;

            if (bWatermark)
                fHeight = 907;
        }
        else if (sKey.starts_with("5//FEATURES/Automatic Purchase/"))
        {
            fOffsetX = 2;
            fWidth = oSetting.sLabel == "Primary" ? 199.f : oSetting.sLabel == "Secondary" ? 242.f : 187.f;
        }
        else if (sKey.starts_with("loadout/"))
        {
            fOffsetX = 0;
            fWidth = 175;
            fHeight = nCount == 3 ? 132.f : 14.f + 39.f * nCount;
        }
        else if (sKey.contains("/ESP Items/Weapon/Icon/"))
        {
            fOffsetX = 6;
            fWidth = oSetting.sLabel == "Dimming" ? 179.f : 174.f;
        }
        else if (sKey.ends_with("/EFFECTS/Exposure/Adaptation") || sKey.contains("/EFFECTS/Depth of Field/") ||
                 sKey.ends_with("/EFFECTS/Color Correction/Tone Curve"))
            fWidth = 176;
        else if (sKey.contains("/LOCAL PLAYER MODEL/") && nCount == 8)
            fWidth = 174;
        else if (oSetting.sLabel == "Retreat Mode")
            fWidth = 218;
        else if (oSetting.sLabel == "Expected Damage")
            fWidth = 175;
        else if (oSetting.sLabel == "Jump on Retreat")
            fWidth = 198;
        else if (sKey.starts_with("3//VIEW/") && oSetting.sLabel == "Disablers")
            fWidth = 201;
        else if (sKey.starts_with("3//WORLD ESP/") && oSetting.sLabel == "Shimmer")
            fWidth = 208;
    }
    else if (sKey.starts_with("1/") && oSetting.sLabel == "Conditions")
    {
        fWidth = nCount == 5 ? 200.f : 232.f;
        fHeight = 14 + 39.f * nCount;
    }
    else if (sKey.starts_with("1/") &&
             (oSetting.sLabel == "Activation" || oSetting.sLabel == "Randomize" || oSetting.sLabel == "Hitboxes"))
        fWidth = 169;
    else if (sKey == "3//HUD/Radar")
        fWidth = 246;
    else if (sKey == "3//VIEW/Unlock Spectating" || sKey == "3//HUD/Scope Overlay")
        fWidth = 169;
    else if (sKey == "3//VIEW/Visual Recoil")
        fWidth = 232;
    else if (sKey == "5//FEATURES/Log Events")
        fWidth = 208;
    else if (sKey == "5//FEATURES/Filter Chat Messages")
    {
        fWidth = 199;
        fHeight = 93;
    }
    else if (sKey.starts_with("2/") && sKey.contains(" MODEL/") && nCount == 8)
    {
        fWidth = 143;
        fHeight = 261;
    }
    else if ((sKey.contains("/ESP Items/") || sKey == "3//HUD/Scope Overlay/Mode") && oSetting.sLabel == "Mode")
        fWidth = nCount == 3 ? 111.f : 108.f;

    // A new list should never inherit hover, animated checks or scroll from
    // an earlier opening, especially after changing the active preset.
    oHost.mScroll["drop" + sKey] = oHost.mMotion["scrolldrop" + sKey] = 0;

    const auto sPrefix = "choice/" + sKey + "/";

    for (size_t nIndex = 0; nIndex < nCount; ++nIndex)
    {
        const auto sId = sPrefix + to_string(nIndex);

        mTweens.erase(sId);
        mTweens.erase(sId + "/on");
        mTweens.erase(sId + "/lit");
    }

    const SBox rcBounds = bCompact ? SBox{rcAnchor.Right() + fOffsetX, rcAnchor.Cy() - fHeight * .25f, fWidth, fHeight}
                                   : SBox{rcAnchor.Mid() - fWidth * .5f, rcAnchor.Cy() - fHeight * .5f, fWidth, fHeight};

    oHost.Open({List, rcBounds, oSetting, oSetting.sLabel, sKey, "", {}, 39});
}

void CItems::ChoicesPane(SPopup &oPopup)
{
    const auto &oSetting = oPopup.oValue;
    bool bFormatPicker = oSetting.sKey == "$Palette Format" && oHost.iDepth && oHost.vPopups[oHost.iDepth - 1].eType == Colors;
    const auto &oValues = oHost.pConfig->ValuesFor(oSetting.sKey);
    int iValue = bFormatPicker ? oSetting.iDefault : oValues.Number(oSetting.sKey, oSetting.iDefault);
    bool bMulti = oSetting.eType == Multi;
    const int iEffectiveValue = bFormatPicker ? iValue : oHost.Effective(oSetting.sKey, iValue);
    bool bPurchase = oSetting.sKey.starts_with("5//FEATURES/Automatic Purchase/");
    const float fStep = oPopup.iIndex == 39 ? 38.75f : 36.f;
    const float fContentHeight = oSetting.vChoices.size() * fStep;
    const float fPaddingY = clamp((oPopup.rcBounds.fHeight - fContentHeight) * .5f, 6.f, 8.5f);

    SBox rcView{
        oPopup.rcBounds.fX + 8,
        oPopup.rcBounds.fY + fPaddingY,
        oPopup.rcBounds.fWidth - 16,
        oPopup.rcBounds.fHeight - fPaddingY * 2
    };

    const bool bWatermark = bMulti && oSetting.sKey.ends_with("/Watermark/Items");
    const bool bBinding = oSetting.sKey.starts_with('@');
    const bool bFractional = !(bWatermark || bBinding || bPurchase);
    const float fOffsetY = bFractional && oPopup.iIndex == 39 ? 1.25f : 0.f;

    rcView.fY -= fOffsetY;

    const int iInitialMask = bWatermark ? iValue : 0;

    if (bWatermark)
    {
        // The popup follows the mask's bit order, independently of the order on the HUD.
        rcView =
            {oPopup.rcBounds.fX + 8, oPopup.rcBounds.fY + 8.625f, oPopup.rcBounds.fWidth - 16, oPopup.rcBounds.fHeight - 15.75f};
    }

    float fY = rcView.fY - Scroller("drop" + oSetting.sKey, rcView, fContentHeight);

    if (rcView.fHeight < fContentHeight)
        rcView.fWidth -= 10;

    const CClipScope oClip(*this, rcView);

    for (int iIndex = 0; iIndex < (int)oSetting.vChoices.size(); ++iIndex, fY += fStep)
    {
        const SBox rcHit{rcView.fX, fY, rcView.fWidth, fStep};
        const SBox rcArea{rcHit.fX, rcHit.fY + fOffsetY, rcHit.fWidth, rcHit.fHeight};
        const bool bClipped = rcHit.Bottom() <= rcView.fY || rcHit.fY >= rcView.Bottom();
        string sId = "choice/" + oSetting.sKey + "/" + to_string(iIndex);
        bool bSelected = bMulti ? (iEffectiveValue & (1 << iIndex)) != 0 : iValue == iIndex;
        const bool bHovered = !bClipped && Hover(rcHit);
        const float fHighlightTarget = bSelected || (bHovered && ImGui::IsMouseDown(0)) ? 1.f : bHovered ? .5f : 0.f;
        const float fHover = Ease(sId, float(bHovered));
        const float fCheckProgress = Ease(sId + "/on", float(bSelected), float(bSelected));
        const float fHighlight = Ease(sId + "/lit", fHighlightTarget, float(bSelected));

        if (bClipped)
            continue;

        Fill(rcHit, CColor::Alpha(CMenuStyle::Hover(), fHover), 10);

        Color clrContent = CColor::Mix(CMenuStyle::ItemText(), CTheme::clrWhite, fHighlight);

        if (bMulti && fCheckProgress > .01f)
        {
            const CScopedValue oFlags(oHost.pDraw->Flags, oHost.pDraw->Flags | (bFractional ? ImDrawListFlags_TextNoPixelSnap : 0));
            const float fCenterX = oPopup.rcBounds.fX + (bPurchase ? 81.f : bWatermark ? 29.f : bBinding ? 28.f : 28.5f);
            const float fCenterY = rcArea.Cy() - (bWatermark ? 1.f : bFractional ? 2.25f : 0.f);

            Icon(fCenterX, fCenterY, 0xf00c, CColor::Alpha(CTheme::clrInk, fCheckProgress), bWatermark ? 13.75f : 14.f);
        }

        const bool bFixedCheck = oSetting.sKey == "3//HUD/Scope Overlay/Selection" || oSetting.sKey == "5//FEATURES/Log Events";
        const float fIndent = bBinding ? 27.f : 27.5f;
        float fLeft =
            oPopup.rcBounds.fX + (bBinding ? 22.f : 22.32f) + (bMulti ? fIndent * (bFixedCheck ? 1.f : fCheckProgress) : 0);

        if (bPurchase)
        {
            fLeft = oPopup.rcBounds.fX + (bMulti ? 102 : 85);

            static constexpr string_view arrPrimary[] = {"", "ak47", "p90", "m249"};
            static constexpr string_view arrSecondary[] = {"", "glock", "deagle", "elite", "p250", "usp_silencer", "fiveseven"};
            static constexpr string_view arrExtras[] =
                {"armor", "helmet", "flashbang", "smokegrenade", "hegrenade", "molotov", "defuser"};
            std::span<const string_view> vImages = arrPrimary;

            if (bMulti)
                vImages = arrExtras;
            else if (oSetting.sLabel == "Secondary")
                vImages = arrSecondary;

            if (size_t(iIndex) < vImages.size() && !vImages[iIndex].empty())
            {
                auto sArt = "esp/" + string(vImages[iIndex]) + "@" + to_string(clamp(int(roundf(56 * oHost.fScale)), 24, 128));
                float fWidth = bMulti ? 25.f : 52.f, fHeight = bMulti ? 19.f : 21.f;

                oHost.Artwork(
                    sArt,
                    {oPopup.rcBounds.fX + (bMulti ? 33 : 43) - fWidth * .5f, rcArea.Cy() - fHeight * .5f, fWidth, fHeight});
            }
        }

        if (bWatermark)
        {
            const float fIconX = oPopup.rcBounds.fX + 34 + 28 * fCheckProgress;

            CWatermarkIcons::Draw(
                oHost.pDraw,
                Pos(fIconX, rcArea.Cy()),
                oHost.fScale,
                CColor::Alpha(clrContent, oHost.fAlpha),
                iIndex,
                oHost.pIcons);
            fLeft = fIconX + 29.f - fCheckProgress;
        }

        const float fAvailable = rcArea.Right() - fLeft - 5.f;
        const float fNominalSize = SControlText::ChoiceSize(oSetting);
        const float fSize =
            fNominalSize * clamp((fAvailable - 1) / std::max(1.f, Width(oSetting.vChoices[iIndex], fNominalSize)), .8f, 1.f);
        const float fTextY = rcArea.Cy() + (bWatermark ? .125f : bBinding ? 0.f : -1.f);
        {
            const CScopedValue oFlags(oHost.pDraw->Flags, oHost.pDraw->Flags | (bFractional ? ImDrawListFlags_TextNoPixelSnap : 0));

            Text(fLeft, fTextY, oSetting.vChoices[iIndex], clrContent, fSize, 0, nullptr, fAvailable);
        }

        // Right-clicking an item leaves the parent dropdown open. Lists inside
        // a hotkey editor edit its value and must not create recursive bindings.
        if (bMulti && !bBinding && ImGui::IsMouseClicked(1) && Hover(rcHit))
        {
            // Reset needs the parent's full default mask even when this preset
            // has never written the multi-select. Only the editor needs a switch.
            auto oField = oSetting;

            oField.sLabel = oSetting.vChoices[iIndex];
            oField.iItemMask = 1 << iIndex;
            oHost.RightClick(rcHit, oField);

            return;
        }

        if (!Click(rcHit))
            continue;

        if (bMulti)
            Base(oSetting) = iValue = (iValue & oSetting.iMax) ^ (1 << iIndex);
        else
        {
            if (bFormatPicker)
                oHost.vPopups[oHost.iDepth - 1].sFilter = iIndex == 2 ? "hsv:" : iIndex ? "rgb:" : "";
            else
                Base(oSetting) = iIndex;

            oHost.Close();
        }
    }

    if (bWatermark && iValue != iInitialMask)
    {
        // RenderPane has already drawn this frame's outer panel. Resize for the next frame.
        const float fWidth = CWatermarkIcons::ItemsWidth(*this, oSetting, iValue);

        if (oHost.iDepth > 0)
        {
            const SBox rcParent = oHost.vPopups[oHost.iDepth - 1].rcBounds;

            oPopup.rcBounds.fX = oPopup.rcBounds.Mid() < rcParent.Mid() ? rcParent.fX + 8 - fWidth : rcParent.Right() - 8;
        }

        oPopup.rcBounds.fWidth = fWidth;
        oHost.FitPopup(oPopup);
    }
}
