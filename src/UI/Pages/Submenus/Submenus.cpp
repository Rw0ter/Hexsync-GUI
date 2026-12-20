#include "UI/Theme/MenuStyle.h"
#include "UI/Pages/Submenus/OptionFields.h"
#include "UI/Pages/Catalog/PageCatalog.h"
#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"

vector<SSetting> CPageCatalog::SubmenuRows(const SSetting &oField) const
{
    return COptionFields(oField).Rows();
}

void CMenu::Submenu(SSetting oField, SBox rcArea)
{
    const auto &sTitle = oField.sLabel;
    const auto &sParent = oField.sKey.empty() ? sTitle : oField.sKey;

    if (sTitle == "Expand preview")
    {
        Close();
        Show(PlayerLarge);

        return;
    }

    if (sTitle == "Ambience")
    {
        Show(Ambience);

        return;
    }

    auto vRows = CPageCatalog::Mark()->SubmenuRows(oField);

    if (vRows.empty())
        return;

    float fHeight = std::min(744.f, 73.f + vRows.size() * 40 + CMenuLayout::Sections(sTitle).size() * 24);

    if (sTitle == "Exposure")
        fHeight = 154;

    if (sTitle == "Bloom")
        fHeight = 496;

    if (sTitle == "Local Contrast")
        fHeight = 273;

    if (sTitle == "Color Correction")
        fHeight = 431;

    bool bRemovals = sParent.ends_with("/EFFECTS/Removals"), bWeather = sParent.ends_with("/EFFECTS/Weather");

    if (sTitle == "Depth of Field")
        fHeight = 233;

    if (bWeather)
        fHeight = 298;

    if (sTitle == "Wind")
        fHeight = 298;

    if (sTitle == "Model Wetness")
        fHeight = 232;

    if (bRemovals)
        fHeight = 472;

    if (oField.bMore && (sTitle == "Delay Shot" || sParent.starts_with("1/")))
        fHeight = 74.f + 40.f * vRows.size();

    if (oField.bMore && sParent.starts_with("1/") && vRows.size() >= 4)
        fHeight = roundf(75 + vRows.size() * CMenuLayout::fOptionPitch);

    if (sParent.starts_with("5//MOVEMENT/"))
        fHeight = sTitle == "Air Strafe" ? 496.f : sTitle == "Jump Bug" ? 232.f : 113.f;

    if (sParent.starts_with("5//FEATURES/"))
        fHeight = sTitle == "Hit Sound" ? 502.f : 74.f + vRows.size() * 40.f;

    if (sTitle == "Limiters")
        fHeight = 351;

    if (CMenuLayout::SelectionDetails(oField))
        fHeight = sTitle == "Quick Stop" ? 194.f : 154.f;

    if (sParent.ends_with("/ANTI AIM/Enabled") || sTitle == "Pitch")
        fHeight = 154;

    if (sTitle == "Yaw")
        fHeight = 522;

    if (sTitle == "Model")
        fHeight = 442;

    if (sTitle == "Weapon")
        fHeight = 324;

    if (sTitle == "Mouse Override")
        fHeight = 338;

    if (sTitle == "Quick Peek Assist")
        fHeight = 298;

    bool bWindow = sParent.starts_with("3//MISCELLANEOUS/Windows/");

    if (bWindow)
        fHeight = sTitle == "Watermark" ? 496.f : sTitle == "Hotkeys" ? 194.f : sTitle == "Event Logs" ? 233.f : 113.f;

    float fWidth = oField.bMore ? 357.f : (sTitle == "Windows" || bRemovals) ? 331.f : 330.f;
    bool bView = sParent.starts_with("3//VIEW/");
    bool bTrajectory = sParent.starts_with("3//WORLD ESP/Grenade Trajectory");
    const bool bGrouped = CMenuLayout::WorldSections(sParent);

    if (bGrouped || sTitle == "Windows")
    {
        fWidth = oField.bMore ? 357.f : 331.f;
        fHeight = CMenuLayout::COptionGroups(oField, vRows).Height();
    }

    if (bView)
    {
        fWidth = 331;

        if (sTitle == "View Options")
            fHeight = 364;

        if (sTitle == "Scope Options")
            fHeight = 338;

        if (sTitle == "Viewmodel Options")
            fHeight = 823;

        if (sTitle == "Perspective Options")
            fHeight = 258;
    }

    if (bTrajectory)
    {
        fWidth = 356;
        fHeight = sTitle == "Shimmer" ? 113.f : 418.f;
    }

    bool bOverlay = CMenuLayout::WorldOverlay(sParent);

    if (bOverlay)
    {
        fWidth = oField.bMore ? 356.f : 331.f;

        if (!oField.bMore)
            fHeight = sTitle == "Bomb" ? 330.f : sTitle == "Grenades" ? CMenuLayout::GrenadeHeight(vRows.size()) : 171.f;
        else
            fHeight = vRows.size() == 1 ? 113.f : vRows.size() == 7 ? 351.f : std::round(75.f + vRows.size() * 39.5f);
    }

    const bool bCombo = oField.eType == Single || oField.eType == Multi;
    float fPopupX = oField.bMore ? rcArea.Mid() + (bCombo && sParent.starts_with("1/") ? 25 : 23) : fX + 6;

    if (bOverlay && oField.bMore)
        fPopupX = rcArea.Mid() + 24;

    float fPopupY = rcArea.Cy() - (oField.bMore ? fHeight * .25f : std::min(fHeight * .25f, 68.f));

    if (sParent.contains("/ANTI AIM/"))
    {
        fPopupX = oField.bMore ? rcArea.Mid() + 24 : fX + 14;
        fPopupY = rcArea.Cy() - fHeight * .25f;
    }

    bool bWorldArrow = sParent.starts_with("3//") && !oField.bMore && vPopups.empty() && sTitle != "Removals";

    if (sTitle == "Model" || sTitle == "Weapon" || bWeather || bRemovals || bWorldArrow)
    {
        fPopupX = fX + 13;
        fPopupY = rcArea.Cy() - fHeight * .25f;
    }

    if (sTitle == "Windows" || (bGrouped && !oField.bMore))
    {
        // Arrow panels follow the horizontal click, including clicks on the
        // label. The vertical anchor remains the center of the entire row.
        fPopupX = SCardRows::Snap(fX + 13);
        fPopupY = rcArea.Cy() - fHeight * .25f;

        if (sParent.starts_with("3//HUD/") && vRows.size() <= 6)
            fPopupY -= .375f;
    }

    if (bWindow || sTitle == "Use Shared Settings" || (bTrajectory && bCombo))
        fPopupX = SCardRows::Snap(rcArea.Mid() + 25);

    if (oField.bMore && sParent.starts_with("map") && !sParent.contains("/EFFECTS/Weather/"))
        fPopupX = SCardRows::Snap(rcArea.Mid() + 21.5f);

    if (bWindow || sTitle == "Use Shared Settings" || (bOverlay && oField.bMore))
        fPopupY = floorf(rcArea.Cy() / 1.25f) * 1.25f - fHeight * .25f;
    else if (bTrajectory && bCombo)
    {
        // The Shimmer ellipsis is paired with the compact combo preview.
        fPopupY = SCardRows::Snap(rcArea.Cy() - 1.05f) + .62f - fHeight * .25f;
    }

    if (!vPopups.empty() && !bWindow && !sParent.contains("/EFFECTS/Weather/") && !(oField.bMore && sParent.starts_with("3//")))
        fPopupX = vPopups.back().rcBounds.Right() - 8;

    SPopup oPopup{Options, {fPopupX, fPopupY, fWidth, fHeight}, oField, sTitle, sParent, "", std::move(vRows)};

    oPopup.fContent = fHeight;
    mScroll["options/" + sParent] = mMotion["scrolloptions/" + sParent] = 0;
    Open(std::move(oPopup));
}

int CMenu::WatermarkLayoutMask()
{
    constexpr int iMask = []
    {
        int iBits = 0;

        for (auto &oEntry : CMenuLayout::arrWatermarkDependencies)
            iBits |= 1 << oEntry.second;

        return iBits;
    }();

    return Effective("3//MISCELLANEOUS/Windows/Watermark/Items", CMenuDefaults::iWatermarkDefault) & iMask;
}

bool CMenu::WatermarkRowVisible(const SSetting &oRow, int iItems)
{
    if (oRow.sKey.starts_with("3//MISCELLANEOUS/Windows/Watermark/"))
        for (const auto &[sLabel, iBit] : CMenuLayout::arrWatermarkDependencies)
            if (sLabel == oRow.sLabel)
                return (iItems & (1 << iBit)) != 0;

    return true;
}

void CMenu::UpdateOptionsPane(SPopup &oPopup)
{
    // FitPopup can reduce the viewport on a small client. Start each layout
    // from the content extent so growing the client restores the full pane.
    if (oPopup.fContent > 0 && oPopup.sTitle != "Options")
        oPopup.rcBounds.fHeight = oPopup.fContent;

    const bool bWatermark = oPopup.sTitle == "Watermark";
    const bool bExposure = oPopup.sTitle == "Exposure";
    const bool bGrenades = oPopup.sKey == CMenuLayout::sGrenadePanel;

    if ((!bGrenades && !bWatermark && !bExposure && oPopup.sTitle != "Depth of Field") || oPopup.vRows.empty())
        return;

    const int iMode = bGrenades    ? Effective(string(CMenuLayout::sSmokeRemoval), 1)
                      : bWatermark ? WatermarkLayoutMask()
                                   : oItems.Value(oPopup.vRows.front());

    // Reserve zero for a newly opened pane. Rebuild only this pane and leave its open Items list in place.
    if (oPopup.iIndex == iMode + 1)
        return;

    if (oPopup.iIndex)
    {
        oPopup.vRows = CPageCatalog::Mark()->SubmenuRows(oPopup.oValue);
        oPopup.sReveal.clear();
    }

    oPopup.iIndex = iMode + 1;
    std::erase_if(
        oPopup.vRows,
        [&](const SSetting &oRow)
        {
            if (oRow.sKey == oPopup.sReveal || (oRow.iColor && oRow.sKey + ".rgb" == oPopup.sReveal))
                return false;

            if (bGrenades)
                return iMode && oRow.sLabel == "Colorize Smoke";

            if (bWatermark)
                return !WatermarkRowVisible(oRow, iMode);

            if (!bExposure)
                return oRow.sLabel == (iMode ? "Focus Distance" : "Focus Speed");

            if (oRow.sLabel == "Adaptation")
                return false;

            if (oRow.sLabel == "Compensation")
                return iMode == 2;

            if (oRow.sLabel == "Fixed Exposure")
                return iMode != 2;

            return iMode != 1;
        });

    const float fHeight = bGrenades    ? CMenuLayout::GrenadeHeight(oPopup.vRows.size())
                          : bWatermark ? CMenuLayout::COptionGroups(oPopup.oValue, oPopup.vRows).Height()
                                       : 75.f + CMenuLayout::fOptionPitch * oPopup.vRows.size();

    oPopup.rcBounds.fY -= (fHeight - oPopup.rcBounds.fHeight) * .25f;
    oPopup.fContent = oPopup.rcBounds.fHeight = fHeight;
}

bool CPageCatalog::SubmenuDisabled(CItems &oItems, const SSetting &oField)
{
    string_view sKey = oField.sKey;

    if (sKey.starts_with("3//VIEW/"))
        sKey.remove_prefix(string_view("3//VIEW/").size());
    else if (CMenuLayout::WorldIndicators(sKey) || sKey.starts_with(CMenuLayout::sWorldRemovals))
        sKey.remove_prefix(string_view("3//MISCELLANEOUS/").size());
    else if (const auto nPos = sKey.find("/ANTI AIM/"); nPos != string_view::npos)
        sKey.remove_prefix(nPos + string_view("/ANTI AIM/").size());
    else
        return false;

    // Search may omit the controller or other rows with the same label. Derive
    // dependencies from the complete submenu and retain its disambiguated keys.
    struct SDependency
    {
        SSetting oController;
        int iRequired;
    };

    static const auto mDependencies = []
    {
        std::map<string, SDependency, std::less<>> mResult;

        for (const string sTitle :
            {"View Options", "Scope Options", "Viewmodel Options", "Pitch", "Yaw", "Hit Marker", "Bullet Tracers", "Removals"})
        {
            const auto oPanel = CControls::Mark()->Next(sTitle);
            const auto vRows = CPageCatalog::Mark()->SubmenuRows(oPanel);

            auto fnLink = [&](int iFirst, int iEnd, int iRequired = 1)
            {
                for (int iIndex = iFirst + 1; iIndex < iEnd; ++iIndex)
                    mResult.emplace(vRows[iIndex].sKey, SDependency{vRows[iFirst], iRequired});
            };

            if (sTitle == "Pitch")
                fnLink(0, 2, 5);
            else if (sTitle == "Removals")
                fnLink(13, 16, 2);
            else if (sTitle == "Yaw")
            {
                fnLink(4, 8);
                fnLink(8, 10);
            }
            else
            {
                const CMenuLayout::COptionGroups oGroups(oPanel, vRows);

                for (int iGroupIndex = 0; iGroupIndex < oGroups.Count(); ++iGroupIndex)
                {
                    const auto oGroup = oGroups.At(iGroupIndex);

                    if (vRows[oGroup.iStoredFirst].sLabel.starts_with("Override ") || sTitle == "Hit Marker" ||
                        sTitle == "Bullet Tracers")
                        fnLink(oGroup.iStoredFirst, oGroup.iStoredEnd);
                }
            }
        }

        return mResult;
    }();

    auto itFound = mDependencies.find(sKey);

    if (itFound == mDependencies.end())
        return false;

    auto oController = itFound->second.oController;

    oController.sKey.insert(0, oField.sKey, 0, oField.sKey.size() - sKey.size());

    return oItems.Value(oController) != itFound->second.iRequired;
}

void CPageCatalog::DrawSubmenuRow(CItems &oItems, SBox rcBounds, const SSetting &oField, bool &bInput, float &fAlpha) const
{
    if (!SubmenuDisabled(oItems, oField))
        return oItems.Row(rcBounds, oField, true);

    const CScopedValue oDisabled(bInput, false);
    const CScopedValue oDim(fAlpha, fAlpha * (CMenuLayout::WorldIndicators(oField.sKey) ? .49f : .43f));

    oItems.Row(rcBounds, oField, true);
}

void CMenu::PaneRows(SPopup &oPopup)
{
    const auto pItems = CItems::Mark(*this);
    auto rcBounds = oPopup.rcBounds;
    {
        // Titles share the menu's 1.25-unit grid. Keep the fractional font
        // bearing here without affecting the controls' own pixel alignment.
        const CScopedValue oTextFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);
        const bool bBuiltIn = oPopup.sTitle == "Hit Sound" && oPopup.iIndex == 2;

        pItems->Text(
            SCardRows::Snap(rcBounds.fX) + 17.70f,
            SCardRows::Snap(rcBounds.fY + 24.5f) - .145f,
            bBuiltIn ? "Built-in Sounds" : oPopup.sTitle,
            CTheme::clrWhite,
            pMedium ? 23.83f : 23.f,
            0,
            pMedium ? pMedium : pBold);
    }

    if (oPopup.sTitle == "Hit Sound")
        return SoundPanel(oPopup);

    const Color clrOutline = CMenuStyle::CardBorder();
    const bool bWatermark = oPopup.sTitle == "Watermark";
    const bool bViewControls = oPopup.sKey.starts_with("3//VIEW/") || oPopup.sKey.starts_with("3//WORLD ESP/Grenade Trajectory");
    const bool bRightSide = bWatermark || oPopup.sTitle == "Windows" || CMenuLayout::WorldSections(oPopup.sKey);
    const bool bSnug = oPopup.sKey.starts_with("3//VIEW/") || oPopup.sTitle == "Hit Marker";
    const bool bShared = oPopup.sTitle == "Use Shared Settings";

    const CMenuLayout::COptionGroups oGroups(
        oPopup.oValue,
        oPopup.vRows,
        bSnug                                          ? 8.f
        : bShared || oPopup.sTitle == "Bullet Impacts" ? 8.75f
                                                       : 8.5f);

    const float fPadding = bWatermark || bShared ? 10.f : 9.f;
    SBox rcView{rcBounds.fX + fPadding, rcBounds.fY + 48, rcBounds.fWidth - 2 * fPadding, std::max(1.f, rcBounds.fHeight - 56)};

    if (oPopup.fContent > rcBounds.fHeight)
    {
        const auto sId = "options/" + oPopup.sKey;
        string_view sReveal = oPopup.sReveal;

        if (sReveal.empty() && !vPendingPath.empty())
            sReveal = vPendingPath.front();

        if (!sReveal.empty())
        {
            if (sReveal.ends_with(".rgb"))
                sReveal.remove_suffix(4);

            const auto itTarget = std::ranges::find(oPopup.vRows, sReveal, &SSetting::sKey);

            if (itTarget != oPopup.vRows.end())
            {
                const float fCenter = oGroups.RowTop(int(itTarget - oPopup.vRows.begin())) + CMenuLayout::fOptionPitch * .5f;

                mScroll[sId] = mMotion["scroll" + sId] =
                    clamp(fCenter - 48 - rcView.fHeight * .5f, 0.f, oPopup.fContent - rcBounds.fHeight);
            }

            oPopup.sReveal.clear();
        }

        rcBounds.fY -= pItems->Scroller(sId, rcView, oPopup.fContent - 56);
        rcBounds.fHeight = oPopup.fContent;
        rcBounds.fWidth -= 10;
        rcView.fWidth -= 10;
    }

    const CItems::CClipScope oClip(*pItems, rcView);

    if (bViewControls || bRightSide || CMenuLayout::SelectionDetails(oPopup.oValue))
    {
        const float fRowWidth = rcView.fWidth - float(bViewControls);

        for (int iIndex = 0; iIndex < oGroups.Count(); ++iIndex)
        {
            const auto oGroup = oGroups.At(iIndex);

            pItems->Border({rcView.fX, rcBounds.fY + oGroup.fY, rcView.fWidth, oGroup.fHeight}, 18, clrOutline);

            for (int iRow = oGroup.iStoredFirst; iRow < oGroup.iStoredEnd; ++iRow)
            {
                const float fRowTop = rcBounds.fY + oGroups.RowTop(iRow);

                if (oGroups.DividerBefore(iRow))
                    pItems->Rule(rcView.fX + 12, fRowTop - CMenuLayout::fDividerSpace * .5f, rcView.fWidth - 24);

                CPageCatalog::Mark()
                    ->DrawSubmenuRow(*pItems, {rcView.fX, fRowTop, fRowWidth, 40}, oPopup.vRows[iRow], bInput, fAlpha);
            }
        }

        return;
    }

    if (oPopup.sKey.contains("/ANTI AIM/"))
    {
        constexpr float arrSectionY[] = {49, 232, 416};

        for (int iRow = 0; iRow < int(oPopup.vRows.size()); ++iRow)
        {
            float fRowY = rcBounds.fY + arrSectionY[iRow / 4];

            if (iRow % 4 == 0)
                pItems->Border(
                    {rcBounds.fX + 9, fRowY, rcBounds.fWidth - 18, iRow + 4 <= int(oPopup.vRows.size()) ? 174.f : 96.f},
                    18,
                    clrOutline);

            float fTop = fRowY + 8.5f + 39.5f * (iRow % 4);

            CPageCatalog::Mark()
                ->DrawSubmenuRow(*pItems, {rcBounds.fX + 9, fTop, rcBounds.fWidth - 18, 40}, oPopup.vRows[iRow], bInput, fAlpha);
        }

        return;
    }

    if (CMenuLayout::WorldOverlay(oPopup.sKey))
    {
        pItems->Border({rcBounds.fX + 9, rcBounds.fY + 49, rcBounds.fWidth - 18, rcBounds.fHeight - 58}, 18, clrOutline);

        int iNested = oPopup.oValue.bMore ? 0 : oPopup.sTitle == "Bomb" ? 2 : 1;

        if (iNested)
            pItems->Border({rcBounds.fX + 18, rcBounds.fY + 58, rcBounds.fWidth - 36, iNested == 2 ? 95.f : 56.f}, 18, clrOutline);

        bool bGrenades = oPopup.sTitle == "Grenades";

        if (bGrenades)
        {
            pItems->Rule(rcBounds.fX + 18, rcBounds.fY + 238, rcBounds.fWidth - 36);
            pItems->Border({rcBounds.fX + 18, rcBounds.Bottom() - 73, rcBounds.fWidth - 36, 56}, 18, clrOutline);
        }

        for (int iRow = 0; iRow < int(oPopup.vRows.size()); ++iRow)
        {
            const bool bEffects = bGrenades && iRow == int(oPopup.vRows.size()) - 1;
            float fInset = iRow < iNested || bEffects ? 18.f : bGrenades ? 9.5f : 9.f;
            const float fFirstRowY = oPopup.sKey.contains("/Enabled/") ? 57.75f : 57.25f;

            float fRowY = rcBounds.fY +
                          (iNested == 0        ? fFirstRowY
                              : iRow < iNested ? 66.25f
                                               : 74.75f) +
                          CMenuLayout::fWorldRowPitch * iRow;

            if (bGrenades && iRow >= 4)
                fRowY += bEffects ? 17.5f : 8.5f;

            float fWidth = rcBounds.fWidth - 2 * fInset;

            if (oPopup.vRows[iRow].eType == Slider)
                fWidth -= 1;

            pItems->Row({rcBounds.fX + fInset, fRowY, fWidth, 40}, oPopup.vRows[iRow], true);
        }

        return;
    }

    if (oPopup.sTitle == "Delay Shot" || (oPopup.oValue.bMore && oPopup.sKey.starts_with("1/")) || oPopup.sKey.starts_with("5//") ||
        oPopup.sKey.starts_with("3//MISCELLANEOUS/Windows/") ||
        (oPopup.sKey.starts_with("map") && oPopup.sKey.contains("/EFFECTS/") &&
            (oPopup.oValue.bMore || oPopup.sTitle == "Weather" || oPopup.sTitle == "Removals")))
    {
        int iSplit = oPopup.sTitle == "Air Strafe" ? 6
                     : oPopup.sTitle == "Bloom"    ? 5
                     : oPopup.sTitle == "Weather"  ? 2
                     : oPopup.sTitle == "Wind"     ? 2
                                                   : 0;

        float fFirstPanelHeight = iSplit ? 17 + iSplit * CMenuLayout::fOptionPitch : rcBounds.fHeight - 58;

        if (iSplit == 6)
            fFirstPanelHeight = 253;

        if (iSplit == 5)
            fFirstPanelHeight = 214;

        const float fInset = oPopup.sKey.starts_with("map") ? 9.5f : 10.f;
        const float fRowWidth = rcBounds.fWidth - 20;

        pItems->Border({rcBounds.fX + fInset, rcBounds.fY + 49, rcBounds.fWidth - 2 * fInset, fFirstPanelHeight}, 18, clrOutline);

        if (iSplit)
            pItems->Border(
                {rcBounds.fX + fInset,
                    rcBounds.fY + 59 + fFirstPanelHeight,
                    rcBounds.fWidth - 2 * fInset,
                    rcBounds.fHeight - 68 - fFirstPanelHeight},
                18,
                clrOutline);

        float fTop = rcBounds.fY + 57.5f;

        for (int iRow = 0; iRow < int(oPopup.vRows.size()); ++iRow)
        {
            if (iSplit && iRow == iSplit)
                fTop = rcBounds.fY + 67.5f + fFirstPanelHeight;

            pItems->Row({rcBounds.fX + fInset, fTop, fRowWidth, 40}, oPopup.vRows[iRow], true);
            fTop += CMenuLayout::fOptionPitch;
        }

        return;
    }

    float fRowY = rcBounds.fY + 49;
    int iCount = (int)oPopup.vRows.size();
    auto vBreaks = CMenuLayout::Sections(oPopup.sTitle);
    bool bWeapon = oPopup.sTitle == "Weapon";
    size_t nPart = 0;

    for (int iRow = 0; iRow < iCount; iRow++)
    {
        if (iRow == 0 || (nPart < vBreaks.size() && iRow == vBreaks[nPart]))
        {
            if (iRow)
            {
                fRowY += bWeapon ? 18.f : 17.f;
                ++nPart;
            }

            const int iEnd = nPart < vBreaks.size() ? vBreaks[nPart] : iCount;

            pItems->Border(
                {rcBounds.fX + 9, fRowY, rcBounds.fWidth - (bWeapon ? 17 : 18), 40.f * (iEnd - iRow) + 14},
                16,
                clrOutline);
            fRowY += 7;
        }

        pItems->Row({rcBounds.fX + 9, fRowY, rcBounds.fWidth - 18, 40}, oPopup.vRows[iRow], true);
        fRowY += 40;
    }
}
