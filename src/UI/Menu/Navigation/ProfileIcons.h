#pragma once

#include "UI/Core/Types.h"
#include <algorithm>
#include <cmath>
#include <iterator>

class CProfileIcons
{
  public:
    static void Draw(ImDrawList *pDraw, ImVec2 vCenter, float fScale, Color clrInk, std::string_view sName)
    {
        if (!pDraw || fScale <= 0 || !(clrInk & IM_COL32_A_MASK))
            return;

        auto fnPaint = [&](float fX, float fY)
        {
            return ImVec2(vCenter.x + (fX - 8) * fScale, vCenter.y + (fY - 8) * fScale);
        };

        auto fnLine = [&](float fX, float fY)
        {
            pDraw->PathLineTo(fnPaint(fX, fY));
        };

        auto fnBend = [&](float fX, float fY, float fEndX, float fEndY)
        {
            pDraw->PathBezierQuadraticCurveTo(fnPaint(fX, fY), fnPaint(fEndX, fEndY), 4);
        };

        if (sName == "Menu Scale")
        {
            fnLine(3.25f, 1.05f);
            fnBend(4, .25f, 4.75f, 1.05f);
            fnLine(7.75f, 4.4f);
            fnBend(8.35f, 5.15f, 7.65f, 5.85f);
            fnBend(7, 6.5f, 6.2f, 5.8f);
            fnLine(5.15f, 4.65f);
            fnLine(5.15f, 14.2f);
            fnBend(5.15f, 15.4f, 4, 15.4f);
            fnBend(2.85f, 15.4f, 2.85f, 14.2f);
            fnLine(2.85f, 4.65f);
            fnLine(1.8f, 5.8f);
            fnBend(1, 6.5f, .35f, 5.85f);
            fnBend(-.35f, 5.15f, .25f, 4.4f);

            pDraw->PathFillConcave(clrInk);
            pDraw->AddRectFilled(fnPaint(9, 1), fnPaint(16, 8), clrInk, 1.1f * fScale);
            pDraw->AddRectFilled(fnPaint(9, 10), fnPaint(14, 15), clrInk, fScale);
        }
        else if (sName == "ESP Scale")
        {
            auto fnLetter = [&](float fX, float fY, float fWidth, float fHeight, float fWeight)
            {
                const float fLeft = fX + (fWidth - fWeight) * .5f, fRadius = fLeft + fWeight;

                fnLine(fX, fY);
                fnLine(fX + fWidth, fY);
                fnLine(fX + fWidth, fY + fWeight * 1.9f);
                fnLine(fX + fWidth - fWeight * .85f, fY + fWeight * 1.9f);
                fnLine(fX + fWidth - fWeight * .85f, fY + fWeight);
                fnLine(fRadius, fY + fWeight);
                fnLine(fRadius, fY + fHeight - fWeight);
                fnLine(fRadius + fWeight, fY + fHeight - fWeight);
                fnLine(fRadius + fWeight, fY + fHeight);
                fnLine(fLeft - fWeight, fY + fHeight);
                fnLine(fLeft - fWeight, fY + fHeight - fWeight);
                fnLine(fLeft, fY + fHeight - fWeight);
                fnLine(fLeft, fY + fWeight);
                fnLine(fX + fWeight * .85f, fY + fWeight);
                fnLine(fX + fWeight * .85f, fY + fWeight * 1.9f);
                fnLine(fX, fY + fWeight * 1.9f);

                pDraw->PathFillConcave(clrInk);
            };

            fnLetter(-3, .5f, 12, 14, 2);
            fnLetter(7, 6.5f, 10, 8, 1.8f);
        }
        else if (sName == "Windows Scale")
        {
            fnLine(6, 3.6f);
            fnLine(6, 2.8f);
            fnBend(6, 1, 7.8f, 1);
            fnLine(13.2f, 1);
            fnBend(15, 1, 15, 2.8f);
            fnLine(15, 8.2f);
            fnBend(15, 10, 13.2f, 10);
            fnLine(12.4f, 10);

            pDraw->PathStroke(clrInk, 0, 2 * fScale);
            pDraw->AddRectFilled(fnPaint(0, 5), fnPaint(11, 16), clrInk, 2.25f * fScale);
        }
        else if (sName == "Units")
        {
            // Split the ruler at a pixel boundary, leaving its triangular opening transparent.
            vCenter.x = std::round(vCenter.x);
            fnLine(0, 1.35f);
            fnBend(.15f, -.2f, 1.65f, .85f);

            auto fnNotch = [&](float fX, float fDepth)
            {
                fnLine(fX, fX - .8f);
                fnLine(fX - fDepth, fX - .8f + fDepth);
                fnLine(fX - fDepth + .8f, fX + fDepth);
                fnLine(fX + .8f, fX);
            };

            fnNotch(3.2f, 1.1f);
            fnNotch(5.85f, 1.65f);
            fnLine(8, 7.2f);
            fnLine(8, 11.45f);
            fnLine(4.2f, 7.65f);
            fnBend(3.55f, 7, 3.55f, 8);
            fnLine(3.55f, 11.85f);
            fnBend(3.55f, 12.5f, 4.2f, 12.5f);
            fnLine(8, 12.5f);
            fnLine(8, 16);
            fnLine(1.35f, 16);
            fnBend(0, 16, 0, 14.65f);

            pDraw->PathFillConcave(clrInk);
            fnLine(8, 7.2f);
            fnNotch(9.3f, 1.05f);
            fnNotch(11.95f, 1.65f);
            fnLine(15.25f, 14.45f);
            fnBend(16.45f, 15.95f, 14.7f, 16);
            fnLine(8, 16);
            fnLine(8, 12.5f);
            fnLine(8.45f, 12.5f);
            fnBend(9.05f, 12.5f, 8.6f, 12.05f);
            fnLine(8, 11.45f);

            pDraw->PathFillConcave(clrInk);
        }
        else if (sName == "Safe Mode")
        {
            // Align the shared edge between pixels so both cutouts reveal the actual background.
            vCenter.x = std::round(vCenter.x);

            ImVec2 vHalf[] = {
                fnPaint(8, 0),
                fnPaint(8, 3.7f),
                fnPaint(7.2f, 3.7f),
                fnPaint(6.8f, 4.1f),
                fnPaint(7, 8.4f),
                fnPaint(7.35f, 8.8f),
                fnPaint(8, 8.8f),
                fnPaint(8, 10),
                fnPaint(7.4f, 10.16f),
                fnPaint(6.96f, 10.6f),
                fnPaint(6.8f, 11.2f),
                fnPaint(6.96f, 11.8f),
                fnPaint(7.4f, 12.24f),
                fnPaint(8, 12.4f),
                fnPaint(8, 16),
                fnPaint(6.1f, 15.05f),
                fnPaint(4.4f, 13.8f),
                fnPaint(2.95f, 12.15f),
                fnPaint(1.8f, 10.05f),
                fnPaint(1.05f, 7.6f),
                fnPaint(.75f, 4.8f),
                fnPaint(.75f, 3.4f),
                fnPaint(1.05f, 2.85f),
                fnPaint(1.6f, 2.5f)
            };

            pDraw->AddConcavePolyFilled(vHalf, IM_ARRAYSIZE(vHalf), clrInk);

            for (auto &vValue : vHalf)
                vValue.x = 2 * vCenter.x - vValue.x;

            std::reverse(std::begin(vHalf), std::end(vHalf));
            pDraw->AddConcavePolyFilled(vHalf, IM_ARRAYSIZE(vHalf), clrInk);
        }
        else if (sName == "Synchronization")
        {
            fnLine(1, 5);
            fnLine(1, 3.4f);
            fnBend(1, 2, 2.4f, 2);
            fnLine(13.6f, 2);
            fnBend(15, 2, 15, 3.4f);
            fnLine(15, 12.1f);
            fnBend(15, 13.5f, 13.6f, 13.5f);
            fnLine(10.25f, 13.5f);

            pDraw->PathStroke(clrInk, 0, 2 * fScale);

            const auto vOrigin = fnPaint(0, 15);

            for (float fCurrentRadius : {2.f, 5.f, 8.f})
            {
                pDraw->PathArcTo(vOrigin, fCurrentRadius * fScale, -1.57079633f, 0, 12);
                pDraw->PathStroke(clrInk, 0, 1.7f * fScale);
            }
        }
        else if (sName == "Developer Mode")
        {
            const auto vMiddle = vCenter;

            for (float fSide : {-1.f, 1.f})
            {
                vCenter.x = vMiddle.x - fSide * fScale;

                // Rotate the second outline by 180 degrees to keep clockwise winding.
                auto fnMirrorPoint = [&](float fX, float fY)
                {
                    return fnPaint(8 + fSide * (fX - 8), 8 + fSide * (fY - 8));
                };

                auto fnCurve = [&](float fControlX1, float fControlY1, float fControlX2, float fControlY2, float fX, float fY)
                {
                    pDraw->PathBezierCubicCurveTo(
                        fnMirrorPoint(fControlX1, fControlY1),
                        fnMirrorPoint(fControlX2, fControlY2),
                        fnMirrorPoint(fX, fY),
                        6);
                };

                pDraw->PathLineTo(fnMirrorPoint(6.25f, 0));
                pDraw->PathLineTo(fnMirrorPoint(6.25f, 2.15f));
                fnCurve(4.8f, 2.15f, 4.6f, 2.7f, 4.6f, 4.5f);
                fnCurve(4.6f, 6.3f, 4.3f, 7.3f, 3, 8);
                fnCurve(4.3f, 8.7f, 4.6f, 9.7f, 4.6f, 11.5f);
                fnCurve(4.6f, 13.3f, 4.8f, 13.85f, 6.25f, 13.85f);

                pDraw->PathLineTo(fnMirrorPoint(6.25f, 16));
                fnCurve(2.8f, 16, 2.3f, 14.5f, 2.3f, 11.7f);
                fnCurve(2.3f, 9.6f, 1.9f, 9.1f, .25f, 9);
                pDraw->PathLineTo(fnMirrorPoint(.25f, 7));

                fnCurve(1.9f, 6.9f, 2.3f, 6.4f, 2.3f, 4.3f);
                fnCurve(2.3f, 1.7f, 2.7f, .2f, 5.65f, .02f);
                pDraw->PathFillConcave(clrInk);
            }
        }
    }
};
