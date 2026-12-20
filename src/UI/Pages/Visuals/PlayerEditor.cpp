#include "UI/Pages/Catalog/PageCatalog.h"
#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include <numbers>

class CPlayerEditor
{
  public:
    inline static constexpr char szEspNames[] =
        "Bounding Box|Name|Distance|Health Bar|Ammo Bar|Skeleton|"
        "Unarmored|Defuser|Blind|Scoped|Reload|Immunity|Slowed|Vulnerable|Bomb|Hostage|Defuse|Pin Pulled|Money|Order Priority|Delay|"
        "Text|Icon|Readiness Bar|Bomb|Defuser|Taser|Hit Chance|Hitboxes";
    inline static const auto vEspNames = CControls::Mark()->Split(szEspNames);

    inline static constexpr int arrSkeletonLinks[][2] = {
        {7, 6},
        {6, 5},
        {5, 1},
        {5, 9},
        {9, 10},
        {10, 11},
        {5, 13},
        {13, 14},
        {14, 15},
        {1, 17},
        {17, 18},
        {18, 19},
        {1, 20},
        {20, 21},
        {21, 22},
    };

    static string EspGroup(int iIndex)
    {
        return iIndex < 6 ? "Main" : iIndex < 21 ? "Flags" : iIndex < 27 ? "Weapon" : "Aimbot";
    }

    static bool IsBar(int iIndex)
    {
        return iIndex == 3 || iIndex == 4 || iIndex == 23;
    }

    static bool IsMarker(int iIndex)
    {
        return iIndex == 0 || iIndex == 5 || iIndex == 28;
    }

    static bool IsIcon(int iIndex)
    {
        return iIndex == 22 || (iIndex >= 24 && iIndex <= 26);
    }

    static int EspEdge(int iIndex)
    {
        if (iIndex == 3 || (iIndex >= 24 && iIndex <= 26))
            return 0;

        if (iIndex == 1)
            return 1;

        if ((iIndex >= 6 && iIndex <= 20) || iIndex == 27)
            return 2;

        return 3;
    }

    struct SPreviewTag
    {
        int iId, iEdge, iOrder;
        SSetting oItem;
        float fSize;
        Color clrTint;
        float fRowHeight;
        SBox rcBounds{};

        SBox Target() const
        {
            if (!IsBar(iId))
                return rcBounds;

            if (iEdge % 2)
                return {rcBounds.fX, rcBounds.fY - 3, rcBounds.fWidth, rcBounds.fHeight + 6};

            return {rcBounds.fX - 3, rcBounds.fY, rcBounds.fWidth + 6, rcBounds.fHeight};
        }
    };

    // Work in menu coordinates so thin strokes have the same hit tolerance at any DPI.
    static SBox StrokeTarget(ImVec2 vMouse, ImVec2 vStart, ImVec2 vEnd, float fRadius)
    {
        float fDeltaX = vEnd.x - vStart.x, fDeltaY = vEnd.y - vStart.y, fLengthSq = fDeltaX * fDeltaX + fDeltaY * fDeltaY;
        float fProjection =
            fLengthSq > 0 ? clamp(((vMouse.x - vStart.x) * fDeltaX + (vMouse.y - vStart.y) * fDeltaY) / fLengthSq, 0.f, 1.f) : 0.f;
        float fX = vStart.x + fProjection * fDeltaX, fY = vStart.y + fProjection * fDeltaY;
        float fOffsetX = vMouse.x - fX, fOffsetY = vMouse.y - fY;

        if (fOffsetX * fOffsetX + fOffsetY * fOffsetY >= fRadius * fRadius)
            return {};

        return {fX - fRadius, fY - fRadius, fRadius * 2, fRadius * 2};
    }

    static void LayoutEdge(
        SBox rcFrame, bool bLarge, int iEdge, const vector<SPreviewTag *> &vBars, const vector<SPreviewTag *> &vLabels)
    {
        bool bVertical = !(iEdge % 2);
        float fMargin = vBars.empty() && (iEdge == 1 || iEdge == 2) ? 1.f : 4.f;

        for (auto *pBar : vBars)
        {
            float fWidth = std::min(7.f, 3 * pBar->fSize);

            if (bVertical)
                pBar->rcBounds =
                    {iEdge == 0 ? rcFrame.fX - fMargin - fWidth : rcFrame.Right() + fMargin, rcFrame.fY, fWidth, rcFrame.fHeight};
            else
                pBar->rcBounds =
                    {rcFrame.fX, iEdge == 1 ? rcFrame.fY - fMargin - fWidth : rcFrame.Bottom() + fMargin, rcFrame.fWidth, fWidth};

            bool bCompactLeft = iEdge == 0 && vBars.size() == 1 && vLabels.size() < 8;

            fMargin += fWidth + (bCompactLeft ? 1 : vBars.size() == 1 ? 7 : 4);
        }

        if (vLabels.empty())
            return;

        float fSpace = bVertical ? rcFrame.fHeight : iEdge == 1 ? rcFrame.fY - (bLarge ? 8 : 118) : 758 - rcFrame.Bottom();
        const float fAvailableHeight = std::max(1.f, fSpace - (bVertical ? 0.f : fMargin));
        float fTotal = 0;

        for (auto *pItem : vLabels)
            fTotal += pItem->fRowHeight;

        int iColumns = bVertical ? 1 : clamp(int(ceilf(fTotal / fAvailableHeight)), 1, 4);
        float fLine = 0, fOffset = 0;

        for (int iIndex = 0; iIndex < int(vLabels.size()); ++iIndex)
        {
            if (iIndex % iColumns == 0)
                fLine = 0;

            fLine = std::max(fLine, vLabels[iIndex]->fRowHeight);

            if (iIndex % iColumns == iColumns - 1 || iIndex + 1 == int(vLabels.size()))
                fOffset += fLine;
        }

        float fScale = std::min(1.f, fAvailableHeight / std::max(1.f, fOffset));

        fOffset = 0;

        for (int iIndex = 0; iIndex < int(vLabels.size()); ++iIndex)
        {
            auto &oTag = *vLabels[iIndex];
            float fHeight = fScale * oTag.fRowHeight;

            if (iIndex % iColumns == 0)
                fLine = 0;

            fLine = std::max(fLine, fHeight);

            if (bVertical)
            {
                float fAvailable = iEdge == 0 ? rcFrame.fX - (bLarge ? 6 : 607) : 994 - rcFrame.Right();
                float fWidth = clamp(fAvailable - fMargin, 1.f, bLarge ? 168.f : 79.f);
                float fX = iEdge ? rcFrame.Right() + fMargin : rcFrame.fX - fMargin - fWidth;

                oTag.rcBounds = {fX, rcFrame.fY + fOffset, fWidth, fHeight};
            }
            else
            {
                float fWidth = rcFrame.fWidth / iColumns;
                float fX = rcFrame.fX + (iIndex % iColumns) * fWidth;
                float fY = iEdge == 1 ? rcFrame.fY - fMargin - fOffset - fHeight : rcFrame.Bottom() + fMargin + fOffset;

                oTag.rcBounds = {fX, fY, fWidth, fHeight};
            }

            if (iIndex % iColumns == iColumns - 1 || iIndex + 1 == int(vLabels.size()))
                fOffset += fLine;
        }
    }

    static int DropEdge(SBox rcFrame, float fX, float fY, int iPrevious)
    {
        // Outside the frame, keep a side label near a corner on its own side.
        // Inside, use the nearest edge with a small dead band at the diagonals.
        const std::array arrScores{rcFrame.fX - fX, rcFrame.fY - fY, fX - rcFrame.Right(), fY - rcFrame.Bottom()};
        int iEdge = int(std::ranges::max_element(arrScores) - arrScores.begin());

        return arrScores[iPrevious] + 5 >= arrScores[iEdge] ? iPrevious : iEdge;
    }

    static float SlotDistance(SBox rcSlot, int iEdge, bool bBar, float fX, float fY)
    {
        if (bBar)
            return iEdge % 2 ? fabsf(fY - rcSlot.Cy()) : fabsf(fX - rcSlot.Mid());

        if (rcSlot.Has(fX, fY))
            return 0;

        if (!(iEdge % 2))
            return fabsf(fY - rcSlot.Cy());

        // Top/bottom rows can wrap. Measure in cells so wide columns don't
        // outweigh a full row of vertical movement.
        float fDeltaX = (fX - rcSlot.Mid()) / std::max(rcSlot.fWidth, 1.f);
        float fDeltaY = (fY - rcSlot.Cy()) / std::max(rcSlot.fHeight, 1.f);

        return fDeltaX * fDeltaX + fDeltaY * fDeltaY;
    }

    static SSetting EspField(const string &sPrefix, int iIndex)
    {
        constexpr int arrDefaults[] = {1, 3, 10, 12, 22, 24, 25, 26, 28};
        bool bChecked = sPrefix == "2/0" ? std::ranges::find(arrDefaults, iIndex) != std::end(arrDefaults) : iIndex == 1;

        return CControls::Mark()->Toggle(
            vEspNames[iIndex],
            bChecked,
            {.sKey = sPrefix + "/ESP Items/" + EspGroup(iIndex) + "/" + vEspNames[iIndex]});
    }

    static Color EspColor(int iIndex, const string &sKey)
    {
        if (iIndex == 1 && sKey.starts_with("2/1/"))
            return CColor::Rgb(0xffffff, 184);

        if (iIndex == 0)
            return CColor::Rgb(0xffffff, 200);

        if (iIndex == 3)
            return CColor::Rgb(0xff4664, 200);

        if (iIndex == 4)
            return CColor::Rgb(0x91aaff, 230);

        if (iIndex == 6 || (iIndex >= 12 && iIndex <= 17) || iIndex == 20 || iIndex == 24)
            return CColor::Rgb(0xff3250, 210);

        if ((iIndex >= 8 && iIndex <= 11) || iIndex == 25)
            return CColor::Rgb(0xa0c8ff, 210);

        if (iIndex == 18)
            return CColor::Rgb(0x91f091, 210);

        if (iIndex == 19)
            return CColor::Rgb(0xffb432, 210);

        if (iIndex == 23)
            return CColor::Rgb(0xffc878);

        return CColor::Rgb(0xffffff, 210);
    }

    static string EspText(int iIndex)
    {
        switch (iIndex)
        {
        case 1:
            return "Hexsync";
        case 2:
            return "12 m";
        case 12:
            return "Slow";
        case 18:
            return "$3200";
        case 19:
            return "#1";
        case 20:
            return "45 ms";
        case 21:
            return "Preview";
        case 27:
            return "75%";
        default:
            return vEspNames[iIndex];
        }
    }

    static SSetting ScaleField(const string &sPrefix)
    {
        return CControls::Mark()->Toggle("Scale together", {.sKey = sPrefix + "/ESP Items/Scale together"});
    }

    static SPopup EspEditor(const SSetting &oField, int iId, float fX, float fY)
    {
        const auto pUi = CControls::Mark();
        const auto sKey = oField.sKey + "/Color";
        auto oColorField = pUi->Swatch(oField.sLabel, EspColor(iId, oField.sKey), {.sKey = sKey});
        SPopup oPanel{Colors, {fX, fY, 330, 440}, std::move(oColorField), oField.sLabel, sKey};
        const bool bHasMode = iId == 6 || iId == 12 || iId == 20;

        if (iId == 3 || bHasMode)
            oPanel.iIndex = iId == 20 ? 2 : 1;

        auto &vRows = oPanel.vRows;

        if (IsBar(iId))
        {
            vRows = pUi->Rows(
                oField,
                pUi->Combo("Mode", "Default|Static|Gradient", iId == 3 ? 0 : 1),
                pUi->Toggle("Background", true),
                pUi->Toggle("Shadow", {.iColor = 0x282830}));

            if (iId != 23)
                vRows.push_back(pUi->Combo("Format", "Hidden|Absolute|Percentage", 1));

            if (iId == 3)
                vRows.push_back(
                    pUi->MultiCombo("Expected Damage", "He Grenades|Bombs|Molotovs|Infernos", 15, {.iColor = 0xff4664}));

            oPanel.rcBounds.fHeight = iId == 3 ? 669.f : iId == 23 ? 581.f : 630.f;
        }
        else if (iId == 22)
        {
            vRows = pUi->Rows(
                oField,
                pUi->Toggle("Inverted"),
                pUi->MultiCombo("Selection", "Weapon|Grenades", 1),
                pUi->Combo("First Row", "Weapon|Grenades"),
                pUi->MultiCombo("Dimming", "On Deploy|On Reload|On Empty Clip", 6),
                pUi->Toggle("Ammo Clip Rect"),
                pUi->Toggle("Show Numbers on Low Ammo"),
                pUi->Toggle("Show All Grenades"),
                pUi->Swatch("Pin Pulled", CColor::Rgb(0xff3250, 210)));
            oPanel.rcBounds.fHeight = 780;
        }
        else if (iId == 26)
        {
            vRows = pUi->Rows(oField, pUi->Toggle("Inverted"), pUi->Swatch("In-Hand Color", CColor::Rgb(0xff3250, 210)));
            oPanel.rcBounds.fHeight = 533;
        }
        else if (IsIcon(iId) || IsMarker(iId))
        {
            vRows = pUi->Rows(oField);

            if (iId == 28)
                oPanel.rcBounds.fHeight = 489;
        }
        else
        {
            vRows = pUi->Rows(oField);

            if (bHasMode)
                vRows.push_back(pUi->Combo("Mode", iId == 6 ? "Default|Separate" : "Default|Gradient", 1));

            vRows.push_back(pUi->Combo("Font", "Regular|Small|Monospace|Bold", iId == 1 ? 0 : 1));
            vRows.push_back(pUi->Combo("Case", "Default|Upper|Lower", iId == 1 || iId == 18 ? 0 : 1));

            if (iId == 1)
                vRows.push_back(pUi->Toggle("Draw Avatar"));

            oPanel.rcBounds.fHeight = iId == 1 ? 582.f : bHasMode ? 581.f : 533.f;
        }

        pUi->AssignKeys(oField.sKey, vRows);

        return oPanel;
    }
};

void CPageCatalog::AddPlayerFields(vector<SCatalogEntry> &vEntries, const string &sPrefix)
{
    const int iCount = sPrefix == "2/1" ? 27 : 29;

    for (int iIndex = 0; iIndex < iCount; ++iIndex)
    {
        auto oField = CPlayerEditor::EspField(sPrefix, iIndex);
        auto sGroup = CPlayerEditor::EspGroup(iIndex);

        vEntries.push_back({Players, "ESP Items", {sGroup}, oField});

        auto oEditor = CPlayerEditor::EspEditor(oField, iIndex, 0, 0);

        for (size_t nRow = 1; nRow < oEditor.vRows.size(); ++nRow)
            vEntries.push_back({Players, "ESP Items", {sGroup, oField.sLabel}, std::move(oEditor.vRows[nRow])});
    }

    vEntries.push_back({Players, "ESP Items", {}, CPlayerEditor::ScaleField(sPrefix)});
}

void CMenu::LocatePlayerItem(const string &sKey)
{
    const string sPrefix = Prefix();
    const bool bTeammate = sPrefix == "2/1";

    Open({EspItems, {619, 120, 370, bTeammate ? 598.f : 692.f}, {}, "ESP Items", sPrefix});

    for (int iIndex = 0; iIndex < (bTeammate ? 27 : 29); ++iIndex)
    {
        const auto oField = CPlayerEditor::EspField(sPrefix, iIndex);

        if (!sKey.starts_with(oField.sKey + "/"))
            continue;

        const auto rcBounds = vPopups.back().rcBounds;

        Open(CPlayerEditor::EspEditor(oField, iIndex, rcBounds.Right() - 8, rcBounds.fY));

        return;
    }
}

void CMenu::EspPane(SPopup &oPopup)
{
    auto rcBounds = oPopup.rcBounds;

    oItems.Text(rcBounds.fX + 17, rcBounds.fY + 28, "ESP Items", CTheme::clrWhite, 23);
    oItems.Rule(rcBounds.fX + 2, rcBounds.fY + 55, rcBounds.fWidth - 4);

    struct SSection
    {
        int iFirst, iEnd;
        float fY, fStoredHeight;
    };

    for (auto oGroup : {SSection{0, 6, 64, 127}, {6, 21, 200, 254}, {21, 27, 463, 128}, {27, 29, 599, 85}})
    {
        if (oGroup.iFirst == 27 && oPopup.sKey == "2/1")
            break;

        oItems.Panel(
            {rcBounds.fX + 8, rcBounds.fY + oGroup.fY, 353, oGroup.fStoredHeight},
            14,
            CColor::Themed(CColor::Rgb(0x05070e, 67), CColor::Rgb(0x121c40, 8)));
        oItems.Text(
            rcBounds.fX + 22,
            rcBounds.fY + oGroup.fY + 21,
            CPlayerEditor::EspGroup(oGroup.iFirst),
            CTheme::clrInk,
            20,
            0,
            pBold);

        auto fnChipWidth = [&](int iIndex)
        {
            float fTextWidth = oItems.Width(CPlayerEditor::vEspNames[iIndex], 21);

            return ceilf(fTextWidth + (fTextWidth > 90 ? 27 : 24));
        };

        for (int iRow = oGroup.iFirst; iRow < oGroup.iEnd; iRow += 3)
        {
            int iEnd = std::min(oGroup.iEnd, iRow + 3);
            float fWidth = 0;

            for (int iIndex = iRow; iIndex < iEnd; ++iIndex)
                fWidth += fnChipWidth(iIndex);

            float fChipScale = std::min(1.f, (322 - (iEnd - iRow - 1) * 7) / fWidth);
            float fChipX = rcBounds.fX + 24;

            for (int iIndex = iRow; iIndex < iEnd; ++iIndex)
            {
                auto oItem = CPlayerEditor::EspField(oPopup.sKey, iIndex);

                mFields[oItem.sKey] = oItem;

                SBox rcChip{
                    fChipX,
                    rcBounds.fY + oGroup.fY + 42 + (iRow - oGroup.iFirst) / 3 * 42,
                    fnChipWidth(iIndex) * fChipScale,
                    34
                };

                bool bSelected = oItems.Value(oItem) != 0;
                float fSelection = oItems.Animate("esp/" + oItem.sKey, float(bSelected), 24, float(bSelected));
                const bool bHover = oItems.Hover(rcChip);
                float fHover = oItems.Animate("chip/" + oItem.sKey, float(bHover), 20);

                oItems.Fill(
                    rcChip,
                    CColor::Alpha(
                        CColor::Themed(CColor::Rgb(0xffffff), CColor::Rgb(0x243684)),
                        .015f + fSelection * .041f + fHover * .062f),
                    7);
                oItems.Border(
                    rcChip,
                    7,
                    CColor::Mix(CColor::Alpha(CTheme::clrMuted, .13f), CColor::Alpha(CTheme::clrAccent, .50f), fSelection));
                oItems.Text(
                    rcChip.Mid(),
                    rcChip.Cy(),
                    oItem.sLabel,
                    CColor::Mix(CTheme::clrInk, CTheme::clrWhite, fSelection),
                    21 * fChipScale,
                    .5f);

                if (bHover)
                {
                    rcHintBox = {rcBounds.fX, rcChip.fY, rcBounds.fWidth, rcChip.fHeight};
                    sHint = "Left-click to toggle, right-click to customize";
                }

                if (oItems.Click(rcChip, 1))
                    Open(CPlayerEditor::EspEditor(oItem, iIndex, fX, fY));

                if (oItems.Click(rcChip))
                    oItems.Base(oItem) = !bSelected;

                fChipX = rcChip.Right() + 7;
            }
        }
    }
}

void CMenu::PlayerView(bool bLarge)
{
    int &iSide = pConfig->oUi.EditNumber("side");
    string sPrefix = Prefix();
    auto oUniform = CPlayerEditor::ScaleField(sPrefix);

    if (!bLarge)
    {
        float fSlide = oItems.Animate("relations", float(iSide), 20, float(iSide));
        float fLeft = 692 - 12 * fSlide, fRight = 806 - 85 * fSlide;

        for (int iIndex = 0; iIndex < 2; ++iIndex)
        {
            float fButtonX = iIndex ? fRight : fLeft, fSelection = iIndex ? fSlide : 1 - fSlide;
            SBox rcButton{fButtonX - 15, 82, 32 + (iIndex ? 92.f : 70.f) * fSelection, 32};
            auto pszName = iIndex ? "Teammates" : "Enemies";

            if (oItems.Hover(rcButton))
                oItems.Fill(rcButton, CColor::Alpha(CTheme::clrAccent, .06f), 8);

            oItems.Icon(fButtonX, 98, iIndex ? 0xf503 : 0xf007, CColor::Mix(CTheme::clrMuted, CTheme::clrAccent, fSelection), 16);

            if (fSelection > .03f)
                oItems.Text(
                    fButtonX + (iIndex ? 21 : 19),
                    98,
                    pszName,
                    CColor::Alpha(CTheme::clrAccent, fSelection),
                    21.5f,
                    0,
                    pBold,
                    (iIndex ? 105 : 85) * fSelection);

            if (oItems.Click(rcButton) && iSide != iIndex)
            {
                iSide = iIndex;
                iLastModel = -1;

                return;
            }
        }

        float fLineX = 841 + 12 * fSlide;

        oItems.Fill({fLineX, 90, 1, 16}, CTheme::clrLine);

        const char *pszHint = iSide ? "Customize Teammate ESP" : "Customize Enemy ESP";

        if (oItems.Tool(fLineX + 27 + fSlide, 98, 0xf022, pszHint))
            Open({EspItems, {619, 120, 370, iSide ? 598.f : 692.f}, {}, "ESP Items", sPrefix});

        SBox rcArrow{fLineX + 49, 82, 32, 32};
        Color clrTint = oItems.Value(oUniform) ? CTheme::clrAccent : CColor::Mix(CTheme::clrMuted, CTheme::clrAccent, .52f);

        if (oItems.Tool(fLineX + 65, 98, 0xf424, "When disabled, ESP items are scaled individually", clrTint))
            oItems.Base(oUniform) = !oItems.Value(oUniform);

        RightClick(rcArrow, oUniform);
    }
    else if (oItems.Tool(965, 30, 0xf00d, "Close"))
        Back();

    if (!bLarge && eOverlay == PlayerLarge)
        return;

    SBox rcFrame = bLarge ? SBox{355, 85, 290, 590} : SBox{687, 167, 224, 483};
    bool bEnabled = Effective(sPrefix + (iSide ? "/TEAMMATE/Enabled" : "/ENEMY/Enabled"), iSide) != 0;
    float fEnlarge = oItems.Animate("player-scale/" + sPrefix, float(bEnabled), 21, float(bEnabled));
    SBox rcArea = bLarge ? SBox{0, 80, 1000, 600} : SBox{614.5f, 217 - 30 * fEnlarge, 369, 402 + 66 * fEnlarge};
    int iCount = bEnabled ? (iSide ? 27 : 29) : 0;
    int iPreset = clamp(Effective("$ESP Scale"), 0, 5);
    float fDisplayScale = (iPreset ? .2f * (iPreset + 3) : 1) * (bLarge ? 1.25f : 1);
    vector<CPlayerEditor::SPreviewTag> vTags;

    vTags.reserve(iCount);

    for (int iIndex = 0; iIndex < iCount; ++iIndex)
    {
        auto oItem = CPlayerEditor::EspField(sPrefix, iIndex);

        if (!oItems.Value(oItem))
            continue;

        auto &sKey = oItem.sKey;
        int iEdge = clamp(pConfig->Number(sKey + "/Edge", CPlayerEditor::EspEdge(iIndex)), 0, 3);
        int iOrder = pConfig->Number(sKey + "/Order", iIndex);
        float fSize = fDisplayScale * clamp(pConfig->EditNumber(sKey + "/Size", 100), 50, 200) * .01f;
        Color clrTint = Effective(sKey + "/Color", CPlayerEditor::EspColor(iIndex, sKey));
        float fHeight = iIndex == 22                    ? (Effective(sKey + "/Selection", 1) == 3 ? 34.f : 16.f)
                        : CPlayerEditor::IsIcon(iIndex) ? 18.f
                                                        : 14.f;

        vTags.push_back({iIndex, iEdge, iOrder, std::move(oItem), fSize, clrTint, fHeight * fSize});
    }

    // The menu clears sDrag on mouse-up. Keep the preview selection only
    // between consecutive frames of this view, never in the saved settings.
    const string sView = (bLarge ? "player/large/" : "player/inline/") + sPrefix + "/";
    const int iFrameIndex = ImGui::GetFrameCount();

    auto fnContinued = [&](const string &sId)
    {
        // Motion stores floats. Keep both frame stamps exactly representable.
        constexpr int iFrameMask = 0xffffff;

        return std::exchange(mMotion[sId], float(iFrameIndex & iFrameMask)) == float((iFrameIndex - 1) & iFrameMask);
    };

    const bool bConsecutive = fnContinued(sView + "frame");
    const bool bEditing = oItems.sNumberKey.starts_with("caption/");
    const bool bReleased = bConsecutive && ImGui::IsMouseReleased(0);
    float &fPending = mMotion[sView + "pending"];
    float &fEdgeHint = mMotion[sView + "edge"];
    CPlayerEditor::SPreviewTag *pDrag = nullptr;
    int iSourceEdge = -1;

    if (bInput && !bEditing && !bUsed && ImGui::IsMousePosValid())
    {
        for (auto &oTag : vTags)
        {
            if (CPlayerEditor::IsMarker(oTag.iId))
                continue;

            bool bHeld = sDrag == oTag.oItem.sKey && ImGui::IsMouseDragging(0);

            if (!bHeld && !(bReleased && fPending == oTag.iId + 1))
                continue;

            pDrag = &oTag;
            iSourceEdge = oTag.iEdge;

            int iPrevious = bConsecutive && fPending == oTag.iId + 1 ? int(fEdgeHint) : iSourceEdge;

            oTag.iEdge = CPlayerEditor::DropEdge(rcFrame, fX, fY, iPrevious);
            fEdgeHint = float(oTag.iEdge);
            bUsed = true;
            break;
        }
    }

    const bool bCarrying = pDrag && !bReleased;

    fPending = bCarrying ? float(pDrag->iId + 1) : 0.f;

    if (bCarrying)
    {
        sHint.clear();
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    }

    for (int iEdge : {1, 3})
    {
        int iLabelCount = 0, iBarCount = 0;

        for (auto &oTag : vTags)
        {
            if (iEdge != oTag.iEdge || CPlayerEditor::IsMarker(oTag.iId))
                continue;

            if (CPlayerEditor::IsBar(oTag.iId))
                ++iBarCount;
            else
                ++iLabelCount;
        }

        float fSpace = iEdge == 1 ? rcFrame.fY - (bLarge ? 8 : 118) : 758 - rcFrame.Bottom();
        float fDesired = std::max(0.f, 4 + float((iLabelCount + 3) / 4) * 12 + iBarCount * 11 - fSpace);
        float fInset = oItems.Animate(sView + "inset/" + to_string(iEdge), fDesired, 20, fDesired);

        if (iEdge == 1)
        {
            rcFrame.fY += fInset;
            rcArea.fY += fInset;
        }

        rcFrame.fHeight -= fInset;
        rcArea.fHeight -= fInset;
    }

    DrawModel(rcArea, iSide ? 34 : 24, 0, "player", false);

    auto fnPoint = [&](int iIndex)
    {
        auto vLandmark = pGraphics->arrLandmarks[iIndex];
        float fExtent = rcArea.fHeight * 1.023f * 1.5f;

        return ImVec2{rcArea.Mid() + fExtent * vLandmark.x, rcArea.Cy() + fExtent * vLandmark.y};
    };

    auto fnHighlighted = [&](const CPlayerEditor::SPreviewTag &oTag)
    {
        if (vPopups.empty())
            return false;

        if (vPopups.back().eType == EspItems)
            return mMotion["chip/" + oTag.oItem.sKey] > .5f;

        return vPopups.back().sKey == oTag.oItem.sKey + "/Color";
    };

    const ImVec2 vMouse{fX, fY};

    for (auto &oTag : vTags)
    {
        if (!CPlayerEditor::IsMarker(oTag.iId))
            continue;

        if (oTag.iId == 0)
        {
            const ImVec2 vCorners[] = {
                {rcFrame.fX, rcFrame.fY},
                {rcFrame.Right(), rcFrame.fY},
                {rcFrame.Right(), rcFrame.Bottom()},
                {rcFrame.fX, rcFrame.Bottom()}
            };

            for (int iIndex = 0; iIndex < 4 && !oTag.rcBounds.fWidth; ++iIndex)
                oTag.rcBounds = CPlayerEditor::StrokeTarget(vMouse, vCorners[iIndex], vCorners[(iIndex + 1) % 4], 4.f);

            auto vStart = oItems.Pos(rcFrame.fX, rcFrame.fY);
            auto vEnd = oItems.Pos(rcFrame.Right(), rcFrame.Bottom());

            pDraw->AddRect(vStart, vEnd, CColor::Alpha(oTag.clrTint, fAlpha), 0, 0, std::max(1.f, fScale * oTag.fSize));
        }
        else if (oTag.iId == 5)
        {
            const float fWidth = 1.3f * fScale * oTag.fSize;
            const Color clrColor = CColor::Alpha(oTag.clrTint, fAlpha);

            for (auto [iFirst, iLast] : CPlayerEditor::arrSkeletonLinks)
            {
                auto vFrom = fnPoint(iFirst), vTo = fnPoint(iLast);

                if (!oTag.rcBounds.fWidth)
                    oTag.rcBounds = CPlayerEditor::StrokeTarget(vMouse, vFrom, vTo, 5.f);

                pDraw->AddLine(oItems.Pos(vFrom.x, vFrom.y), oItems.Pos(vTo.x, vTo.y), clrColor, fWidth);
            }
        }
        else
        {
            const auto vHead = fnPoint(7);

            oTag.rcBounds = {vHead.x - 7, vHead.y - 7, 14, 14};

            const bool bVisible = oItems.Hover(oTag.rcBounds) || fnHighlighted(oTag);
            const float fMarkerOpacity = oItems.Animate(sView + "markers", float(bVisible), 24);

            if (fMarkerOpacity < .01f)
                continue;

            oItems.Dot(
                vHead.x,
                vHead.y,
                6 * oTag.fSize,
                CColor::Alpha(Effective(oTag.oItem.sKey + "/Color1", CColor::Rgb(0xff3250, 210)), fMarkerOpacity));

            for (int iLandmark : {5, 1})
            {
                auto vPos = fnPoint(iLandmark);

                oItems.Dot(vPos.x, vPos.y, 4 * oTag.fSize, CColor::Alpha(oTag.clrTint, fMarkerOpacity));
            }
        }
    }

    // Layout reserves the real destination. Only the visible copy follows
    // the pointer, so animations never feed back into insertion hit testing.
    auto fnPlace = [&](CPlayerEditor::SPreviewTag &oTag, SBox rcSlot)
    {
        const string sId = sView + to_string(oTag.iId);
        const bool bHeld = bCarrying && &oTag == pDrag;

        if (!fnContinued(sId + "/frame"))
        {
            mMotion[sId + "/x"] = rcSlot.Mid();
            mMotion[sId + "/y"] = rcSlot.Cy();
            mMotion[sId + "/lift"] = mMotion[sId + "/hover"] = 0;
        }

        const float fLift = oItems.Animate(sId + "/lift", float(bHeld), 26);

        if (bHeld)
        {
            const bool bVertical = !(oTag.iEdge % 2);

            SBox rcRail{
                oTag.iEdge == 2 ? rcFrame.Right() : rcFrame.fX,
                oTag.iEdge == 3 ? rcFrame.Bottom() : rcFrame.fY,
                bVertical ? 2.f : rcFrame.fWidth,
                bVertical ? rcFrame.fHeight : 2.f
            };

            oItems.Fill(rcRail, CColor::Alpha(CTheme::clrAccent, .46f * fLift));

            auto rcGuide = rcSlot.In(-2);

            oItems.Fill(rcGuide, CColor::Alpha(CTheme::clrAccent, .14f * fLift), 3);
            oItems.Border(rcGuide, 3, CColor::Alpha(CTheme::clrAccent, .72f * fLift));
        }

        SBox rcBounds = rcSlot;

        if (CPlayerEditor::IsBar(oTag.iId))
        {
            // Carry a short sample when rotating the bar between axes.
            float &fLength = oTag.iEdge % 2 ? rcBounds.fWidth : rcBounds.fHeight;

            fLength = std::lerp(fLength, std::min(88.f, fLength), fLift);
        }

        if (bHeld)
        {
            float fDragX = fX - mMotion[sView + "grabX"] * rcBounds.fWidth;
            float fDragY = fY - mMotion[sView + "grabY"] * rcBounds.fHeight;

            rcBounds.fX = clamp(fDragX, bLarge ? 6.f : 607.f, 994.f - rcBounds.fWidth);
            rcBounds.fY = clamp(fDragY, bLarge ? 8.f : 118.f, 758.f - rcBounds.fHeight);
            mMotion[sId + "/x"] = rcBounds.Mid();
            mMotion[sId + "/y"] = rcBounds.Cy();
        }
        else
        {
            rcBounds.fX = oItems.Animate(sId + "/x", rcSlot.Mid(), 24, rcSlot.Mid()) - rcBounds.fWidth * .5f;
            rcBounds.fY = oItems.Animate(sId + "/y", rcSlot.Cy(), 24, rcSlot.Cy()) - rcBounds.fHeight * .5f;
        }

        if (fLift > .01f)
        {
            SBox rcPlate = rcBounds.In(-3);

            oItems.Shadow(rcPlate, 4, CColor::Alpha(CColor::Rgb(0, 140), fLift), 7);
            oItems.Fill(rcPlate, CColor::Alpha(CColor::Themed(CColor::Rgb(0x151722, 220), CColor::Rgb(0xe8ebfa, 228)), fLift), 4);
            oItems.Border(rcPlate, 4, CColor::Alpha(CTheme::clrAccent, .62f * fLift));
        }

        oTag.rcBounds = rcBounds;

        return rcBounds;
    };

    auto fnDrawBar = [&](CPlayerEditor::SPreviewTag &oTag)
    {
        const auto &sKey = oTag.oItem.sKey;
        bool bVertical = !(oTag.iEdge % 2);
        auto rcBounds = fnPlace(oTag, oTag.rcBounds);
        bool bHealth = oTag.iId == 3;
        int iMode = Effective(sKey + "/Mode", bHealth ? 0 : 1);
        int iFormatId = oTag.iId == 23 ? 0 : Effective(sKey + "/Format", 1);
        float fFill = bHealth ? .5f : oTag.iId == 4 ? .8f : .65f;
        auto clrEnd = Color(Effective(sKey + "/Color1", CColor::Rgb(0x64ff64, 200)));

        if (Effective(sKey + "/Shadow"))
            oItems.Shadow(rcBounds, 1, Effective(sKey + "/Shadow.rgb", CColor::Rgb(0x282830)), 5);

        if (Effective(sKey + "/Background", 1))
            oItems.Fill(rcBounds.In(-1), CColor::Rgb(0x050609, 186), 1);

        if (bVertical)
        {
            rcBounds.fY += rcBounds.fHeight * (1 - fFill);
            rcBounds.fHeight *= fFill;
        }
        else
            rcBounds.fWidth *= fFill;

        if (iMode == 1)
            oItems.Fill(rcBounds, oTag.clrTint);
        else
        {
            if (!iMode)
                clrEnd = CColor::Mix(oTag.clrTint, clrEnd, fFill);

            oItems.Gradient(rcBounds, bVertical ? oTag.clrTint : clrEnd, bVertical ? clrEnd : oTag.clrTint, 0, bVertical);
        }

        if (bHealth && (Effective(sKey + "/Expected Damage", 15) & 15))
        {
            // One fixed 15-point example on the 50-point preview bar.
            constexpr float fFraction = 15.f / 50.f;
            SBox rcSample = rcBounds;

            if (bVertical)
                rcSample.fHeight *= fFraction;
            else
            {
                rcSample.fWidth *= fFraction;
                rcSample.fX = rcBounds.Right() - rcSample.fWidth;
            }

            Color clrTint = Effective(sKey + "/Expected Damage.rgb", CColor::Rgb(0xff4664));
            float fPulse = .5f - .5f * cosf(fTime * 2 * std::numbers::pi_v<float>);

            // Keep the pulse legible when the static bar and sample share a tint.
            oItems.Fill(rcSample, CColor::Alpha(CColor::Rgb(0x080a12, 108), (1 - fPulse) * (clrTint >> 24) / 255.f));
            oItems.Fill(rcSample, CColor::Alpha(clrTint, fPulse));
        }

        if (iFormatId)
        {
            string sLabel = to_string(int(roundf(fFill * 100)));

            if (iFormatId == 2)
                sLabel += "%";
            else if (oTag.iId == 4)
                sLabel = "24";

            float fLabelX = bVertical ? rcBounds.Mid() : rcBounds.Right(), fLabelY = bVertical ? rcBounds.fY : rcBounds.Cy();

            if (bVertical)
            {
                float fInset = std::max(0.f, oItems.Width(sLabel, 12 * oTag.fSize) * .5f - rcBounds.fWidth * .5f - 5.f);

                fLabelX += oTag.iEdge == 0 ? fInset : -fInset;
            }

            oItems.Text(fLabelX + 1, fLabelY + 1, sLabel, CColor::Rgb(0), 12 * oTag.fSize, .5f);
            oItems.Text(fLabelX, fLabelY, sLabel, CColor::Rgb(0xffffff), 12 * oTag.fSize, .5f);
        }
    };

    auto fnDrawSymbol = [&](ImTextureID hTexture, ImVec2 vStart, ImVec2 vEnd, bool bFlipped, Color clrTint)
    {
        ImVec2 vUV0{bFlipped ? 1.f : 0.f, 0}, vUV1{bFlipped ? 0.f : 1.f, 1};

        pDraw->AddImage(hTexture, vStart, vEnd, vUV0, vUV1, CColor::Alpha(clrTint, fAlpha));
    };

    auto fnDrawLabel = [&](CPlayerEditor::SPreviewTag &oTag)
    {
        auto &sKey = oTag.oItem.sKey;
        auto rcBounds = oTag.rcBounds;

        if (oTag.iId == 22)
        {
            int iSelection = Effective(sKey + "/Selection", 1);
            bool bBoth = iSelection == 3, bAll = Effective(sKey + "/Show All Grenades") != 0;
            bool bSwap = bBoth && Effective(sKey + "/First Row");
            float fRowHeight = rcBounds.fHeight / (bBoth ? 2 : 1);
            float fLimit = std::min(rcBounds.fWidth, bLarge ? 150.f : 66.f);
            float fSymbolWidth = std::min(fLimit, fRowHeight * 3.42f);

            if (oTag.iEdge == 0)
                rcBounds.fX = rcBounds.Right() - fSymbolWidth;

            if (oTag.iEdge % 2)
                rcBounds.fX = rcBounds.Mid() - fSymbolWidth * .5f;

            rcBounds.fWidth = fSymbolWidth;
            rcBounds = fnPlace(oTag, rcBounds);

            bool bFlipped = Effective(sKey + "/Inverted") != 0;

            auto fnSymbol = [&](const char *pszName, SBox rcSymbol, Color clrSymbol)
            {
                auto hSymbolTexture = pGraphics->Image(pszName, rcSymbol.fHeight * fScale);

                if (!hSymbolTexture)
                    return;

                auto vStart = oItems.Pos(rcSymbol.fX, rcSymbol.fY);
                auto vEnd = oItems.Pos(rcSymbol.Right(), rcSymbol.Bottom());

                fnDrawSymbol(hSymbolTexture, vStart, vEnd, bFlipped, clrSymbol);
            };

            if (!iSelection)
                oItems.Border(rcBounds, 4, CTheme::clrLine);

            if (iSelection & 1)
            {
                float fCenterY = rcBounds.fY + fRowHeight * (bSwap ? 1.5f : .5f);
                int iDimmingMask = Effective(sKey + "/Dimming", 6);
                bool bLow = Effective(sKey + "/Show Numbers on Low Ammo") != 0;
                float fOpacity = 1.f;

                if ((iDimmingMask & 2) && Effective(sPrefix + "/ESP Items/Flags/Reload", !iSide))
                    fOpacity = .68f;
                else if ((iDimmingMask & 4) && bLow)
                    fOpacity = .38f;
                else if (iDimmingMask & 1)
                    fOpacity = .65f + .25f * cosf(fTime * 2);

                fnSymbol(
                    "esp/awp",
                    {rcBounds.fX, fCenterY - fSymbolWidth / 6.84f, fSymbolWidth, fSymbolWidth / 3.42f},
                    CColor::Alpha(oTag.clrTint, fOpacity));

                if (Effective(sKey + "/Ammo Clip Rect"))
                {
                    oItems.Fill({rcBounds.fX, fCenterY + fRowHeight * .39f, fSymbolWidth, 2}, CColor::Rgb(0x080810, 150));
                    oItems.Fill({rcBounds.fX, fCenterY + fRowHeight * .39f, fSymbolWidth * (bLow ? .15f : .8f), 2}, oTag.clrTint);
                }

                if (bLow)
                {
                    oItems.Dot(rcBounds.Right() - 4, fCenterY, 6, CColor::Rgb(0x181820, 208));
                    oItems.Text(rcBounds.Right() - 4, fCenterY, "3", oTag.clrTint, 13, .5f);
                }
            }

            if (iSelection & 2)
            {
                float fCenterY = rcBounds.Bottom() - fRowHeight * (bSwap ? 1.5f : .5f);
                const char *arrIcons[] = {"esp/hegrenade", "esp/flashbang", "esp/smokegrenade", "esp/molotov"};
                constexpr float arrWidths[] = {68.f / 90, 84.f / 90, 42.f / 90, 62.f / 90};
                float fHeight = std::min(fRowHeight * .9f, fSymbolWidth / (bAll ? 3.5f : 1.f));
                float fGrenadeX = rcBounds.Mid() - .5f * fHeight * (bAll ? 3.44f : arrWidths[0]);
                bool bShow = Effective(sPrefix + "/ESP Items/Flags/Pin Pulled") || oItems.Hover(rcBounds);

                for (int iIndex = 0; iIndex < (bAll ? 4 : 1); ++iIndex)
                {
                    float fWidth = arrWidths[iIndex] * fHeight;
                    Color clrTint =
                        iIndex == 0 && bShow ? Effective(sKey + "/Pin Pulled", CColor::Rgb(0xff3250, 210)) : oTag.clrTint;

                    fnSymbol(arrIcons[iIndex], {fGrenadeX, fCenterY - fHeight * .5f, fWidth, fHeight}, clrTint);
                    fGrenadeX += fWidth + .2f * fHeight;
                }
            }

            return;
        }

        if (CPlayerEditor::IsIcon(oTag.iId))
        {
            auto pszIcon = oTag.iId == 24 ? "esp/c4" : oTag.iId == 25 ? "esp/defuser" : "esp/taser";
            float fAspectRatio = oTag.iId == 24 ? 1.f : oTag.iId == 25 ? 1.12f : 1.3f;
            float fIconWidth = std::min({rcBounds.fWidth, rcBounds.fHeight * fAspectRatio * .73f, 14 * oTag.fSize}),
                  fIconHeight = fIconWidth / fAspectRatio;

            if (oTag.iEdge == 0)
                rcBounds.fX = rcBounds.Right() - fIconWidth;

            if (oTag.iEdge % 2)
                rcBounds.fX = rcBounds.Mid() - fIconWidth * .5f;

            rcBounds.fWidth = fIconWidth;
            rcBounds = fnPlace(oTag, rcBounds);

            bool bFlipped = oTag.iId == 26 && Effective(sKey + "/Inverted");

            if (oTag.iId == 26 && oItems.Hover(rcBounds))
                oTag.clrTint = Effective(sKey + "/In-Hand Color", CColor::Rgb(0xff3250, 210));

            if (auto hSymbolTexture = pGraphics->Image(pszIcon, fIconHeight * fScale))
            {
                auto vStart = oItems.Pos(rcBounds.fX, rcBounds.Cy() - fIconHeight * .5f);
                auto vEnd = oItems.Pos(rcBounds.Right(), rcBounds.Cy() + fIconHeight * .5f);

                fnDrawSymbol(hSymbolTexture, vStart, vEnd, bFlipped, oTag.clrTint);
            }

            return;
        }

        int iFont = Effective(sKey + "/Font", oTag.iId == 1 ? 0 : 1);
        int iTextCase = Effective(sKey + "/Case", oTag.iId == 1 || oTag.iId == 18 ? 0 : 1);
        auto sText = pConfig->EditText(sKey + "/Text");
        bool bCustom = !sText.empty();

        if (!bCustom)
            sText = CPlayerEditor::EspText(oTag.iId);

        if (oTag.iId == 6 && Effective(sKey + "/Mode", 1))
        {
            bool bAlternate = std::fmod(fTime, 6.f) > 3.f;

            if (!bCustom)
                sText = bAlternate ? "No Helmet" : "No Armor";

            if (bAlternate)
                oTag.clrTint = Effective(sKey + "/Color1", CColor::Rgb(0xffb432, 210));
        }

        if ((oTag.iId == 12 || oTag.iId == 20) && Effective(sKey + "/Mode", 1))
        {
            float fProgress = .5f + .5f * sinf(fTime * 1.27f);
            Color clrMiddle = Effective(sKey + "/Color1", CColor::Rgb(0xffb432, 210));

            if (oTag.iId == 12)
                oTag.clrTint = CColor::Mix(oTag.clrTint, clrMiddle, fProgress);
            else
            {
                oTag.clrTint =
                    fProgress < .5f
                        ? CColor::Mix(oTag.clrTint, clrMiddle, 2 * fProgress)
                        : CColor::Mix(clrMiddle, Effective(sKey + "/Color2", CColor::Rgb(0xffffff, 210)), 2 * fProgress - 1);

                if (!bCustom)
                    sText = to_string(int(120 - 105 * fProgress)) + " ms";
            }
        }

        if (Effective("$Language") && !bCustom)
            sText = CLanguage::Text(sText);

        for (auto &chByte : sText)
        {
            if (iTextCase == 1 && chByte >= 'a' && chByte <= 'z')
                chByte -= 'a' - 'A';

            if (iTextCase == 2 && chByte >= 'A' && chByte <= 'Z')
                chByte += 'a' - 'A';
        }

        auto pFace = iFont == 3 ? pBold : pFont;
        float fSize = rcBounds.fHeight * (iFont == 1 ? .82f : oTag.iId == 1 && !bCustom ? 1.32f : 1.f);
        bool bAvatar = oTag.iId == 1 && Effective(sKey + "/Draw Avatar");

        bool bAscii = std::ranges::none_of(
            sText,
            [](unsigned char chByte)
            {
                return chByte >= 128;
            });

        bool bMono = iFont == 2 && bAscii;
        float fSpace = bAvatar ? rcBounds.fHeight + 2 : 0;

        auto fnMeasure = [&]
        {
            if (bMono)
                return sText.size() * .58f * fSize;

            if (!bCustom)
                return oItems.Width(sText, fSize, pFace);

            auto pFontFace = bAscii ? pFace : pFont;

            return pFontFace->CalcTextSizeA(fSize * fScale, FLT_MAX, 0, sText.c_str()).x / fScale;
        };

        fSize *= clamp((rcBounds.fWidth - fSpace) / std::max(1.f, fnMeasure()), .65f, 1.f);

        float fWidth = std::min(rcBounds.fWidth, fnMeasure() + fSpace);
        float fTextX = oTag.iEdge == 0 ? rcBounds.Right() - fWidth : oTag.iEdge == 2 ? rcBounds.fX : rcBounds.Mid() - fWidth * .5f;

        rcBounds = fnPlace(oTag, {fTextX, rcBounds.fY, fWidth, rcBounds.fHeight});
        fTextX = rcBounds.fX;

        if (bAvatar)
        {
            Avatar(fTextX + rcBounds.fHeight * .5f, rcBounds.Cy(), rcBounds.fHeight * .5f);
            fTextX += fSpace;
        }

        if (bMono)
        {
            oItems.Clip(oTag.rcBounds);

            for (auto chByte : sText)
            {
                if (fTextX > oTag.rcBounds.Right())
                    break;

                oItems.Text(fTextX + .29f * fSize, rcBounds.Cy(), string(1, chByte), oTag.clrTint, fSize, .5f);
                fTextX += .58f * fSize;
            }

            oItems.EndClip();
        }
        else
            oItems.Literal(fTextX, rcBounds.Cy(), sText, oTag.clrTint, fSize, 0, pFace, std::max(1.f, fWidth - fSpace));
    };

    for (int iEdge = 0; iEdge < 4; ++iEdge)
    {
        vector<CPlayerEditor::SPreviewTag *> vBars, vLabels;

        for (auto &oTag : vTags)
            if (oTag.iEdge == iEdge && !CPlayerEditor::IsMarker(oTag.iId))
                (CPlayerEditor::IsBar(oTag.iId) ? vBars : vLabels).push_back(&oTag);

        auto fnEarlier = [](auto *pFirst, auto *pLast)
        {
            return pFirst->iOrder < pLast->iOrder;
        };

        std::ranges::stable_sort(vBars, fnEarlier);
        std::ranges::stable_sort(vLabels, fnEarlier);
        CPlayerEditor::LayoutEdge(rcFrame, bLarge, iEdge, vBars, vLabels);

        if (pDrag && pDrag->iEdge == iEdge)
        {
            const bool bBar = CPlayerEditor::IsBar(pDrag->iId);
            auto &vPeers = bBar ? vBars : vLabels;
            auto itFrom = std::ranges::find(vPeers, pDrag);

            auto itTo = std::ranges::min_element(
                vPeers,
                {},
                [&](CPlayerEditor::SPreviewTag *pItem)
                {
                    return CPlayerEditor::SlotDistance(pItem->rcBounds, iEdge, bBar, fX, fY);
                });

            const bool bChanged = itFrom != itTo || iEdge != iSourceEdge;

            if (itFrom != itTo)
            {
                if (itFrom < itTo)
                    std::rotate(itFrom, itFrom + 1, itTo + 1);
                else
                    std::rotate(itTo, itFrom, itFrom + 1);

                CPlayerEditor::LayoutEdge(rcFrame, bLarge, iEdge, vBars, vLabels);
            }

            if (bReleased && bChanged)
            {
                pConfig->EditNumber(pDrag->oItem.sKey + "/Edge") = iEdge;

                int iOrder = 0;

                for (auto *pPeer : vPeers)
                    pConfig->EditNumber(pPeer->oItem.sKey + "/Order") = iOrder++;
            }
        }

        for (auto *pBar : vBars)
            if (pBar != pDrag)
                fnDrawBar(*pBar);

        for (auto *pLabel : vLabels)
            if (pLabel != pDrag)
                fnDrawLabel(*pLabel);
    }

    if (pDrag)
    {
        if (CPlayerEditor::IsBar(pDrag->iId))
            fnDrawBar(*pDrag);
        else
            fnDrawLabel(*pDrag);
    }

    // Labels and bars are drawn over the marker strokes. Let them take overlapping hits first.
    const CPlayerEditor::SPreviewTag *pHovered = nullptr;

    if (!bEditing && !pDrag)
        for (const auto &oTag : vTags)
        {
            if (!oTag.rcBounds.fWidth || (!sDrag.empty() && sDrag != oTag.oItem.sKey) || !oItems.Hover(oTag.Target()))
                continue;

            pHovered = &oTag;

            if (!CPlayerEditor::IsMarker(oTag.iId))
                break;
        }

    bool bOverTag = pDrag || pHovered;

    for (auto &oTag : vTags)
    {
        auto &sKey = oTag.oItem.sKey;
        const SBox rcTarget = oTag.Target();
        const bool bHover = pHovered == &oTag;
        const float fGlow = oItems.Animate(sView + to_string(oTag.iId) + "/hover", float(bHover || fnHighlighted(oTag)), 23);

        if (fGlow > .01f && oTag.iId == 0)
            oItems.Border(rcFrame.In(-2 * fGlow), 0, CColor::Alpha(CTheme::clrAccent, .52f * fGlow));
        else if (fGlow > .01f && oTag.iId == 5)
        {
            for (auto [iFirst, iLast] : CPlayerEditor::arrSkeletonLinks)
            {
                auto vFrom = fnPoint(iFirst), vTo = fnPoint(iLast);

                pDraw->AddLine(
                    oItems.Pos(vFrom.x, vFrom.y),
                    oItems.Pos(vTo.x, vTo.y),
                    CColor::Alpha(CTheme::clrAccent, .33f * fGlow * fAlpha),
                    (1.3f * oTag.fSize + 2) * fScale);
            }
        }
        else if (fGlow > .01f && &oTag != pDrag)
        {
            const auto rcHalo = rcTarget.In(-2 * fGlow);

            oItems.Fill(rcHalo, CColor::Alpha(CTheme::clrAccent, .09f * fGlow), 3);
            oItems.Border(rcHalo, 3, CColor::Alpha(CTheme::clrAccent, .38f * fGlow));

            if (CPlayerEditor::IsBar(oTag.iId) && bHover)
                for (int iRing = 12; iRing > 0; --iRing)
                    oItems.Dot(fX, fY, iRing * 1.65f, CColor::Alpha(CColor::Rgb(0x62adff, 9 - iRing / 2), fGlow));
        }

        if (!bHover)
            continue;

        bool bCaption = !CPlayerEditor::IsBar(oTag.iId) && !CPlayerEditor::IsIcon(oTag.iId) && !CPlayerEditor::IsMarker(oTag.iId);

        if (bCaption && ImGui::IsMouseDoubleClicked(0))
        {
            oItems.sNumberKey = "caption/" + sKey;
            oItems.sNumber = pConfig->EditText(sKey + "/Text");
            oItems.bNumberFocus = bUsed = true;
            continue;
        }

        auto sName = Effective("$Language") ? CLanguage::Text(oTag.oItem.sLabel) : oTag.oItem.sLabel;

        for (char &chByte : sName)
            if (chByte >= 'A' && chByte <= 'Z')
                chByte += 'a' - 'A';

        sHint = "ESP/" + sName;

        if (!CPlayerEditor::IsMarker(oTag.iId))
            sHint += "\n· Hold M1 to move the item";

        sHint += "\n· Use M2 to customize the item\n· Use mouse wheel to resize";

        if (bCaption)
            sHint += "\n· Double-click to edit text";

        rcHintBox = oTag.rcBounds;

        float fWheel = ImGui::GetIO().MouseWheel;

        if (fWheel && !ImGui::IsMouseDown(0))
        {
            int iSize = clamp(pConfig->EditNumber(sKey + "/Size", 100) + (fWheel > 0 ? 25 : -25), 50, 200);

            pConfig->EditNumber(sKey + "/Size") = iSize;

            if (oItems.Value(oUniform))
                for (int iIndex = 0; iIndex < iCount; ++iIndex)
                    pConfig->EditNumber(CPlayerEditor::EspField(sPrefix, iIndex).sKey + "/Size") = iSize;
        }

        if (oItems.Click(rcTarget, 1))
            Open(CPlayerEditor::EspEditor(oTag.oItem, oTag.iId, fX, fY));

        if (!CPlayerEditor::IsMarker(oTag.iId) && oItems.Drag(rcTarget, sKey) && ImGui::IsMouseClicked(0))
        {
            auto rcBounds = oTag.rcBounds;

            mMotion[sView + "grabX"] = clamp((fX - rcBounds.fX) / std::max(1.f, rcBounds.fWidth), 0.f, 1.f);
            mMotion[sView + "grabY"] = clamp((fY - rcBounds.fY) / std::max(1.f, rcBounds.fHeight), 0.f, 1.f);
        }
    }

    if (bInput && oItems.sNumberKey.starts_with("caption/"))
    {
        auto fnCurrent = [&](const CPlayerEditor::SPreviewTag &oTag)
        {
            return oItems.sNumberKey == "caption/" + oTag.oItem.sKey;
        };

        auto itItem = std::ranges::find_if(vTags, fnCurrent);

        if (itItem == vTags.end())
            oItems.sNumberKey.clear();
        else
        {
            const float fEditorX = clamp(itItem->rcBounds.Mid() - 90, bLarge ? 10.f : 608.f, 810.f);
            SBox rcField{fEditorX, itItem->rcBounds.Cy() - 17, 180, 34};

            oItems.Panel(rcField, 9, CColor::Themed(CColor::Rgb(0x20212c), CColor::Rgb(0xf4f6fd)));

            bool bFocusCaption = std::exchange(oItems.bNumberFocus, false);

            oItems.Input(
                rcField,
                oItems.sNumberKey,
                oItems.sNumber,
                CPlayerEditor::EspText(itItem->iId),
                bFocusCaption,
                ImGuiInputTextFlags_AutoSelectAll);

            bool bCancel = ImGui::IsKeyPressed(ImGuiKey_Escape);

            if (!bFocusCaption && (ImGui::IsItemDeactivated() || ImGui::IsKeyPressed(ImGuiKey_Enter) || bCancel))
            {
                if (!bCancel)
                    pConfig->EditText(itItem->oItem.sKey + "/Text") = oItems.sNumber;

                oItems.sNumberKey.clear();
            }

            bOverTag = true;
        }
    }

    if (!bLarge && !bOverTag && oItems.Hover(rcArea))
    {
        if (oItems.Tap(rcArea) && ImGui::GetIO().MouseClickedLastCount[0] == 2)
            Show(PlayerLarge);

        if (oItems.Click(rcArea, 1))
            Submenu(CControls::Mark()->Next("Preview settings"), {fX, fY, 30, 30});
    }
}
