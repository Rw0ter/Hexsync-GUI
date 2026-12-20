#pragma once

#include "UI/Controls/Items.h"
#include <algorithm>
#include "UI/Hud/HudSymbol.h"

class CHotkeyIcons
{
  public:
    static void Key(CItems &oItems, float fX, float fY, ImU32 clrColor)
    {
        CHudSymbol::Outline(
            oItems,
            fX,
            fY,
            clrColor,
            10.5f,
            6,
            [](float fU, float fV)
            {
                fU = fabsf(fU + .05f);

                // Three short keys along the baseline, and three rounded rays.
                const float fKeys = std::min(fU - 2.9f, fabsf(fU - 8.04f) - .93f);
                const float fBase = hypotf(std::max(0.f, fKeys), fV - 4.54f) - 1.02f;
                const float fTop = hypotf(fU, std::max(0.f, fabsf(fV + 3.18f) - 1.5f)) - .94f;
                const float fRayX = fU - 5.5f, fRayY = fV + 1.08f;
                const float fRay =
                    hypotf(std::max(0.f, fabsf(.693f * fRayX - .721f * fRayY) - 1.285f), .721f * fRayX + .693f * fRayY) - .985f;

                return std::min(fBase, std::min(fTop, fRay));
            });
    }

    static void Hold(CItems &oItems, float fX, float fY, ImU32 clrColor)
    {
        CHudSymbol::Outline(
            oItems,
            fX,
            fY,
            clrColor,
            10,
            8.5f,
            [](float fU, float fV)
            {
                // Hollow keys leave the current button background visible, including during fades.
                if (fV < 1.7f)
                {
                    const float fBody = CHudSymbol::Rounded(fabsf(fU - .03f) - 9.5f, fabsf(fV + 3.7f) - 4.32f, 2);
                    const float fCol = fabsf(fU - .22f);
                    constexpr float fPitch = 3.09f;
                    const float fKey = fabsf(fCol - std::min(2.f, roundf(fCol / fPitch)) * fPitch) - 1.045f;
                    const float fSpace = std::min(fCol - 4.15f, fabsf(fCol - 2 * fPitch) - 1.045f);
                    const float fHoles = std::min(
                        CHudSymbol::Rounded(fKey, fabsf(fV + 5.5f) - .985f, .78f),
                        CHudSymbol::Rounded(fSpace, fabsf(fV + 2.385f) - .985f, .78f));

                    return std::max(fBody, -fHoles);
                }

                const float fAx = fabsf(fU - .21f);
                const float fEdge = hypotf(std::max(0.f, fAx - 3.23f), std::max(0.f, 3.765f - fV)) - 1;

                return std::max(fEdge, (fAx * .98f + fV - 8.065f) * .714f);
            });
    }
};
