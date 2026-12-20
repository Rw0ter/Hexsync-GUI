#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include <cctype>

CItems *CItems::Mark(CMenu &oMenu) noexcept
{
    return &oMenu.oItems;
}

shared_ptr<CItems> CItems::Mark()
{
    auto pOwner = CMenu::Mark();

    return {pOwner, Mark(*pOwner)};
}

float CItems::Animate(const string &sId, float fTarget, float fSpeed, float fInitial)
{
    float &fValue = oHost.mMotion.try_emplace(sId, fInitial).first->second;

    fValue = std::lerp(fValue, fTarget, 1 - expf(-fSpeed * oHost.fDelta));

    if (fabsf(fTarget - fValue) < .001f)
        fValue = fTarget;

    return fValue;
}

ImVec2 CItems::Pos(float fX, float fY) const
{
    return {(fX + oHost.vOrigin.x) * oHost.fScale, (fY + oHost.vOrigin.y) * oHost.fScale};
}

void CItems::Clip(SBox rcArea)
{
    ImGui::PushClipRect(Pos(rcArea.fX, rcArea.fY), Pos(rcArea.Right(), rcArea.Bottom()), true);
}

void CItems::EndClip()
{
    ImGui::PopClipRect();
}

void CItems::Fill(SBox rcArea, Color clrFill, float fRadius)
{
    if (rcArea.fWidth > 0 && rcArea.fHeight > 0)
        oHost.pDraw->AddRectFilled(
            Pos(rcArea.fX, rcArea.fY),
            Pos(rcArea.Right(), rcArea.Bottom()),
            CColor::Alpha(clrFill, oHost.fAlpha),
            fRadius * oHost.fScale);
}

void CItems::Border(SBox rcArea, float fRadius, Color clrStroke)
{
    oHost.pDraw->AddRect(
        Pos(rcArea.fX, rcArea.fY),
        Pos(rcArea.Right(), rcArea.Bottom()),
        CColor::Alpha(clrStroke, oHost.fAlpha),
        fRadius * oHost.fScale);
}

void CItems::Panel(SBox rcArea, float fRadius, Color clrBackground)
{
    Fill(rcArea, clrBackground, fRadius);
    Border(rcArea, fRadius);
}

void CItems::Shadow(SBox rcArea, float fRadius, Color clrShadow, int iWidth)
{
    for (int iOffset = iWidth; iOffset > 0; --iOffset)
    {
        auto rcBounds = rcArea.In(-float(iOffset));
        float fAlpha = oHost.fAlpha * expf(-4.f * iOffset * iOffset / (iWidth * iWidth)) * .48f;

        oHost.pDraw->AddRect(
            Pos(rcBounds.fX, rcBounds.fY),
            Pos(rcBounds.Right(), rcBounds.Bottom()),
            CColor::Alpha(clrShadow, fAlpha),
            oHost.fScale * (fRadius + iOffset),
            0,
            1.8f);
    }
}

void CItems::Dot(float fX, float fY, float fRadius, Color clrFill)
{
    oHost.pDraw->AddCircleFilled(Pos(fX, fY), fRadius * oHost.fScale, CColor::Alpha(clrFill, oHost.fAlpha), 32);
}

void CItems::Rule(float fX, float fY, float fWidth)
{
    Fill({fX, roundf(fY), fWidth, 1}, CTheme::clrLine);
}

void CItems::Gradient(SBox rcArea, Color clrStart, Color clrEnd, float fRadius, bool bVertical)
{
    auto iFirstVertex = oHost.pDraw->VtxBuffer.Size;

    Fill(rcArea, 0xffffffff, fRadius);

    for (int iVertex = iFirstVertex; iVertex < oHost.pDraw->VtxBuffer.Size; iVertex++)
    {
        auto &oVertex = oHost.pDraw->VtxBuffer[iVertex];
        auto vOrigin = Pos(rcArea.fX, rcArea.fY);
        float fProgress = bVertical ? (oVertex.pos.y - vOrigin.y) / (rcArea.fHeight * oHost.fScale)
                                    : (oVertex.pos.x - vOrigin.x) / (rcArea.fWidth * oHost.fScale);

        oVertex.col = CColor::Alpha(CColor::Mix(clrStart, clrEnd, clamp(fProgress, 0.f, 1.f)), float(oVertex.col >> 24) / 255);
    }
}

float CItems::Width(const string &sValue, float fSize, ImFont *pFont)
{
    const auto &sText = !bLiteral && oHost.Effective("$Language") ? CLanguage::Text(sValue) : sValue;

    if (pFont != oHost.pIcons && std::ranges::any_of(
                                     sText,
                                     [](unsigned char chValue)
                                     {
                                         return chValue >= 128;
                                     }))
        pFont = oHost.pFont;

    return (pFont ? pFont : oHost.pFont)->CalcTextSizeA(fSize * oHost.fScale, FLT_MAX, 0, sText.c_str()).x / oHost.fScale;
}

void CItems::Text(
    float fX, float fCenterY, const string &sValue, Color clrText, float fSize, float fAlign, ImFont *pFont, float fMax)
{
    const auto &sText = !bLiteral && oHost.Effective("$Language") ? CLanguage::Text(sValue) : sValue;

    if (pFont != oHost.pIcons && std::ranges::any_of(
                                     sText,
                                     [](unsigned char chValue)
                                     {
                                         return chValue >= 128;
                                     }))
        pFont = oHost.pFont;

    if (sText.empty())
        return;

    if (!pFont)
        pFont = oHost.pFont;

    float fWidth = Width(sText, fSize, pFont);
    float fLeft = fX - fAlign * (fMax > 0 ? std::min(fMax, fWidth) : fWidth);

    if (fMax > 0)
        Clip({fLeft, fCenterY - fSize, fMax, fSize * 2});

    auto vPos = Pos(fLeft, fCenterY - fSize * .5f);

    if (!(oHost.pDraw->Flags & ImDrawListFlags_TextNoPixelSnap))
    {
        vPos.x = roundf(vPos.x);
        vPos.y = roundf(vPos.y);
    }

    oHost.pDraw->AddText(pFont, fSize * oHost.fScale, vPos, CColor::Alpha(clrText, oHost.fAlpha), sText.c_str());

    if (fMax > 0)
        EndClip();
}

// Both surfaces use the same HX outline. Layer offsets are in the mark's
// logical coordinate space, so the antialias fringe stays one device pixel.
void CItems::DrawMark(ImVec2 vCenter, float fScale, bool bWatermark)
{
    if (fScale <= 0 || oHost.fAlpha <= 0)
        return;

    struct SPoint
    {
        float fX, fY;
    };

    constexpr SPoint arrOutlineH[] = {
        {0, 0},
        {3.25f, 0},
        {3.25f, 5.25f},
        {8, 5.25f},
        {8, 0},
        {11.25f, 0},
        {11.25f, 13.5f},
        {8, 13.5f},
        {8, 8.25f},
        {3.25f, 8.25f},
        {3.25f, 13.5f},
        {0, 13.5f}
    };

    constexpr SPoint arrOutlineX[] = {
        {12.15f, 0},
        {16.05f, 0},
        {18.7f, 4.1f},
        {21.25f, 0},
        {25.1f, 0},
        {20.65f, 6.5f},
        {25.35f, 13.5f},
        {21.3f, 13.5f},
        {18.55f, 9.05f},
        {15.75f, 13.5f},
        {11.8f, 13.5f},
        {16.6f, 6.5f}
    };

    auto fnLayer = [&](float fOffsetX, float fOffsetY, Color clrLayer)
    {
        const auto vOrigin = ImVec2(vCenter.x + (fOffsetX - 12.675f) * fScale, vCenter.y + (fOffsetY - 6.75f) * fScale);

        for (auto pOutline : {arrOutlineH, arrOutlineX})
        {
            ImVec2 arrVertices[std::size(arrOutlineH)];

            for (size_t nIndex = 0; nIndex < std::size(arrOutlineH); ++nIndex)
                arrVertices[nIndex] = {vOrigin.x + pOutline[nIndex].fX * fScale, vOrigin.y + pOutline[nIndex].fY * fScale};

            oHost.pDraw->AddConcavePolyFilled(arrVertices, IM_ARRAYSIZE(arrVertices), CColor::Alpha(clrLayer, oHost.fAlpha));
        }
    };

    if (bWatermark)
    {
        fnLayer(.95f, 1.2f, CColor::Rgb(0x797eaf, 162));
        fnLayer(.55f, .65f, CColor::Rgb(0xc1bdeb));
        fnLayer(-.45f, -.42f, CColor::Rgb(0xf6f5ff));
    }
    else
    {
        fnLayer(-1.55f, -.95f, CColor::Rgb(0x016ca6, 205));
        fnLayer(-.68f, -.65f, CColor::Rgb(0x059ff1));
        fnLayer(.25f, -.12f, CColor::Rgb(0x33b1f1));
        fnLayer(.95f, .42f, CColor::Rgb(0xffffff));
    }
}

void CItems::Monogram(float fX, float fY)
{
    DrawMark(Pos(fX, fY), oHost.fScale, false);
}

void CItems::Monogram(float fX, float fY, float fWatermarkScale)
{
    DrawMark(Pos(fX, fY), oHost.fScale * fWatermarkScale, true);
}

void CItems::Icon(float fX, float fCenterY, int iGlyph, Color clrTint, float fSize)
{
    char szUtf8Glyph[] = {char(0xe0 | (iGlyph >> 12)), char(0x80 | ((iGlyph >> 6) & 63)), char(0x80 | (iGlyph & 63)), 0};

    Text(fX, fCenterY, szUtf8Glyph, clrTint, fSize, .5f, oHost.pIcons);
}

void CItems::Picture(const string &sKey, SBox rcArea, Color clrTint)
{
    if (auto hTexture = oHost.pGraphics->Image(sKey))
        oHost.pDraw->AddImage(
            hTexture,
            Pos(rcArea.fX, rcArea.fY),
            Pos(rcArea.Right(), rcArea.Bottom()),
            {0, 0},
            {1, 1},
            CColor::Alpha(clrTint, oHost.fAlpha));
}
