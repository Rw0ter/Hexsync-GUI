#include "UI/Menu/Menu.h"
#include "UI/Hud/HudAppearance.h"
#include "UI/Motion/HudTransitions.h"

SBox CMenu::HudPosition(const string &sId, SBox rcBounds)
{
    // Save a fraction of the available travel so both edges survive a resize or a scale change.
    const string sKey = "hud/" + sId;
    auto &oUi = pConfig->oUi;
    const float fRight = std::max(0.f, vPopupLimit.x - rcBounds.fWidth);
    const float fBottom = std::max(0.f, vPopupLimit.y - rcBounds.fHeight);

    auto fnPlace = [&](float fFallback, float fLimit, const char *pszAxis)
    {
        auto itSaved = oUi.mNumbers.find(sKey + pszAxis);
        float fValue = itSaved == oUi.mNumbers.end() ? fFallback : itSaved->second * .00001f * fLimit;

        return clamp(roundf(fValue * fScale) / fScale, 0.f, fLimit);
    };

    rcBounds.fX = fnPlace(rcBounds.fX, fRight, "/x");
    rcBounds.fY = fnPlace(rcBounds.fY, fBottom, "/y");

    // On the press frame the last drawn HUD under the pointer wins an overlap.
    bool bOverlap = bInput && sDrag.starts_with("hud/") && ImGui::IsMouseClicked(0) && rcBounds.Has(fX, fY);

    if (bOverlap || oItems.Click(rcBounds))
    {
        sDrag = sKey;
        mMotion["hud/grabX"] = fX - rcBounds.fX;
        mMotion["hud/grabY"] = fY - rcBounds.fY;
    }

    if (bInput && sDrag == sKey && ImGui::IsMouseDown(0))
    {
        bUsed = true;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);

        if (ImGui::IsMousePosValid() && ImGui::IsMouseDragging(0, 1.f))
        {
            auto fnMove = [&](float fPos, float fLimit, const char *pszAxis)
            {
                float fValue = clamp(roundf(fPos * fScale) / fScale, 0.f, fLimit);

                if (fLimit > 0)
                    oUi.EditNumber(sKey + pszAxis) = int(roundf(fValue / fLimit * 100000));

                return fValue;
            };

            rcBounds.fX = fnMove(fX - mMotion["hud/grabX"], fRight, "/x");
            rcBounds.fY = fnMove(fY - mMotion["hud/grabY"], fBottom, "/y");
        }
    }

    return rcBounds;
}

void CMenu::HudPanel(SBox rcBounds, float fRadius, Color clrBackground, float fOpacity)
{
    fOpacity = clamp(fOpacity, 0.f, 1.f);

    const float fCoverage = fOpacity * (clrBackground >> 24) / 255.f;

    CHudPainter{oItems, *pDraw, *pGraphics, fScale, fAlpha}.Panel(
        rcBounds,
        fRadius,
        CColor::Alpha(clrBackground, .78f * fOpacity),
        CColor::Alpha(CColor::Rgb(0, 178), fCoverage),
        fCoverage);
}

void CMenu::HudTitle(SBox rcBox, EHudHeading eHeading, float fUnit, Color clrMarker, float fRadius, Color clrTint, float fOpacity)
{
    if (fOpacity <= 0 || fAlpha <= 0)
        return;

    const CScopedValue oFade(fAlpha, fAlpha * fOpacity);
    const bool bEye = eHeading == EHudHeading::Spectators, bMirror = eHeading == EHudHeading::RightHotkeys;
    const auto oTitle = CHudTitle::Measure(fUnit, fRadius);

    CHudPainter{oItems, *pDraw, *pGraphics, fScale, fAlpha}.Glass(rcBox, oTitle.fRadius, clrTint, fUnit);

    const float fCenterY = rcBox.fY + 16 * fUnit;

    if (bEye)
    {
        // The light HUD retains the accent on both symbols. Do not apply
        // the additional text contrast correction used by light menu rows.
        const CScopedValue oRawAccent(CTheme::fThemeLevel, 0.f);

        oItems.Icon(rcBox.fX + 20 * fUnit, fCenterY - fUnit, 0xf06e, clrMarker, 17 * fUnit);
    }
    else
        oItems.HotkeysGlyph(bMirror ? rcBox.Right() - 27 * fUnit : rcBox.fX + 11 * fUnit, fCenterY + fUnit, fUnit, clrMarker);

    const float fDivider = bMirror ? rcBox.Right() - 35 * fUnit : rcBox.fX + (bEye ? 35 : 34) * fUnit;

    oItems.Fill({fDivider, fCenterY - 11 * fUnit, (bEye ? 2 : 1) * fUnit, 22 * fUnit}, CHudTitle::Edge(clrTint));

    const float fStart = bMirror ? rcBox.Right() - 41 * fUnit : rcBox.fX + (bEye ? 42 : 41) * fUnit;

    oItems.Text(fStart, fCenterY, bEye ? "Spectators" : "Hotkeys", CHudTitle::Text(), oTitle.fSize, bMirror ? 1.f : 0.f, pBold);
}

void CMenu::DrawHud()
{
    const string sWin = "3//MISCELLANEOUS/Windows/";

    // Explicit Windows Scale values are independent of the menu's scale.
    int iSize = clamp(Effective("$Windows Scale", 2), 0, 5);
    float fHudScale = (iSize + 3) * .2f / fScale;

    // Keep the default windows in the space around a centered menu on smaller clients.
    if (iSize == 2)
    {
        float fFit = std::min((vPopupLimit.x - 1000) / 308, (vPopupLimit.y - 766) / 92);

        fHudScale = std::min(fHudScale, std::max(.75f, fFit));
    }

    if (!bHidden && Effective(sWin + "Spectators", 1))
    {
        auto rcBox = HudPosition(
            "spectators",
            {vPopupLimit.x - 152 * fHudScale,
                vPopupLimit.y * (700.f / 1440),
                139 * fHudScale,
                CHudTitle::Measure(fHudScale).fHeight});

        HudTitle(rcBox, EHudHeading::Spectators, fHudScale, CTheme::clrAccent, 16, CHudTitle::Background());
    }

    const SBox rcWatermark = DrawWatermark(fHudScale);

    DrawIndicators(fHudScale);

    DrawEventLogs(fHudScale, rcWatermark);
    DrawHotkeys(fHudScale);
}
