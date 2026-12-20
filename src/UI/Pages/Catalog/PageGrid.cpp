#include "UI/Menu/Menu.h"
#include "UI/Pages/Catalog/PageCatalog.h"

string CMenu::Prefix()
{
    return CPageCatalog::Mark()->Prefix(
        iPage,
        iPage <= Legit ? string_view(pConfig->EditText("weapon", "Global")) : string_view{},
        iPage == Players ? pConfig->oUi.EditNumber("side") : 0);
}

void CMenu::PageGrid()
{
    const auto pItems = CItems::Mark(*this);
    const auto &oLayout = CPageCatalog::Mark()->Layout(iPage, iPage == Players && pConfig->oUi.EditNumber("side") != 0);

    if (iPage == Players)
        PlayerView(false);

    float fTop = 106;

    if (iPage == Misc)
        fTop -= pItems->Scroller("misc", {225, 82, 762, 670}, 690);

    const CItems::CClipScope oContent(*pItems, {214, 70, 786, 691});

    // Preserve fractional glyph bearings within the grid only.
    const CScopedValue oTextFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);
    const auto sPrefix = Prefix();
    const float fWidth = iPage == Misc ? 363.f : 372.f;

    pItems->DrawColumn({227, fTop, fWidth, 0}, oLayout.vLeft, sPrefix);
    pItems->DrawColumn({227 + fWidth + 14, fTop, fWidth, 0}, oLayout.vRight, sPrefix);
}
