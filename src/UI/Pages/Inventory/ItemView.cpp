#include "UI/Pages/Inventory/ItemData.h"
#include "UI/Menu/Menu.h"
#include "imgui_internal.h"
#include <numeric>

class CItemSelection
{
    // Both maps are ordered. Compare just these two item subtrees, including keys
    // that exist only on the destination and would be removed on the next apply.
    template <class Map, class Normalize>
    static bool SameSettings(const Map &mValues, const string &sSource, const string &sDestination, Normalize fnNormalize)
    {
        auto itSource = mValues.lower_bound(sSource), itDestination = mValues.lower_bound(sDestination);

        for (;;)
        {
            const bool bHasSource = itSource != mValues.end() && itSource->first.starts_with(sSource);
            const bool bHasDestination = itDestination != mValues.end() && itDestination->first.starts_with(sDestination);

            if (!bHasSource && !bHasDestination)
                return true;

            const auto sSourceKey = bHasSource ? string_view(itSource->first).substr(sSource.size()) : string_view{};
            const auto sDestinationKey =
                bHasDestination ? string_view(itDestination->first).substr(sDestination.size()) : string_view{};
            const auto sKey = !bHasDestination || (bHasSource && sSourceKey < sDestinationKey) ? sSourceKey : sDestinationKey;

            if (fnNormalize(sKey, bHasSource && sSourceKey == sKey ? &itSource->second : nullptr) !=
                fnNormalize(sKey, bHasDestination && sDestinationKey == sKey ? &itDestination->second : nullptr))
                return false;

            if (bHasSource && sSourceKey == sKey)
                ++itSource;

            if (bHasDestination && sDestinationKey == sKey)
                ++itDestination;
        }
    }

  public:
    static bool SameItem(const CValues &oCfg, const CCatalog &oCatalog, int iId, const string &sSource, const string &sDestination)
    {
        // Applying copies saved values. Runtime overrides and merely opening
        // a field (which can materialize its default) must not change the state.
        auto fnNumber = [&](string_view sKey, const int *pValue)
        {
            if (sKey == "skin")
                return CItemData::FinishIndex(oCatalog, iId, pValue ? *pValue : 0);

            if (pValue)
                return *pValue;

            if (sKey == "Cloth Physics")
                return 1;

            if (sKey == "Glow.rgb")
                return int(CColor::Rgb(0xecebf0));

            if (sKey == "Colorize StatTrak.rgb")
                return int(CColor::Rgb(0xffffff));

            if (sKey == "Model0.rgb" || sKey == "Overlay1.rgb" || sKey == "Arms2.rgb" || sKey == "Overlay3.rgb")
                return int(CColor::Rgb(0x303652));

            return 0;
        };

        auto fnText = [](string_view sKey, const string *pValue) -> string_view
        {
            if (pValue && !pValue->empty())
                return *pValue;

            return sKey == "value" ? "0" : "";
        };

        return SameSettings(oCfg.mNumbers, sSource, sDestination, fnNumber) &&
               SameSettings(oCfg.mText, sSource, sDestination, fnText);
    }

    template <class Map> static void CopySettings(Map &mValues, const string &sSource, const string &sDestination)
    {
        // The team prefixes are disjoint. Inserting into std::map keeps the
        // source iterators valid, so no copy of the entire preset is needed.
        auto itEntry = mValues.lower_bound(sDestination);

        while (itEntry != mValues.end() && itEntry->first.starts_with(sDestination))
            itEntry = mValues.erase(itEntry);

        for (itEntry = mValues.lower_bound(sSource); itEntry != mValues.end() && itEntry->first.starts_with(sSource); ++itEntry)
            mValues.emplace(sDestination + itEntry->first.substr(sSource.size()), itEntry->second);
    }

    static vector<int> FinishOrder(int iId, const vector<SFinish> &vCatalog)
    {
        vector<int> vOrder(vCatalog.size());

        std::iota(vOrder.begin(), vOrder.end(), 0);

        if (iId == 86)
        {
            // Old presets may still contain a patch index. The selectable list is pins, medals and coins.
            std::erase_if(
                vOrder,
                [&](int iIndex)
                {
                    return vCatalog[iIndex].sKey.starts_with("patch_");
                });
            std::ranges::stable_sort(
                vOrder,
                std::greater<int>{},
                [&](int iIndex)
                {
                    return vCatalog[iIndex].iRank;
                });
        }

        if (iId == 87)
            std::ranges::stable_sort(
                vOrder,
                [&](int iFirst, int iSecond)
                {
                    return vCatalog[iFirst].sName < vCatalog[iSecond].sName;
                });

        if (CCatalog::Hands(iId) && iId != 85)
            vOrder.erase(vOrder.begin());

        if (iId == 79 && vCatalog.size() == 13)
            return {1, 3, 7, 9, 12, 2, 10, 11, 4, 6, 8, 5};

        if (iId != 15 || vOrder.size() <= 5)
            return vOrder;

        if (!vCatalog[1].sKey.contains("phase1") || !vCatalog[5].sKey.contains("phase3"))
            return vOrder;

        std::swap(vOrder[1], vOrder[5]);

        auto itSlot = std::ranges::find(vCatalog, "glock_jdpeek", &SFinish::sKey);

        if (itSlot != vCatalog.end() && vOrder.size() > 8 && vCatalog[8].sKey == "glock_shinobu")
            std::swap(vOrder[8], vOrder[itSlot - vCatalog.begin()]);

        return vOrder;
    }
};

const vector<int> &CMenu::ItemOrder(int iModel, bool bAgents)
{
    const int iTeam = Team();
    const auto &oLast = oListing;

    if (oLast.iModel == iModel && oLast.bAgents == bAgents && oLast.iTeam == iTeam && oLast.iSort == iSort &&
        oLast.sFilter == sFilter)
        return oLast.vOrder;

    const auto &vCatalog = pCatalog->vItems.at(iModel);
    auto vOrder = bAgents ? ModelOptions(15) : CItemSelection::FinishOrder(iModel, vCatalog);
    auto fnName = [&](int iIndex) -> const string &
    {
        return bAgents ? ItemName(iIndex) : vCatalog[iIndex].sName;
    };

    if (bAgents && iTeam)
        std::ranges::stable_sort(
            vOrder,
            std::less<int>{},
            [](int iId)
            {
                constexpr int arrAgentOrder[] = {110, 115, 37, 38, 39, 40, 114, 41, 42};

                return int(std::ranges::find(arrAgentOrder, iId) - std::begin(arrAgentOrder));
            });

    if (!sFilter.empty())
    {
        std::erase_if(
            vOrder,
            [&](int iIndex)
            {
                const auto &oEntry = bAgents ? pCatalog->vItems[iIndex][0] : vCatalog[iIndex];

                return !CText::Matches(fnName(iIndex), sFilter) && !CText::Matches(oEntry.sKey, sFilter);
            });
    }

    if (iSort == 2)
        std::ranges::sort(
            vOrder,
            [&](int iFirst, int iSecond)
            {
                return fnName(iFirst) < fnName(iSecond);
            });

    if (iSort == 1)
    {
        if (iModel == 86 || iModel == 87)
            std::ranges::stable_sort(
                vOrder,
                [&](int iFirst, int iSecond)
                {
                    return vCatalog[iFirst].sPattern > vCatalog[iSecond].sPattern;
                });
        else
            std::ranges::sort(vOrder, std::greater<int>());
    }

    oListing = {iModel, iTeam, iSort, bAgents, sFilter, std::move(vOrder)};

    return oListing.vOrder;
}

void CMenu::Stamps(float fPositionX, float fPositionY, const string &sPrefix)
{
    auto &oConfig = *pConfig;

    // The selected slot is local UI state, never part of a preset or a team copy.
    const ImGuiID uPreset = ImHashData(oConfig.sPreset.data(), oConfig.sPreset.size(), ImGui::GetID(this));
    const ImGuiID uSelection = ImHashStr(sPrefix.c_str(), 0, uPreset);
    auto *pState = ImGui::GetStateStorage();

    iSticker = clamp(pState->GetInt(uSelection, 0), 0, 4);

    auto fnOpen = [&](SBox rcBounds, int iStickerSlot)
    {
        pState->SetInt(uSelection, iStickerSlot);
        iSticker = iStickerSlot;

        SPopup oPopup{Sticker, rcBounds, {}, "Stickers", sPrefix};

        oPopup.iIndex = iStickerSlot;
        Open(std::move(oPopup));
    };

    const bool bMovingStickers = oConfig.Number(sPrefix + "move") != 0;

    oItems.Text(fPositionX, fPositionY - 46, "Moving Toggle", bMovingStickers ? CTheme::clrAccent : CTheme::clrDim, 16, 1);

    if (oItems.Click({fPositionX - 124, fPositionY - 60, 126, 26}))
        oConfig.EditNumber(sPrefix + "move") = !bMovingStickers;

    auto fnSheet = [&](float fCenterX, float fCenterY, float fFactor, bool bHover)
    {
        oItems.Dot(fCenterX, fCenterY, 18 * fFactor, bHover ? CTheme::clrAccent : CColor::Rgb(0x3b474e));

        SBox rcPaper{fCenterX - 16 * fFactor, fCenterY - 16 * fFactor, 32 * fFactor, 32 * fFactor};

        oItems.Gradient(rcPaper, CColor::Rgb(0x364049), CColor::Rgb(0x11141a), 16 * fFactor, true);

        auto fnPoint = [&](float fDeltaX, float fDeltaY)
        {
            return oItems.Pos(fCenterX + fDeltaX * fFactor, fCenterY + fDeltaY * fFactor);
        };

        auto fnTriangle = [&](float fX1, float fY1, float fX2, float fY2, float fX3, float fY3, Color clrFill)
        {
            pDraw->AddTriangleFilled(fnPoint(fX1, fY1), fnPoint(fX2, fY2), fnPoint(fX3, fY3), CColor::Alpha(clrFill, fAlpha));
        };

        fnTriangle(-21, 2, -20, -21, 10, -20, CColor::Rgb(0x11131b));
        fnTriangle(-18, 0, 7, -17, 1, -4, CColor::Rgb(0x11141b));
        fnTriangle(-18, 0, 7, -17, 1, -6, CColor::Rgb(0x58646c));
        fnTriangle(-18, 0, 1, -6, -4, -2, CColor::Rgb(0x3b4951));
    };

    if (oItems.Button({fPositionX - 106, fPositionY - 32, 106, 32}, "stickers", "", 0, CTheme::clrAccent, true))
        fnOpen({fPositionX - 266, fPositionY + 10, 266, 212}, iSticker);

    fnSheet(fPositionX - 87, fPositionY - 16, .55f, false);
    oItems.Text(fPositionX - 69, fPositionY - 16, "Stickers", CTheme::clrAccent, 21);
    oItems.Picture("detach", {fPositionX - 135, fPositionY - 27, 22, 22}, CColor::Rgb(0xffce5b));
    oItems.Picture("detach", {fPositionX - 310, fPositionY + 14, 32, 32}, CColor::Rgb(0xc29a47));

    for (int iIndex = 0; iIndex < 5; ++iIndex)
    {
        SBox rcArea{fPositionX - 260 + iIndex * 52.f, fPositionY + 11, 40, 39};
        const string sKey = CItemData::StickerKey(sPrefix, iIndex);
        const int iStickerId = oConfig.Number(sKey);

        if (iStickerId > 0)
            oItems.Picture("decal" + to_string(iStickerId - 1), rcArea);
        else
            fnSheet(rcArea.Mid(), rcArea.Cy(), 1, oItems.Hover(rcArea));

        if (bMovingStickers && iIndex == iSticker && iStickerId > 0)
            oItems.Border(rcArea.In(-2), 9, CTheme::clrAccent);

        if (oItems.Click(rcArea))
            fnOpen({rcArea.fX - 110, rcArea.fY + 42, 266, 212}, iIndex);

        if (oItems.Click(rcArea, 1))
            CItemData::ClearSticker(oConfig, sKey);
    }
}

void CMenu::ItemView(bool bLarge)
{
    bool bAgent = iSlot == 15;
    int iId = Model(iSlot);
    bool bGloves = CCatalog::Hands(iId);
    bool bCollectible = !CCatalog::Mesh(iId);
    auto &vFinishes = pCatalog->vItems[iId];
    int &iSkin = Skin(iId);
    string sPrefix = ItemKey(iId);
    auto &oFinish = vFinishes[iSkin];
    auto sName = bCollectible ? string{} : pConfig->EditText(sPrefix + "name");
    string sTitle = bCollectible ? oFinish.sName : ItemName(iId);

    if (!bAgent && !bCollectible && iSkin)
        sTitle += " | " + oFinish.sName;

    if (bGloves && iId != 85)
        sTitle = "★ " + sTitle;

    if (!sName.empty())
        sTitle = sName + "  ·  " + sTitle;

    const float fMid = bLarge ? fCanvasWidth * .5f : 606.f;
    const float fBar = bLarge ? std::min(688.f, fCanvasWidth * .6f) : 375.f;
    bool bDecorated = !bAgent && !bCollectible && iSkin != 0;
    bool bHasEmblem = !bGloves && !oFinish.sEmblem.empty() && oFinish.sEmblem != "-";
    float fFactor = bLarge ? clamp(std::min(fCanvasHeight / 900.f, fCanvasWidth / 1450.f), .60f, 1.f) : 1;
    float fLine = bLarge ? 135 * fFactor : bGloves ? 82 : 81;

    if (bLarge)
    {
        auto sDescription = ((bDecorated && !bGloves) || bCollectible) ? CItemData::Subtitle(oFinish) : string{};
        float fBadgeWidth = 0, fGap = 0, fSize = 94 * fFactor;

        if (bDecorated && bHasEmblem && pGraphics->Image(oFinish.sEmblem))
        {
            auto vSpan = pGraphics->ArtBounds(oFinish.sEmblem).second;

            fBadgeWidth = fSize * vSpan.x / std::max(vSpan.x, vSpan.y);
            fGap = 30 * fFactor;
        }

        float fRoom = std::max(1.f, fCanvasWidth - 152 - fBadgeWidth - fGap);
        float fHeadingSize = 55 * fFactor, fCaptionSize = 42 * fFactor;
        auto fnMeasure = [&]
        {
            return std::max(oItems.Width(sTitle, fHeadingSize), oItems.Width(sDescription, fCaptionSize));
        };

        float fFit = clamp(fRoom / std::max(1.f, fnMeasure()), .68f, 1.f);

        fHeadingSize *= fFit;
        fCaptionSize *= fFit;

        float fWidth = std::min(fRoom, fnMeasure());
        float fLeft = fMid - (fBadgeWidth + fGap + fWidth) * .5f;

        if (fBadgeWidth)
            Artwork(oFinish.sEmblem, {fLeft, (fLine - fSize) * .5f, fBadgeWidth, fSize});

        float fHeadingX = fBadgeWidth ? fLeft + fBadgeWidth + fGap : fMid;
        float fAlign = fBadgeWidth ? 0.f : .5f;
        float fHeadingY = !sDescription.empty() ? 46.f * fFactor : bDecorated ? 52.f * fFactor : fLine * .5f;

        oItems.Text(fHeadingX, fHeadingY, sTitle, CTheme::clrWhite, fHeadingSize, fAlign, nullptr, fRoom);
        oItems.Text(fHeadingX, 96 * fFactor, sDescription, CTheme::clrInk, fCaptionSize, fAlign, nullptr, fRoom);
    }
    else if (bDecorated)
    {
        if (bHasEmblem)
            Artwork(oFinish.sEmblem, {fMid - 160, (fLine - 55) * .5f, 55, 55});

        float fHeadingX = bHasEmblem ? fMid - 92 : fMid;
        auto sDescription = bGloves ? string{} : CItemData::Subtitle(oFinish);
        float fSpace = bHasEmblem ? 345 : 550;
        float fAlign = bHasEmblem ? 0 : .5f;
        float fTitleY = sDescription.empty() ? (bGloves ? 27.5f : 30.f) : 28.f;

        oItems.Text(fHeadingX, fTitleY, sTitle, CTheme::clrWhite, 31, fAlign, nullptr, fSpace);
        oItems.Text(fHeadingX, 58, sDescription, CTheme::clrInk, 24, fAlign, nullptr, fSpace);
    }
    else
    {
        float fFit = clamp(592.f / std::max(1.f, oItems.Width(sTitle, 31)), .65f, 1.f);
        auto sSubtitle = bCollectible ? CItemData::Subtitle(oFinish) : string{};
        float fHeadingX = fMid - .5f * std::min(600.f, oItems.Width(sTitle, 31 * fFit));

        oItems.Text(fHeadingX, 29, sTitle, CTheme::clrWhite, 31 * fFit, 0, nullptr, 600);

        if (!sSubtitle.empty())
            oItems.Text(fHeadingX, 57, sSubtitle, CTheme::clrInk, 23.5f);
    }

    int iTitleRank = bAgent && iId != CItemData::arrDefault[Team()][15] ? 5 : oFinish.iRank;

    oItems.Fill({fMid - fBar / 2, fLine, fBar, bGloves ? 6.f : 7.f}, CItemData::Rarity(iTitleRank));

    if (oItems.Tool((bLarge ? fCanvasWidth : 1000) - 33, bLarge ? 42.f : 30.f, 0xf00d, "Close"))
    {
        Back();

        return;
    }

    if (!bLarge && iSkin && oItems.Tool(922, 30, 0xf2ed, "Remove skin", CTheme::clrRed))
    {
        if (bGloves)
        {
            pConfig->EditNumber(SlotKey() + "19") = 85;
            fGloveStart = fTime;

            return;
        }

        iSkin = 0;
    }

    float fLeft = bLarge ? 30.f : 243.f, fToolbarY = bLarge ? fCanvasHeight - 31 : 363.f;

    if (bLarge && bGloves)
    {
        float fModelTop = fLine + 16 + fCanvasHeight * .067f;

        DrawModel({0, fModelTop, fCanvasWidth, fCanvasHeight - fModelTop}, iId, iSkin, sPrefix);
    }

    if (!bAgent && !bCollectible && oItems.Tool(fLeft, fToolbarY, 0xf1de, "Options"))
        Open({Options, {fLeft + 27, fToolbarY - 186, 331, 747}, {}, "Options", sPrefix});

    if (bLarge && !bAgent && iSlot < 15 && iSlot % 3 == 2 && CCatalog::Mesh(iId))
    {
        auto pszHint = bInspectCloser ? "Fit to Window" : "Zoom In";

        if (oItems.Tool(fLeft + 37, fToolbarY, 0xf002, pszHint, bInspectCloser ? CTheme::clrAccent : CTheme::clrInk))
            bInspectCloser = !bInspectCloser;
    }

    if (!bLarge || bGloves)
    {
        if (!bLarge &&
            oItems.Tool(fLeft + (bAgent || bCollectible ? 0 : 37), fToolbarY + (bAgent ? 357 : 0), 0xf065, "Toggle Big Preview"))
            Show(Inspector);

        static constexpr int arrTeamOnly[] = {0, 4, 5, 11, 15, 16, 18, 19, 20, 21, 44, 47, 49, 53, 54, 62, 63};
        bool bBoth = !bAgent && !bCollectible && std::ranges::find(arrTeamOnly, iId) == std::end(arrTeamOnly);
        const auto sOther = "loadout/" + to_string(1 - Team()) + "/";
        const auto sOtherItemKey = sOther + "item" + to_string(iId) + "/";
        const auto sOtherSlot = sOther + to_string(iSlot);
        const bool bShared = bBoth && CItemData::StoredModel(*pConfig, *pCatalog, 1 - Team(), iSlot) == iId &&
                             CItemSelection::SameItem(*pConfig, *pCatalog, iId, sPrefix, sOtherItemKey);

        if (bBoth && oItems.Tool(
                         fLeft + (bLarge ? 37 : 75),
                         fToolbarY,
                         0xf560,
                         "Apply to Both Teams",
                         bShared ? CTheme::clrAccent : CTheme::clrInk))
        {
            CItemSelection::CopySettings(pConfig->mNumbers, sPrefix, sOtherItemKey);
            CItemSelection::CopySettings(pConfig->mText, sPrefix, sOtherItemKey);
            pConfig->EditNumber(sOtherSlot) = iId;
            Toast("Applied to both teams");
        }

        if (bBoth && sHint == "Apply to Both Teams")
            sHintBody = Effective("$Language")
                            ? "高亮表示两队已保存的物品设置相同。点击会覆盖另一队的设置。"
                            : "Highlighted when saved settings match. Click to replace the other team's item settings.";

        if (bAgent && oItems.Tool(fLeft + 37, 720, 0xf2f1, "Replay entrance"))
            fAgentStart = fTime;
    }

    if (!bAgent && iId < 77)
        Stamps((bLarge ? fCanvasWidth : 1000) - 16, bLarge ? fCanvasHeight - 89 : 330, sPrefix);

    if (bLarge)
    {
        if (bGloves)
            return;

        float fHeight = bAgent ? std::min(fCanvasHeight - 262, 925.f) : fCanvasHeight - fLine - 116;
        float fModelTop = bAgent ? (fCanvasHeight - fHeight) * .5f + std::min(26.f, fCanvasHeight * .02f) : fLine + 16;

        if (bCollectible)
            Artwork(vFinishes[iSkin].sIcon, {40, fModelTop + .1f * fHeight, fCanvasWidth - 80, fHeight * .8f});
        else
            DrawModel({40, fModelTop, fCanvasWidth - 80, fHeight}, iId, iSkin, sPrefix);

        return;
    }

    if (bAgent)
        DrawModel({222, 128, 303, 577}, iId, iSkin, sPrefix);
    else
    {
        if (bCollectible)
            Artwork(vFinishes[iSkin].sIcon, iId == 87 ? SBox{487, 110, 266, 195} : SBox{466, 123, 280, 225});
        else
            DrawModel({223, 90, 765, 298}, iId, iSkin, sPrefix);

        oItems.Rule(214, 394, 785);
    }

    float fFilterY = bAgent ? 100.f : 408.f, fFilterX = bAgent ? 538.f : 224.f;

    if (!bAgent && !bCollectible)
    {
        auto sCaption = (iId == 85 ? "" : "★ ") + ItemName(iId);
        SBox rcPick = bGloves ? SBox{338, 343.5f, oItems.Width(sCaption, 21.5f) + 15, 39} : SBox{fFilterX, fFilterY, 156, 32};

        if (bGloves)
        {
            if (oItems.Hover(rcPick))
                oItems.Fill(rcPick, CTheme::clrField, 7);

            oItems.Text(345, 362, sCaption, CTheme::clrInk, 21.5f);
        }
        else
        {
            oItems.Panel(rcPick, 7, CTheme::clrField);
            oItems.ChoicePreview(
                {fFilterX + 8, fFilterY, 120, 32},
                "inventory/model",
                ItemName(iId),
                CTheme::clrInk,
                21,
                oItems.Hover(rcPick));
            oItems.Icon(fFilterX + 138, fFilterY + 16, 0xf078, CTheme::clrInk, 12);
        }

        if (oItems.Click(rcPick))
        {
            auto vModels = ModelOptions(iSlot);
            float fHeight = std::min(442.f, 13 + 39.f * vModels.size()), fPickerWidth = rcPick.fWidth;

            for (int iModel : vModels)
                fPickerWidth = std::max(fPickerWidth, oItems.Width(ItemName(iModel), 21.5f) + 44);

            if (bGloves)
                Open({PickModel, {rcPick.Right() + 3, 272, 375, 364}, {}, "Gloves"});
            else
                Open({PickModel, {rcPick.Mid() - fPickerWidth * .5f, rcPick.Cy() - fHeight * .5f, fPickerWidth, fHeight}});
        }

        if (!bGloves)
            fFilterX += 162;
    }

    SBox rcSort{fFilterX, fFilterY, 112, 32};

    oItems.Panel(rcSort, 7, CTheme::clrField);
    oItems.Text(fFilterX + 8, fFilterY + 16, CItemData::arrSortNames[iSort], CTheme::clrInk, 21);
    oItems.Icon(fFilterX + 96, fFilterY + 16, 0xf078, CTheme::clrInk, 12);

    if (oItems.Click(rcSort))
        Open({PickModel, {rcSort.fX, rcSort.Cy() - 65.5f, rcSort.fWidth, 131}, {}, "Sort"});

    fFilterX += 119;

    SBox rcSearch{fFilterX, fFilterY, 984 - fFilterX, 32};

    oItems.Panel(rcSearch, 7, CTheme::clrField);

    if (oItems.Input(rcSearch, "skinsearch", sFilter, "Search"))
        mScroll["skins"] = mMotion["scrollskins"] = 0;

    const int iColumnCount = bAgent ? 3 : 5;
    SBox rcGrid = bAgent ? SBox{538, 140, 447, 618} : bCollectible ? SBox{224, 450, 761, 302} : SBox{224, 452, 761, 306};
    const auto &vOrder = ItemOrder(iId, bAgent);

    if ((bGloves || bCollectible) && !iSort && sFilter.empty() && fTime - fGloveStart <= fDelta + .0001f)
    {
        int iSelectedRow = int(std::ranges::find(vOrder, iSkin) - vOrder.begin()) / iColumnCount;

        mScroll["skins"] = mMotion["scrollskins"] = std::max(0, iSelectedRow * 156 - 6);
    }

    const auto nRows = (vOrder.size() + iColumnCount - 1) / iColumnCount;
    float fTop = rcGrid.fY - oItems.Scroller("skins", rcGrid, 156.f * nRows);

    oItems.Clip(rcGrid);

    if (vOrder.empty())
        oItems.Text(rcGrid.Mid(), rcGrid.fY + 72, "No results", CTheme::clrMuted, 22, .5f);

    const Color clrHovered = CColor::Themed(CColor::Rgb(0x262837), CColor::Rgb(0xcfcfd1, 175));
    const Color clrIdle = CColor::Themed(CColor::Rgb(0x1b1b25, 140), CColor::Rgb(0xf1f1f1, 142));
    const int iFirst = std::max(0, int((rcGrid.fY - fTop) / 156.f)) * iColumnCount;
    const int iEnd = std::min(int(vOrder.size()), (int((rcGrid.Bottom() - fTop) / 156.f) + 1) * iColumnCount);
    const float fCellWidth = bAgent ? 149.f : 151.25f;

    for (int iCell = iFirst; iCell < iEnd; ++iCell)
    {
        const int iIndex = vOrder[iCell];
        SBox rcArea{rcGrid.fX + (iCell % iColumnCount) * fCellWidth, fTop + 156 * (iCell / iColumnCount), fCellWidth - 6, 126};
        const auto &oCellFinish = bAgent ? pCatalog->vItems[iIndex][0] : vFinishes[iIndex];
        bool bSelected = bAgent ? iIndex == iId : iIndex == iSkin;
        SBox rcHit{rcArea.fX, rcArea.fY, rcArea.fWidth, 151};
        bool bHover = oItems.Hover(rcHit);
        float fGlow = oItems.Animate("item-hover/" + to_string(iCell), float(bHover), 19);

        oItems.Panel(rcArea, 11, CColor::Mix(clrIdle, clrHovered, fGlow));

        if (bCollectible)
            Artwork(
                oCellFinish.sIcon,
                iId == 87 ? SBox{rcArea.Mid() - 55, rcArea.Cy() - 48, 110, 90}
                          : SBox{rcArea.Mid() - 61, rcArea.Cy() - 51, 122, 99});
        else
            oItems.Picture(oCellFinish.sIcon, bAgent ? rcArea.In(10.f) : SBox{rcArea.Mid() - 66, rcArea.Cy() - 51, 132, 99});

        if (bSelected)
        {
            oItems.Dot(rcArea.Right() - 12, rcArea.fY + 12, 6, CTheme::clrAccent);
            oItems.Dot(rcArea.Right() - 12, rcArea.fY + 12, 4.6f, CColor::Rgb(0x16171c));
            oItems.Dot(rcArea.Right() - 12, rcArea.fY + 12, 2.6f, CTheme::clrAccent);
        }

        int iRank = bAgent ? (iIndex == CItemData::arrDefault[Team()][15] ? 0 : 5) : oCellFinish.iRank;

        oItems.Fill({rcArea.fX, rcArea.Bottom() - 4, rcArea.fWidth, 4}, CItemData::Rarity(iRank));

        auto &fTimer = mMotion["item-label/" + to_string(iCell)];

        fTimer = bHover ? fTimer + fDelta : 0;
        oItems.Marquee(
            {rcArea.fX, rcArea.Bottom(), rcArea.fWidth - 4, 30},
            bAgent ? ItemName(iIndex) : oCellFinish.sName,
            CTheme::clrWhite,
            19,
            fTimer);

        if (bHover)
        {
            iHovered = bAgent ? iIndex : iId;
            iHoverSkin = bAgent ? 0 : iIndex;
            rcHintBox = rcHit;
        }

        if (oItems.Click(rcHit))
        {
            if (bAgent)
            {
                pConfig->EditNumber(SlotKey() + "15") = iIndex;
                fYaw = fPitch = 0;
            }
            else
                iSkin = iIndex;
        }
    }

    oItems.EndClip();
}

void CMenu::ItemPane(SPopup &oPopup)
{
    auto rcBounds = oPopup.rcBounds;

    if (oPopup.eType == Sticker)
    {
        if (oPopup.iIndex < 0 || oPopup.iIndex >= 5)
        {
            Close();

            return;
        }

        const auto sKey = CItemData::StickerKey(oPopup.sKey, oPopup.iIndex);

        oItems.Text(rcBounds.fX + 15, rcBounds.fY + 20, "Stickers", CTheme::clrWhite, 22, 0, pBold);
        oItems.Text(
            rcBounds.Right() - 54,
            rcBounds.fY + 20,
            (Effective("$Language") ? "槽位 " : "Slot ") + to_string(oPopup.iIndex + 1),
            CTheme::clrAccent,
            20,
            1);

        if (oItems.Tool(rcBounds.Right() - 24, rcBounds.fY + 21, 0xf2ed, "Clear slot", CTheme::clrRed))
        {
            CItemData::ClearSticker(*pConfig, sKey);
            Close();

            return;
        }

        SBox rcView{rcBounds.fX + 4, rcBounds.fY + 39, rcBounds.fWidth - 8, rcBounds.fHeight - 44};
        float fOffset = oItems.Scroller("decals", rcView, 53 * ((pCatalog->iDecals + 4) / 5));

        oItems.Clip(rcView);

        for (int iIndex = 0; iIndex < pCatalog->iDecals; iIndex++)
        {
            SBox rcArea{rcBounds.fX + 6 + 51 * (iIndex % 5), rcBounds.fY + 43 + 53 * (iIndex / 5) - fOffset, 49, 49};

            if (rcArea.Bottom() < rcView.fY || rcArea.fY > rcView.Bottom())
                continue;

            if (oItems.Hover(rcArea))
                oItems.Fill(rcArea, CTheme::clrField, 8);

            oItems.Picture("decal" + to_string(iIndex), rcArea);

            if (oItems.Click(rcArea))
            {
                pConfig->EditNumber(sKey) = iIndex + 1;
                Close();
            }
        }

        oItems.EndClip();

        return;
    }

    const bool bWear = oPopup.sTitle == "Wear", bSort = oPopup.sTitle == "Sort", bGloves = oPopup.sTitle == "Gloves";
    vector<int> vValues;

    if (bWear)
        vValues = {0, 9, 19, 40, 60};
    else if (bSort)
        vValues = {0, 1, 2};
    else
        vValues = ModelOptions(iSlot);

    int iActive = bSort ? iSort : Model(iSlot);

    if (bWear)
        iActive = vValues[CItemData::WearIndex(oItems.Value(oPopup.oValue))];

    SBox rcView = rcBounds.In(bWear ? 7.f : 6.5f);

    if (bGloves)
    {
        oItems.Text(rcBounds.Mid(), rcBounds.fY + 23, "Gloves", CTheme::clrWhite, 22.5f, .5f, pBold);
        rcView = {rcBounds.fX + 7.5f, rcBounds.fY + 47.5f, rcBounds.fWidth - 15, rcBounds.fHeight - 52};
    }

    const auto sKey = "pick" + to_string(iSlot) + oPopup.sTitle;
    const Color clrHighlight = CColor::Themed(CColor::Rgb(0xffffff, 17), CColor::Rgb(0x182245, 24));
    const Color clrNormal = CColor::Themed(CColor::Rgb(0xbebec5), CColor::Rgb(0x464651));
    float fRowY = rcView.fY - oItems.Scroller(sKey, rcView, 39.f * vValues.size());

    if (39.f * vValues.size() > rcView.fHeight)
        rcView.fWidth -= 9;

    oItems.Clip(rcView);

    for (int iIndex = 0; iIndex < int(vValues.size()); ++iIndex, fRowY += 39)
    {
        SBox rcRow{rcView.fX, fRowY, rcView.fWidth, 39};

        if (rcRow.Bottom() <= rcView.fY || fRowY >= rcView.Bottom())
            continue;

        float fHover = oItems.Animate(sKey + "/" + to_string(iIndex), oItems.Hover(rcRow) ? 1.f : 0.f, 25);

        oItems.Fill(rcRow, CColor::Alpha(clrHighlight, fHover), 10);

        auto clrColor = CColor::Mix(clrNormal, CTheme::clrWhite, std::max(fHover, float(vValues[iIndex] == iActive)));
        string sLabel;

        if (bWear)
            sLabel = CItemData::arrWearNames[iIndex];
        else if (bSort)
            sLabel = CItemData::arrSortNames[iIndex];
        else
            sLabel = ItemName(vValues[iIndex]);

        if (bGloves)
            oItems.Text(rcBounds.fX + 87, rcRow.Cy(), "★ " + sLabel, clrColor, 21.5f, 0, nullptr, rcRow.fWidth - 93);
        else
            oItems.Text(rcBounds.fX + 22, rcRow.Cy(), sLabel, clrColor, 21.5f, 0, nullptr, rcRow.fWidth - 21);

        if (!oItems.Click(rcRow))
            continue;

        if (bWear)
            oItems.Base(oPopup.oValue) = vValues[iIndex];
        else if (bSort)
            iSort = iIndex;
        else
        {
            pConfig->EditNumber(SlotKey() + to_string(iSlot)) = vValues[iIndex];
            fYaw = fPitch = fSwing = fIdle = 0;
            fGloveStart = fTime;
            sFilter.clear();
        }

        if (!bWear)
            mScroll["skins"] = mMotion["scrollskins"] = 0;

        Close();
    }

    oItems.EndClip();
}

void CMenu::ItemOptions(SPopup &oPopup)
{
    const auto pUi = CControls::Mark();
    auto rcBounds = oPopup.rcBounds;
    const auto &sKey = oPopup.sKey;
    float fPanelX = rcBounds.fX + 9, fPanelY = rcBounds.fY;
    auto &oConfig = *pConfig;

    oItems.Text(fPanelX + 8, fPanelY + 24, "Options", CTheme::clrWhite, 23, 0, pBold);

    const Color clrPanel = CColor::Themed(CColor::Rgb(0x111219, 84), CColor::Rgb(0xf1f1f1, 142));
    auto fnCard = [&](float fTop, float fHeight)
    {
        oItems.Panel({fPanelX, fPanelY + fTop, 313, fHeight}, 18, clrPanel);
    };

    const bool bChinese = Effective("$Language") != 0;

    auto fnRow = [&](float fCenterY, SSetting oField, string sSuffix = "", const char *pszDescription = nullptr)
    {
        oField.sKey = sKey + (sSuffix.empty() ? oField.sLabel : sSuffix);

        const SBox rcField{fPanelX, fPanelY + fCenterY - 20, 313, 40};

        oItems.Row(rcField, oField, true);

        if (pszDescription && sGuideTitle == oField.sLabel && oItems.Hover(rcField))
            sHintBody = pszDescription;
    };

    auto fnInput = [&](float fCenterY, string sLabel, string sId, bool bNumeric = false)
    {
        const bool bInactive = bNumeric && Effective(sKey + "StatTrak") <= 0;

        oItems.Text(fPanelX + 23, fPanelY + fCenterY + 1, sLabel, bInactive ? CTheme::clrMuted : CTheme::clrInk, 21.6f);

        SBox rcArea{fPanelX + 183, fPanelY + fCenterY - 15, 107, 30};

        oItems.Fill(rcArea, bInactive ? CColor::Alpha(CTheme::clrField, .6f) : CTheme::clrField, 8);

        const auto sField = sKey + sId;

        if (bInactive)
        {
            // A binding can disable the counter while its editor owns focus.
            // Do not clear another input or create an empty saved value here.
            if (ImGui::GetActiveID() == ImGui::GetID(("##" + sField).c_str()))
                ImGui::ClearActiveID();

            oItems.Literal(
                rcArea.fX + 7,
                rcArea.Cy(),
                CItemData::CounterText(oConfig, sField),
                CTheme::clrDim,
                21,
                0,
                nullptr,
                rcArea.fWidth - 14);

            return;
        }

        const CScopedValue oEnabled(bInput, bInput && !bUsed);
        const auto iFlags = bNumeric ? ImGuiInputTextFlags_CharsDecimal : 0;

        oItems.Input(rcArea, sField, oConfig.EditText(sField), bNumeric ? "0" : "", false, iFlags);
    };

    fnCard(49, 136);
    fnInput(76, "Name", "name");
    fnRow(117, pUi->Range("Seed", 0, 1000));

    auto oColors = pUi->Swatch("Colors", 0, {.sKey = sKey + "Colors"});

    oItems.Text(fPanelX + 23, fPanelY + 157, "Colors", CTheme::clrInk, 21.6f);

    SBox rcSwatch{fPanelX + 265, fPanelY + 146, 20, 20};

    if (oItems.Hover(rcSwatch.In(-5)))
        oItems.Fill(rcSwatch.In(-5), CColor::Rgb(0xffffff, 18), 8);

    int iModel = Model(iSlot), iSkin = Skin(iModel);

    auto fnChip = [&](int iIndex)
    {
        int iSaved = Effective(oColors.sKey + (iIndex ? to_string(iIndex) : ""));

        return iSaved ? Color(iSaved) : ItemColor(iModel, iSkin, iIndex);
    };

    oItems.Gradient(rcSwatch, fnChip(0), fnChip(1), 7);
    mFields[oColors.sKey] = oColors;
    RightClick({fPanelX, fPanelY + 137, 313, 39}, oColors);

    if (oItems.Click(rcSwatch.In(-7)))
        Open({Colors, {rcBounds.fX + 307, fPanelY + 40, 331, 464}, oColors, "Colors", oColors.sKey});

    fnCard(194.5f, 96);

    auto oWear = pUi->Range("Wear", 0, 100, "%", {.sKey = sKey + "Wear"});
    int iWearPercent = oItems.Value(oWear);
    SBox rcWearRow{fPanelX + 8, fPanelY + 202.5f, 297, 40};

    if (oItems.Hover(rcWearRow) || vPopups.back().sTitle == "Wear")
        oItems.Fill(rcWearRow, CColor::Themed(CColor::Rgb(0xffffff, 12), CColor::Rgb(0x243359, 12)), 11);

    oItems.Text(fPanelX + 23, fPanelY + 223, "Wear", CTheme::clrInk, 21.6f);
    oItems.Text(fPanelX + 274, fPanelY + 223, CItemData::arrWearNames[CItemData::WearIndex(iWearPercent)], CTheme::clrInk, 20, 1);
    oItems.Icon(fPanelX + 284, fPanelY + 222, 0xf054, CTheme::clrInk, 13);

    if (oItems.Click(rcWearRow))
        Open({PickModel, {rcBounds.Right() - 9, rcWearRow.Cy() - 52.25f, 175, 209}, oWear, "Wear"});

    SBox rcLine{fPanelX + 23, fPanelY + 257, 266, 8};

    if (oItems.Drag(rcLine.In(-8), oWear.sKey))
    {
        int iPercent = int(std::round(100 * (fX - rcLine.fX) / rcLine.fWidth));

        iWearPercent = oItems.Base(oWear) = clamp(iPercent, 0, 100);
    }

    mFields[oWear.sKey] = oWear;
    RightClick({fPanelX, fPanelY + 195, 313, 95}, oWear);

    constexpr float arrWidths[] = {.07f, .08f, .23f, .07f, .55f};
    constexpr int arrPalette[] = {0x198692, 0x9ec242, 0xffdd49, 0xff9546, 0xf15538};

    oItems.Border(rcLine.In(-1.5f), 5, CColor::Rgb(0xffffff, 23));

    float fSegmentX = rcLine.fX;

    for (int iIndex = 0; iIndex < 5; iIndex++)
    {
        ImDrawFlags iFlags = ImDrawFlags_RoundCornersNone;

        if (iIndex == 0)
            iFlags = ImDrawFlags_RoundCornersLeft;

        if (iIndex == 4)
            iFlags = ImDrawFlags_RoundCornersRight;

        auto vStart = oItems.Pos(fSegmentX, rcLine.fY);

        fSegmentX += rcLine.fWidth * arrWidths[iIndex];

        auto vEnd = oItems.Pos(fSegmentX + .35f, rcLine.Bottom());

        pDraw->AddRectFilled(vStart, vEnd, CColor::Alpha(CColor::Rgb(arrPalette[iIndex]), fAlpha), 4 * fScale, iFlags);
    }

    oItems.Gradient(rcLine, CColor::Rgb(0xffffff, 29), CColor::Rgb(0, 17), 4, true);

    float fMarkerX = rcLine.fX + rcLine.fWidth * iWearPercent / 100;
    auto vLeft = oItems.Pos(fMarkerX - 4, fPanelY + 250);
    auto vRight = oItems.Pos(fMarkerX + 4, fPanelY + 250);

    pDraw->AddTriangleFilled(vLeft, vRight, oItems.Pos(fMarkerX, fPanelY + 255), CColor::Alpha(CTheme::clrWhite, fAlpha));
    fnCard(300, 96);
    fnRow(328, pUi->Combo("StatTrak", "None|Static|Increment"));
    fnInput(367, "Value", "value", true);
    fnCard(405.5f, 333);

    const auto pszSavedOnly =
        bChinese ? "仅保存设置，当前预览不显示此效果。" : "Saved only. This effect is unavailable in the current preview.";
    const auto fnStyle = [pUi](const char *pszLabel)
    {
        return pUi->Combo(pszLabel, CMenuDefaults::szModelStyles, {.iColor = 0x303652});
    };

    // Keep the stored keys stable when disambiguating the two overlay labels.
    fnRow(434, fnStyle("Model"), "Model0", bChinese ? "设置预览物品的材质。" : "Sets the material of the preview item.");
    fnRow(
        473.5f,
        fnStyle(bChinese ? "模型叠加层" : "Model Overlay"),
        "Overlay1",
        bChinese ? "在预览物品上叠加第二层材质。" : "Applies a second material over the preview item.");
    fnRow(513, fnStyle("Arms"), "Arms2", pszSavedOnly);
    fnRow(552.5f, fnStyle(bChinese ? "手臂叠加层" : "Arms Overlay"), "Overlay3", pszSavedOnly);
    fnRow(591.5f, pUi->Toggle("Colorize StatTrak", {.iColor = 0xffffff}));
    fnRow(631, pUi->Toggle("Glow", {.iColor = 0xecebf0}));
    fnRow(670.5f, pUi->Toggle("Cloth Physics", true), "", pszSavedOnly);
    fnRow(710, pUi->Toggle("Remove Sleeves"), "", pszSavedOnly);
}
