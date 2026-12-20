#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"

void CItems::Row(SBox rcArea, SSetting oSetting, bool bCompact)
{
    if (!bCompact && (rcArea.Bottom() < 0 || rcArea.fY > oHost.fCanvasHeight))
        return;

    if (oSetting.sKey.empty())
        oSetting.sKey = oHost.Prefix() + "/" + oSetting.sLabel;

    if (!oSetting.sKey.starts_with("@"))
        oHost.mFields[oSetting.sKey] = oSetting;

    if (oSetting.sKey == "3//HUD/Scope Overlay" && Value(oSetting) != 1)
        oSetting.iColor = 0;

    bool bLoadout = bCompact && oSetting.sKey.starts_with("loadout/");
    bool bWorldEsp = bCompact && oSetting.sKey.starts_with("3//WORLD ESP/");
    bool bAntiAim = bCompact && oSetting.sKey.contains("/ANTI AIM/");
    bool bIconRow = bCompact && oSetting.iIcon > 0 &&
                    (oSetting.sKey.starts_with("3//") || oSetting.sKey.contains("/ANTI AIM/Mouse Override/") ||
                        oSetting.sKey.contains("/EFFECTS/"));
    bool bFilter = oSetting.sKey == "5//FEATURES/Filter Chat Messages";
    bool bPurchase = oSetting.sKey.starts_with("5//FEATURES/Automatic Purchase/");
    bool bHovered = Hover(rcArea);
    const bool bBinding =
        bCompact && oSetting.sKey.starts_with("@") && (oSetting.sKey.ends_with("/value") || oSetting.sKey.ends_with("/visible"));
    float fBindingHover = 0;
    const auto clrBindingInk = CMenuStyle::ItemText();
    const auto clrBindingOn = CTheme::clrWhite;
    const auto clrBindingBright = CColor::Themed(CColor::Rgb(0xd6d6db), CColor::Rgb(0x262938));

    // Log appearance rows use inline feedback, including the small value bubble on the slider.
    bool bInlineLog = bCompact && oSetting.sKey.starts_with("3//MISCELLANEOUS/Windows/Event Logs/");
    bool bLimiters = oSetting.sKey.starts_with("0/") && oSetting.sKey.ends_with("/MAIN/Limiters");

    if (bHovered && oSetting.eType != Arrow && !bInlineLog && !bLimiters)
        Describe(rcArea, oSetting, bCompact);

    if (bFilter)
    {
        auto &fTimer = oHost.mMotion["marquee/" + oSetting.sKey];

        fTimer = bHovered ? fTimer + oHost.fDelta : 0;
    }

    const bool bCard = !bCompact && rcArea.fHeight == SCardRows::fHeight;
    const bool bWorldPane =
        bCompact && rcArea.fWidth <= 339 && (oSetting.sKey.starts_with("3//") || oSetting.sKey.contains("/EFFECTS/"));
    float fCursorX = rcArea.Right() - (bLoadout || bIconRow || bWorldEsp || bAntiAim || bWorldPane ? 23 : bCompact ? 21 : 17);
    const float fCenterY = bCard ? SCardRows::Center(rcArea.fY) : rcArea.Cy();
    float fLeft = rcArea.fX + (bIconRow ? 25.f : bLoadout || bWorldEsp || bAntiAim || bWorldPane ? 23.f : bCompact ? 22.f : 16.94f);
    const bool bDetail = bCompact && (oSetting.sKey.starts_with("0/") || oSetting.sKey.starts_with("1/")) && !bAntiAim &&
                         (rcArea.fWidth == 339 || rcArea.fWidth == 337);
    const bool bAligned = bDetail || bIconRow || bWorldPane;

    if (bDetail)
    {
        fCursorX = rcArea.Mid() + 145.5f;
        fLeft = rcArea.Mid() - 146.5f;
    }

    if (bBinding)
    {
        fCursorX = rcArea.Right() - 23;
        fLeft = rcArea.fX + 25;
    }

    const bool bWide = rcArea.fWidth > 600;

    if (bWide)
    {
        fLeft = rcArea.fX + 17;
        fCursorX = rcArea.Right() - 17;
    }

    float fRowHover = 0, fRowLit = 0, fPreviewHover = 0;
    const bool bTick = oSetting.eType == Switch && oSetting.iIcon == -1;

    // In a popover both check-list options and conventional rows use the
    // same inset surface. The hit test must stop at the adjacent row.
    const float fInset = bDetail ? (rcArea.fWidth - 321.f) * .5f : 8.f;

    const SBox rcStrip = bWide ? rcArea
                               : SBox{
                                     rcArea.fX + fInset,
                                     rcArea.fY,
                                     rcArea.fWidth - 2 * fInset,
                                     bBinding ? rcArea.fHeight : std::min(rcArea.fHeight, 39.5f)
                                 };

    if (bCompact || oSetting.eType == Arrow)
    {
        bool bExpanded = std::ranges::any_of(
            oHost.vPopups,
            [&](const SPopup &oPopup)
            {
                return oPopup.sKey == oSetting.sKey &&
                       (oPopup.eType == List || (oSetting.eType == Arrow && oPopup.eType == Options));
            });

        const bool bStripHovered = bCompact ? Hover(rcStrip) : bHovered;

        fRowHover = Ease("row-hover/" + oSetting.sKey, float(bStripHovered || bExpanded));

        if (bCompact)
        {
            const bool bOn = oSetting.eType == Switch && Value(oSetting);
            const bool bActive = bOn || (bStripHovered && ImGui::IsMouseDown(0));

            fRowLit = Ease("row-lit/" + oSetting.sKey, bActive ? 1.f : (bStripHovered || bExpanded) ? .5f : 0.f, float(bOn));

            if (bBinding)
                fBindingHover = fRowHover;

            SBox rcPaint = rcStrip;

            if (bDetail)
            {
                // Keep the leading edge on a physical pixel, even when a
                // popup is anchored to a half-pixel row center.
                const auto vPos = Pos(rcStrip.fX, rcStrip.fY + .25f);

                rcPaint.fX = roundf(vPos.x) / oHost.fScale - oHost.vOrigin.x;
                rcPaint.fY = roundf(vPos.y) / oHost.fScale - oHost.vOrigin.y;
                rcPaint.fHeight = rcArea.fHeight;
            }

            Color clrTint = CMenuStyle::Hover();

            if (oSetting.eType == Switch && !bTick && !bBinding)
            {
                const SBox rcToggle{fCursorX - 40, fCenterY - 12.5f, 40, 25};
                const float fToggleHover = Ease("toggle-surface/" + oSetting.sKey, float(Hover(rcToggle)));

                clrTint = CColor::Mix(clrTint, (clrTint & 0xffffff) | (92u << 24), fToggleHover);
            }

            Fill(rcPaint, CColor::Alpha(clrTint, fRowHover), 11.72f);
        }
    }

    if (oSetting.iIcon == -2)
    {
        const auto sBindingKey = oSetting.sKey.substr(0, oSetting.sKey.size() - 3);
        bool bCapturing = sBindingKey == oHost.sCapture;
        auto sKeyName = bCapturing ? "..." : Display(oSetting, Value(oSetting));
        float fKeycapWidth = std::max(27.f, Width(sKeyName, 20) + 20);
        SBox rcKeycap{fCursorX - fKeycapWidth, fCenterY - 15, fKeycapWidth, 30};

        Text(fLeft, fCenterY, oSetting.sLabel, CTheme::clrInk, 21.5f);
        FieldBox(rcKeycap);
        Text(rcKeycap.Mid(), fCenterY, sKeyName, bCapturing ? CTheme::clrAccent : CTheme::clrInk, 20, .5f);
        oHost.RightClick(rcArea, oSetting);

        if (Click(rcArea))
            oHost.sCapture = bCapturing ? "" : sBindingKey;

        return;
    }

    auto fnCompactBaseline = [&]
    {
        return SCardRows::Snap(fCenterY - 1.05f) + .62f;
    };

    auto fnCompactStart = [](float fStartX)
    {
        return SCardRows::Snap(fStartX) + .19f;
    };

    auto fnDetailLabel = [&](float fStartX, Color clrTint, float fSize, float fRoom = 0.f)
    {
        const CScopedValue oTextFlags(oHost.pDraw->Flags, oHost.pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);

        Text(fnCompactStart(fStartX), fnCompactBaseline(), oSetting.sLabel, clrTint, fSize, 0, nullptr, fRoom);
    };

    if (bTick)
    {
        bool bChecked = Value(oSetting) != 0;
        const float fCheckProgress = Ease("tick/" + oSetting.sKey, float(bChecked), float(bChecked));
        const bool bFixedIndent =
            oSetting.sKey.starts_with("3//HUD/Scoreboard/") || oSetting.sKey.starts_with("3//MISCELLANEOUS/Removals/");
        {
            const CScopedValue oFlags(oHost.pDraw->Flags, oHost.pDraw->Flags | (bDetail ? ImDrawListFlags_TextNoPixelSnap : 0));

            Icon(
                rcArea.fX + (bFixedIndent ? 30.f
                                : bDetail ? 29.5f
                                          : 29.f),
                bDetail ? fnCompactBaseline() - .75f : fCenterY,
                0xf00c,
                CColor::Alpha(CTheme::clrInk, fCheckProgress),
                14);
        }
        fnDetailLabel(
            rcArea.fX + 23 + 28 * (bFixedIndent ? 1.f : fCheckProgress),
            CColor::Mix(CMenuStyle::ItemText(), CTheme::clrWhite, fRowLit),
            SControlText::fLabel);
        oHost.RightClick(rcStrip, oSetting);

        if (Click(rcStrip))
            Base(oSetting) = !bChecked;

        return;
    }

    const Color clrInactive = CMenuStyle::ItemText();
    const Color clrWindowText = CColor::Mix(clrInactive, CTheme::clrWhite, fRowLit);

    if (oSetting.iIcon)
    {
        if (bBinding)
            Icon(
                fLeft + (oSetting.iIcon == 0xf0c1 ? 10.5f : 10.f),
                fCenterY + (oSetting.iIcon == 0xf0c1 ? .5f : -.5f),
                oSetting.iIcon,
                oSetting.eType == Switch && Value(oSetting) ? clrBindingOn
                                                            : CColor::Mix(clrBindingInk, clrBindingBright, fBindingHover),
                oSetting.iIcon == 0xf0c1 ? 17.f : 16.5f);
        else
            DrawSettingIcon(
                oHost.pDraw,
                oSetting,
                fLeft,
                fCenterY,
                oHost.fScale,
                oHost.fAlpha,
                bIconRow ? clrWindowText : CTheme::clrInk);

        constexpr string_view sWindows = "3//MISCELLANEOUS/Windows/";
        const bool bRootWindow = oSetting.sKey.starts_with(sWindows) && oSetting.sKey.find('/', sWindows.size()) == string::npos;

        fLeft += bIconRow && !bRootWindow ? 38 : 39;
    }

    bool bShortBar = bCompact && oSetting.eType == Slider;

    if (oSetting.eType == Switch)
    {
        fCursorX -= 40;

        SBox rcToggle{fCursorX + (bCompact ? 0.f : .75f), fCenterY - 12.5f, 40, 25};

        SwitchAt(rcToggle, oSetting.sKey, Value(oSetting) != 0);
    }
    else if (oSetting.eType == Arrow)
    {
        fCursorX -= 20;
        Icon(
            fCursorX + (bCompact ? 14.f : 14.33f),
            fCenterY + (bCompact ? 0.f : .245f),
            0xf054,
            CColor::Mix(
                bCompact ? CTheme::clrInk : CColor::Mix(CTheme::clrInk, CTheme::clrWhite, .68f),
                CTheme::clrWhite,
                fRowHover),
            bCompact ? 14.f : 14.65f);
    }
    else if (oSetting.eType == Swatch)
    {
        fCursorX -= bIconRow ? 24.5f : 22.f;
        SwatchAt({fCursorX, fCenterY - 10, 20, 20}, oSetting);
    }
    else if (bCompact && !oSetting.sKey.starts_with("$") && (oSetting.eType == Single || oSetting.eType == Multi))
    {
        const bool bWatermarkItems = oSetting.sKey.ends_with("/Watermark/Items");
        auto sSelection = Display(oSetting, Value(oSetting));

        if (!bWatermarkItems && Value(oSetting) && oSetting.eType == Multi && !oHost.Effective("$Language") &&
            ((bBinding && sSelection.contains(", ")) || oSetting.sLabel == "Retreat Mode" || oSetting.sLabel == "Expected Damage" ||
                (oSetting.sKey == "3//HUD/Scope Overlay/Selection" && sSelection.contains(", ")) ||
                ((oSetting.sLabel == "Disable Overhead" || oSetting.sLabel == "Shimmer") && sSelection.contains(", "))))
        {
            sSelection.clear();

            for (int iIndex = 0; iIndex < (int)oSetting.vChoices.size(); ++iIndex)
                if ((Value(oSetting) & (1 << iIndex)) && !oSetting.vChoices[iIndex].empty())
                {
                    if (!sSelection.empty())
                        sSelection += ", ";

                    sSelection += oSetting.vChoices[iIndex].front();
                }
        }

        // Allow a long selection to take space from the label. The two text
        // regions scroll separately and never draw over the chevron.
        const bool bRetreat = oSetting.sKey.ends_with("/Quick Peek Assist/Jump on Retreat");
        constexpr float fTextSize = SControlText::fPreview;
        const float fPadding = bAligned ? (oSetting.bMore ? 14.f : 15.25f) : bBinding ? 16.f : 20.f;
        const float fReservedWidth =
            Width(oSetting.sLabel, bAligned ? SControlText::fLabel : 21.6f) + (oSetting.iColor ? 32.f : 0.f);
        const float fAvailable =
            bRetreat ? fCursorX - fLeft - 118.f
                     : std::min(164.f, fCursorX - fLeft - fReservedWidth - (bAligned ? 0.f : 12.f) - (oSetting.bMore ? 40.f : 0.f));

        // Keep the ellipsis adjacent to short previews, so the previous
        // minimum dropdown width cannot steal the submenu's mouse target.
        const float fMinWidth = bAligned && oSetting.bMore ? 39.f : 65.f;
        const float fSelectionWidth = Width(sSelection, fTextSize);
        const float fPreviewWidth =
            clamp(fSelectionWidth + fPadding + (bRetreat || bAligned ? 0.f : 4.f), fMinWidth, std::max(fMinWidth, fAvailable));
        SBox rcPreview{fCursorX - fPreviewWidth + (bLoadout ? 4.f : 0.f), fCenterY - 18, fPreviewWidth - fPadding, 36};

        if (bAligned)
        {
            rcPreview.fWidth = std::min(rcPreview.fWidth, fSelectionWidth);

            const bool bStandardInset = bWorldPane && !oSetting.bMore;

            rcPreview.fX =
                SCardRows::Snap(fCursorX - (bStandardInset ? 16.25f : 15.f) - rcPreview.fWidth) + (bStandardInset ? .18f : .16f);
            rcPreview.fY = fnCompactBaseline() - 18.f;
        }

        {
            const CScopedValue oFlags(oHost.pDraw->Flags, oHost.pDraw->Flags | (bAligned ? ImDrawListFlags_TextNoPixelSnap : 0));

            ChoicePreview(
                rcPreview,
                oSetting.sKey,
                sSelection,
                bBinding    ? clrBindingInk
                : bPurchase ? CTheme::clrMuted
                            : clrInactive,
                fTextSize,
                Hover({fCursorX - fPreviewWidth, fCenterY - 18, fPreviewWidth, 36}),
                bAligned ? 0.f : 1.f);
        }
        Icon(fCursorX - 6, fCenterY, 0xf054, bBinding ? CTheme::clrInk : clrInactive, 13);
        fCursorX -= fPreviewWidth;

        const SBox rcTarget = oSetting.iColor || oSetting.bMore ? SBox{fCursorX - 3, fCenterY - 18, fPreviewWidth + 7, 36} : rcArea;

        if (Click(rcTarget))
            OpenChoices(rcArea, oSetting, true);
    }
    else
    {
        float fControlWidth =
            bCompact ? (rcArea.fWidth >= 339 ? 128.f : 118.f) : (oSetting.iColor ? 134.f : std::min(169.f, rcArea.fWidth * .454f));

        if (oSetting.sKey == "5//FEATURES/Log Events")
            fControlWidth = 129;

        if (oSetting.sKey == "3//HUD/Scope Overlay")
            fControlWidth = 169;

        if (bShortBar && rcArea.fWidth == 337)
        {
            if (oSetting.sLabel == "Future Ticks")
                fLeft = rcArea.fX + 23;

            fCursorX = rcArea.Right() - 23;
            fControlWidth = oSetting.sLabel == "Future Ticks" ? 127.f : 128.f;
        }

        if (bShortBar && (bAntiAim || oSetting.sKey.starts_with("3//VIEW/")))
            fControlWidth = 117;

        if (bShortBar && bWorldEsp)
            fControlWidth = 127;

        if (bShortBar && (bIconRow || bWorldPane) && !bWide)
            fControlWidth = rcArea.fWidth == 321 ? 122.f : rcArea.fWidth >= 335 ? 127.f : 117.f;

        if (bShortBar && oSetting.sKey.contains("/EFFECTS/") && rcArea.fWidth < 335)
            fControlWidth = 122;

        if (bBinding && bShortBar)
            fControlWidth = 110;

        if (oSetting.sLabel == "Filter Chat Messages")
            fControlWidth = 162;

        if (bWide)
            fControlWidth = bCompact ? 286.f : (oSetting.iColor ? 292.f : 324.f);

        fCursorX -= fControlWidth;

        if (oSetting.eType == Slider)
        {
            const float fTrackY = bCard ? rcArea.Cy() + .25f : fCenterY;
            const float fNumberY = bCard ? fCenterY - .2f : fCenterY;

            Bar({fCursorX + (bCompact ? 0.f : .75f), fTrackY - 15, fControlWidth, 30}, oSetting, bCompact, fNumberY - fTrackY);
        }
        else
            fPreviewHover = Drop({fCursorX, fCenterY - 15, fControlWidth, 30}, oSetting, !bCompact);
    }

    if (oSetting.iColor && oSetting.eType != Swatch)
    {
        fCursorX -= 32;
        SwatchAt(
            {fCursorX, fCenterY - 10, 20, 20},
            {oSetting.sKey + ".rgb", oSetting.sLabel, Swatch, (int)CColor::Rgb(oSetting.iColor)},
            oSetting.sLabel == "Log Events");
    }

    if (oSetting.bMore)
    {
        fCursorX -= bWorldEsp && oSetting.iColor ? 44 : bIconRow ? 40 : 39;

        SBox rcMore{fCursorX + (!bCompact && oSetting.eType == Switch ? 3.f : 1.f), fCenterY - 15, 30, 30};

        bool bOpen = std::ranges::any_of(
            oHost.vPopups,
            [&](auto &oPopup)
            {
                return oPopup.eType == Options && oPopup.sKey == oSetting.sKey;
            });

        float fHover = Animate("more/" + oSetting.sKey, bOpen || Hover(rcMore) ? 1.f : 0.f, 24);

        Fill(rcMore, CColor::Alpha(CMenuStyle::Hover(), fHover), 7);

        const bool bCombo = oSetting.eType == Single || oSetting.eType == Multi;
        const float fIconOffsetX = !bCard ? 0.f : bCombo ? .95f : oSetting.eType == Slider ? -1.65f : -1.25f;

        Icon(rcMore.Mid() + fIconOffsetX, fCenterY, 0xf141, CTheme::clrInk, bCompact ? 16.f : 17.f);

        if (!oHost.FollowResult(oSetting, rcMore) && Click(rcMore))
            oHost.Submenu(oSetting, rcMore);
    }

    const float fLabelGap = bShortBar && bIconRow && rcArea.fWidth >= 321 && rcArea.fWidth < 322        ? 10.f
                            : bAligned && (oSetting.eType == Multi || oSetting.eType == Single)         ? 0.f
                            : bCompact && oSetting.sKey.ends_with("/Quick Peek Assist/Jump on Retreat") ? 6.f
                                                                                                        : 4.f;

    float fLabelRoom = std::max(1.f, fCursorX - fLeft - fLabelGap);
    const float fBaseSize = bCompact && !bAligned ? 21.6f : SControlText::fLabel;
    float fFontSize = fBaseSize * clamp((fLabelRoom - 1) / std::max(1.f, Width(oSetting.sLabel, fBaseSize)), .82f, 1.f);
    auto clrForeground = oSetting.eType == Arrow ? CColor::Mix(CTheme::clrInk, CTheme::clrWhite, fRowHover)
                         : Value(oSetting)       ? CTheme::clrInk
                                                 : CColor::Mix(clrInactive, CTheme::clrInk, fRowHover);

    if (bAligned)
        clrForeground = clrWindowText;

    if (!bCompact && oSetting.eType == Switch)
        clrForeground = Value(oSetting) ? CTheme::clrWhite : CTheme::clrInk;

    if (oSetting.eType == Multi || oSetting.eType == Single)
        clrForeground = CColor::Mix(clrInactive, CTheme::clrWhite, bCompact ? fRowLit : fPreviewHover);

    if (bBinding)
    {
        // Hovering the label, icon or value moves only the clipped label.
        const Color clrText = oSetting.eType == Switch && Value(oSetting)
                                  ? clrBindingOn
                                  : CColor::Mix(clrBindingInk, clrBindingBright, fBindingHover);

        ChoicePreview(
            {fLeft, rcArea.fY + .25f, std::max(1.f, fCursorX - fLeft - 12.5f), rcArea.fHeight},
            "bind-label/" + oSetting.sKey,
            oSetting.sLabel,
            clrText,
            22.1325f,
            bHovered);
    }
    else if (bFilter)
        Marquee(
            {fLeft, rcArea.fY, std::min(fLabelRoom, 145.f), rcArea.fHeight},
            oSetting.sLabel,
            clrForeground,
            21.6f,
            oHost.mMotion["marquee/" + oSetting.sKey]);
    else if (oSetting.sKey == "5//FEATURES/Automatic Grenade Release/Molotov Distance Threshold" ||
             ((oSetting.sKey.starts_with("map") || oSetting.sKey.starts_with("3//")) &&
                 Width(oSetting.sLabel, fBaseSize) > fLabelRoom))
    {
        auto &fTimer = oHost.mMotion["marquee/" + oSetting.sKey];

        if (Hover(oSetting.sLabel == "Overlay Transparency" ? SBox{fLeft, rcArea.fY, fLabelRoom, rcArea.fHeight} : rcArea))
        {
            fTimer += oHost.fDelta;

            float fPeriod = (Width(oSetting.sLabel, fBaseSize) + 25) / 46;

            if (fTimer > .35f + fPeriod)
                fTimer -= fPeriod;
        }
        else
        {
            fTimer = std::max(0.f, fTimer - .35f) * expf(-20 * oHost.fDelta);
            fTimer = fTimer > .002f ? fTimer + .35f : 0;
        }

        if (bAligned)
        {
            const CScopedValue oTextFlags(oHost.pDraw->Flags, oHost.pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);

            Marquee(
                {fnCompactStart(fLeft), fnCompactBaseline() - rcArea.fHeight * .5f, fLabelRoom, rcArea.fHeight},
                oSetting.sLabel,
                clrForeground,
                fBaseSize,
                fTimer);
        }
        else
            Marquee({fLeft, rcArea.fY, fLabelRoom, rcArea.fHeight}, oSetting.sLabel, clrForeground, fBaseSize, fTimer);
    }
    else if (Width(oSetting.sLabel, fBaseSize) > fLabelRoom)
        ChoicePreview(
            {fLeft, rcArea.fY, fLabelRoom, rcArea.fHeight},
            "row-label/" + oSetting.sKey,
            oSetting.sLabel,
            clrForeground,
            fBaseSize,
            bHovered);
    else if (bAligned)
        fnDetailLabel(fLeft, clrForeground, fFontSize, fLabelRoom);
    else
        Text(fLeft, fCenterY + (bCompact ? 0.f : .34f), oSetting.sLabel, clrForeground, fFontSize, 0, nullptr, fLabelRoom);

    if (oSetting.eType == Slider && !bCompact)
        oHost.RightClick(
            {rcArea.Right() - 17 - std::min(169.f, rcArea.fWidth * .454f),
                fCenterY - 15,
                std::min(169.f, rcArea.fWidth * .454f),
                30},
            oSetting);
    else if (oSetting.eType != Arrow)
        oHost.RightClick(rcArea, oSetting);

    if (oSetting.eType == Arrow && !oHost.FollowResult(oSetting, rcArea) && Click(rcArea))
        oHost.Submenu(oSetting, rcArea);

    if (oSetting.eType == Switch && Click(rcArea))
        Base(oSetting) = !Value(oSetting);
}

float CItems::DrawColumn(SBox rcFrame, std::span<const SGroup> vGroups, const string &sPrefix)
{
    const float fTop = rcFrame.fY;
    const auto &sRoot = sPrefix.empty() ? oHost.Prefix() : sPrefix;

    for (const auto &oGroup : vGroups)
        rcFrame.fY += GroupBox(rcFrame, oGroup, sRoot);

    return rcFrame.fY - fTop;
}

float CItems::GroupBox(SBox rcFrame, const SGroup &oGroup, const string &sPrefix)
{
    if (oGroup.vRows.empty())
        return 0.f;

    // Align text and control centers to the same logical grid. Keep card
    // dimensions and layout advance independent from the painted border.
    constexpr float fPitch = SCardRows::fPitch;
    const float fCaptionY = floorf(rcFrame.fY * 2) * .5f;
    const float fColumnX = SCardRows::Snap(rcFrame.fX - .75f) + .75f;

    Text(fColumnX + 16.96f, SCardRows::Snap(fCaptionY - 16.5f) + .75f, oGroup.sName, CMenuStyle::Caption(), 17);
    rcFrame.fHeight = fPitch * oGroup.vRows.size() - 2.4f;

    const SBox rcSurface{rcFrame.fX, rcFrame.fY, rcFrame.fWidth + 1, rcFrame.fHeight + 1};

    Fill(rcSurface, CTheme::clrCard, 18);
    Border(rcSurface, 18, CMenuStyle::CardBorder());

    int iRow = 0;

    CControls::Mark()->VisitGroup(
        oGroup,
        sPrefix.empty() ? oHost.Prefix() : sPrefix,
        [&](SSetting oField)
        {
            const float fTop = rcFrame.fY + iRow * fPitch;
            SBox rcRow{fColumnX, fTop, rcFrame.fWidth, SCardRows::fHeight};

            if (iRow)
                Fill({rcFrame.fX + 8, fCaptionY + iRow * fPitch - .95f, rcFrame.fWidth - 16, 1.25f}, CMenuStyle::CardLine());

            Row(rcRow, std::move(oField));
            ++iRow;
        });

    return rcFrame.fHeight + 45.6f;
}
