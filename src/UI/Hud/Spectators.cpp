#include "UI/Menu/Menu.h"
#include "UI/Hud/HudAppearance.h"
#include "UI/Motion/HudTransitions.h"

struct CMenu::SSpectatorHud
{
    struct SRow
    {
        SSpectator oItem;
        CHudCubicFade oFade;
        float fProgress = 0;
        bool bPresent = true;
    };

    vector<SRow> vRows;
};

void CMenu::SetSpectators(vector<SSpectator> vEntries)
{
    if (!pSpectatorHud)
        pSpectatorHud = std::make_shared<SSpectatorHud>();

    auto &vRows = pSpectatorHud->vRows;

    for (auto &oRow : vRows)
        oRow.bPresent = false;

    for (auto &oEntry : vEntries)
    {
        if (oEntry.sName.empty())
            continue;

        auto itRow = std::ranges::find_if(
            vRows,
            [&](const auto &oRow)
            {
                return !oRow.bPresent && oRow.oItem.sName == oEntry.sName;
            });

        if (itRow == vRows.end())
            vRows.push_back({std::move(oEntry), {}});
        else
        {
            itRow->oItem = std::move(oEntry);
            itRow->bPresent = true;
        }
    }
}

void CMenu::DrawSpectators(float fHudScale)
{
    const auto oTitle = CHudTitle::Measure(fHudScale);
    const float fUnit = 1.25f * fHudScale;
    const float fStep = oTitle.fSize + 14 * fUnit;
    float fHeight = fStep;

    if (pSpectatorHud)
    {
        auto &vRows = pSpectatorHud->vRows;
        const double dNow = ImGui::GetTime();

        for (auto &oRow : vRows)
        {
            oRow.fProgress = oRow.oFade.Update(oRow.bPresent, dNow);
            fHeight += fStep * oRow.fProgress;
        }

        std::erase_if(
            vRows,
            [](const auto &oRow)
            {
                return !oRow.bPresent && oRow.fProgress <= 0;
            });
    }

    if (bHidden && (!pSpectatorHud || pSpectatorHud->vRows.empty()))
        return;

    const auto rcHeader = HudPosition(
        "spectators",
        {vPopupLimit.x - 152 * fHudScale, (vPopupLimit.y - fHeight) * .5f, 139 * fHudScale, oTitle.fHeight});

    HudTitle(rcHeader, EHudHeading::Spectators, fHudScale, CTheme::clrAccent, 16, CHudTitle::Background());

    if (!pSpectatorHud)
        return;

    const CScopedValue oLiteral(oItems.bLiteral, true);
    const float fRowHeight = oTitle.fSize + 6 * fUnit;
    const bool bLeft = rcHeader.Mid() < .5f * vPopupLimit.x;
    float fTop = rcHeader.fY + fStep;

    for (const auto &oRow : pSpectatorHud->vRows)
    {
        if (oRow.fProgress <= 0)
            continue;

        const CScopedValue oOpacity(fAlpha, fAlpha * oRow.fProgress);
        const auto &oItem = oRow.oItem;
        const float fWidth = std::min(
            vPopupLimit.x - 3 * fUnit,
            std::floor(oItems.Width(oItem.sName, oTitle.fSize) + .95f) + fRowHeight + 12 * fUnit);
        const float fAnchor = bLeft ? rcHeader.fX + 3 * fUnit : rcHeader.Right() - fWidth;
        const float fLeft = clamp(fAnchor - (1 - oRow.fProgress) * 8 * fUnit, 1.5f * fUnit, vPopupLimit.x - fWidth);
        const SBox rcBox{fLeft - 1.5f * fUnit, fTop, fWidth + 1.5f * fUnit, fRowHeight};
        const CHudPainter oPainter{oItems, *pDraw, *pGraphics, fScale, fAlpha};

        oPainter.Plate(
            rcBox,
            10 * fUnit,
            5 / fScale,
            CColor::Alpha(CHudTitle::Background(), 128.f / 255.f),
            CColor::Alpha(CHudTitle::Shadow(), .75f));
        oPainter.Stripe(rcBox, fUnit, oItem.clrLine, 1);
        oItems.Text(
            fLeft + 6 * fUnit,
            rcBox.Cy(),
            oItem.sName,
            CHudTitle::Text(),
            oTitle.fSize,
            0,
            pFont,
            fWidth - fRowHeight - 12 * fUnit);

        if (const auto hAvatar = pGraphics->Image(oItem.sAvatar))
            pDraw->AddImageRounded(
                hAvatar,
                oItems.Pos(rcBox.Right() - fRowHeight, fTop),
                oItems.Pos(rcBox.Right(), rcBox.Bottom()),
                {0, 0},
                {1, 1},
                CColor::Alpha(IM_COL32_WHITE, fAlpha),
                10 * fUnit * fScale);

        fTop += fStep * oRow.fProgress;
    }
}
