#pragma once

#include "UI/Controls/Items.h"
#include <cmath>

class CHudSymbol
{
  public:
    // Evaluate the outlines in logical pixels. Fill applies the menu's opacity and clip.
    template <class Distance>
    static void Outline(
        CItems &oItems, float fX, float fY, ImU32 clrColor, float fRadiusX, float fRadiusY, Distance fnDistance, float fZoom = 1)
    {
        const auto vCenter = oItems.Pos(fX, fY);
        const float fScale = (oItems.Pos(fX + 32, fY).x - vCenter.x) / 32;

        if (fScale <= 0)
            return;

        const float fUnit = 1 / fScale;

        Paint(
            vCenter,
            fScale * fZoom,
            clrColor,
            fRadiusX,
            fRadiusY,
            fnDistance,
            [&](int iLeft, int iRight, int iPixelY, Color clrInk)
            {
                oItems.Fill(
                    {fX + (iLeft - vCenter.x) * fUnit, fY + (iPixelY - vCenter.y) * fUnit, (iRight - iLeft) * fUnit, fUnit},
                    clrInk);
            });
    }

    static float Rounded(float fX, float fY, float fRadius)
    {
        fX += fRadius;
        fY += fRadius;

        return hypotf(std::max(0.f, fX), std::max(0.f, fY)) + std::min(0.f, std::max(fX, fY)) - fRadius;
    }

    // Subpixel coverage for the small, transparent cut-outs in the status symbols.
    // Distances are in design units. Merge runs so adding a larger icon doesn't
    // require a draw-list quad for every pixel of its interior.
    template <class Distance, class Emit>
    static void Paint(
        ImVec2 vCenter, float fScale, Color clrColor, float fRadiusX, float fRadiusY, Distance fnDistance, Emit fnPaint)
    {
        if (fScale <= 0 || !(clrColor & IM_COL32_A_MASK))
            return;

        const int iLeft = int(floorf(vCenter.x - fRadiusX * fScale - .5f)),
                  iRight = int(ceilf(vCenter.x + fRadiusX * fScale + .5f));
        const int iTop = int(floorf(vCenter.y - fRadiusY * fScale - .5f)),
                  iBottom = int(ceilf(vCenter.y + fRadiusY * fScale + .5f));
        const float fInv = 1 / fScale;

        for (int iY = iTop; iY < iBottom; ++iY)
        {
            const float fValue = (iY + .5f - vCenter.y) * fInv;
            int iStart = iLeft;
            Color clrRun = 0;

            for (int iX = iLeft; iX <= iRight; ++iX)
            {
                const float fU = (iX + .5f - vCenter.x) * fInv;
                const float fCoverage = iX == iRight ? 0.f : .5f - fScale * fnDistance(fU, fValue);
                const Color clrNext = fCoverage > 0 ? CColor::Alpha(clrColor, fCoverage) : 0;

                if (clrNext == clrRun)
                    continue;

                if (clrRun)
                    fnPaint(iStart, iX, iY, clrRun);

                clrRun = clrNext;
                iStart = iX;
            }
        }
    }
};
