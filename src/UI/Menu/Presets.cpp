#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "UI/Pages/Catalog/PageCatalog.h"
#include "imgui_internal.h"
#include <cctype>

float CMenu::ConfigHeight(const SPopup &oPopup) const
{
    auto iCount = std::ranges::count_if(
        pConfig->mPresets,
        [&](auto &oEntry)
        {
            return CText::Matches(oEntry.first, oPopup.sFilter);
        });

    return 95.f + fPresetPitch * clamp(int(iCount), 1, 9);
}

void CMenu::FinishRename(SPopup &oPopup, bool bCancel)
{
    if (oPopup.eType == Weapons)
        return FinishWeaponRename(oPopup, bCancel);

    if (oPopup.eType != Presets || oPopup.sKey.empty())
        return;

    if (!bCancel && oPopup.sKey != oPopup.oValue.sLabel)
    {
        if (pConfig->Rename(oPopup.sKey, oPopup.oValue.sLabel))
        {
            pConfig->Flush();

            if (pConfig->bFailed)
                Toast("Could not save settings");
        }
        else
            Toast("Choose a unique, shorter name");
    }

    oPopup.sKey.clear();
}

void CMenu::PresetPane(SPopup &oPopup)
{
    auto *pControls = &oItems;
    auto rcBounds = oPopup.rcBounds;
    auto &oConfig = *pConfig;

    if (oPopup.eType == Profile)
    {
        ProfilePane(oPopup);

        return;
    }

    if (oPopup.eType == Info && oPopup.sTitle == "Chat")
    {
        pControls->Text(rcBounds.fX + 18, rcBounds.fY + 22, "Chat", CTheme::clrWhite, 23, 0, pBold);
        pControls->Text(rcBounds.fX + 18, rcBounds.fY + 50, "Offline · Local draft only", CTheme::clrMuted, 19);

        SBox rcDraft{rcBounds.fX + 14, rcBounds.fY + 68, rcBounds.fWidth - 28, 38};

        pControls->Panel(rcDraft, 9, CTheme::clrField);
        pControls->Input(rcDraft, "local-chat", oPopup.sFilter, "Message");

        return;
    }

    if (oPopup.eType == Info)
    {
        pControls->Text(rcBounds.fX + 18, rcBounds.fY + 22, "Hexsync", CTheme::clrWhite, 23, 0, pBold);
        pControls->Text(rcBounds.fX + 18, rcBounds.fY + 50, "Offline   ·   DirectX 11", CTheme::clrInk, 20);
        pControls->Text(rcBounds.fX + 18, rcBounds.fY + 85, "Ins / Delete     Show or hide", CTheme::clrMuted, 19);

        return;
    }

    auto fnResetList = [&]
    {
        mScroll["presets"] = mMotion["scrollpresets"] = 0;
    };

    auto fnCreate = [&](SPopup &oList, const string &sSource)
    {
        if (!oConfig.AddPreset(sSource))
        {
            Toast("Preset limit reached");

            return;
        }

        oList.sFilter.clear();
        fnResetList();
        oConfig.Flush();

        if (oConfig.bFailed)
            Toast("Could not save settings");
    };

    if (oPopup.eType == Presets)
    {
        auto fnTool = [&](float fPositionX,
                          float fPositionY,
                          int iGlyph,
                          const string &sInputHint,
                          Color clrColor,
                          const string &sId,
                          bool bEnabled = true)
        {
            SBox rcHit{fPositionX - 15, fPositionY - 15, 30, 30};
            bool bHover = pControls->Hover(rcHit);

            if (bHover)
            {
                sHint = sInputHint;
                rcHintBox = rcHit;
            }

            float fProgress = pControls->Animate("preset/" + sId, float(bHover && bEnabled), 21);

            pControls->Fill(
                rcHit,
                CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff, 19), CColor::Rgb(0x11378a, 19)), fProgress),
                8);

            auto clrTint = CColor::Mix(clrColor, CTheme::clrWhite, .6f * fProgress);

            if (iGlyph == 0xf093)
            {
                auto fnAt = [&](float fDeltaX, float fDeltaY)
                {
                    return pControls->Pos(fPositionX + fDeltaX, fPositionY + fDeltaY);
                };

                ImVec2 vTip[]{
                    fnAt(-1, -8),
                    fnAt(1, -8),
                    fnAt(5, -4),
                    fnAt(5, -3),
                    fnAt(4, -2),
                    fnAt(-4, -2),
                    fnAt(-5, -3),
                    fnAt(-5, -4)
                };

                ImVec2 vTray[]{fnAt(-6, 1.5f), fnAt(-6, 5.5f), fnAt(-4.5f, 7), fnAt(4.5f, 7), fnAt(6, 5.5f), fnAt(6, 1.5f)};

                pDraw->AddConvexPolyFilled(vTip, IM_ARRAYSIZE(vTip), CColor::Alpha(clrTint, fAlpha));
                pControls->Fill({fPositionX - 2, fPositionY - 2, 4, 5}, clrTint, 1);
                pDraw->AddPolyline(vTray, IM_ARRAYSIZE(vTray), CColor::Alpha(clrTint, fAlpha), ImDrawFlags_None, 2 * fScale);
            }
            else
                pControls->Icon(fPositionX, fPositionY, iGlyph, clrTint);

            return bEnabled && pControls->Click(rcHit);
        };

        float fTop = rcBounds.fY + 22, fRight = rcBounds.Right();
        auto clrNormal = CColor::Themed(CColor::Rgb(0xaeafb2), CColor::Rgb(0x28282a));

        pControls->Fill(
            {rcBounds.fX + 8, rcBounds.fY + 7, 110, 30},
            CColor::Themed(CColor::Rgb(0xffffff, 14), CColor::Rgb(0x11378a, 14)),
            9);
        pControls->Icon(rcBounds.fX + 25, fTop + .5f, 0xf0c2, CTheme::clrAccent, 16.5f);
        pControls->Text(rcBounds.fX + 44, fTop + 1, "PRESETS", CTheme::clrAccent, 22.5f);

        const bool bReset = pControls->Click({rcBounds.fX + 8, rcBounds.fY + 7, 110, 30});

        if (fnTool(
                fRight - 82,
                fTop + 1,
                0xf093,
                "Automatic Save",
                oConfig.AutoSave() ? CColor::Alpha(CTheme::clrAccent, .75f) : CTheme::clrMuted,
                "autosave"))
        {
            oConfig.AutoSave(!oConfig.AutoSave());

            if (oConfig.bFailed)
                Toast("Could not save settings");
        }

        auto vDeleted = oConfig.Removed();
        bool bAvailable = !vDeleted.empty();

        if (fnTool(
                fRight - 54,
                fTop + 1,
                0xf1f8,
                "Recently deleted",
                bAvailable ? CTheme::clrInk : CColor::Alpha(CTheme::clrDim, .8f),
                "trash",
                bAvailable))
            Open({Action, {fX, fY, 245, 15 + 39.f * std::min(8, int(vDeleted.size()))}, {}, "Trash"});

        pControls->Dot(fRight - 48, fTop + 4, 6, CColor::Themed(CColor::Rgb(0x10121a), CColor::Rgb(0xe6e6ed)));
        pControls->Icon(fRight - 48, fTop + 4, 0xf017, bAvailable ? CTheme::clrInk : CTheme::clrDim, 9);

        const bool bAdd = fnTool(fRight - 22, fTop + 1, 0xf067, "Create", clrNormal, "new");

        pControls->Rule(rcBounds.fX + 3, rcBounds.fY + 44, rcBounds.fWidth - 6);

        SBox rcSearch{rcBounds.fX + 8, rcBounds.fY + 51, rcBounds.fWidth - 51, 30};
        auto clrTint = CColor::Themed(CColor::Rgb(0x191b28, 200), CColor::Rgb(0xcfcfd1, 175));
        float fFocus = pControls->Animate("preset-search", pControls->Hover(rcSearch) ? 1.f : 0.f, 22);

        pControls->Panel(
            rcSearch,
            7,
            CColor::Mix(clrTint, CColor::Themed(CColor::Rgb(0x20212c), CColor::Rgb(0xe7e8ee)), .8f * fFocus));
        pControls->Icon(rcSearch.fX + 15, rcSearch.Cy(), 0xf002, CTheme::clrDim);

        if (pControls->Input({rcSearch.fX + 24, rcSearch.fY, rcSearch.fWidth - 48, 30}, "preset-filter", oPopup.sFilter))
            fnResetList();

        if (oPopup.sFilter.empty())
            pControls->Text(rcSearch.fX + 31, rcSearch.Cy() - .5f, "Search", CTheme::clrDim, 22.5f);

        // A focused input writes its final text back when the toolbar click deactivates it.
        if (bReset ||
            (!oPopup.sFilter.empty() && fnTool(rcSearch.Right() - 14, rcSearch.Cy(), 0xf00d, "Clear", CTheme::clrMuted, "clear")))
        {
            oPopup.sFilter.clear();
            ImGui::ClearActiveID();
            fnResetList();
        }

        if (bAdd)
            fnCreate(oPopup, {});

        int iCurrentSort = clamp(oConfig.oUi.EditNumber("sort"), 0, 2);

        if (fnTool(fRight - 23, rcSearch.Cy() - 1, 0xf884, "Sort", clrNormal, "sort"))
            Open({Action, {fX, fY, 185, 133}, {}, "Sort"});

        pControls->Rule(rcBounds.fX + 3, rcBounds.fY + 87, rcBounds.fWidth - 6);

        vector<string> vNames;

        for (auto &[sName, oValues] : oConfig.mPresets)
            if (CText::Matches(sName, oPopup.sFilter))
                vNames.push_back(sName);

        if (iCurrentSort == 2)
        {
            const auto fnLower = [](unsigned char chValue)
            {
                return std::tolower(chValue);
            };

            std::ranges::stable_sort(
                vNames,
                [fnLower](const string &sLeft, const string &sRight)
                {
                    return std::ranges::lexicographical_compare(sLeft, sRight, {}, fnLower, fnLower);
                });
        }
        else
            std::ranges::stable_sort(
                vNames,
                std::greater<>{},
                [&](auto &oName)
                {
                    return oConfig.PresetOrder(oName, iCurrentSort == 1);
                });

        SBox rcView{rcBounds.fX + 5, rcBounds.fY + 92, rcBounds.fWidth - 12, rcBounds.fHeight - 95};
        float fCurrentY = rcView.fY + 2 - pControls->Scroller("presets", rcView, fPresetPitch * vNames.size());

        if (vNames.empty())
            pControls->Text(rcView.Mid(), rcView.Cy(), "No results", CTheme::clrMuted, 21, .5f);

        if (!vNames.empty() && vNames.size() <= 9)
            pControls->Fill(
                {fRight - 14, rcView.fY + 14, 6, rcView.fHeight - 35},
                CColor::Themed(CColor::Rgb(0x31313a), CColor::Rgb(0xc0c1ca)),
                3);

        pControls->Clip(rcView);

        for (auto &sName : vNames)
        {
            SBox rcRow{rcBounds.fX + 8, fCurrentY, rcBounds.fWidth - 24, 46};

            fCurrentY += fPresetPitch;

            bool bCurrent = sName == oConfig.sPreset;

            if ((rcRow.Bottom() <= rcView.fY || rcRow.fY >= rcView.Bottom()) && oPopup.sKey != sName)
                continue;

            bool bActions =
                iDepth + 1 < int(vPopups.size()) && vPopups[iDepth + 1].sTitle == "Preset" && vPopups[iDepth + 1].sKey == sName;
            float fProgress = pControls->Animate("preset-hover/" + sName, float(pControls->Hover(rcRow) || bActions), 23);
            float fSelected = pControls->Animate("preset-select/" + sName, float(bCurrent), 19, float(bCurrent));

            pControls->Fill(
                rcRow,
                CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff, 6), CColor::Rgb(0x162048, 6)), std::max(fSelected, fProgress)),
                10);
            pControls->Border(
                rcRow,
                10,
                CColor::Mix(CColor::Alpha(CTheme::clrLine, 1 + 2 * fProgress), CColor::Alpha(CTheme::clrAccent, .50f), fSelected));

            Color clrColor = CColor::Mix(CTheme::clrMuted, CTheme::clrInk, std::max(fSelected, fProgress));
            SBox rcLabel{rcRow.fX + 7, rcRow.fY + 6, rcRow.fWidth - 83, 34};
            bool bStart = oPopup.sKey.empty() && pControls->Click(rcLabel);

            if (bStart)
                oPopup.oValue.sLabel = oPopup.sKey = sName;

            if (oPopup.sKey == sName && bInput)
            {
                bool bSubmit = pControls->Input(
                    rcLabel,
                    "rename/" + sName,
                    oPopup.oValue.sLabel,
                    "Name",
                    bStart,
                    ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue);

                bool bCancel = ImGui::IsKeyPressed(ImGuiKey_Escape, false);

                if (!bStart && (bCancel || bSubmit || ImGui::IsItemDeactivated()))
                {
                    FinishRename(oPopup, bCancel);
                    bUsed = true;
                }
            }
            else
                pControls->Literal(
                    rcRow.fX + 15,
                    rcRow.Cy() - .5f,
                    sName,
                    CColor::Mix(clrNormal, CTheme::clrWhite, std::max(fSelected, fProgress)),
                    22.5f,
                    0,
                    nullptr,
                    rcLabel.fWidth - 12);

            if (fnTool(rcRow.Right() - 53, rcRow.Cy() + 2, 0xf141, "Preset actions", clrColor, "actions/" + sName))
                Open({Action, {fX, fY, 160, 142}, {}, "Preset", sName});

            if (fnTool(
                    rcRow.Right() - 23,
                    rcRow.Cy() + 2,
                    bCurrent ? 0xf0c7 : 0xf0ed,
                    bCurrent ? "Save" : "Load",
                    clrColor,
                    "load/" + sName))
            {
                if (bCurrent)
                {
                    oConfig.Save(sName);
                    oConfig.Flush();
                    Toast(oConfig.bFailed ? "Save failed" : "Preset saved");
                }
                else if (oConfig.Select(sName))
                {
                    ForgetKeys();
                    oConfig.Flush();

                    if (oConfig.bFailed)
                        Toast("Could not save settings");

                    Close();
                }
                else
                    Toast("Could not save settings");
            }
        }

        pControls->EndClip();
    }
    else if (oPopup.eType == Action && oPopup.sTitle == "Sort")
    {
        static constexpr const char *arrSortNames[] = {"Newest First", "Recently Modified", "Alphabetical"};
        int &iCurrentSort = oConfig.oUi.EditNumber("sort");

        for (int iIndex = 0; iIndex < 3; ++iIndex)
        {
            SBox rcRow{rcBounds.fX + 8, rcBounds.fY + 9 + iIndex * 39.f, rcBounds.fWidth - 16, 39};
            Color clrColor = iIndex == iCurrentSort || pControls->Hover(rcRow) ? CTheme::clrWhite : CTheme::clrInk;

            if (pControls->Button(rcRow, "presets/sort/" + to_string(iIndex), arrSortNames[iIndex], 0, clrColor))
            {
                iCurrentSort = iIndex;
                fnResetList();
                oConfig.Flush();
                Close();
            }
        }
    }
    else if (oPopup.eType == Action && oPopup.sTitle == "Trash")
    {
        auto vNames = oConfig.Removed();
        SBox rcView = rcBounds.In(7);
        float fCurrentY = rcView.fY - pControls->Scroller("preset-trash", rcView, 39.f * vNames.size());

        pControls->Clip(rcView);

        for (auto &sName : vNames)
        {
            SBox rcRow{rcView.fX, fCurrentY, rcView.fWidth - 9, 39};

            if (pControls->Button(rcRow, "restore/" + sName))
            {
                if (oConfig.Restore(sName))
                {
                    oConfig.Flush();
                    Toast(oConfig.bFailed ? "Could not save settings" : "Restored");
                }
                else
                    Toast("Choose a unique, shorter name");

                Close();
            }

            pControls->Literal(rcRow.fX + 10, rcRow.Cy(), sName, CTheme::clrInk, 21, 0, nullptr, rcRow.fWidth - 46);
            pControls->Icon(rcRow.Right() - 18, rcRow.Cy(), 0xf2ea, CTheme::clrMuted);
            fCurrentY += 39;
        }

        pControls->EndClip();
    }
    else if (oPopup.eType == Action && oPopup.sTitle == "Preset")
    {
        auto fnAction = [&](float fPositionY, const string &sLabel, int iIcon, Color clrColor)
        {
            SBox rcRow{rcBounds.fX + 7, rcBounds.fY + fPositionY - 19, rcBounds.fWidth - 14, 38};
            bool bHover = pControls->Hover(rcRow);
            bool bClicked = pControls->Button(rcRow, "preset-action/" + sLabel);

            if (bHover && clrColor == CTheme::clrInk)
                clrColor = CTheme::clrWhite;

            pControls->Icon(rcBounds.fX + 36, rcRow.Cy(), iIcon, clrColor);
            pControls->Text(rcBounds.fX + 64, rcRow.Cy(), sLabel, clrColor, 22.5f);

            return bClicked;
        };

        pControls->Rule(rcBounds.fX + 3, rcBounds.fY + 91, rcBounds.fWidth - 6);

        if (fnAction(29, "Share", 0xf064, CTheme::clrInk))
        {
            auto sData = oConfig.Export(oPopup.sKey);

            if (!sData.empty())
            {
                ImGui::SetClipboardText(sData.c_str());
                Toast("Preset copied");
            }

            Close();
        }
        else if (fnAction(68, "Duplicate", 0xf0c5, CTheme::clrInk))
        {
            fnCreate(vPopups[iDepth - 1], oPopup.sKey);
            Close();
        }
        else if (fnAction(116, "Delete", 0xf2ed, CTheme::clrRed))
        {
            bool bCurrent = oConfig.sPreset == oPopup.sKey;

            if (oConfig.Remove(oPopup.sKey))
            {
                if (bCurrent)
                    ForgetKeys();

                oConfig.Flush();

                if (oConfig.bFailed)
                    Toast("Could not save settings");
            }
            else
                Toast("Keep at least one preset");

            Close();
        }
    }
    else if (oPopup.eType == Maps)
    {
        const auto vNames = CPageCatalog::Mark()->MapNames();

        for (int iIndex = 0; iIndex < (int)vNames.size(); iIndex++)
        {
            SBox rcRow{rcBounds.fX + 6, rcBounds.fY + 6 + iIndex * 37.f, rcBounds.fWidth - 12, 36};
            int iIcon = oConfig.EditNumber("maps", 1) & (1 << iIndex) ? 0xf00c : 0xf067;

            if (!pControls->Button(
                    rcRow,
                    "map" + vNames[iIndex],
                    vNames[iIndex],
                    iIcon,
                    CTheme::clrInk,
                    oConfig.EditNumber("map") == iIndex))
                continue;

            oConfig.EditNumber("map") = iIndex;
            oConfig.EditNumber("maps") |= 1 << iIndex;
            Close();
        }
    }
    else if (oPopup.eType == Action && (oPopup.sTitle == "Map" || oPopup.sTitle == "Map Copy"))
    {
        auto sPrefix = "map" + oPopup.sKey + "/";

        auto fnReset = [&]
        {
            std::erase_if(
                oConfig.mNumbers,
                [&](auto &oEntry)
                {
                    return oEntry.first.starts_with(sPrefix);
                });
            std::erase_if(
                oConfig.mText,
                [&](auto &oEntry)
                {
                    return oEntry.first.starts_with(sPrefix);
                });
        };

        int iRow = 0;

        auto fnItem = [&](string sLabel, int iIcon)
        {
            return pControls->Button(
                {rcBounds.fX + 7, rcBounds.fY + 8 + iRow++ * 39, rcBounds.fWidth - 14, 39},
                "map/" + sLabel,
                sLabel,
                iIcon,
                sLabel == "Delete" ? CTheme::clrRed : CTheme::clrInk);
        };

        if (fnItem("Copy", 0xf0c5))
        {
            oMapCopy = {};
            sMapSource = oPopup.sKey;

            for (auto &[sKey, iValue] : oConfig.mNumbers)
                if (sKey.starts_with(sPrefix))
                    oMapCopy.EditNumber(sKey.substr(sPrefix.size())) = iValue;

            for (auto &[sKey, sValue] : oConfig.mText)
                if (sKey.starts_with(sPrefix))
                    oMapCopy.EditText(sKey.substr(sPrefix.size())) = sValue;

            Toast("Copied");
            Close();
        }
        else if (!sMapSource.empty() && sMapSource != oPopup.sKey && fnItem("Paste", 0xf0ea))
        {
            fnReset();

            for (auto &[sKey, iValue] : oMapCopy.mNumbers)
                oConfig.EditNumber(sPrefix + sKey) = iValue;

            for (auto &[sKey, sValue] : oMapCopy.mText)
                oConfig.EditText(sPrefix + sKey) = sValue;

            Close();
        }
        else if (oPopup.sTitle == "Map" && fnItem("Reset", 0xf2ea))
        {
            fnReset();
            Close();
        }
        else if (oPopup.sTitle == "Map" && oPopup.sKey != "0" && fnItem("Delete", 0xf2ed))
        {
            oConfig.EditNumber("maps") &= ~(1 << std::stoi(oPopup.sKey));
            oConfig.EditNumber("map") = 0;
            Close();
        }
    }
}
