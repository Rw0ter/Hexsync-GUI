#include "UI/Menu/Menu.h"
#include "UI/Hud/Hotkeys/HotkeyIcons.h"
#include "UI/Motion/HudTransitions.h"
#include "UI/Theme/MenuStyle.h"
#include <charconv>

// A removed row retains only its drawing data while the rest of the list slides up.
struct SHotkeyList
{
    struct SRow
    {
        string sLabel;
        vector<string> vPath;
        CHudScalar oVisibility;
        float fAlpha = 0;
        bool bPresent = false;
    };

    struct SBySerial
    {
        bool operator()(const string &sLeft, const string &sRight) const
        {
            return sLeft.size() != sRight.size() ? sLeft.size() < sRight.size() : sLeft < sRight;
        }
    };

    std::map<string, SRow, SBySerial> mRows;
    CHudScalar oWidth;
    CHudLinear oSlide, oSelection;
    float fHeight = 0;
    string sFollow;

    void Begin()
    {
        for (auto &[sUnusedKey, oEntry] : mRows)
            oEntry.bPresent = false;
    }

    void Advance(double dNow)
    {
        for (auto &[sUnusedKey, oEntry] : mRows)
            oEntry.fAlpha = oEntry.oVisibility.Update(oEntry.bPresent ? 1.f : 0.f, dNow, oEntry.bPresent ? .16f : .14f);

        std::erase_if(
            mRows,
            [](const auto &oRow)
            {
                return !oRow.second.bPresent && oRow.second.fAlpha <= 0;
            });
    }
};

void CMenu::SizeHotkeyContext(SPopup &oPopup)
{
    const bool bFirst = !oPopup.pHotkeyList;

    if (bFirst)
        oPopup.pHotkeyList = std::make_shared<SHotkeyList>();

    auto &oList = *oPopup.pHotkeyList;
    const auto dNow = ImGui::GetTime();

    oList.Begin();

    const auto vKeys = HotkeyBindings().Keys(oPopup.sKey, oPopup.oValue.iItemMask);

    for (const string &sId : vKeys)
    {
        auto [itEntry, bAdded] = oList.mRows.try_emplace(sId);
        auto &oEntry = itEntry->second;

        oEntry.bPresent = true;

        const int iCode = pConfig->Number(sId + "key");
        const bool bChinese = Effective("$Language") != 0;

        if (iCode)
        {
            const string sMode = pConfig->Number(sId + "mode") ? "Hold" : "Toggle";

            oEntry.sLabel = (bChinese ? CLanguage::Text(sMode) : sMode) + " \"" + HotkeyName(iCode) + "\"";
        }
        else
            oEntry.sLabel = bChinese ? CLanguage::Text("Unbound") : "Unbound";

        if (bAdded && !bFirst)
            oEntry.oVisibility.Update(0, dNow);
    }

    oList.Advance(dNow);
    oList.fHeight = 0;

    for (const auto &[sUnusedKey, oEntry] : oList.mRows)
        oList.fHeight += 39 * oEntry.fAlpha;

    // Long labels scroll within the same 204 px panel as a short binding.
    float fWidth = vKeys.empty() ? 180.f : 204.f + (vKeys.size() > 8 ? 9.f : 0.f);

    oPopup.rcBounds.fWidth = oList.oWidth.Update(fWidth, dNow, vKeys.empty() ? .14f : .16f);
    oPopup.rcBounds.fHeight = 140 + std::min(312.f, oList.fHeight);
}

void CMenu::RightClick(SBox rcArea, const SSetting &oSetting)
{
    auto *pControls = &oItems;

    if (oSetting.sKey.starts_with("@") || oSetting.eType == Arrow || !pControls->Click(rcArea, 1))
        return;

    SPopup oContext{Context, {fX, fY, 0, 0}, oSetting, oSetting.sLabel, oSetting.sKey};

    SizeHotkeyContext(oContext);
    mScroll["context"] = mMotion["scrollcontext"] = 0;
    Open(std::move(oContext));
}

void CMenu::BindEditor(SSetting oSetting, string sId)
{
    auto *pControls = &oItems;
    auto &oConfig = *pConfig;
    const bool bCreate = sId.empty();
    const int iParentDefault = oSetting.iDefault;

    if (oSetting.eType == Multi && oSetting.iItemMask)
    {
        oSetting.eType = Switch;
        oSetting.iDefault = (iParentDefault & oSetting.iItemMask) != 0;
        oSetting.iMax = 1;
        oSetting.vChoices.clear();
    }

    if (bCreate)
    {
        int &iSerial = oConfig.EditNumber("serial");

        // Imported profiles can have a counter older than the saved bindings.
        for (const auto &[sKey, sTarget] : oConfig.mText)
        {
            if (sKey.size() < 3 || sKey.front() != '@' || sKey.back() != '/' || sTarget.empty())
                continue;

            int iExisting;
            auto pszEnd = sKey.data() + sKey.size() - 1;
            auto oParsed = std::from_chars(sKey.data() + 1, pszEnd, iExisting);

            if (oParsed.ec == std::errc{} && oParsed.ptr == pszEnd)
                iSerial = std::max(iSerial, iExisting);
        }

        do
        {
            iSerial = iSerial < 0 || iSerial == INT_MAX ? 1 : iSerial + 1;
            sId = "@" + to_string(iSerial) + "/";
        } while (oConfig.mText.contains(sId) || oConfig.mNumbers.contains(sId + "key"));

        oConfig.EditText(sId) = oSetting.sKey;
        oConfig.EditText(sId + "name") = oSetting.sLabel;
        oConfig.EditNumber(sId + "key") = 0;
        oConfig.EditNumber(sId + "mode") = 0;

        int iInitial = oSetting.iDefault;

        if (oSetting.iItemMask)
        {
            oConfig.EditNumber(sId + "item") = oSetting.iItemMask;

            const int iSelected = Effective(oSetting.sKey, iParentDefault);

            iInitial = (iSelected & oSetting.iItemMask) != 0;
        }
        else if (oSetting.eType == Multi || oSetting.eType == Single)
            iInitial = pControls->Value(oSetting);
        else if (oSetting.eType == Switch)
            iInitial = !pControls->Value(oSetting);

        oConfig.EditNumber(sId + "value") = iInitial;
        oConfig.EditNumber(sId + "visible") = 0;
        oConfig.EditNumber(sId + "type") = oSetting.eType;
        oConfig.EditNumber(sId + "max") = oSetting.iMax;

        if (oSetting.eType == Slider)
            oConfig.EditNumber(sId + "min") = oSetting.iMin;

        oConfig.EditNumber(sId + "default") = oSetting.iDefault;
        oConfig.EditText(sId + "unit") = oSetting.sUnit;

        string sItems;

        for (auto &sLabel : oSetting.vChoices)
            sItems += (sItems.empty() ? "" : "|") + sLabel;

        oConfig.EditText(sId + "choices") = sItems;
    }

    SPopup oEditor{Bind, {fX + 8, fY - 58, 292, 228}, oSetting, oSetting.sLabel, sId};

    if (!vPopups.empty() && vPopups.back().eType == Context)
    {
        // The click can land anywhere within the row. Attach to its center.
        auto &oParent = vPopups.back();

        oEditor.fContent = oParent.fContent;
        oEditor.rcBounds.fX = oParent.rcBounds.Right();
        oEditor.rcBounds.fY = oParent.rcBounds.fY + oParent.fContent - 58;

        if (bCreate)
        {
            // New Hotkey opens at the old action position, before the parent expands.
            oEditor.iIndex = int(roundf(oParent.rcBounds.fWidth));
            SizeHotkeyContext(oParent);
        }
    }

    Open(std::move(oEditor));

    if (bCreate && !vPopups.empty() && vPopups.back().eType == Bind && vPopups.back().sKey == sId)
        sCapture = sId;
}

void CMenu::HotkeyPane(SPopup &oPopup)
{
    auto *pControls = &oItems;
    auto &oConfig = *pConfig;
    SBox rcBounds = oPopup.rcBounds;
    const auto clrNormal = CMenuStyle::ItemText();
    const auto clrBright = CColor::Themed(CColor::Rgb(0xd6d6db), CColor::Rgb(0x151722));
    const auto clrDanger = CColor::Themed(CColor::Rgb(0xdb6361), CColor::Rgb(0xb6353b));
    const auto clrChip = CColor::Themed(CColor::Rgb(0xffffff, 12), CColor::Rgb(0x243359, 18));
    auto fnRow = [&](float fCenterY)
    {
        return SBox{rcBounds.fX + 8, fCenterY - 19.5f, rcBounds.fWidth - 16, 39};
    };

    constexpr float fLabelSize = 22.1325f;

    auto fnHighlight = [&](SBox rcStrip, const string &sName, Color clrBase, bool bSelected = false)
    {
        float fHeight = pControls->Animate("bind-hover/" + sName, bSelected || pControls->Hover(rcStrip) ? 1.f : 0.f, 23);
        const float fRecording = pControls->Animate("bind-record/" + sName, bSelected ? 1.f : 0.f, 23);

        pControls->Fill(
            rcStrip,
            CColor::Alpha(
                CColor::Mix(CMenuStyle::Hover(), CColor::Themed(CColor::Rgb(0xffffff, 22), CColor::Rgb(0x243359, 29)), fRecording),
                fHeight),
            11.72f);

        return CColor::Mix(clrBase, clrBase == clrDanger ? CTheme::clrRed : clrBright, fHeight);
    };

    auto fnAction = [&](float fCenterY, const string &sName, int iIcon, Color clrBase)
    {
        SBox rcStrip = fnRow(fCenterY);
        Color clrTint = fnHighlight(rcStrip, sName, clrBase);
        const float fIconSize = iIcon == 0xf0ca ? 17.5f : iIcon == 0xf055 ? 17.f : 16.5f;
        const float fDeltaY = iIcon == 0xf055 ? -1.5f : oPopup.eType == Context ? -.6f : 0.f;

        pControls->Icon(rcBounds.fX + (iIcon == 0xf0ca ? 34.5f : 35.f), fCenterY + fDeltaY, iIcon, clrTint, fIconSize);

        const bool bParent = oPopup.eType == Context;

        pControls->Text(
            rcBounds.fX + (bParent ? 63 : 64),
            fCenterY - (bParent ? .5f : 0),
            sName,
            clrTint,
            fLabelSize,
            0,
            nullptr,
            rcBounds.fWidth - 75);

        return pControls->Click(rcStrip);
    };

    auto fnKeyButton = [&](SBox rcArea, const string &sId, bool bCompact = false)
    {
        bool bCapturing = sCapture == sId;
        const int iCode = oConfig.EditNumber(sId + "key");
        auto sLabel = bCapturing && !bCompact ? "..." : HotkeyName(iCode);

        if (!bCompact && !bCapturing && (iCode == ImGuiKey_LeftShift || iCode == ImGuiKey_LeftCtrl || iCode == ImGuiKey_LeftAlt))
            sLabel.erase(0, 1);

        // Long device names should not push the keycap into the Key label.
        const float fNominal = bCompact ? fLabelSize : 22.25f;
        const float fSpan = pControls->Width(sLabel, fNominal);
        const float fSize = fNominal * clamp((rcArea.fWidth - 6) / std::max(1.f, fSpan), .5f, 1.f);

        if (bCompact)
        {
            float fWidth = clamp(roundf(pControls->Width(sLabel, fSize)) + 16, 27.f, rcArea.fWidth);

            rcArea.fX = rcArea.Right() - fWidth;
            rcArea.fWidth = fWidth;
        }

        if (bCompact)
            pControls->Fill(rcArea, clrChip, 7);
        else
        {
            float fHover = pControls->Animate("bind-key/" + sId, float(bCapturing || pControls->Hover(rcArea)), 22);

            pControls->Panel(rcArea, 7, CColor::Mix(CTheme::clrField, CMenuStyle::FieldHovered(), fHover));
        }

        pControls->Literal(
            rcArea.Mid() - (bCompact ? 0.f : .3125f),
            rcArea.Cy(),
            sLabel,
            bCompact     ? clrNormal
            : bCapturing ? CTheme::clrAccent
                         : CTheme::clrInk,
            fSize,
            .5f,
            nullptr,
            rcArea.fWidth - 6);

        if (pControls->Click(bCompact ? fnRow(rcArea.Cy()) : rcArea))
            sCapture = bCapturing ? "" : sId;
    };

    if (oPopup.eType == Context)
    {
        auto &oList = *oPopup.pHotkeyList;
        SBox rcView{rcBounds.fX + 8, rcBounds.fY + 8.5f, rcBounds.fWidth - 16, std::max(0.f, rcBounds.fHeight - 140)};

        if (rcView.fHeight > 0)
        {
            if (!oList.sFollow.empty())
            {
                float fBottom = 0;

                for (auto &[sKey, oEntry] : oList.mRows)
                {
                    fBottom += 39 * oEntry.fAlpha;

                    if (sKey != oList.sFollow)
                        continue;

                    mScroll["context"] = mMotion["scrollcontext"] = std::max(0.f, fBottom - rcView.fHeight);

                    if (!oEntry.bPresent || oEntry.fAlpha >= 1)
                        oList.sFollow.clear();

                    break;
                }
            }

            const float fScroll = rcView.fHeight > 36 ? pControls->Scroller("context", rcView, oList.fHeight) : 0;
            float fTop = rcView.fY - fScroll;
            const CItems::CClipScope oListClip(*pControls, rcView);

            for (const auto &[sKey, oEntry] : oList.mRows)
            {
                SBox rcStrip{rcView.fX, fTop, rcView.fWidth, 39 * oEntry.fAlpha};

                fTop = rcStrip.Bottom();

                if (fTop <= rcView.fY || rcStrip.fY >= rcView.Bottom() || oEntry.fAlpha <= 0)
                    continue;

                if (oList.fHeight > rcView.fHeight + .01f)
                    rcStrip.fWidth -= 9;

                const float fCenterY = rcStrip.Cy();
                const CScopedValue oFade(fAlpha, fAlpha * oEntry.fAlpha);
                const CItems::CClipScope oRowClip(*pControls, rcStrip);
                auto clrTint = fnHighlight(rcStrip, sKey, clrNormal);

                CHotkeyIcons::Key(oItems, rcBounds.fX + 34.4f, fCenterY - .5f, clrTint);
                pControls->ChoicePreview(
                    {rcBounds.fX + 63, rcStrip.fY - .5f, rcStrip.fWidth - 83, rcStrip.fHeight},
                    "bind/" + sKey,
                    oEntry.sLabel,
                    clrTint,
                    fLabelSize,
                    oEntry.bPresent && pControls->Hover(rcStrip));
                pControls->Icon(rcStrip.Right() - 22, fCenterY - .75f, 0xf054, clrBright, 14.5f);

                if (oEntry.bPresent && iDepth + 1 < int(vPopups.size()))
                {
                    auto &oChild = vPopups[iDepth + 1];

                    if (oChild.eType == Bind && oChild.sKey == sKey && oChild.iIndex == 0)
                        oChild.fContent = fCenterY - rcBounds.fY;
                }

                if (oEntry.bPresent && pControls->Click(rcStrip))
                {
                    oList.sFollow.clear();
                    mScroll["context"] = mMotion["scrollcontext"] = fScroll;
                    oPopup.fContent = fCenterY - rcBounds.fY;
                    BindEditor(oPopup.oValue, sKey);
                    break;
                }
            }
        }

        float fCurrentY = rcBounds.fY + 28 + rcView.fHeight;

        if (fnAction(fCurrentY, "All Hotkeys", 0xf0ca, clrNormal))
        {
            // The overview replaces the menu which launched it.
            vPopups.pop_back();
            Open({Bindings});

            return;
        }

        if (fnAction(fCurrentY + 39, "New Hotkey", 0xf055, clrNormal))
        {
            oPopup.fContent = fCurrentY + 39 - rcBounds.fY;
            BindEditor(oPopup.oValue, "");
            oList.sFollow = sCapture;
        }

        pControls->Rule(rcBounds.fX + 15, fCurrentY + 61, rcBounds.fWidth - 30);

        if (fnAction(fCurrentY + 86, "Reset", 0xf2ea, clrDanger))
        {
            auto &iBase = pControls->Base(oPopup.oValue);
            const int iItem = oPopup.oValue.iItemMask;

            if (iItem)
                iBase = (iBase & ~iItem) | (oPopup.oValue.iDefault & iItem);
            else
                iBase = oPopup.oValue.iDefault;

            ResetTarget(oPopup.oValue.sKey, iItem);
            Close();
        }
    }
    else if (oPopup.eType == Bind)
    {
        auto sId = oPopup.sKey;
        const float fCurrentX = rcBounds.fX + 35, fCurrentY = rcBounds.fY + 28, fRight = rcBounds.Right() - 23;
        const Color clrKeyTint = fnHighlight(fnRow(fCurrentY), sId + "key", clrNormal, sCapture == sId);

        CHotkeyIcons::Key(oItems, fCurrentX, fCurrentY - .5f, clrKeyTint);
        pControls->Text(rcBounds.fX + 64, fCurrentY + .75f, "Key", clrKeyTint, fLabelSize);
        fnKeyButton({fRight - 168, fCurrentY - 15, 168, 30}, sId, true);

        const float fCenterY = fCurrentY + 39;
        const auto clrModeTint = fnHighlight(fnRow(fCenterY), sId + "mode", clrNormal);

        pControls->Icon(fCurrentX, fCenterY, 0xf11c, clrModeTint, 18);
        pControls->Text(rcBounds.fX + 64, fCenterY, "Mode", clrModeTint, fLabelSize);

        int &iMode = oConfig.EditNumber(sId + "mode");

        // Both ends, including the expanded caption, operate one switch.
        // Keep its two tracks on the popup so reopening adopts the stored mode.
        if (!oPopup.pHotkeyList)
            oPopup.pHotkeyList = std::make_shared<SHotkeyList>();

        auto &oState = *oPopup.pHotkeyList;
        const double dNow = ImGui::GetTime();
        const float fMix = oState.oSlide.Update(iMode != 0, dNow, .15f);
        const float fColor = oState.oSelection.Update(iMode != 0, dNow, .04f);
        const SBox rcTrack{fRight - 134 + 16 * fMix, fCenterY - 15, 134 - 16 * fMix, 30};

        if (pControls->Click(rcTrack))
        {
            iMode = !iMode;
            HotkeyBindings().ClearToggle(sId);
            oState.oSlide.Update(iMode != 0, dNow, .15f);
            oState.oSelection.Update(iMode != 0, dNow, .04f);
        }

        auto fnModeButton = [&](SBox rcButton, bool bHold)
        {
            const float fWidth = bHold ? fMix : 1 - fMix;
            Color clrTint = CColor::Mix(clrBright, CTheme::clrAccent, bHold ? fColor : 1 - fColor);

            pControls->Fill(rcButton, CColor::Alpha(clrChip, fWidth), 10);

            if (bHold)
                CHotkeyIcons::Hold(oItems, rcButton.fX + 18.5f, fCenterY, clrTint);
            else
                pControls->Icon(rcButton.fX + 18, fCenterY, 0xf205, clrTint, 17);

            if (fWidth > 0 && rcButton.fWidth > 36)
                pControls->Text(
                    rcButton.fX + 36,
                    fCenterY,
                    bHold ? "Hold" : "Toggle",
                    CColor::Alpha(clrTint, fWidth),
                    fLabelSize,
                    0,
                    nullptr,
                    rcButton.fWidth - 36);
        };

        const float fHoldWidth = 37 + 44 * fMix;

        fnModeButton({rcTrack.fX, rcTrack.fY, rcTrack.fWidth - fHoldWidth, rcTrack.fHeight}, false);
        fnModeButton({fRight - fHoldWidth, rcTrack.fY, fHoldWidth, rcTrack.fHeight}, true);
        pControls->Rule(rcBounds.fX + 16, rcBounds.fY + 90, rcBounds.fWidth - 32);

        auto oSetting = oPopup.oValue;

        oSetting.sKey = sId + "value";

        if (oSetting.eType == Swatch && oSetting.sLabel == "Log Events")
            oSetting.sLabel = "Damage Dealt";

        oSetting.bMore = false;
        oSetting.iIcon = 0xf0c1;
        oSetting.iColor = 0;
        pControls->Row({rcBounds.fX, rcBounds.fY + 95, rcBounds.fWidth, 39}, oSetting, true);

        auto oVisible = CControls::Mark()->Toggle("Visible");

        oVisible.sKey = sId + "visible";
        oVisible.iIcon = 0xf06e;

        const SBox rcVisibilityRow{rcBounds.fX, rcBounds.fY + 134, rcBounds.fWidth, 39};

        pControls->Row(rcVisibilityRow, oVisible, true);

        if (pControls->Hover(rcVisibilityRow))
        {
            rcHintBox = rcVisibilityRow;
            sHint = "Display in Hotkey List";
        }

        pControls->Rule(rcBounds.fX + 16, rcBounds.fY + 176, rcBounds.fWidth - 32);

        if (fnAction(rcBounds.fY + 201, "Delete", 0xf2ed, clrDanger))
        {
            Discard(sId);
            Close();
        }
    }
    else
    {
        auto *pHeadingFont = pMedium ? pMedium : pBold;

        pControls->Text(rcBounds.Mid() - 1, rcBounds.fY + 25, "All Hotkeys", CTheme::clrWhite, 23.835f, .5f, pHeadingFont);

        if (pControls->Tool(rcBounds.Right() - 26, rcBounds.fY + 28, 0xf00d, "Close"))
            Close();

        // Group by the visible breadcrumb. A weapon preset is part of a binding's
        // identity, but not a path component in the overview.
        if (!oPopup.pHotkeyList)
            oPopup.pHotkeyList = std::make_shared<SHotkeyList>();

        auto &oList = *oPopup.pHotkeyList;

        oList.Begin();

        for (const auto &sId : HotkeyBindings().Keys())
        {
            auto vParts = CControls::Mark()->Split(oConfig.EditText(sId), '/');

            if (vParts.empty())
                continue;

            static const vector<string> arrRoots[] = {
                {"AIMBOT", "Rage"},
                {"AIMBOT", "Legit"},
                {"COMMON", "Visuals", "Players"},
                {"COMMON", "Visuals", "World"},
                {"COMMON", "Inventory"},
                {"COMMON", "Miscellaneous"},
                {"EXTENSIONS"}
            };

            vector<string> vPath;
            size_t nStart = 0;

            if (vParts[0].size() == 1 && vParts[0][0] >= '0' && vParts[0][0] <= '6')
            {
                int iCurrentPage = vParts[0][0] - '0';

                vPath = arrRoots[iCurrentPage];
                nStart = 2;

                if (iCurrentPage == Players && vParts.size() > 1)
                    vPath.push_back(vParts[1] == "1" ? "Teammates" : "Enemies");
            }

            for (size_t nIndex = nStart; nIndex + 1 < vParts.size(); ++nIndex)
            {
                auto sPart = vParts[nIndex];

                if (sPart.empty())
                    continue;

                if (!Effective("$Language") && nIndex == nStart && nStart)
                    for (size_t nColumn = 1; nColumn < sPart.size(); ++nColumn)
                        if (sPart[nColumn - 1] != ' ' && sPart[nColumn] >= 'A' && sPart[nColumn] <= 'Z')
                            sPart[nColumn] += 'a' - 'A';

                vPath.push_back(std::move(sPart));
            }

            if (oConfig.Number(sId + "item"))
                vPath.push_back(vParts.back());

            if (vPath.empty())
                vPath.push_back(vParts[0]);

            auto &oEntry = oList.mRows[sId];

            oEntry.vPath = std::move(vPath);
            oEntry.bPresent = true;
        }

        oList.Advance(ImGui::GetTime());

        // Retain a deleted row's space until its neighbours have slid into
        // place. Never consult its removed configuration while closing.
        constexpr float fCurrentPitch = 29.625f, fHeading = 38.75f, fGap = 21.25f, fBreadcrumb = 23.75f;

        struct SSection
        {
            vector<string> vRows;
            float fHeight = 0, fVisibility = 0;
            bool bPresent = false;
        };

        std::map<vector<string>, SSection> mGroups;

        for (const auto &[sId, oEntry] : oList.mRows)
        {
            auto &oGroup = mGroups[oEntry.vPath];

            oGroup.vRows.push_back(sId);
            oGroup.fHeight += fCurrentPitch * oEntry.fAlpha;
            oGroup.fVisibility = std::max(oGroup.fVisibility, oEntry.fAlpha);
            oGroup.bPresent |= oEntry.bPresent;
        }

        float fTotal = 0;

        for (const auto &[vUnused, oGroup] : mGroups)
            fTotal += oGroup.fHeight + (fHeading + fGap + fBreadcrumb) * oGroup.fVisibility;

        oPopup.fContent = std::max(0.f, fTotal - fGap);

        if (mGroups.empty())
        {
            pControls->Text(rcBounds.Mid(), rcBounds.Cy() + 10, "Right-click a setting to add a hotkey", CTheme::clrMuted, 22, .5f);

            return;
        }

        SBox rcView{rcBounds.fX + 12, rcBounds.fY + 48, rcBounds.fWidth - 24, rcBounds.fHeight - 62};
        const float fStep = (rcBounds.fWidth - 99) / 5;
        const float fStart = rcBounds.fX + 30;
        const float fEnd = fStart + 5 * fStep;
        float fCurrentY = rcView.fY - pControls->Scroller("allkeys", rcView, oPopup.fContent);
        const CItems::CClipScope oListClip(*pControls, rcView);

        for (const auto &[vPath, oGroup] : mGroups)
        {
            const float fCurrentHeight = fHeading * oGroup.fVisibility + oGroup.fHeight;
            const float fTop = fCurrentY + fBreadcrumb * oGroup.fVisibility;

            fCurrentY = fTop + fCurrentHeight + fGap * oGroup.fVisibility;

            if (!oGroup.bPresent || fTop + fCurrentHeight < rcView.fY || fTop - fBreadcrumb >= rcView.Bottom())
                continue;

            float fCurrentX = fStart;
            {
                const CItems::CClipScope oCrumbClip(*pControls, {fCurrentX, fTop - 23, fEnd - fCurrentX, 23});

                for (const auto &sPart : vPath)
                {
                    if (fCurrentX != fStart)
                    {
                        pControls->Icon(fCurrentX + 9, fTop - 16, 0xf054, CTheme::clrDim, 11);
                        fCurrentX += 21.75f;
                    }

                    pControls->Text(fCurrentX, fTop - 16, sPart, CTheme::clrDim, 17.f);
                    fCurrentX += pControls->Width(sPart, 17.f);
                }
            }
            pControls->Panel(
                {rcView.fX, fTop, rcBounds.fWidth - 31, fCurrentHeight},
                18,
                CColor::Themed(CColor::Rgb(0x15161f, 182), CColor::Rgb(0xf9f9fb, 199)));

            int iColumn = 0;

            for (const auto &sName : CControls::Mark()->Split("Feature|Key|Mode|Visibility|New Value"))
            {
                pControls->Text(
                    fStart + (iColumn + .5f) * fStep - 1,
                    fTop + 18.875f,
                    sName,
                    CTheme::clrWhite,
                    22.5f,
                    .5f,
                    pHeadingFont,
                    fStep - 8);
                ++iColumn;
                pControls->Fill({roundf(fStart + iColumn * fStep), fTop + 8, 1, fCurrentHeight - 16}, CTheme::clrLine);
            }

            float fRowY = fTop + 30.625f;

            for (const auto &sId : oGroup.vRows)
            {
                const auto &oEntry = oList.mRows.at(sId);
                const float fCenterY = fRowY + fCurrentPitch / 2;

                fRowY += fCurrentPitch * oEntry.fAlpha;

                if (!oEntry.bPresent || fRowY < rcView.fY || fCenterY - fCurrentPitch / 2 >= rcView.Bottom())
                    continue;

                auto fnCell = [&](int iCol)
                {
                    return SBox{fStart + iCol * fStep - .5f, fCenterY - fCurrentPitch / 2, fStep - 1, fCurrentPitch};
                };

                SSetting oSetting = HotkeyBindings().Describe(sId);
                const auto rcFeature = fnCell(0);
                const bool bOver = pControls->Hover(rcFeature);
                auto rcCaption = rcFeature.In(2);

                rcCaption.fX -= .4375f;
                rcCaption.fY -= .125f;
                pControls->ChoicePreview(
                    rcCaption,
                    sId + "feature",
                    oSetting.sLabel,
                    bOver ? CTheme::clrWhite : CTheme::clrInk,
                    22.25f,
                    bOver,
                    .5f);

                if (pControls->Click(rcFeature))
                    BindEditor(oSetting, sId);

                fnKeyButton(fnCell(1), sId);

                auto oMode = CControls::Mark()->Combo("Mode", "Toggle|Hold");

                oMode.sKey = sId + "mode";
                pControls->Drop(fnCell(2), oMode);

                if (oConfig.EditNumber(sId + "mode"))
                    HotkeyBindings().ClearToggle(sId);

                auto oVisible = CControls::Mark()->Combo("Visibility", "Hidden|Visible");

                oVisible.sKey = sId + "visible";
                pControls->Drop(fnCell(3), oVisible);

                auto rcArea = fnCell(4);

                oSetting.sKey = sId + "value";

                if (oSetting.eType == Switch)
                {
                    oSetting.eType = Single;
                    oSetting.vChoices = {"Off", "On"};
                }

                if (oSetting.eType == Slider)
                    pControls->Bar(rcArea, oSetting, false);
                else if (oSetting.eType == Swatch)
                    pControls->SwatchAt({rcArea.Mid() - 10, fCenterY - 10, 20, 20}, oSetting);
                else
                    pControls->Drop(rcArea, oSetting);

                if (pControls->Button({fEnd, fCenterY - 14, 25, 28}, sId + "remove", "", 0xf2ed, CTheme::clrMuted))
                    Discard(sId);
            }
        }
    }
}
