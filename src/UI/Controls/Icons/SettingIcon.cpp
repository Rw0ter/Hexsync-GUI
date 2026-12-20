#include "UI/Menu/Menu.h"
#include "UI/Hud/Hotkeys/HotkeyIcons.h"
#include "UI/Controls/Icons/SettingGlyph.h"

// Faces are centered on a 20-unit column. Custom symbols
// use the same origin, scale and opacity as their adjacent text and switches.
void CItems::DrawSettingIcon(
    ImDrawList *pDraw, const SSetting &oField, float fLeft, float fCenterY, float fScale, float fAlpha, Color clrInk)
{
    // Palette rows use a slightly narrower gutter than the full option rows.
    if (oField.eType == Slider && oField.sKey.starts_with("3//MISCELLANEOUS/Bullet Impacts/"))
    {
        fLeft -= 1;
        fCenterY += oField.sKey.contains("/Impact Sparks/") ? .2f : -.5f;
    }

    if (oField.sKey.starts_with("3//HUD/Scope Overlay/"))
        fLeft -= .5f;

    if (oField.sKey.ends_with("/EFFECTS/Nightmode/Overlay Transparency"))
        fLeft -= 1.f;

    if (oField.sKey.starts_with("3//MISCELLANEOUS/Windows/Watermark/"))
        fLeft += .75f;
    else if (oField.sKey.starts_with("3//MISCELLANEOUS/Windows/"))
        fCenterY -= .25f;

    if (oField.sKey == "3//MISCELLANEOUS/Bullet Impacts/Impact Sparks")
        fCenterY -= .75f;

    const float fCenterX = fLeft + 10;
    const auto clrTint = CColor::Alpha(clrInk, fAlpha);
    auto fnPoint = [&](float fOffsetX, float fOffsetY)
    {
        return Pos(fCenterX + fOffsetX, fCenterY + fOffsetY);
    };

    auto fnStroke = [&](float fStartX, float fStartY, float fEndX, float fEndY, float fWeight)
    {
        pDraw->AddLine(fnPoint(fStartX, fStartY), fnPoint(fEndX, fEndY), clrTint, fWeight * fScale);
    };

    auto fnRoundedStroke = [&](float fStartX, float fStartY, float fEndX, float fEndY, float fWeight = 1.9f)
    {
        fnStroke(fStartX, fStartY, fEndX, fEndY, fWeight);

        for (auto vEndpoint : {fnPoint(fStartX, fStartY), fnPoint(fEndX, fEndY)})
            pDraw->AddCircleFilled(vEndpoint, fWeight * .5f * fScale, clrTint, 12);
    };

    switch (oField.iIcon)
    {
    case CSettingGlyph::Overlap:
    {
        // Two outlines share an opaque lens at their intersection.
        constexpr float fRadius = 6.125f;
        constexpr float fAngle = .354f, fSpan = 1.034f;
        const auto vLeftCenter = fnPoint(-3.f, -1.125f), vRightCenter = fnPoint(3.125f, 1.125f);

        pDraw->AddCircle(vLeftCenter, fRadius * fScale, clrTint, 28, 2.f * fScale);
        pDraw->AddCircle(vRightCenter, fRadius * fScale, clrTint, 28, 2.f * fScale);
        pDraw->PathArcTo(vLeftCenter, fRadius * fScale, fAngle - fSpan, fAngle + fSpan, 9);
        pDraw->PathArcTo(vRightCenter, fRadius * fScale, 3.14159f + fAngle - fSpan, 3.14159f + fAngle + fSpan, 9);
        pDraw->PathFillConvex(clrTint);

        return;
    }
    case CSettingGlyph::Tree:
        HotkeysGlyph(fLeft + 2.75f, fCenterY + .625f, 1, clrInk);

        return;
    case CSettingGlyph::ArrowToLine:
        Fill({fLeft, fCenterY - 6.5f, 2.25f, 12}, clrInk, 1);
        Fill({fLeft + 10, fCenterY - 3.25f, 10.5f, 4.5f}, clrInk, 1);
        pDraw->AddTriangleFilled(fnPoint(-6, -1), fnPoint(.8f, -6.5f), fnPoint(.8f, 4.5f), clrTint);

        return;
    case CSettingGlyph::DashedSquare:
        for (float fSignX : {-1.f, 1.f})
        {
            Fill({fCenterX - 1, fCenterY + fSignX * 6 - 1, 4, 2}, clrInk, .7f);
            Fill({fCenterX + fSignX * 6, fCenterY - 2, 2, 4}, clrInk, .7f);

            for (float fSignY : {-1.f, 1.f})
            {
                const ImVec2 arrCorner[] = {
                    fnPoint(1 + 3 * fSignX, 6 * fSignY),
                    fnPoint(1 + 5 * fSignX, 6 * fSignY),
                    fnPoint(1 + 6 * fSignX, 5 * fSignY),
                    fnPoint(1 + 6 * fSignX, 3 * fSignY)
                };

                pDraw->AddPolyline(arrCorner, 4, clrTint, 1.8f * fScale);
            }
        }

        return;
    case CSettingGlyph::Reticle:
        pDraw->AddCircle(fnPoint(.8f, .55f), 7.1f * fScale, clrTint, 32, 2 * fScale);

        for (float fSign : {-1.f, 1.f})
        {
            fnRoundedStroke(.5f + 4.7f * fSign, 0, .5f + 6 * fSign, 0);
            fnRoundedStroke(.5f, 4.7f * fSign, .5f, 6 * fSign);
        }

        return;
    case CSettingGlyph::Keycap:
        CHotkeyIcons::Hold(*this, fCenterX + .5f, fCenterY - .5f, clrInk);

        return;
    case CSettingGlyph::Downhill:
        pDraw->AddCircleFilled(fnPoint(5.5f, -5.5f), 1.5f * fScale, clrTint, 12);
        fnRoundedStroke(-2, -2.5f, 3, -2.5f, 2.5f);
        fnRoundedStroke(3, -2.5f, -1, 1.5f, 3.2f);
        fnRoundedStroke(-1, 1.5f, 4, 1.5f, 2.2f);
        fnRoundedStroke(4, 1.5f, 4, 4.5f, 1.7f);
        fnRoundedStroke(-6.5f, -.4f, 6.5f, 6, 1.7f);
        fnRoundedStroke(6.5f, 6, 8.1f, 5.5f, 1.5f);

        return;
    case CSettingGlyph::Jump:
        pDraw->AddCircleFilled(fnPoint(5.5f, -6.5f), 1.5f * fScale, clrTint, 16);
        fnRoundedStroke(-2, -4, 1.6f, -4, 2.25f);
        fnRoundedStroke(2, -3.7f, -1, -.2f, 2.8f);
        fnRoundedStroke(-1, -.2f, -2.5f, 4.2f, 2);
        fnRoundedStroke(-6, 6.7f, 6.5f, -.3f, 1.65f);
        fnRoundedStroke(6.5f, -.3f, 8.f, -2.7f, 1.5f);

        return;
    case CSettingGlyph::Timer:
        fCenterY = floorf(fCenterY * fScale) / fScale;
        pDraw->PathArcTo(fnPoint(0, 0), 7 * fScale, -1.68f, 4.02f, 32);
        pDraw->PathStroke(clrTint, 2 * fScale);
        fnRoundedStroke(0, -6.6f, 0, -5);
        fnRoundedStroke(-3.4f, -3.5f, -.3f, -.3f, 1.6f);

        return;
    case CSettingGlyph::Hundred:
    {
        // Italic 100 with two underlines. The two counters remain hollow.
        fnRoundedStroke(-7, -5, -5, -6, 2);
        fnRoundedStroke(-5, -6, -6.4f, .3f, 2);

        for (float fZeroX : {-1.f, 5.f})
        {
            for (int iIndex = 0; iIndex < 20; ++iIndex)
            {
                float fAngle = iIndex * .314159265f, fOffsetY = 3 * sinf(fAngle);

                pDraw->PathLineTo(fnPoint(fZeroX + 1.8f * cosf(fAngle) - .10f * fOffsetY, fOffsetY - 3.f));
            }

            pDraw->PathStroke(clrTint, 1.9f * fScale, ImDrawFlags_Closed);
        }

        fnRoundedStroke(-7, 3.8f, 7, 2.1f);
        fnRoundedStroke(0, 5.8f, 7, 5);

        return;
    }
    case CSettingGlyph::LocalPlayer:
    {
        const ImVec2 arrCap[] = {
            fnPoint(-4, -7.5f),
            fnPoint(-1.4f, -6.5f),
            fnPoint(0, -7.5f),
            fnPoint(1.4f, -6.5f),
            fnPoint(4, -7.5f),
            fnPoint(3.7f, -4),
            fnPoint(-3.7f, -4)
        };

        pDraw->AddConcavePolyFilled(arrCap, IM_ARRAYSIZE(arrCap), clrTint);
        pDraw->PathArcTo(fnPoint(0, -4), 3 * fScale, 0, 3.141593f, 16);
        pDraw->PathStroke(clrTint, 1.7f * fScale);
        pDraw->AddRectFilled(fnPoint(-7, 1.4f), fnPoint(7, 8), clrTint, 6 * fScale, ImDrawFlags_RoundCornersTop);

        return;
    }
    case CSettingGlyph::Glow:
        fnRoundedStroke(-.5f, -5.5f, -.5f, -2.5f);
        fnRoundedStroke(-6.9f, -3.7f, -5.2f, -1);
        fnRoundedStroke(5.9f, -3.7f, 4.2f, -1);
        Fill({fCenterX - 10.5f, fCenterY + 3, 4.5f, 2}, clrInk, 1);
        Fill({fCenterX - 4.5f, fCenterY + 3, 8.5f, 2}, clrInk, 1);
        Fill({fCenterX + 5.75f, fCenterY + 3, 4.5f, 2}, clrInk, 1);

        return;
    case CSettingGlyph::Scale:
        fnRoundedStroke(-4.4f, -6, -4.4f, 6);
        fnRoundedStroke(-7.1f, -3.4f, -4.4f, -6.3f);
        fnRoundedStroke(-1.7f, -3.4f, -4.4f, -6.3f);
        pDraw->AddRectFilled(fnPoint(1, -7), fnPoint(8, 0), clrTint, 1.4f * fScale);
        pDraw->AddRectFilled(fnPoint(1, 2), fnPoint(6, 7), clrTint, 1.4f * fScale);

        return;
    case CSettingGlyph::Brick:
        for (int iRow = 0; iRow < 4; ++iRow)
        {
            const float fY = iRow * 4.f - 7.5f;
            auto fnBrick = [&](float fBrickLeft, float fBrickRight)
            {
                pDraw->AddRectFilled(fnPoint(fBrickLeft, fY), fnPoint(fBrickRight, fY + 3), clrTint, .55f * fScale);
            };

            if (iRow % 2)
            {
                fnBrick(-7.5f, -.65f);
                fnBrick(.65f, 7.5f);
            }
            else
            {
                fnBrick(-7.5f, -5);
                fnBrick(-3.7f, 3.7f);
                fnBrick(5, 7.5f);
            }
        }

        return;
    case CSettingGlyph::RightAngle:
        fnRoundedStroke(-6.4f, -6.4f, -6.4f, 6.4f, 2.2f);
        fnRoundedStroke(-6.4f, 6.4f, 6.4f, 6.4f, 2.2f);

        for (float fAngle : {-1.23f, -.785f, -.34f})
        {
            pDraw->PathArcTo(fnPoint(-6.4f, 6.4f), 11.35f * fScale, fAngle - .145f, fAngle + .145f, 5);
            pDraw->PathStroke(clrTint, 1.85f * fScale);
        }

        return;
    case CSettingGlyph::Brightness:
    case CSettingGlyph::LowBrightness:
    {
        const bool bLow = oField.iIcon == CSettingGlyph::LowBrightness;
        const float fRadius = bLow ? 2.7f : 4.f;

        pDraw->AddCircleFilled(fnPoint(0, 0), fRadius * fScale, clrTint, 20);

        for (int iIndex = 0; iIndex < 8; ++iIndex)
        {
            const float fAngle = iIndex * .785398163f, fDirectionX = cosf(fAngle), fDirectionY = sinf(fAngle);

            if (bLow)
                pDraw->AddCircleFilled(fnPoint(6 * fDirectionX, 6 * fDirectionY), 1.1f * fScale, clrTint, 12);
            else
                fnRoundedStroke(5.6f * fDirectionX, 5.6f * fDirectionY, 7.4f * fDirectionX, 7.4f * fDirectionY, 1.7f);
        }

        return;
    }
    case CSettingGlyph::Distance:
    case CSettingGlyph::AboveLine:
    case CSettingGlyph::BelowLine:
    {
        const bool bDistance = oField.iIcon == CSettingGlyph::Distance;
        const float fSign = oField.iIcon == CSettingGlyph::BelowLine ? -1.f : 1.f;
        const float fLineY = bDistance ? -7.f : 7.f * fSign;

        for (int iIndex = -2; iIndex <= 2; ++iIndex)
            pDraw->AddCircleFilled(fnPoint(3.f * iIndex, fLineY), fScale, clrTint, 10);

        const float fTipY = bDistance ? -3.5f : -7.f * fSign;
        const float fTailY = bDistance ? 7.f : 3.5f * fSign;
        const float fWidth = bDistance ? 2.f : 3.5f;

        fnRoundedStroke(0, fTipY + fSign, 0, fTailY, fWidth);

        for (float fDeltaX : {-4.f, 4.f})
            fnRoundedStroke(fDeltaX, fTipY + 4.f * fSign, 0, fTipY, 2.2f);

        return;
    }
    case CSettingGlyph::Raindrops:
        Icon(fCenterX - 4, fCenterY + 2.3f, 0xf043, clrInk, 13);
        Icon(fCenterX + 4, fCenterY - 3.4f, 0xf043, clrInk, 10);
        Icon(fCenterX + 4.5f, fCenterY + 5.5f, 0xf043, clrInk, 6.5f);

        return;
    case CSettingGlyph::Snowflakes:
        Icon(fCenterX - 3.6f, fCenterY + 1, 0xf2dc, clrInk, 13);
        Icon(fCenterX + 4.8f, fCenterY - 4.8f, 0xf2dc, clrInk, 8.5f);
        Icon(fCenterX + 5.6f, fCenterY + 4.6f, 0xf2dc, clrInk, 7.5f);

        return;
    case CSettingGlyph::SineWave:
        for (int iIndex = 0; iIndex <= 24; ++iIndex)
            pDraw->PathLineTo(fnPoint(iIndex * .75f - 9, -5.6f * sinf(iIndex * .2617994f)));

        pDraw->PathStroke(clrTint, 2.4f * fScale);

        return;
    case CSettingGlyph::Smoke:
        for (float fDeltaX : {-5.f, 0.f, 5.f})
        {
            const float fDeltaY = fDeltaX == 0 ? -1.f : 1.f;

            pDraw->PathLineTo(fnPoint(fDeltaX + .8f, 6.4f + fDeltaY));
            pDraw->PathBezierCubicCurveTo(
                fnPoint(fDeltaX + 3.3f, 2.2f + fDeltaY),
                fnPoint(fDeltaX - 3.3f, -1.7f + fDeltaY),
                fnPoint(fDeltaX - .8f, -6.4f + fDeltaY),
                13);
            pDraw->PathStroke(clrTint, 2.8f * fScale);
        }

        return;
    case CSettingGlyph::Flame:
        pDraw->PathLineTo(fnPoint(0, -6.4f));
        pDraw->PathBezierCubicCurveTo(fnPoint(-2.1f, -4.5f), fnPoint(-5.1f, -.5f), fnPoint(-5.1f, 2), 10);
        pDraw->PathBezierCubicCurveTo(fnPoint(-5.1f, 8.9f), fnPoint(5.15f, 8.9f), fnPoint(5.15f, 2), 14);
        pDraw->PathBezierCubicCurveTo(fnPoint(5.15f, -.5f), fnPoint(2.4f, -4.8f), fnPoint(0, -6.4f), 10);
        pDraw->PathStroke(clrTint, 2.45f * fScale);
        pDraw->PathLineTo(fnPoint(-.45f, -5));
        pDraw->PathBezierCubicCurveTo(fnPoint(-2.4f, -2.15f), fnPoint(-1.35f, -.8f), fnPoint(-.4f, 1.55f), 9);

        pDraw->PathStroke(clrTint, 2.3f * fScale);
        pDraw->AddCircleFilled(fnPoint(-.4f, 1.55f), 1.15f * fScale, clrTint, 10);

        return;
    case CSettingGlyph::Selection:
        fnRoundedStroke(-9, -5.5f, -4.7f, -5.5f);
        fnRoundedStroke(-4.7f, -5.5f, 3.7f, 5.5f);
        fnRoundedStroke(3.7f, 5.5f, 9, 5.5f);
        fnRoundedStroke(4.2f, -5.5f, 9, -5.5f);

        return;
    case CSettingGlyph::Offset:
        for (float fSign : {-1.f, 1.f})
        {
            fnRoundedStroke(0, 3.5f * fSign, 0, 6.7f * fSign);
            fnRoundedStroke(-2.3f, 5.2f * fSign, 0, 7 * fSign);
            fnRoundedStroke(2.3f, 5.2f * fSign, 0, 7 * fSign);
        }

        for (int iIndex = -2; iIndex <= 2; ++iIndex)
            pDraw->AddCircleFilled(fnPoint(iIndex * 3.f, 0), fScale, clrTint, 10);

        return;
    case CSettingGlyph::Spread:
        fnRoundedStroke(-6.5f, -6.8f, -6.5f, 6.8f, 1.5f);
        fnRoundedStroke(5.8f, -6.8f, 5.8f, 6.8f, 1.5f);
        pDraw->AddRectFilled(fnPoint(-3, -4.8f), fnPoint(3, 4.8f), clrTint, 1.5f * fScale);

        return;
    case CSettingGlyph::DashedCircle:
        for (int iIndex = 0; iIndex < 8; ++iIndex)
        {
            const float fAngle = (iIndex + .5f) * .785398163f;

            pDraw->PathArcTo(fnPoint(0, 0), 7 * fScale, fAngle - .26f, fAngle + .26f, 5);
            pDraw->PathStroke(clrTint, 2 * fScale);
        }

        return;
    case CSettingGlyph::Sparkles:
    {
        auto fnSparkle = [&](float fX, float fY, float fRadius)
        {
            const float fInnerOffset = fRadius * .29f;

            const ImVec2 arrPoints[] = {
                fnPoint(fX, fY - fRadius),
                fnPoint(fX + fInnerOffset, fY - fInnerOffset),
                fnPoint(fX + fRadius, fY),
                fnPoint(fX + fInnerOffset, fY + fInnerOffset),
                fnPoint(fX, fY + fRadius),
                fnPoint(fX - fInnerOffset, fY + fInnerOffset),
                fnPoint(fX - fRadius, fY),
                fnPoint(fX - fInnerOffset, fY - fInnerOffset)
            };

            pDraw->AddConcavePolyFilled(arrPoints, IM_ARRAYSIZE(arrPoints), clrTint);
        };

        fnSparkle(-2, 0, 6.4f);
        fnSparkle(5, -5, 3.3f);
        fnSparkle(5, 5, 3.3f);

        return;
    }
    // The wider faces in the bundled solid font use a different side bearing.
    case 0xf641: // Ad
    case 0xf120: // Terminal
    case 0xf538: // Memory

        return Icon(fCenterX, fCenterY, oField.iIcon, clrInk, 17.5f);
    case 0xf06e: // Eye
    case 0xe19b: // Gun
    case 0xf160: // Sort

        return Icon(fCenterX, fCenterY - .65f, oField.iIcon, clrInk, 17.5f);
    case 0xf53f: // Palette
    case 0xf071: // Warning

        return Icon(fCenterX + .8f, fCenterY - .75f, oField.iIcon, clrInk, 17);
    case 0xf503: // User minus

        return Icon(fCenterX - 1, fCenterY, oField.iIcon, clrInk, 17);
    case 0xf2f9: // Rotate

        return Icon(fCenterX, fCenterY - 1.25f, oField.iIcon, clrInk, 17);
    case 0xf05b: // Crosshairs
    case 0xe54d: // Person rays
    case 0xf185: // Sun

        return Icon(fCenterX, fCenterY, oField.iIcon, clrInk, 17.25f);
    default:
        return Icon(fCenterX, fCenterY, oField.iIcon, clrInk, 17);
    }
}
