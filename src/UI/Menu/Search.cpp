#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "UI/Controls/Palette/PaletteStyle.h"
#include "UI/Controls/Palette/PaletteFields.h"
#include "UI/Pages/Catalog/PageCatalog.h"
#include "imgui_internal.h"
#include <cctype>

class CSearchPath
{
  public:
    inline static const string arrPages[] = {"Rage", "Legit", "Players", "World", "Inventory", "Miscellaneous", "Extensions"};

    static bool ExactLabel(const string &sName, const string &sWord)
    {
        return (sName.size() == sWord.size() && CText::Matches(sName, sWord)) || CLanguage::Text(sName) == sWord;
    }

    // The inventory grid expects an item or finish name, without the page name or extra spaces.
    static string InventoryFilter(const vector<string> &vWords)
    {
        string sFilter;

        for (const auto &sWord : vWords)
        {
            if (sWord.empty() || ExactLabel(arrPages[Inventory], sWord))
                continue;

            if (!sFilter.empty())
                sFilter += ' ';

            sFilter += sWord;
        }

        return sFilter;
    }

    static vector<string> Breadcrumbs(EPage ePage, const string &sSection, const vector<string> &vPath, const string &sKey)
    {
        vector<string> vNames{ePage <= Legit ? "AIMBOT" : "COMMON"};

        if (ePage == Players || ePage == World)
            vNames.push_back("Visuals");

        vNames.push_back(arrPages[ePage]);

        // The two player editors have the same section names but edit different keys.
        if (ePage == Players && sSection == "ESP Items")
            vNames.push_back(sKey.starts_with("2/1/") ? "TEAMMATE" : "ENEMY");

        if (!sSection.empty())
            vNames.push_back(sSection);

        vNames.insert(vNames.end(), vPath.begin(), vPath.end());

        return vNames;
    }

    static string SectionTitle(string sText)
    {
        if (std::ranges::any_of(
                sText,
                [](unsigned char chValue)
                {
                    return std::islower(chValue);
                }))
            return sText;

        bool bFirst = true;

        for (auto &chValue : sText)
        {
            if (!bFirst)
                chValue = char(std::tolower(static_cast<unsigned char>(chValue)));

            bFirst = (chValue == ' ');
        }

        if (sText == "World Esp")
            return "World ESP";

        if (sText == "Hud")
            return "HUD";

        return sText;
    }
};

void CMenu::CollectResults()
{
    // Looking up defaults must not mark the selected preset as modified.
    auto itSelection = pConfig->mText.find("weapon");
    const string sWeapon = itSelection == pConfig->mText.end() ? "Global" : itSelection->second;
    auto itLevel = pConfig->mNumbers.find("map");
    const int iMap = itLevel == pConfig->mNumbers.end() ? 0 : itLevel->second;
    const int iTeam = Team(), iWatermarkItems = WatermarkLayoutMask();
    const bool bSameSearch =
        oResults.sQuery == sSearch && oResults.sWeapon == sWeapon && oResults.iMap == iMap && oResults.iTeam == iTeam;

    if (bSameSearch && oResults.iWatermarkItems == iWatermarkItems)
        return;

    oResults = {sSearch, sWeapon, iMap, iTeam, iWatermarkItems};

    if (!bSameSearch)
        mScroll["results"] = mMotion["scrollresults"] = 0;

    auto &vGroups = oResults.vGroups;
    auto vTokens = CControls::Mark()->Split(sSearch, ' ');

    std::erase(vTokens, string{});

    if (vTokens.empty())
    {
        oResults.fHeight = 66;

        return;
    }

    string sPhrase = vTokens.front();

    for (size_t nIndex = 1; nIndex < vTokens.size(); ++nIndex)
        sPhrase += " " + vTokens[nIndex];

    auto fnExact = [&](const string &sName)
    {
        return CSearchPath::ExactLabel(sName, sPhrase);
    };

    const bool bPageOnly = std::ranges::any_of(CSearchPath::arrPages, fnExact);
    const auto vCatalog = CPageCatalog::Mark()->Entries(sWeapon, iMap);

    // Directly naming a submenu searches its branch before inventory or preview labels.
    const bool bBranch =
        !bPageOnly && std::ranges::any_of(
                          vCatalog,
                          [&](const auto &oEntry)
                          {
                              return oEntry.vPath.empty() && oEntry.oField.eType == Arrow && fnExact(oEntry.oField.sLabel);
                          });

    for (const auto &oCurrentEntry : vCatalog)
    {
        if (bPageOnly && !fnExact(CSearchPath::arrPages[oCurrentEntry.ePage]))
            continue;

        if (!WatermarkRowVisible(oCurrentEntry.oField, iWatermarkItems))
            continue;

        if (bBranch)
        {
            if (oCurrentEntry.sGroup == "ESP Items")
                continue;

            if (oCurrentEntry.vPath.empty() ? oCurrentEntry.oField.eType != Arrow || !fnExact(oCurrentEntry.oField.sLabel)
                                            : !fnExact(oCurrentEntry.vPath.front()))
                continue;
        }

        auto vPath =
            CSearchPath::Breadcrumbs(oCurrentEntry.ePage, oCurrentEntry.sGroup, oCurrentEntry.vPath, oCurrentEntry.oField.sKey);

        if (oCurrentEntry.ePage == Players && oCurrentEntry.sGroup == "ESP Items")
            vPath.push_back(oCurrentEntry.oField.sKey.starts_with("2/1/") ? "Teammates" : "Enemies");

        vPath.push_back(oCurrentEntry.oField.sLabel);

        if (!std::ranges::all_of(
                vTokens,
                [&](const string &sWord)
                {
                    return std::ranges::any_of(
                        vPath,
                        [&](const string &sName)
                        {
                            return CText::Matches(sName, sWord) || CText::Matches(CLanguage::Text(sName), sWord);
                        });
                }))
            continue;

        auto itGroup = std::ranges::find_if(
            vGroups,
            [&](const SResultGroup &oGroup)
            {
                if (oGroup.ePage != oCurrentEntry.ePage || oGroup.sSection != oCurrentEntry.sGroup ||
                    oGroup.vPath != oCurrentEntry.vPath)
                    return false;

                return oGroup.ePage != Players ||
                       oGroup.vFields.front().sKey.starts_with("2/1/") == oCurrentEntry.oField.sKey.starts_with("2/1/");
            });

        if (itGroup == vGroups.end())
        {
            vGroups.push_back({oCurrentEntry.ePage, oCurrentEntry.sGroup, oCurrentEntry.vPath, {}});
            itGroup = vGroups.end() - 1;
        }

        itGroup->vFields.push_back(oCurrentEntry.oField);
    }

    // Search the selected loadout's item names and finishes as well as the settings catalog.
    SResultGroup oInventory{Inventory, {}, {}, {}};
    const auto sCurrentFilter = CSearchPath::InventoryFilter(vTokens);
    const bool bAllItems = sCurrentFilter.empty() || CText::Matches(CSearchPath::arrPages[Inventory], sPhrase) ||
                           CText::Matches(CLanguage::Text(CSearchPath::arrPages[Inventory]), sPhrase);

    for (int iCurrentSlot = 0; iCurrentSlot < 21 && !bBranch && (!bPageOnly || fnExact(CSearchPath::arrPages[Inventory]));
        ++iCurrentSlot)
    {
        int iModel = Model(iCurrentSlot);
        const auto &sTitle = ItemName(iModel);
        const auto &vItems = pCatalog->vItems[iModel];
        bool bMatch = bAllItems || CText::Matches(sTitle, sCurrentFilter);

        // Match the same selectable items as FinishOrder in the inventory grid.
        const bool bSkipDefault = CCatalog::Hands(iModel) && iModel != 85 && !vItems.empty();

        if (bMatch || std::any_of(
                          vItems.begin() + int(bSkipDefault),
                          vItems.end(),
                          [&](const auto &oItem)
                          {
                              return !(iModel == 86 && oItem.sKey.starts_with("patch_")) &&
                                     (CText::Matches(oItem.sName, sCurrentFilter) || CText::Matches(oItem.sKey, sCurrentFilter));
                          }))
            oInventory.vFields.push_back({to_string(iCurrentSlot), sTitle, Arrow, int(bMatch)});
    }

    if (!oInventory.vFields.empty())
        vGroups.push_back(std::move(oInventory));

    std::stable_sort(
        vGroups.begin(),
        vGroups.end(),
        [](const SResultGroup &oLeft, const SResultGroup &oRight)
        {
            return oLeft.vPath.size() < oRight.vPath.size();
        });

    // A page-name match in the reference includes six groups, starting with its top-level panels.
    if (bPageOnly && vGroups.size() > 6)
        vGroups.resize(6);

    for (const auto &oCurrentGroup : vGroups)
        oResults.fHeight += 46 + oCurrentGroup.Height();

    if (vGroups.empty())
        oResults.fHeight = 66;
    else if (vGroups.back().WorldItems())
        oResults.fHeight += 4;
}

void CMenu::LocateResult(const SResultGroup &oGroup)
{
    Go(oGroup.ePage);
    bSearch = false;
    bFocus = false;
    ImGui::ClearActiveID();

    if (oGroup.ePage == Misc)
        mScroll["misc"] = mMotion["scrollmisc"] = 0;

    if (oGroup.ePage == Players)
    {
        if (oGroup.sSection == "Preview settings")
        {
            if (!oGroup.vFields.empty() && oGroup.vFields.front().sLabel == "Expand preview")
                Show(PlayerLarge);
            else
                Submenu(CControls::Mark()->Next(oGroup.sSection), {fX, fY, 30, 30});

            return;
        }

        const auto &sKey = oGroup.vFields.front().sKey;
        auto &iSide = pConfig->oUi.EditNumber("side");
        const int iTargetSide = sKey.starts_with("2/1/");

        if (iSide != iTargetSide)
            iLastModel = -1;

        iSide = iTargetSide;

        if (oGroup.sSection == "ESP Items")
        {
            // Scale together lives on the player page toolbar, outside the item editor.
            if (!oGroup.vPath.empty())
                LocatePlayerItem(sKey);

            return;
        }
    }

    if (oGroup.vPath.empty())
        return;

    fPage = 1;

    vector<string> vPath;
    const auto vCatalog = CPageCatalog::Mark()->Entries(oResults.sWeapon, oResults.iMap);
    const auto &sTarget = oGroup.vFields.front().sKey;

    sPendingReveal = sTarget;

    for (const auto &sName : oGroup.vPath)
    {
        if (sName == "Ambience" && oGroup.ePage == World)
        {
            Show(Ambience);
            vPath.push_back(sName);
            continue;
        }

        auto itEntry = std::ranges::find_if(
            vCatalog,
            [&](const auto &oEntry)
            {
                return oGroup.ePage == oEntry.ePage && oGroup.sSection == oEntry.sGroup && oEntry.vPath == vPath &&
                       sName == oEntry.oField.sLabel && sTarget.starts_with(oEntry.oField.sKey);
            });

        if (itEntry == vCatalog.end())
            break;

        if (itEntry->oField.iColor && itEntry->oField.eType != Arrow && !itEntry->oField.bMore)
        {
            const auto &oSetting = itEntry->oField;
            SSetting oColor{oSetting.sKey + ".rgb", sName, Swatch, int(CColor::Rgb(oSetting.iColor))};

            // A breadcrumb represents all matched rows. When both a parent
            // toggle and its hidden value match, reveal the latter so both
            // are reachable, including duplicate captions such as Exponent.
            if (oGroup.vFields.size() > 1)
            {
                const SPopup oPreview{Colors, {}, oColor, sName, oColor.sKey, "", CPaletteFields::Mark()->Rows(oColor)};
                const SPaletteRows oLayout(oItems, oPreview);

                for (int iIndex = 1; iIndex < int(oPreview.vRows.size()); ++iIndex)
                    if (!oLayout.Visible(iIndex) &&
                        std::ranges::find(oGroup.vFields, oPreview.vRows[iIndex].sKey, &SSetting::sKey) != oGroup.vFields.end())
                    {
                        sPendingReveal = oPreview.vRows[iIndex].sKey;
                        break;
                    }
            }

            // An offscreen or conditional color editor can be inspected from
            // search without changing its parent's current mode or selection.
            if (vPendingPath.empty() && oSetting.sKey == "3//HUD/Scope Overlay" && oItems.Value(oSetting) != 1)
                oItems.OpenPalette({fX - 10, fY - 10, 20, 20}, oColor);
            else
                vPendingPath.push_back(oColor.sKey);
        }
        else
            vPendingPath.push_back(itEntry->oField.sKey);

        vPath.push_back(sName);
    }

    if (vPendingPath.empty())
        sPendingReveal.clear();
}

// Follow the live controls on the target page. Each parent supplies the position of its own child.
bool CMenu::FollowResult(const SSetting &oField, SBox rcButton)
{
    if (vPendingPath.empty() || vPendingPath.front() != oField.sKey)
        return false;

    vPendingPath.erase(vPendingPath.begin());

    if (oField.eType == Swatch)
    {
        oItems.OpenPalette(rcButton, oField);

        return true;
    }

    const auto nDepth = vPopups.size();

    Submenu(oField, rcButton);

    if (oField.eType == Arrow && nDepth == 0 && !vPopups.empty())
    {
        auto &oPopup = vPopups.back();

        oPopup.rcBounds.fX = rcButton.Right() + 10;

        if (oPopup.rcBounds.Right() > vPopupLimit.x - 7 && rcButton.fX - oPopup.rcBounds.fWidth > 7 - vOrigin.x)
            oPopup.rcBounds.fX = rcButton.fX - oPopup.rcBounds.fWidth - 10;

        FitPopup(oPopup);
    }

    return true;
}

void CMenu::SearchResults()
{
    CollectResults();

    const float fHeight = std::min(564.f, oResults.fHeight);
    SBox rcPane{226, 59, 760, fHeight};
    SBox rcOuter{226, 14, 760, fHeight + 45};

    oItems.Clip(rcPane);
    oItems.Shadow(rcOuter, 13);
    pGraphics->Blur(pDraw, oItems.Pos(rcOuter.fX, rcOuter.fY), oItems.Pos(rcOuter.Right(), rcOuter.Bottom()), 13 * fScale, 1);
    oItems.Panel(rcOuter, 13, CColor::Themed(CColor::Rgb(0x14141c, 234), CColor::Rgb(0xf2f2f2, 234)));
    oItems.Rule(rcPane.fX, rcPane.fY, rcPane.fWidth);

    if (oResults.vGroups.empty())
        oItems.Text(rcPane.Mid(), rcPane.Cy(), "No results", CTheme::clrMuted, 21, .5f);

    bool bScroll = oResults.fHeight > fHeight;
    SBox rcTrack = rcPane.In(13);
    float fTop = rcPane.fY + 37 - oItems.Scroller("results", rcTrack, oResults.fHeight - 26);
    const Color clrBackground = CColor::Themed(CColor::Rgb(0x17181f, 98), CColor::Rgb(0xe7e8eb, 125));
    const Color clrNested = CColor::Themed(CColor::Rgb(0x111219, 42), CColor::Rgb(0x111219, 4));

    for (const auto &oGroup : oResults.vGroups)
    {
        SBox rcPanel{239, fTop, bScroll ? 716.f : 734.f, oGroup.Height()};

        fTop = rcPanel.Bottom() + 46;

        if (rcPanel.Bottom() < rcPane.fY || rcPanel.fY - 32 >= rcPane.Bottom())
            continue;

        float fCenterY = rcPanel.fY - 16;
        auto vPath = CSearchPath::Breadcrumbs(oGroup.ePage, oGroup.sSection, oGroup.vPath, oGroup.vFields.front().sKey);
        float fCurrentX = rcPanel.fX + 17;
        bool bHovered = oItems.Hover({fCurrentX, fCenterY - 13, rcPanel.fWidth - 34, 26});

        for (size_t nCount = 0; nCount < vPath.size(); ++nCount)
        {
            const auto &sLabel = vPath[nCount];

            if (nCount)
            {
                oItems.Icon(fCurrentX + 11, fCenterY, 0xf054, CTheme::clrDim, 10);
                fCurrentX += 22;
            }

            string sTitle = nCount && !Effective("$Language") ? CSearchPath::SectionTitle(sLabel) : sLabel;

            oItems.Text(fCurrentX, fCenterY, sTitle, bHovered ? CTheme::clrInk : CTheme::clrDim, 16.5f);
            fCurrentX += oItems.Width(sTitle, 16.5f);
        }

        oItems.Icon(fCurrentX + 15, fCenterY, 0xf0c1, bHovered ? CTheme::clrAccent : CTheme::clrDim, 13);

        if (oItems.Click({rcPanel.fX + 10, fCenterY - 14, fCurrentX + 30 - rcPanel.fX, 28}))
        {
            LocateResult(oGroup);
            break;
        }

        oItems.Panel(rcPanel, 18, clrBackground);

        const bool bCompact = !oGroup.vPath.empty();
        const bool bWorld = oGroup.WorldItems();
        const bool bInner = bWorld && oGroup.vPath.size() == 1;
        float fCurrentY = rcPanel.fY + (bWorld ? 8.25f : 0);

        if (bInner && !oGroup.vFields.front().iIcon)
        {
            const auto nCurrentCount = std::ranges::find_if(
                                           oGroup.vFields,
                                           [](const auto &oField)
                                           {
                                               return oField.iIcon != 0;
                                           }) -
                                       oGroup.vFields.begin();

            oItems.Panel({rcPanel.fX, rcPanel.fY, rcPanel.fWidth, 16.5f + nCurrentCount * 39.5f}, 18, clrNested);
        }

        for (size_t nCount = 0; nCount < oGroup.vFields.size(); ++nCount)
        {
            auto &oCurrentField = oGroup.vFields[nCount];
            bool bInset = bWorld && (!bInner || !oCurrentField.iIcon);

            if (bInner && oCurrentField.iIcon && nCount && !oGroup.vFields[nCount - 1].iIcon)
                fCurrentY += 8.25f;

            if (oGroup.GrenadeSections() && nCount == 4)
            {
                oItems.Rule(rcPanel.fX + 9, fCurrentY + 4, rcPanel.fWidth - 18);
                fCurrentY += 8.5f;
            }

            if (oGroup.GrenadeSections() && nCount + 1 == oGroup.vFields.size())
            {
                oItems.Panel({rcPanel.fX, fCurrentY, rcPanel.fWidth, 56}, 18, clrNested);
                fCurrentY += 8.25f;
            }

            SBox rcRow{rcPanel.fX, fCurrentY, rcPanel.fWidth, bCompact ? 39.5f : 47.f};

            if (bInset)
                rcRow = {rcRow.fX + 8.5f, fCurrentY, rcRow.fWidth - 17, rcRow.fHeight};

            fCurrentY += bCompact ? 39.5f : 48.3f;

            if (rcRow.Bottom() <= rcPane.fY || rcRow.fY >= rcPane.Bottom())
                continue;

            if (!bCompact && rcRow.fY > rcPanel.fY)
                oItems.Rule(rcRow.fX + 8, rcRow.fY - 1, rcRow.fWidth - 16);

            if (oGroup.ePage == Inventory)
            {
                oItems.Text(rcRow.fX + 17, rcRow.Cy(), oCurrentField.sLabel, CTheme::clrInk, 21.6f);
                oItems.Icon(rcRow.Right() - 23, rcRow.Cy(), 0xf054, CTheme::clrInk, 14);

                if (oItems.Click(rcRow))
                {
                    string sQuery =
                        oCurrentField.iDefault ? "" : CSearchPath::InventoryFilter(CControls::Mark()->Split(sSearch, ' '));

                    Go(Inventory);
                    iSlot = std::stoi(oCurrentField.sKey);
                    Show(iSlot == 15 ? Agents : Skins);
                    sFilter = sQuery;
                    break;
                }
            }
            else
            {
                if (bCompact)
                    CPageCatalog::Mark()->DrawSubmenuRow(oItems, rcRow, oCurrentField, bInput, fAlpha);
                else
                    oItems.Row(rcRow, oCurrentField);

                if (eOverlay != None)
                {
                    bSearch = false;
                    sSearch.clear();
                }
            }
        }

        if (!bSearch)
            break;
    }

    oItems.EndClip();
}
