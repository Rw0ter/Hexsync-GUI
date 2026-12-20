#include "UI/Motion/Entrance.h"
#include "UI/Menu/Menu.h"

// Each band shares a circular corner centre with the toast. Using vertex alpha
// across the bands keeps the rim continuous at fractional scales.
void CMenu::DrawToastGlow(SBox rcArea, float fRadius, const CEntrance::SFrame &oFrame)
{
    struct SBand
    {
        float fDistance, fOpacity;
    };

    // Positive distances extend outside the panel. The inside falls off faster.
    constexpr SBand arrBands[] = {
        {-10, 0},
        {-7, .035f},
        {-5, .10f},
        {-3, .19f},
        {-1, .27f},
        {0, .32f},
        {.75f, .59f},
        {4, .54f},
        {8, .38f},
        {12, .19f},
        {17, .045f},
        {22, 0}
    };

    constexpr int iCount = int(std::size(arrBands));
    constexpr int iArc = 16, iPoints = 4 * (iArc + 1);

    const ImVec2 vCentres[] = {
        {rcArea.Right() - fRadius, rcArea.fY + fRadius},
        {rcArea.Right() - fRadius, rcArea.Bottom() - fRadius},
        {rcArea.fX + fRadius, rcArea.Bottom() - fRadius},
        {rcArea.fX + fRadius, rcArea.fY + fRadius}
    };

    const auto vUV = ImGui::GetFontTexUvWhitePixel();
    const float fDirX = cosf(oFrame.fGlowAngle), fDirY = sinf(oFrame.fGlowAngle);
    const float fAmbient = oFrame.Compact() ? .58f : .66f;

    pDraw->PrimReserve(iPoints * (iCount - 1) * 6, iPoints * iCount);

    const auto uBase = pDraw->_VtxCurrentIdx;

    for (int iIndex = 0; iIndex < iPoints; ++iIndex)
    {
        const int iCorner = iIndex / (iArc + 1), iStep = iIndex % (iArc + 1);
        const float fTheta = (iCorner - 1 + float(iStep) / iArc) * 1.57079633f;
        const float fNx = cosf(fTheta), fNy = sinf(fTheta);
        const float fCurrentX = vCentres[iCorner].x + fRadius * fNx, fCurrentY = vCentres[iCorner].y + fRadius * fNy;

        // The recorded blue-minus-red contrast varies by about 16 levels
        // on the outer edges. The inner bevel stays nearly stationary.
        // Use the outward normal. The long top edge pulses in phase across
        // its width with a small, nearly constant left-to-right gradient.
        const float fLight = fNx * fDirX + fNy * fDirY;
        const float fGradient = fNy * fNy * (.10f * (fCurrentX - rcArea.Mid()) / rcArea.fWidth - .035f);
        const float fIntensity = fAlpha * (fAmbient + .35f * fLight + fGradient);
        const ImVec2 vPos = oItems.Pos(fCurrentX, fCurrentY);

        for (auto oBand : arrBands)
        {
            const float fDistance = oBand.fDistance * fScale;
            const Color clrTint = fDistance > 0 ? CColor::Rgb(0x929eff) : CColor::Rgb(0xb5bafd);

            pDraw->PrimWriteVtx(
                {vPos.x + fNx * fDistance, vPos.y + fNy * fDistance},
                vUV,
                CColor::Alpha(clrTint, oBand.fOpacity * (fDistance > 0 ? fIntensity : fAlpha)));
        }

        for (int iColumn = 0; iColumn < iCount - 1; ++iColumn)
        {
            const auto uStart = uBase + iIndex * iCount + iColumn, uValue = uBase + (iIndex + 1) % iPoints * iCount + iColumn;

            for (auto uOffset : {uStart, uStart + 1, uValue, uValue, uStart + 1, uValue + 1})
                pDraw->PrimWriteIdx(ImDrawIdx(uOffset));
        }
    }
}

void CMenu::DrawEntrance()
{
    const auto oFrame = CEntrance::Sample(fIntro);

    if (oFrame.fOpacity <= 0 || fAlpha <= 0 || fScale <= 0)
        return;

    const CStateRestore oRestore(vOrigin, fScale, fAlpha);
    const float fRoom = ImGui::GetIO().DisplaySize.x / fScale;

    fScale *= oFrame.fScale;
    fAlpha *= oFrame.fOpacity;
    vOrigin = {oFrame.Left(fRoom) / oFrame.fScale, oFrame.Top() / oFrame.fScale};

    // The compact shell was rounded independently of the 80% content grid.
    const SBox rcArea{0, 0, oFrame.Width() / oFrame.fScale, oFrame.Height() / oFrame.fScale};
    constexpr float fRadius = 29;

    pGraphics->Blur(pDraw, oItems.Pos(0, 0), oItems.Pos(rcArea.fWidth, rcArea.fHeight), fRadius * fScale, fAlpha);
    oItems.Gradient(rcArea, CColor::Rgb(0x24252e, 216), CColor::Rgb(0x39383b, 196), fRadius);
    DrawToastGlow(rcArea, fRadius, oFrame);
    oItems.Fill({28, 15, 52, 51}, CColor::Rgb(0x0e1522, 236), 14);
    {
        // The compact HX has two opaque layers. Correct their combined
        // coverage so the mark fades with the text instead of lingering.
        const CScopedValue oMarkAlpha(fAlpha, fAlpha / (1.f + .75f * fAlpha * (1.f - fAlpha)));

        oItems.Monogram(53.5f, 39.5f, .87f);
    }

    const bool bCompact = oFrame.Compact();

    oItems.Text(107.4f, 27, "hexsync", CColor::Rgb(0xc9cbcf), 23, 0, pBold);
    oItems.Text(
        107.4f,
        bCompact ? 52.f : 53.f,
        oFrame.iStep == 10 ? "Initialization complete" : "Initialization in progress",
        CColor::Rgb(0x888991),
        22.1f);
    oItems.Text(
        bCompact ? 357.f : 358.f,
        bCompact ? 26.f : 27.f,
        to_string(oFrame.iStep) + " of 10",
        CColor::Rgb(0x8d8e94),
        22,
        1,
        pBold);
}
