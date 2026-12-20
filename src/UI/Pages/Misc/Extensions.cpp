#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include <iterator>

void CMenu::ExtensionsView()
{
    const CScopedValue oTextFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);
    const Color clrLabel = CColor::Mix(CTheme::clrInk, CTheme::clrWhite, .2f);
    constexpr float fSize = 22.13f;

    fHeaderEnd = 939; // Keep the toolbar out of the title-bar drag region.
    oItems.Text(15.46f, 27.82f, "Manage Extensions", CColor::Mix(CTheme::clrInk, CTheme::clrWhite, .68f), 31.49f, 0, pMedium);

    constexpr SBox rcMarket{704, 14, 101, 36}, rcDocs{816, 14, 118, 36}, rcClose{944, 14, 36, 36};

    for (SBox rcArea : {rcMarket, rcDocs, rcClose})
        if (oItems.Hover(rcArea))
            oItems.Fill(rcArea, CMenuStyle::Hover(), 9);

    const Color clrMarketInk = oItems.Hover(rcMarket) ? CTheme::clrWhite : CTheme::clrMuted;

    oItems.Icon(723, 28.65f, 0xf290, clrMarketInk, 16.17f);
    oItems.Text(738.85f, 29, "Market", clrMarketInk, fSize);
    oItems.Icon(835.5f, 28.1f, 0xf518, CTheme::clrWhite, 14.07f);
    oItems.Text(852.85f, 29, "API Docs", clrLabel, 22.83f);
    oItems.Icon(961.9f, 30.25f, 0xf00d, clrLabel, 13.2f);

    if (oItems.Click(rcMarket))
        Toast("Market is unavailable offline");

    if (oItems.Click(rcDocs))
        Toast("API Docs are unavailable offline");

    if (oItems.Click(rcClose))
    {
        Go(Rage, true);

        return;
    }

    constexpr SBox rcSearch{13, 66, 967.5f, 44};

    // Both themes keep dark translucent controls on the extensions sheet.
    oItems.Fill(rcSearch, CColor::Rgb(0x181c26, 110), 10);
    oItems.Icon(35.25f, 84.6f, 0xf002, CTheme::clrMuted, 13.1f);

    const bool bFocusSearch = oItems.Click({rcSearch.fX, rcSearch.fY, 39, rcSearch.fHeight}) || bFocus;

    bFocus = bSearch = false;
    oItems.Input(
        {rcSearch.fX + 39, rcSearch.fY, rcSearch.fWidth - 39, rcSearch.fHeight},
        "extensions/filter",
        sExtensionsFilter,
        "",
        bFocusSearch);

    if (sExtensionsFilter.empty())
        oItems.Text(60.8f, 87.8f, "Search", CTheme::clrDim, fSize);

    struct SFilter
    {
        SBox rcBox;
        const char *pszText;
        float fTextX;
        int iGlyph = 0;
        Color clrTint = 0;
    };

    auto fnRow = [&](int &iSelected, const SFilter(&arrChoices)[3])
    {
        for (int iIndex = 0; iIndex < std::ssize(arrChoices); ++iIndex)
            if (oItems.Click(arrChoices[iIndex].rcBox))
                iSelected = iIndex;

        for (int iIndex = 0; iIndex < std::ssize(arrChoices); ++iIndex)
        {
            const auto &[rcBox, pszText, fTextX, iGlyph, clrTint] = arrChoices[iIndex];

            if (iIndex == iSelected || oItems.Hover(rcBox))
                oItems.Fill(rcBox, CColor::Rgb(0x2d333b, iIndex == iSelected ? 108 : 64), 10.5f);

            if (iGlyph)
                oItems.Icon(rcBox.fX + 16, rcBox.Cy() - .65f, iGlyph, clrTint, 13.2f);

            oItems.Text(fTextX, rcBox.Cy() + .1f, pszText, clrLabel, fSize, iGlyph ? 0.f : .5f);
        }
    };

    fnRow(
        iExtensionsState,
        {{{15.5f, 117, 47.5f, 36.5f}, "All", 40},
            {{71.75f, 117, 77.5f, 36.5f}, "Active", 110.1f},
            {{157.5f, 117, 90, 36.5f}, "Expired", 202.5f}});
    fnRow(
        iExtensionsVisibility,
        {{{15.5f, 162, 47.5f, 36.5f}, "All", 40},
            {{70.5f, 162, 115.25f, 36.5f}, "Favorites", 105.1f, 0xf005, CColor::Rgb(0xc29c62)},
            {{202.5f, 162, 100, 36.5f}, "Hidden", 235.9f, 0xf070, CTheme::clrMuted}});

    oItems.Text(15.8f, 222, "INSTALLED", CTheme::clrDim, 16.84f);
    oItems.Text(12.25f, 244, "No matching extensions", clrLabel, 22.38f);
}
