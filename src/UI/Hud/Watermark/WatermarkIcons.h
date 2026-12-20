#pragma once

#include "UI/Controls/Items.h"
#include "UI/Hud/HudSymbol.h"

class CWatermarkIcons
{
    template <class Distance>
    static void Outline(
        ImDrawList &oDraw, ImVec2 vCenter, float fScale, Color clrColor, float fRadiusX, float fRadiusY, Distance fnDistance)
    {
        CHudSymbol::Paint(
            vCenter,
            fScale,
            clrColor,
            fRadiusX,
            fRadiusY,
            fnDistance,
            [&](int iLeft, int iRight, int iY, Color clrInk)
            {
                oDraw.AddRectFilled({float(iLeft), float(iY)}, {float(iRight), float(iY + 1)}, clrInk);
            });
    }

    static float Segment(float fX, float fY, float fX0, float fY0, float fX1, float fY1, float fRadius)
    {
        const float fDeltaX = fX1 - fX0, fDeltaY = fY1 - fY0;
        const float fProgress =
            clamp(((fX - fX0) * fDeltaX + (fY - fY0) * fDeltaY) / (fDeltaX * fDeltaX + fDeltaY * fDeltaY), 0.f, 1.f);

        return hypotf(fX - fX0 - fDeltaX * fProgress, fY - fY0 - fDeltaY * fProgress) - fRadius;
    }

    static float Ratio(float fX, float fY)
    {
        constexpr float fDiagonal = .70710678f;

        fY -= .4f;

        // Reflect into the nearest of the eight radial capsule axes.
        float fU = std::max(fabsf(fX), fabsf(fY)), fValue = std::min(fabsf(fX), fabsf(fY));

        if ((fU + fValue) * fDiagonal > fU)
        {
            const float fAxis = (fU + fValue) * fDiagonal;

            fValue = (fU - fValue) * fDiagonal;
            fU = fAxis;
        }

        const float fRim = hypotf(std::max(0.f, fU - 4.8f), fValue) - 3.1f;
        const float fDots = .9f - std::min(hypotf(fX + 2, fY + 2), hypotf(fX - 2, fY - 2));
        const float fSlash = .72f - hypotf((fX + fY) * fDiagonal, std::max(0.f, fabsf(fX - fY) * fDiagonal - 2.7f));

        return std::max({fRim, fDots, fSlash});
    }

    static float Frequency(float fX, float fY)
    {
        fX -= .06f;

        const float fLine = std::min(
            {Segment(fX, fY, -7, -.9f, -2, -4.9f, 1),
                Segment(fX, fY, -2, -4.9f, 2, -1.9f, 1),
                Segment(fX, fY, 2, -1.9f, 7, -5.75f, 1)});

        const int iBar = clamp(int(floorf((fX + 8) * .25f)), 0, 3);
        constexpr float arrTop[] = {3.25f, .25f, 2.4f, .25f};

        return std::min(fLine, hypotf(fX + 6 - iBar * 4.05f, fY - clamp(fY, arrTop[iBar], 6.1f)) - 1.f);
    }

    static float Display(float fX, float fY)
    {
        fX = fabsf(fX + .05f);
        fY += .935f;

        const float fU = fX - 6.12f, fValue = fabsf(fY) - 3.1f;
        const float fFrame = hypotf(std::max(0.f, fU), std::max(0.f, fValue)) + std::min(std::max(fU, fValue), 0.f) - 1.95f;
        const float fBezel = std::max(fabsf(fFrame) - .975f, std::min(4.59f - fX, fY));
        const float fFoot = std::max((fX + (1.52f - fY) * .905f) * .742f, fY - 8.13f);

        return std::min(fBezel, fFoot);
    }

    static float Cores(float fX, float fY)
    {
        const float fAxis =
            std::min(Segment(fX, fY, -6.75f, -5.8f, -6.75f, 5.55f, 1.1f), Segment(fX, fY, -6.1f, 6.2f, 7.55f, 6.2f, 1.1f));
        const int iBar = clamp(int(floorf((fX + 3.9f) / 3.03f)), 0, 3);
        constexpr float arrTop[] = {.3f, -2.7f, -.85f, -4.85f};

        return std::min(fAxis, hypotf(fX + 2.4f - iBar * 3.03f, fY - clamp(fY, arrTop[iBar], 2.15f)) - 1.f);
    }

    static float Signal(float fX, float fY)
    {
        const int iBar = clamp(int(floorf((fX + 11) * .2f)), 0, 3);

        return hypotf(fX + 8.1f - iBar * 5.05f, fY - clamp(fY, 5.5f - iBar * 4, 6.3f)) - 1.48f;
    }

    static float Delivery(float fX, float fY)
    {
        fX = fabsf(fX + .54f);

        const float fWave = std::max(fabsf(hypotf(fX, fY - 6.93f) - 12.8f) - 1.f, std::max(2.6f - fX, .7f * fX + fY - 5.08f));
        const float fInner = Segment(fX, fY, 3.07f, -.32f, 5.23f, 1.1f, 1.f);
        const float fStem = Segment(fX, fY, 0, -5.25f, 0, 1.16f, 1.06f - .073f * fY);

        return std::min({fWave, fInner, fStem, hypotf(fX, fY - 5.25f) - 1.9f});
    }

    static float Disconnected(float fX, float fY)
    {
        // Two horizontal links, with transparent clearance along the slash.
        fX += .56f;
        fY -= .12f;

        const float fDiagonal = Segment(fX, fY, -9.2f, -7.25f, 9.2f, 7.25f, .77f);

        auto fnLink = [](float fLocalX, float fLocalY)
        {
            const float fRing = fabsf(hypotf(fLocalX - clamp(fLocalX, -5.55f, -.56f), fLocalY + 1.55f) - 3.48f) - 1.02f;

            return std::max(fRing, std::min(fLocalX + 5.48f, fLocalY + .15f));
        };

        const float fLinks = std::min(fnLink(fX, fY), fnLink(-fX, -fY));

        return std::min(fDiagonal, fY > .79f * fX ? std::max(fLinks, 1.6f - fDiagonal) : fLinks);
    }

    static float Timer(float fX, float fY)
    {
        // Open stopwatch dial. The short tick at noon and diagonal hand are
        // separate from the outline. Both gaps reveal the underlying surface.
        fX -= .59f;
        fY -= .16f;

        const float fArc = fX < 0 && fY < .96f * fX ? hypotf(fX + 5.1f, fY + 4.9f) : fabsf(hypotf(fX, fY) - 7.08f);

        return std::min({fArc - 1.05f, Segment(fX, fY, 0, -7.08f, 0, -5.37f, 1.05f), Segment(fX, fY, -2.5f, -2.5f, 0, 0, .71f)});
    }

    static float Traffic(float fX, float fY)
    {
        fX -= .5f;
        fY -= .15f;

        auto fnArrow = [](float fU, float fValue)
        {
            const float fShaft = Segment(fU, fValue, -4.1f, -5.7f, -4.1f, 5.9f, 1.04f);
            const float fHead = Segment(fabsf(fU + 4.1f), fValue, 0, -6, 2.88f, -3.12f, 1.05f);

            return std::min(fShaft, fHead);
        };

        return std::min(fnArrow(fX, fY), fnArrow(-fX, -fY));
    }

    // The strip uses a 15-unit face in place of the picker's 16. Optical
    // offsets keep the monitor and frequency marks aligned with the numerals.
    struct SStripFit
    {
        float fScale, fDeltaX, fDeltaY;

        constexpr SStripFit(float fInputScale = 15.f / 16, float fDx = 0, float fDy = 0)
            : fScale(fInputScale), fDeltaX(fDx), fDeltaY(fDy)
        {
        }
    };

    struct SSymbol
    {
        using Shape = float (*)(float, float);
        ImWchar uCode = 0;
        float fSize = 0, fDeltaX = 0;
        Shape fnContour = nullptr;
        float fRadiusX = 0, fRadiusY = 0;
        SStripFit oStrip;

        constexpr SSymbol(ImWchar uGlyph, float fEm = 17, float fOffset = 0, SStripFit oFit = {})
            : uCode(uGlyph), fSize(fEm), fDeltaX(fOffset), oStrip(oFit)
        {
        }

        constexpr SSymbol(Shape fnShape, float fHalfWidth, float fHalfHeight, SStripFit oFit = {})
            : fnContour(fnShape), fRadiusX(fHalfWidth), fRadiusY(fHalfHeight), oStrip(oFit)
        {
        }
    };

  public:
    enum class ESurface
    {
        Picker,
        Strip
    };

    // Checking a row moves the symbol by 28 px and the first letter by 27 px.
    static constexpr float fLabelSize = 22.125f;

    static float ItemsWidth(CItems &oItems, const SSetting &oSetting, int iMask)
    {
        float fRight = 0;

        for (int iIndex = 0; iIndex < int(oSetting.vChoices.size()); ++iIndex)
        {
            const float fLeft = (iMask & (1 << iIndex)) ? 90.f : 63.f;

            fRight = std::max(fRight, fLeft + oItems.Width(oSetting.vChoices[iIndex], fLabelSize));
        }

        return roundf(fRight + 23);
    }

    // Center and scale are in draw-list coordinates. The caller supplies the final alpha.
    static void Draw(
        ImDrawList *pDraw,
        ImVec2 vCenter,
        float fScale,
        Color clrInk,
        int iIndex,
        ImFont *pIcons,
        ESurface eSurface = ESurface::Picker)
    {
        // One entry per bit in the Items mask. The strip can reorder or hide cells
        // without changing which symbol appears in the adjacent picker.
        static constexpr SSymbol arrSymbols[] = {
            {0xf641},
            {Ratio, 8, 8.5f, {.941f}},
            {0xf3fd},
            {0xe473, 16.5f, 0, {.957f}},
            {Display, 9.2f, 7.2f, {.928f, 0, .325f}},
            {0xf2db},
            {Frequency, 8, 8.5f, {.928f, -.125f, .25f}},
            {Cores, 9, 8},
            {0xf538},
            {Signal, 10, 8},
            {Delivery, 11, 8},
            {0xf233, 16.5f},
            {Disconnected, 12, 9},
            {0xe097, 17.5f},
            {0xf017, 16.5f, .75f},
            {0xf83e, 16.5f},
            {0xf11c, 17.5f},
            {0xf04e, 17.5f, .75f},
            {Traffic, 9, 8},
            {0xf601, 17.5f, .75f},
            {0xf0c2},
            {0xf007},
            {Timer, 9, 9}
        };
        static_assert(std::size(arrSymbols) == string_view(CMenuDefaults::szWatermarkOrder).size());

        if (!pDraw || fScale <= 0 || !(clrInk & IM_COL32_A_MASK) || iIndex < 0 || iIndex >= IM_ARRAYSIZE(arrSymbols))
            return;

        const auto &oSymbol = arrSymbols[iIndex];

        if (eSurface == ESurface::Strip)
        {
            vCenter.x += oSymbol.oStrip.fDeltaX * fScale;
            vCenter.y += oSymbol.oStrip.fDeltaY * fScale;
            fScale *= oSymbol.oStrip.fScale;
        }

        if (oSymbol.fnContour)
            return Outline(*pDraw, vCenter, fScale, clrInk, oSymbol.fRadiusX, oSymbol.fRadiusY, oSymbol.fnContour);

        if (!pIcons)
            return;

        const float fSize = fScale * oSymbol.fSize;
        auto *pBaked = pIcons->GetFontBaked(fSize);

        if (auto *pGraphics = pBaked->FindGlyphNoFallback(oSymbol.uCode))
        {
            const float fHalf = .5f * fSize / pBaked->Size;

            pIcons->RenderChar(
                pDraw,
                fSize,
                {roundf(vCenter.x + fScale * oSymbol.fDeltaX - (pGraphics->X0 + pGraphics->X1) * fHalf),
                    roundf(vCenter.y - (pGraphics->Y0 + pGraphics->Y1) * fHalf)},
                clrInk,
                oSymbol.uCode);
        }
    }
};
