#pragma once

#include "UI/Controls/Items.h"
#include <array>

// The HUD is rendered before the main panel. Use the same crop as DrawBackdrop
// so each tap stays in screen space when the window moves or the UI is scaled.
class CHudBackdrop
{
    ImDrawList &oDraw;
    ImTextureID hTexture;
    ImVec2 vViewport, vTexel;

    ImVec2 UV(ImVec2 vPosition, float fDeltaX, float fDeltaY) const
    {
        return {
            .5f + (vPosition.x - .5f * vViewport.x + fDeltaX) * vTexel.x,
            .5f + (vPosition.y - .5f * vViewport.y + fDeltaY) * vTexel.y
        };
    }

  public:
    CHudBackdrop(ImDrawList &oList, ImTextureID hScene) : oDraw(oList), hTexture(hScene), vViewport(ImGui::GetIO().DisplaySize)
    {
        if (vViewport.x <= 0 || vViewport.y <= 0)
        {
            hTexture = 0;

            return;
        }

        const float fAspect = (vViewport.x * 9) / (vViewport.y * 16);

        vTexel = {std::min(1.f, fAspect) / vViewport.x, std::min(1.f, 1.f / fAspect) / vViewport.y};
    }

    explicit operator bool() const
    {
        return hTexture != 0;
    }

    // Center-first order avoids an off-center first sample in partially
    // covered corners. Undo source-over accumulation for each new tap.
    void Blur(ImVec2 vStart, ImVec2 vEnd, float fRadius, float fOpacity, float fSpread, bool bCompact = false) const
    {
        if (!hTexture || fOpacity <= 0 || vStart.x >= vEnd.x || vStart.y >= vEnd.y)
            return;

        constexpr std::array arrOffsets{0, -1, 1, -2, 2};
        constexpr std::array arrGaussian{.402619947f, .244201342f, .054488685f};
        constexpr std::array arrShortKernel{.5f, .25f, 0.f};
        const auto &arrWeights = bCompact ? arrShortKernel : arrGaussian;
        const int iCount = bCompact ? 3 : 5;
        float fAccumulated = 1 - fOpacity;

        oDraw.PushTexture(hTexture);

        for (int iRow = 0; iRow < iCount; ++iRow)
            for (int iCol = 0; iCol < iCount; ++iCol)
            {
                const int iX = arrOffsets[iCol], iY = arrOffsets[iRow];
                const float fWidth = fOpacity * arrWeights[std::abs(iX)] * arrWeights[std::abs(iY)];

                fAccumulated += fWidth;

                const Color clrTint = CColor::Rgb(0xffffff, int(roundf(255 * fWidth / fAccumulated)));

                oDraw.AddImageRounded(
                    hTexture,
                    vStart,
                    vEnd,
                    UV(vStart, iX * fSpread, iY * fSpread),
                    UV(vEnd, iX * fSpread, iY * fSpread),
                    clrTint,
                    fRadius);
            }

        oDraw.PopTexture();
    }
};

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

    void Panel(SBox rcBounds, float fRadius, Color clrTint, Color clrShadow, float fCoverage, float fFeatherPixels = .2f) const
    {
        if (fCoverage <= 0 || rcBounds.fWidth <= 0 || rcBounds.fHeight <= 0)
            return;

        fRadius = clamp(fRadius, 0.f, std::min(rcBounds.fWidth, rcBounds.fHeight) * .5f);

        auto vStart = oItems.Pos(rcBounds.fX, rcBounds.fY), vEnd = oItems.Pos(rcBounds.Right(), rcBounds.Bottom());

        if (CHudBackdrop oBackdrop{oDraw, oGraphics.Image("backdrop")})
            oBackdrop
                .Blur(vStart, vEnd, fRadius * fScale, std::min(1.f, fCoverage * 1.8f) * fAlpha, clamp(3.2f * fScale, 2.25f, 4.f));
        else
            oGraphics.Blur(&oDraw, vStart, vEnd, fRadius * fScale, fCoverage * fAlpha);

        // Repeated backdrop samples erase the shadow at partially covered pixels.
        // Lay it over the blur, overlapping the fill by half a screen pixel.
        const float fInset = std::min(.5f / fScale, .25f * std::min(rcBounds.fWidth, rcBounds.fHeight));

        // The root window clips off its outermost pixel. Let the shadow reach the screen edge.
        oDraw.PushClipRectFullScreen();
        oItems.Shadow(rcBounds.In(fInset), std::max(0.f, fRadius - fInset), clrShadow, 12);
        oDraw.PopClipRect();

        const float fFeather = 2 * fFeatherPixels * fInset;

        oItems.Fill(rcBounds.In(fFeather), clrTint, std::max(0.f, fRadius - fFeather));
    }

    void Glass(SBox rcBounds, float fRadius, Color clrTint, float fUnit) const
    {
        const float fCoverage = (clrTint >> 24) / 255.f;

        if (fCoverage <= 0 || rcBounds.fWidth <= 0 || rcBounds.fHeight <= 0)
            return;

        const auto vStart = oItems.Pos(rcBounds.fX, rcBounds.fY), vEnd = oItems.Pos(rcBounds.Right(), rcBounds.Bottom());

        if (!oGraphics.Image("backdrop"))
            oGraphics.Blur(&oDraw, vStart, vEnd, fRadius * fScale, fCoverage * fAlpha);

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
