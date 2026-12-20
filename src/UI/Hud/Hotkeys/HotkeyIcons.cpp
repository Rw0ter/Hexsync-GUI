#include "UI/Hud/Hotkeys/HotkeyIcons.h"

void CItems::HotkeysGlyph(float fLeft, float fCenterY, float fHudScale, Color clrMarker)
{
    // Round the branch ends and keep the narrow connecting line on a
    // fractional center. All three strokes share the same right edge.
    CHudSymbol::Outline(
        *this,
        fLeft + 8 * fHudScale,
        fCenterY,
        clrMarker,
        8.5f,
        8.5f,
        [](float fX, float fY)
        {
            fX += 8;

            constexpr float fSpine = 1.52f, fTurn = 1.06f, fLow = 3.94f, fHigh = -1.09f;
            const float fTrunk = hypotf(fX - fSpine, fY - clamp(fY, -6.22f, fLow - fTurn)) - .75f;
            const float fHead = CHudSymbol::Rounded(fabsf(fX - fSpine) - 1.55f, fabsf(fY + 6.22f) - 1.76f, 1.4f);

            // The lower branch turns through a quarter circle before the last node.
            const float fU = fX - fSpine - fTurn, fV = fY - fLow + fTurn;
            const float fBend = fU < 0 && fV > 0 ? fabsf(hypotf(fU, fV) - fTurn) - .75f : 1.f;
            const bool bLower = fY > 1.5f;
            const float fNode = CHudSymbol::Rounded(fabsf(fX - 5.56f) - 1.56f, fabsf(fY - (bLower ? 4.06f : fHigh)) - 1.54f, 1.22f);
            const float fBranch = hypotf(fX - clamp(fX, bLower ? fSpine + fTurn : fSpine, 5.56f), fY - (bLower ? fLow : fHigh)) -
                                  (bLower ? .84f : .9f);
            const bool bFirst = fY < -3.5f;
            const float fBarY = bFirst ? -6.03f : (bLower ? fLow : fHigh);
            const float fBar =
                CHudSymbol::Rounded(std::max((bFirst ? 5.25f : 9.27f) - fX, fX - 16.02f), fabsf(fY - fBarY) - .99f, .69f);

            return std::min({fTrunk, fHead, fBend, fNode, fBranch, fBar});
        },
        fHudScale);
}
