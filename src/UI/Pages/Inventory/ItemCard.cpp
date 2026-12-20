#include "UI/Pages/Inventory/ItemData.h"
#include "UI/Menu/Menu.h"
#include "imgui_internal.h"

void CMenu::ItemCard()
{
    const auto vPreviousOrigin = vOrigin;
    const float fPreviousAlpha = fAlpha;

    auto fnBeginCard = [&](float fWidth, float fHeight, float fOpacity)
    {
        rcHintRegion = oItems.HintBounds(rcHintBox, fWidth, fHeight);
        vOrigin.x += rcHintRegion.fX;
        vOrigin.y += rcHintRegion.fY;
        fAlpha *= fOpacity;

        SBox rcBox{0, 0, fWidth, fHeight};

        oItems.Shadow(rcBox, 12, CColor::Rgb(0, 158), 16);
        pGraphics->Blur(pDraw, oItems.Pos(0, 0), oItems.Pos(fWidth, fHeight), 12 * fScale, fAlpha);
        oItems.Panel(rcBox, 12, CColor::Themed(CColor::Rgb(0x15141d, 245), CColor::Rgb(0xf5f5f7, 247)));
    };

    auto fnEndCard = [&]()
    {
        vOrigin = vPreviousOrigin;
        fAlpha = fPreviousAlpha;
    };

    const bool bBlocked = bUsed || !vPopups.empty() || ImGui::IsMouseDown(0) || ImGui::IsMouseDown(1);

    if (sHint.starts_with("ESP/") && !bBlocked)
    {
        iCard = -1;
        fCardAlpha = 0;

        if (ImGui::GetCurrentContext()->MouseStationaryTimer < .22f)
            return;

        const auto vLines = CControls::Mark()->Split(string_view(sHint).substr(4), '\n');

        if (vLines.empty())
            return;

        float fWidth = std::max(261.f, 26 + ceilf(oItems.Width(vLines.front(), 22, pBold)));

        for (size_t nIndex = 1; nIndex < vLines.size(); ++nIndex)
            fWidth = std::max(fWidth, 26 + ceilf(oItems.Width(vLines[nIndex], 22)));

        fnBeginCard(fWidth, 50 + 23.f * (vLines.size() - 1), 1);
        oItems.Text(13, 22, vLines.front(), CTheme::clrWhite, 22, 0, pBold);

        for (size_t nIndex = 1; nIndex < vLines.size(); ++nIndex)
            oItems.Text(13, 49 + 23.f * (nIndex - 1), vLines[nIndex], CTheme::clrInk, 22);

        fnEndCard();

        return;
    }

    if (iHovered < 0 || bBlocked || bSearch)
    {
        iCard = -1;
        fCardAlpha = 0;

        return;
    }

    if (iCard != iHovered || iCardSkin != iHoverSkin)
    {
        fCardDelay = fTime + .12f;
        fCardAlpha = 0;
        iCard = iHovered;
        iCardSkin = iHoverSkin;
    }

    if (fTime < fCardDelay)
        return;

    fCardAlpha = std::min(1.f, fCardAlpha + fDelta * 10);

    const auto &oFinish = pCatalog->vItems[iCard][iCardSkin];
    const bool bPainted = iCardSkin > 0 && iCard < 86;
    const bool bCollectible = iCard == 86 || iCard == 87;
    const bool bSwatch = eOverlay == Skins;

    if (bCollectible)
    {
        // The collectible caption mixes semibold Latin and the regular CJK fallback.
        const auto &sName = oFinish.sName;

        auto fnCaption = [&](bool bPaint, float fCaptionScale)
        {
            float fWidth = 0;
            const char *pszStart = sName.data(), *pszEnd = pszStart + sName.size();

            while (pszStart < pszEnd)
            {
                bool bLatin = static_cast<unsigned char>(*pszStart) < 128;
                auto pszNext = pszStart + 1;

                while (pszNext < pszEnd && (static_cast<unsigned char>(*pszNext) < 128) == bLatin)
                    ++pszNext;

                auto pRunFont = bLatin ? pBold : pFont;
                float fSize = (bLatin ? 22.25f : 23.25f) * fCaptionScale;

                if (bPaint)
                {
                    auto vPos = oItems.Pos(12 + fWidth, 23 - fSize * .5f);

                    pDraw->AddText(
                        pRunFont,
                        fSize * fScale,
                        vPos,
                        CColor::Alpha(CItemData::Rarity(oFinish.iRank), fAlpha),
                        pszStart,
                        pszNext);
                }

                fWidth += pRunFont->CalcTextSizeA(fSize * fScale, FLT_MAX, 0, pszStart, pszNext).x / fScale;
                pszStart = pszNext;
            }

            return fWidth;
        };

        float fWidth = fnCaption(false, 1.f);
        float fAvailable = std::max(1.f, vPopupLimit.x + vOrigin.x - 38);
        float fFitScale = std::min(1.f, fAvailable / std::max(1.f, fWidth));

        fnBeginCard(roundf(fWidth * fFitScale) + 24, 46, fCardAlpha);
        fnCaption(true, fFitScale);
        fnEndCard();

        return;
    }

    auto sKey = ItemKey(iCard);
    auto sTitle = bSwatch ? oFinish.sName : ItemName(iCard);

    if (!bSwatch)
    {
        if (iCardSkin && oFinish.sName != "No Skin")
            sTitle += " | " + oFinish.sName;

        if (iCard == 22 || (iCard >= 56 && iCard <= 76))
            sTitle = "★ " + sTitle;
    }

    auto sSubtitle = CItemData::Subtitle(oFinish);

    auto fnResource = [&](const string &sName) -> string
    {
        auto itEntry = pCatalog->mFiles.find(sName);

        if (itEntry == pCatalog->mFiles.end())
            return {};

        return string((char *)itEntry->second.data(), itEntry->second.size());
    };

    auto vParagraphs = CControls::Mark()->Split(fnResource("about/" + oFinish.sKey), '\t');
    bool bEmblem = !oFinish.sEmblem.empty() && oFinish.sEmblem != "-";
    bool bAgent = CCatalog::Agent(iCard) && iCard != 24 && iCard != 34;
    bool bRanked = bPainted || bAgent;
    int iRank = bAgent ? 5 : clamp(oFinish.iRank, 0, 6);
    Color clrTone = bRanked ? CItemData::Rarity(iRank) : CTheme::clrWhite;

    if (bRanked)
        clrTone = CColor::Mix(clrTone, CColor::Rgb(0x141626), .34f * CTheme::fThemeLevel);

    bool bCompact = !bRanked && iCardSkin == 0 && iCard < 86;

    if (bCompact)
    {
        float fPixels = pFont->CalcTextSizeA(22 * fScale, FLT_MAX, 0, sTitle.c_str()).x;
        float fWidth = std::max(60.f, ceilf(fPixels / fScale) + 32);

        fnBeginCard(fWidth, 46, fCardAlpha);
        oItems.Literal(fWidth * .5f, 23, sTitle, CTheme::clrWhite, 22, .5f, pFont);
        fnEndCard();

        return;
    }

    float fWidth = !bSwatch && bEmblem ? clamp(oItems.Width(sSubtitle, 21.5f) + 240, 384.f, 399.f) : 384.f;
    float fLineHeight = 25, fBodyWidth = fWidth - 24;
    auto fnHeight = [&](const string &sText, float fSize, float fWrapWidth)
    {
        return ceilf(pFont->CalcTextSizeA(fSize * fScale, FLT_MAX, fWrapWidth * fScale, sText.c_str()).y / fScale);
    };

    float fLeft = bEmblem ? 88.f : 12.f, fSpace = fWidth - fLeft - 10;
    float fTitleHeight = fnHeight(sTitle, 23, fSpace), fSubtitleHeight = sSubtitle.empty() ? 0 : fnHeight(sSubtitle, 22.8f, fSpace);
    float fHeaderHeight = std::max(bEmblem ? 74.f : 46.f, 22 + fTitleHeight + fSubtitleHeight);
    float fDetailsHeight = bSwatch ? 11.f : bRanked ? 11 + fLineHeight : 0.f;

    if (bPainted && !bSwatch)
        fDetailsHeight += fLineHeight * 3;

    float fCardHeight = fHeaderHeight + fDetailsHeight;

    for (auto &sParagraph : vParagraphs)
        fCardHeight += fnHeight(sParagraph, 23.f, fBodyWidth) + 2.5f;

    if (fCardHeight > fHeaderHeight)
        fCardHeight += 10;

    if (bPainted && vParagraphs.size() > 1)
        fCardHeight = std::max(fCardHeight, bSwatch ? 170.f : bEmblem ? 270.f : 264.f);

    fnBeginCard(fWidth, fCardHeight, fCardAlpha);

    if (bEmblem)
        Artwork(oFinish.sEmblem, {19, (fHeaderHeight - 52) / 2, 52, 52});

    auto fnWrapped = [&](float fPositionX, float fPositionY, const string &sValue, float fSize, Color clrText, float fWrapWidth)
    {
        auto vAt = oItems.Pos(fPositionX, fPositionY);

        pDraw->AddText(pFont, fSize * fScale, vAt, CColor::Alpha(clrText, fAlpha), sValue.c_str(), nullptr, fWrapWidth * fScale);
    };

    float fTextY = (fHeaderHeight - fTitleHeight - fSubtitleHeight) / 2;

    fnWrapped(fLeft, fTextY - 1, sTitle, 23, clrTone, fSpace);

    if (!sSubtitle.empty())
        fnWrapped(fLeft, fTextY + fTitleHeight + 2, sSubtitle, 22.8f, CTheme::clrInk, fSpace);

    if (fCardHeight > fHeaderHeight)
        oItems.Rule(11, fHeaderHeight, fWidth - 22);

    fTextY = fHeaderHeight + 11;

    auto fnRow = [&](string sLabel, string sValue, Color clrValue)
    {
        oItems.Text(12, fTextY + 9, sLabel, CTheme::clrInk, 22.5f);
        oItems.Text(99, fTextY + 9, sValue, clrValue, 22.5f);
        fTextY += fLineHeight;
    };

    if (bRanked && !bSwatch)
        fnRow("稀有度:", CItemData::arrRarityNames[iRank], clrTone);

    if (bPainted && !bSwatch)
    {
        int iWear = clamp(Effective(sKey + "Wear"), 0, 100);

        fnRow("外观:", CItemData::arrWearNames[CItemData::WearIndex(iWear)], CTheme::clrInk);
        fnRow("磨损率:", format("{:.9f}", iWear ? iWear * .01 : .001), CTheme::clrInk);
        fnRow("图案模板:", to_string(Effective(sKey + "Seed")), CTheme::clrInk);
    }

    for (auto &sParagraph : vParagraphs)
    {
        fnWrapped(12, fTextY, sParagraph, 23, CTheme::clrInk, fBodyWidth);
        fTextY += fnHeight(sParagraph, 23.f, fBodyWidth) + 2.5f;
    }

    fnEndCard();
}
