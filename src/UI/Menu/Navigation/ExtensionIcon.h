#pragma once

#include "UI/Core/Types.h"
#include "imgui_internal.h"

class CNavigationIcons
{
  public:
    static void Extension(ImDrawList *pDraw, ImVec2 vOrigin, float fScale, Color clrTint)
    {
        for (int iPiece = 0; iPiece < 4; ++iPiece)
        {
            auto fnPoint = [&](float fX, float fY)
            {
                ImVec2 vPos;

                switch (iPiece)
                {
                case 0:
                    vPos = {fX, fY + 2};
                    break;
                case 1:
                    vPos = {16 - fY, fX};
                    break;
                case 2:
                    vPos = {fX, fY + 9.5f};
                    break;
                default:
                    vPos = {7.5f + fY, 16 - fX};
                    break;
                }

                return ImVec2(vOrigin.x + fScale * vPos.x, vOrigin.y + fScale * vPos.y);
            };

            auto fnLine = [&](float fX, float fY)
            {
                pDraw->PathLineTo(fnPoint(fX, fY));
            };

            auto fnBend = [&](float fX, float fY, float fEndX, float fEndY)
            {
                pDraw->PathBezierQuadraticCurveTo(fnPoint(fX, fY), fnPoint(fEndX, fEndY), 3);
            };

            if (iPiece < 2)
            {
                fnLine(6, 0);
                fnBend(6.5f, 0, 6.5f, .5f);
                fnLine(6.5f, 1.6f);
                fnBend(6.5f, 2, 7, 2);
                fnBend(8, 2, 8, 3);
                fnBend(8, 4, 7, 4);
                fnBend(6.5f, 4, 6.5f, 4.4f);
                fnLine(6.5f, 6);
                fnBend(6.5f, 6.5f, 6, 6.5f);
                fnLine(5, 6.5f);
                fnBend(4.5f, 6.5f, 4.5f, 6);
                fnLine(4.5f, 5.5f);
                fnBend(4.5f, 4.5f, 3.5f, 4.5f);
                fnBend(2.5f, 4.5f, 2.5f, 5.5f);
                fnLine(2.5f, 6);
                fnBend(2.5f, 6.5f, 2, 6.5f);
                fnLine(.5f, 6.5f);
                fnBend(0, 6.5f, 0, 6);
                fnLine(0, 2);
                fnBend(0, 0, 2, 0);
            }
            else
            {
                fnLine(6, 0);
                fnBend(6.5f, 0, 6.5f, .5f);
                fnLine(6.5f, 1.5f);
                fnBend(6.5f, 2, 6, 2);
                fnLine(5.5f, 2);
                fnBend(4.5f, 2, 4.5f, 3);
                fnBend(4.5f, 4, 5.5f, 4);
                fnLine(6, 4);
                fnBend(6.5f, 4, 6.5f, 4.5f);
                fnLine(6.5f, 6);
                fnBend(6.5f, 6.5f, 6, 6.5f);
                fnLine(2, 6.5f);
                fnBend(0, 6.5f, 0, 4.5f);
                fnLine(0, .5f);
                fnBend(0, 0, .5f, 0);
            }

            pDraw->PathFillConcave(clrTint);
        }
    }

    static void Misc(ImDrawList *pDraw, ImVec2 vCenter, float fScale, Color clrTint)
    {
        const float fUnit = 1.25f * fScale;
        const float fX0 = floorf(vCenter.x - 5.5f * fUnit), fX1 = ceilf(vCenter.x + 5.5f * fUnit);
        const float fY0 = floorf(vCenter.y - 6 * fUnit), fY1 = ceilf(vCenter.y + 6 * fUnit);
        auto fnDistance = [](float fX, float fY)
        {
            return sqrtf(fX * fX + fY * fY);
        };

        for (float fPy = fY0; fPy < fY1; ++fPy)
        {
            float fY = (fPy + .5f - vCenter.y) / fUnit;
            float fTrack = fabsf(fY) - 2;
            float fKnob = fY < 0 ? -1.5f : 1.5f;

            for (float fPx = fX0; fPx < fX1; ++fPx)
            {
                float fX = (fPx + .5f - vCenter.x) / fUnit;
                float fOuter = 2 - fnDistance(std::max(0.f, fabsf(fX) - 3.5f), std::max(0.f, fabsf(fY) - 4));
                float fRail = fnDistance(std::max(0.f, fabsf(fX) - 2.5f), fTrack) - 1;
                float fThumb = fnDistance(fX - fKnob, std::max(0.f, fabsf(fTrack) - 1)) - 1;
                float fAlpha = std::min({fOuter, fRail, fThumb}) * fUnit + .5f;

                if (fAlpha > 0)
                    pDraw->AddRectFilled({fPx, fPy}, {fPx + 1, fPy + 1}, CColor::Alpha(clrTint, fAlpha));
            }
        }
    }
};
