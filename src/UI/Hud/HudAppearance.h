#pragma once

#include "UI/Controls/Items.h"
#include <array>

struct CHudTitle
{
    float fSize, fHeight, fRadius;

    static CHudTitle Measure(float fUnit, float fRounding = 16)
    {
        // The default Windows scale is 125%. Preserve the fractional
        // edge of the face until the renderer computes pixel coverage.
        const float fLocal = 1.25f * fUnit;
        const float fSize = 17.706f * fLocal;
        const float fHeight = fSize + 9 * fLocal;

        return {fSize, fHeight, std::min(fHeight * .5f, fRounding * fLocal)};
    }

    static Color Background()
    {
        return CColor::Themed(CColor::Rgb(0), CColor::Rgb(0xe0ebff));
    }

    static Color Shadow()
    {
        return CColor::Themed(CColor::Rgb(0, 204), CColor::Rgb(0, 77));
    }

    static Color Edge(Color clrTint)
    {
        return CColor::Alpha(clrTint, 26.f / 255.f);
    }

    static Color Text()
    {
        return CColor::Themed(CColor::Rgb(0xa3a3a8), CColor::Rgb(0x333333));
    }
};

// Sample the rounded outline in screen space so the antialiased band stays
// one pixel wide even when Windows Scale and menu scale differ. Sharing the
// vertices between adjacent bands avoids dark seams from stacked strokes.
struct CHudEdgeShadow
{
    static float Smooth(float fProgress)
    {
        fProgress = clamp(fProgress, 0.f, 1.f);

        return fProgress * fProgress * (3 - 2 * fProgress);
    }

    static void Paint(ImDrawList &oDraw, ImVec2 vStart, ImVec2 vEnd, float fRadius, float fReach, Color clrColor)
    {
        if (fReach <= 0 || !(clrColor >> 24))
            return;

        const float fHalf = .5f * std::min(vEnd.x - vStart.x, vEnd.y - vStart.y);

        if (fHalf <= 0)
            return;

        // Match the radius cap in ImDrawList::PathRect, including its 1 px
        // allowance for antialiasing. A square corner stays square inside.
        fRadius = clamp(fRadius, 0.f, std::max(0.f, fHalf - 1));

        constexpr int iArc = 16, iPoints = 4 * (iArc + 1);
        constexpr int iOuter = 8;
        constexpr std::array arrEdge{-1.5f, -1.f, -.75f, -.5f, -.25f, 0.f, .25f, .5f, .75f, 1.f, 1.25f, 1.5f};
        constexpr int iTransition = int(arrEdge.size()), iBands = iTransition + iOuter;
        const auto vUV = ImGui::GetFontTexUvWhitePixel();

        oDraw.PrimReserve(iPoints * (iBands - 1) * 6, iPoints * iBands);

        const auto uBase = oDraw._VtxCurrentIdx;

        for (int iIndex = 0; iIndex < iPoints; ++iIndex)
        {
            const int iCorner = iIndex / (iArc + 1);
            const float fAngle = (iCorner - 1 + float(iIndex % (iArc + 1)) / iArc) * 1.57079633f;
            const float fNx = cosf(fAngle), fNy = sinf(fAngle);
            const float fWidth = fabsf(fNx) + fabsf(fNy);

            for (int iColumn = 0; iColumn < iBands; ++iColumn)
            {
                const float fDistance =
                    iColumn < iTransition
                        ? arrEdge[iColumn]
                        : std::lerp(arrEdge.back(), std::max(arrEdge.back(), fReach), float(iColumn + 1 - iTransition) / iOuter);

                const float fCentre = std::min(fHalf, std::max(fRadius, -fDistance));
                const float fX = iCorner < 2 ? vEnd.x - fCentre : vStart.x + fCentre;
                const float fY = iCorner == 0 || iCorner == 3 ? vStart.y + fCentre : vEnd.y - fCentre;
                const float fCurrentRadius = std::max(0.f, fRadius + fDistance);
                const float fOutside = Smooth(.5f + .5f * fDistance / fWidth);
                const float fFalloff = Smooth(.5f - .5f * fDistance / fReach);
                const auto clrOpacity = Color(roundf((clrColor >> 24) * fOutside * fFalloff));

                oDraw.PrimWriteVtx(
                    {fX + fNx * fCurrentRadius, fY + fNy * fCurrentRadius},
                    vUV,
                    (clrColor & 0xffffff) | (clrOpacity << 24));
            }

            for (int iColumn = 0; iColumn < iBands - 1; ++iColumn)
            {
                const auto uStart = uBase + iIndex * iBands + iColumn, uValue = uBase + (iIndex + 1) % iPoints * iBands + iColumn;

                for (auto uOffset : {uStart, uStart + 1, uValue, uValue, uStart + 1, uValue + 1})
                    oDraw.PrimWriteIdx(ImDrawIdx(uOffset));
            }
        }
    }
};

struct CHudPainter
{
    CItems &oItems;
    ImDrawList &oDraw;
    CGraphics &oGraphics;
    float fScale, fAlpha;

    void Plate(SBox rcBox, float fRadius, float fReach, Color clrFill, Color clrShadow) const
    {
        if (fAlpha <= 0 || rcBox.fWidth <= 0 || rcBox.fHeight <= 0)
            return;

        SPanelPaint oPaint;

        oPaint.eLayer = SPanelPaint::ELayer::Hud;
        oPaint.clrFill = clrFill;
        oPaint.clrShadow = clrShadow;
        oPaint.fRadius = fRadius * fScale;
        oPaint.fReach = fReach * fScale;
        oPaint.fOpacity = fAlpha;

        const auto vStart = oItems.Pos(rcBox.fX, rcBox.fY), vEnd = oItems.Pos(rcBox.Right(), rcBox.Bottom());

        oGraphics.Panel().Draw(oDraw, vStart, vEnd, oGraphics.Backdrop().Hud(), oPaint);
    }

    void Row(SBox rcBox, float fRadius, float fUnit, float fBackground, Color clrLine, float fLine) const
    {
        // The slider attenuates the tint and shadow. Active rows keep a
        // fully sampled backdrop until the background is disabled.
        if (fBackground > 0)
            Plate(
                rcBox,
                fRadius,
                5 * fUnit,
                CColor::Alpha(CColor::Rgb(0, 128), fBackground),
                CColor::Alpha(CColor::Rgb(0, 204), fBackground));

        Stripe(rcBox, fUnit, clrLine, fLine);
    }

    void Stripe(SBox rcBox, float fUnit, Color clrLine, float fOpacity) const
    {
        if (fOpacity <= 0 || fAlpha <= 0)
            return;

        const float fRadius = 1.5f * fUnit;
        SPanelPaint oPaint;

        oPaint.eLayer = SPanelPaint::ELayer::Stripe;
        oPaint.clrFill = clrLine;
        oPaint.fRadius = fRadius * fScale;
        oPaint.fReach = 5 * fUnit * fScale;
        oPaint.fOpacity = fAlpha * fOpacity;

        oGraphics.Panel()
            .Draw(oDraw, oItems.Pos(rcBox.fX - fRadius, rcBox.fY), oItems.Pos(rcBox.fX + fRadius, rcBox.Bottom()), 0, oPaint);
    }

    void Chip(SBox rcBox, float fRadius, Color clrBackground, float fOpacity) const
    {
        const float fCoverage = fAlpha * fOpacity * (clrBackground >> 24) / 255.f;

        if (fCoverage <= 0 || rcBox.fWidth <= 0 || rcBox.fHeight <= 0)
            return;

        if (const auto hImage = oGraphics.Backdrop().Hud())
        {
            const auto vStart = oItems.Pos(rcBox.fX, rcBox.fY), vEnd = oItems.Pos(rcBox.Right(), rcBox.Bottom());
            const auto vScreen = ImGui::GetIO().DisplaySize;

            oDraw.AddImageRounded(
                hImage,
                vStart,
                vEnd,
                {vStart.x / vScreen.x, vStart.y / vScreen.y},
                {vEnd.x / vScreen.x, vEnd.y / vScreen.y},
                CColor::Alpha(IM_COL32_WHITE, fCoverage),
                fRadius * fScale);
        }

        oItems.Fill(rcBox, CColor::Alpha(clrBackground, 64.f / 255.f * fOpacity), fRadius);
    }

    void Title(SBox rcBounds, float fRadius, Color clrTint, float fUnit) const
    {
        const float fCoverage = (clrTint >> 24) / 255.f;

        if (fCoverage <= 0 || rcBounds.fWidth <= 0 || rcBounds.fHeight <= 0)
            return;

        const auto vStart = oItems.Pos(rcBounds.fX, rcBounds.fY), vEnd = oItems.Pos(rcBounds.Right(), rcBounds.Bottom());

        oDraw.PushClipRectFullScreen();
        CHudEdgeShadow::Paint(
            oDraw,
            vStart,
            vEnd,
            fRadius * fScale,
            9 * 1.25f * fUnit * fScale,
            CColor::Alpha(CHudTitle::Shadow(), fCoverage * fAlpha));
        oDraw.PopClipRect();
        oItems.Fill(rcBounds, CColor::Alpha(clrTint, 128.f / 255.f), fRadius);
        oItems.Border(rcBounds, fRadius, CHudTitle::Edge(clrTint));
    }
};
