#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"

class CWeaponPresets
{
  public:
    struct SWeaponIcon
    {
        const char *pszName, *pszIcon;
        float fWidth;
    };

    inline static constexpr SWeaponIcon arrCategories[] = {
        {"Autosnipers", "scar20", 50},
        {"SSG-08", "ssg08", 47},
        {"AWP", "awp", 52},
        {"Desert Eagle", "deagle", 23},
        {"R8 Revolver", "revolver", 27},
        {"Pistols", "usp_silencer", 35},
        {"Rifles", "ak47", 47},
        {"SMGs", "p90", 32},
        {"Shotguns", "nova", 62},
        {"Machineguns", "m249", 46},
        {"Taser", "taser", 19}
    };
    inline static constexpr int iCategoryCount = int(std::size(arrCategories));
    // Keep the picker order independent of the shortcuts. For example, the three sniper
    // shortcuts all draw from the same Rifles section in the individual weapon picker.
    inline static constexpr SWeaponIcon arrWeaponsByType[] = {
        {"P2000", "hkp2000", 16},
        {"USP消音版", "usp_silencer", 33},
        {"格洛克18型", "glock", 21},
        {"P250", "p250", 18},
        {"CZ75自动型", "cz75a", 23},
        {"FN57", "fiveseven", 19},
        {"Tec-9", "tec9", 25},
        {"双持贝瑞塔", "elite", 32},
        {"沙漠之鹰", "deagle", 23},
        {"R8左轮手枪", "revolver", 25},
        {"加利尔AR", "galilar", 42},
        {"法玛斯", "famas", 37},
        {"AK-47", "ak47", 42},
        {"M4A4", "m4a1", 37},
        {"M4A1消音版", "m4a1_silencer", 46},
        {"SG 553", "sg556", 43},
        {"AUG", "aug", 36},
        {"SSG 08", "ssg08", 47},
        {"AWP", "awp", 52},
        {"G3SG1", "g3sg1", 44},
        {"SCAR-20", "scar20", 46},
        {"MP7", "mp7", 24},
        {"MP9", "mp9", 35},
        {"MAC-10", "mac10", 20},
        {"UMP-45", "ump45", 40},
        {"MP5-SD", "mp5sd", 36},
        {"P90", "p90", 33},
        {"PP-野牛", "bizon", 42},
        {"新星", "nova", 47},
        {"XM1014", "xm1014", 46},
        {"MAG-7", "mag7", 31},
        {"截短霰弹枪", "sawedoff", 40},
        {"M249", "m249", 46},
        {"内格夫", "negev", 39},
        {"宙斯x27电击枪", "taser", 20}
    };
    inline static constexpr int iWeaponCount = int(std::size(arrWeaponsByType));
    using MembersMask = uint64_t;
    static_assert(iWeaponCount < 64);

    static constexpr MembersMask Member(int iIndex)
    {
        return MembersMask(1) << iIndex;
    }

    struct SWeaponSection
    {
        const char *pszLabel;
        int iFirst, iEnd;
    };

    inline static constexpr SWeaponSection arrSectionsByType[] = {
        {"Pistols", 0, 10}, {"Rifles", 10, 21}, {"Mid-Tier", 21, 34}, {"OTHER", 34, iWeaponCount}
    };

    static constexpr MembersMask SectionMembers(int iFirst, int iEnd)
    {
        return Member(iEnd) - Member(iFirst);
    }

    inline static const MembersMask arrCategoryMembers[] = {
        SectionMembers(19, 21),
        Member(17),
        Member(18),
        Member(8),
        Member(9),
        SectionMembers(0, 9),
        SectionMembers(10, 17),
        SectionMembers(21, 28),
        SectionMembers(28, 32),
        SectionMembers(32, 34),
        Member(34)
    };
    static_assert(std::size(arrCategoryMembers) == iCategoryCount);
    inline static constexpr float fGroupLimit = 369;
    inline static constexpr char szGroupScroll[] = "weapon/groups";
    inline static constexpr char szPickerScroll[] = "weapon/categories";

    enum EWeaponPanel
    {
        Groups,
        AddGroup,
        Members
    };

    // Older profiles can have a custom label "AWP" and a generated shortcut id "AWP 2".
    // Only the stable id owns the shortcut. A user-entered label must never own it.
    static bool IsShortcutId(string_view sId, string_view sCategory)
    {
        if (sId == sCategory)
            return true;

        if (!sId.starts_with(sCategory))
            return false;

        sId.remove_prefix(sCategory.size());

        if (sId.size() < 2 || sId.front() != ' ')
            return false;

        sId.remove_prefix(1);

        return sId.front() != '0' && sId != "1" && sId.find_first_not_of("0123456789") == string_view::npos;
    }

    static MembersMask DefaultMembers(const string &sName)
    {
        for (int iIndex = 0; iIndex < iCategoryCount; ++iIndex)
            if (IsShortcutId(sName, arrCategories[iIndex].pszName))
                return arrCategoryMembers[iIndex];

        return 0;
    }

    static string MemberKey(const string &sId)
    {
        return "weaponMembers/" + sId;
    }

    static MembersMask ReadMembers(const CValues &oConfig, const string &sId)
    {
        auto sKey = MemberKey(sId);
        MembersMask uMask = 0;

        if (auto itSaved = oConfig.mText.find(sKey); itSaved != oConfig.mText.end())
        {
            for (const auto &sIcon : CControls::Mark()->Split(itSaved->second))
                for (int iIndex = 0; iIndex < iWeaponCount; ++iIndex)
                    if (sIcon == arrWeaponsByType[iIndex].pszIcon)
                        uMask |= Member(iIndex);

            return uMask;
        }

        if (auto itLegacy = oConfig.mNumbers.find(sKey); itLegacy != oConfig.mNumbers.end())
        {
            for (int iIndex = 0; iIndex < iCategoryCount; ++iIndex)
                if (itLegacy->second & (1 << iIndex))
                    uMask |= arrCategoryMembers[iIndex];

            return uMask;
        }

        return DefaultMembers(sId);
    }

    static void SaveMembers(CValues &oConfig, const string &sId, MembersMask uMask)
    {
        string sIconNames;

        for (int iIndex = 0; iIndex < iWeaponCount; ++iIndex)
            if (uMask & Member(iIndex))
            {
                if (!sIconNames.empty())
                    sIconNames += '|';

                sIconNames += arrWeaponsByType[iIndex].pszIcon;
            }

        oConfig.mNumbers.erase(MemberKey(sId));
        oConfig.EditText(MemberKey(sId)) = std::move(sIconNames);
    }

    static string LabelKey(const string &sId)
    {
        return "weaponLabel/" + sId;
    }

    static const string &GroupLabel(const CValues &oConfig, const string &sId)
    {
        auto itFound = oConfig.mText.find(LabelKey(sId));

        return itFound == oConfig.mText.end() || itFound->second.empty() ? sId : itFound->second;
    }

    struct SWeaponGroup
    {
        string sId;
        MembersMask uMask;
        vector<std::pair<int, SBox>> vChips;
        float fHeight;
    };

    static vector<SWeaponGroup> ReadGroups(const CValues &oCfg)
    {
        vector<SWeaponGroup> vResult{{"Global", 0, {}, 40}};
        auto itSaved = oCfg.mText.find("weaponNames");

        if (itSaved == oCfg.mText.end())
            return vResult;

        std::set<string> setNames{"Global"};

        for (const auto &sName : CControls::Mark()->Split(itSaved->second))
        {
            if (sName.empty() || sName.contains('/') || !setNames.insert(sName).second)
                continue;

            auto uMask = ReadMembers(oCfg, sName);
            auto &oGroup = vResult.emplace_back(SWeaponGroup{sName, uMask, {}, 75});
            float fX = 15, fY = 39;

            for (int iIndex = 0; iIndex <= iWeaponCount; ++iIndex)
            {
                if (iIndex == iWeaponCount && uMask == SectionMembers(0, iWeaponCount))
                    break;

                if (iIndex != iWeaponCount && !(uMask & Member(iIndex)))
                    continue;

                float fWidth = iIndex == iWeaponCount ? 27.f : arrWeaponsByType[iIndex].fWidth + 12;

                if (fX + fWidth > 256)
                {
                    fX = 15;
                    fY += 33;
                    oGroup.fHeight += 33;
                }

                oGroup.vChips.push_back({iIndex, {fX, fY, fWidth, 27}});
                fX += fWidth + 6;
            }
        }

        return vResult;
    }

    static float GroupHeight(const vector<SWeaponGroup> &vGroups)
    {
        float fHeight = 50;

        for (const auto &oGroup : vGroups)
            fHeight += oGroup.fHeight + 6;

        return fHeight;
    }

    static bool GroupNameTaken(
        const CValues &oConfig, const vector<SWeaponGroup> &vGroups, const string &sName, const string &sExcept = {})
    {
        auto fnSame = [&](const string &sOther)
        {
            return sName.size() == sOther.size() && CText::Matches(sName, sOther);
        };

        for (const auto &oWeaponGroup : vGroups)
            if (oWeaponGroup.sId != sExcept && (fnSame(oWeaponGroup.sId) || fnSame(GroupLabel(oConfig, oWeaponGroup.sId))))
                return true;

        if (sExcept.empty())
            return false;

        if (fnSame(CLanguage::Text("Global")))
            return true;

        for (const auto &oCategory : arrCategories)
            if (!IsShortcutId(sExcept, oCategory.pszName) &&
                (fnSame(oCategory.pszName) || fnSame(CLanguage::Text(oCategory.pszName))))
                return true;

        return false;
    }

    static string AddWeaponGroup(CValues &oConfig, const vector<SWeaponGroup> &vGroups, int iIndex)
    {
        string sBase = iIndex < 0 ? "Group" : arrCategories[iIndex].pszName;
        string sId = sBase;

        for (int iSuffix = 2; GroupNameTaken(oConfig, vGroups, sId); ++iSuffix)
            sId = sBase + " " + to_string(iSuffix);

        oConfig.EditText("weaponNames", "Global") += "|" + sId;
        SaveMembers(oConfig, sId, iIndex < 0 ? 0 : arrCategoryMembers[iIndex]);
        oConfig.EditText("weapon") = sId;

        return sId;
    }

    static void ToggleMember(CValues &oConfig, const vector<SWeaponGroup> &vGroups, const string &sId, int iIndex)
    {
        auto itGroup = std::ranges::find(vGroups, sId, &SWeaponGroup::sId);

        if (sId != "Global" && itGroup != vGroups.end())
            SaveMembers(oConfig, sId, itGroup->uMask ^ Member(iIndex));
    }

    template <typename Unbind>
    static void EraseWeaponGroup(CValues &oConfig, const vector<SWeaponGroup> &vGroups, const string &sId, Unbind fnUnbind)
    {
        if (sId.empty() || sId == "Global")
            return;

        string sGroupNames;

        for (const auto &oGroup : vGroups)
            if (oGroup.sId != sId)
                sGroupNames += (sGroupNames.empty() ? "" : "|") + oGroup.sId;

        oConfig.EditText("weaponNames") = sGroupNames;

        if (oConfig.EditText("weapon", "Global") == sId)
            oConfig.EditText("weapon") = "Global";

        oConfig.mNumbers.erase(MemberKey(sId));
        oConfig.mText.erase(MemberKey(sId));
        oConfig.mText.erase(LabelKey(sId));

        string sRage = "0/" + sId + "/", sLegit = "1/" + sId + "/";
        auto fnScoped = [&](const string &sKey)
        {
            return sKey.starts_with(sRage) || sKey.starts_with(sLegit);
        };

        vector<string> vBindings;

        for (const auto &[sKey, sTarget] : oConfig.mText)
            if (sKey.starts_with('@') && sKey.ends_with('/') && fnScoped(sTarget))
                vBindings.push_back(sKey);

        for (const auto &sBinding : vBindings)
            fnUnbind(sBinding);

        std::erase_if(
            oConfig.mNumbers,
            [&](auto &oItem)
            {
                return fnScoped(oItem.first);
            });
        std::erase_if(
            oConfig.mText,
            [&](auto &oItem)
            {
                return fnScoped(oItem.first);
            });
    }
};

void CMenu::FinishWeaponRename(SPopup &oPopup, bool bCancel)
{
    if (oPopup.eType != Weapons || oPopup.iIndex != CWeaponPresets::Groups || oPopup.sFilter.empty())
        return;

    const string sId = std::exchange(oPopup.sFilter, {});

    if (bCancel || sId == "Global")
        return;

    auto &oCfg = *pConfig;
    auto vGroups = CWeaponPresets::ReadGroups(oCfg);

    if (std::ranges::find(vGroups, sId, &CWeaponPresets::SWeaponGroup::sId) == vGroups.end() ||
        sEdit == CWeaponPresets::GroupLabel(oCfg, sId))
        return;

    if (sEdit.empty() || sEdit.size() > 54 || sEdit.find_first_not_of(" \t") != 0 ||
        sEdit.find_last_not_of(" \t") != sEdit.size() - 1 || CWeaponPresets::GroupNameTaken(oCfg, vGroups, sEdit, sId))
    {
        Toast("Choose a unique, shorter name");

        return;
    }

    if (sEdit == sId)
        oCfg.mText.erase(CWeaponPresets::LabelKey(sId));
    else
        oCfg.EditText(CWeaponPresets::LabelKey(sId)) = sEdit;
}

void CMenu::WeaponHeader(float fPositionX)
{
    auto &oCfg = *pConfig;
    const auto &sSelected = oCfg.EditText("weapon", "Global");
    const auto &sLabel = CWeaponPresets::GroupLabel(oCfg, sSelected);

    oItems.bLiteral = sLabel != sSelected;

    SBox rcButton{fPositionX, 17, clamp(oItems.Width(sLabel, CMenuMetrics::fLabel) + 59, 108.f, 210.f), 36};

    oItems.bLiteral = false;
    fHeaderEnd = rcButton.Right();

    float fHover = oItems.Ease("weapon/header", float(oItems.Hover(rcButton)));

    oItems.Panel(rcButton, 7, CColor::Themed(CColor::Rgb(0x111219, 58), CColor::Rgb(0xe5e5e6, 120)));
    oItems.Fill(rcButton, CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff, 13), CColor::Rgb(0x243359, 13)), fHover), 7);
    oItems.bLiteral = sLabel != sSelected;
    oItems.ChoicePreview(
        {fPositionX + 14.67f, 17.69f, rcButton.fWidth - 49, rcButton.fHeight},
        "header/weapon",
        sLabel,
        CTheme::clrInk,
        CMenuMetrics::fLabel,
        oItems.Hover(rcButton));

    oItems.bLiteral = false;
    oItems.Icon(rcButton.Right() - 22, rcButton.Cy(), 0xf078, CTheme::clrInk, 12);

    if (oItems.Click(rcButton))
    {
        float fHeight = std::min(CWeaponPresets::fGroupLimit, CWeaponPresets::GroupHeight(CWeaponPresets::ReadGroups(oCfg)));

        mScroll[CWeaponPresets::szGroupScroll] = mMotion["scroll" + string(CWeaponPresets::szGroupScroll)] = 0;
        Open({Weapons, {roundf(rcButton.Mid() - 143.5f), -1, 287, fHeight}, {}, "Weapon Presets", "weapon"});
    }
}

void CMenu::WeaponPane(SPopup &oPopup)
{
    auto &oCfg = *pConfig;
    auto vGroups = CWeaponPresets::ReadGroups(oCfg);
    auto rcBounds = oPopup.rcBounds;
    auto &sSelected = oCfg.EditText("weapon", "Global");

    auto fnRefresh = [&](bool bReveal)
    {
        auto &oParent = vPopups[oPopup.iIndex == CWeaponPresets::Groups ? iDepth : iDepth - 1];
        float fHeight = CWeaponPresets::GroupHeight(CWeaponPresets::ReadGroups(oCfg));

        oParent.rcBounds.fHeight = std::min(CWeaponPresets::fGroupLimit, fHeight);
        FitPopup(oParent);

        if (bReveal)
            mScroll[CWeaponPresets::szGroupScroll] = std::max(0.f, fHeight - oParent.rcBounds.fHeight);
    };

    auto fnErase = [&](const string &sId)
    {
        CWeaponPresets::EraseWeaponGroup(
            oCfg,
            vGroups,
            sId,
            [&](const string &sBinding)
            {
                Discard(sBinding);
            });
        fnRefresh(false);
    };

    const Color clrIconTint = CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff), CColor::Rgb(0x28282a)), fAlpha);

    auto fnPicture = [&](const CWeaponPresets::SWeaponIcon &oCategory, float fPositionX, float fPositionY)
    {
        string sKey = "esp/" + string(oCategory.pszIcon) + "@" + to_string(clamp(int(roundf(56 * fScale)), 24, 128));
        auto hImage = pGraphics->Image(sKey);

        if (!hImage)
            return;

        // Dark mode fits the opaque artwork. Light mode uses the full texture, including its padding.
        SBox rcArea{fPositionX - oCategory.fWidth / 2, fPositionY - 6.5f, oCategory.fWidth, 13};
        auto [vUV, vSpan] = pGraphics->ArtBounds(sKey);
        const float fFactor = std::min(rcArea.fWidth / vSpan.x, rcArea.fHeight / vSpan.y) * .5f;
        auto fnBlend = [](float fDark, float fLight)
        {
            return std::lerp(fDark, fLight, CTheme::fThemeLevel);
        };

        auto vTopLeft =
            oItems.Pos(fnBlend(rcArea.Mid() - vSpan.x * fFactor, rcArea.fX), fnBlend(rcArea.Cy() - vSpan.y * fFactor, rcArea.fY));
        auto vBottomRight = oItems.Pos(
            fnBlend(rcArea.Mid() + vSpan.x * fFactor, rcArea.Right()),
            fnBlend(rcArea.Cy() + vSpan.y * fFactor, rcArea.Bottom()));

        pDraw->AddImage(
            hImage,
            vTopLeft,
            vBottomRight,
            {fnBlend(vUV.x, 0), fnBlend(vUV.y, 0)},
            {fnBlend(vUV.z, 1), fnBlend(vUV.w, 1)},
            clrIconTint);
    };

    const Color clrRowTint = CColor::Themed(CColor::Rgb(0xffffff, 15), CColor::Rgb(0x243359, 15));

    auto fnHighlight = [&](SBox rcHighlight, const string &sKey, bool bSelected = false)
    {
        float fHighlight = oItems.Animate("weapon/hover/" + sKey, oItems.Hover(rcHighlight) || bSelected ? 1.f : 0.f, 24);

        oItems.Fill(rcHighlight, CColor::Alpha(clrRowTint, fHighlight), 9);

        return fHighlight;
    };

    if (oPopup.iIndex == CWeaponPresets::Members)
    {
        auto uMask = CWeaponPresets::ReadMembers(oCfg, oPopup.sKey);
        vector<int> vEntries;

        for (int iSection = 0; iSection < int(std::size(CWeaponPresets::arrSectionsByType)); ++iSection)
        {
            auto &oCategory = CWeaponPresets::arrSectionsByType[iSection];

            if (!(CWeaponPresets::SectionMembers(oCategory.iFirst, oCategory.iEnd) & ~uMask))
                continue;

            vEntries.push_back(-1 - iSection);

            for (int iIndex = oCategory.iFirst; iIndex < oCategory.iEnd; ++iIndex)
                if (!(uMask & CWeaponPresets::Member(iIndex)))
                    vEntries.push_back(iIndex);
        }

        SBox rcView{rcBounds.fX + 8, rcBounds.fY + 12, rcBounds.fWidth - 16, rcBounds.fHeight - 24};
        float fRowY =
            rcBounds.fY + 8 - oItems.Scroller(CWeaponPresets::szPickerScroll, rcView, std::max(0.f, vEntries.size() * 38.85f - 14));

        oItems.Clip(rcBounds);

        for (int iIndex : vEntries)
        {
            SBox rcRow{rcView.fX, fRowY, 195, 40};

            fRowY += 38.85f;

            if (rcRow.Bottom() <= rcBounds.fY || rcRow.fY >= rcBounds.Bottom())
                continue;

            if (iIndex < 0)
            {
                oItems.Text(
                    rcBounds.fX + 23,
                    rcRow.Cy(),
                    CWeaponPresets::arrSectionsByType[-iIndex - 1].pszLabel,
                    CTheme::clrWhite,
                    21.5f,
                    0,
                    pBold);
                continue;
            }

            float fProgress = fnHighlight(rcRow, "weapon/" + to_string(iIndex));

            fnPicture(CWeaponPresets::arrWeaponsByType[iIndex], rcBounds.fX + 49, rcRow.Cy());
            oItems.Text(
                rcBounds.fX + 90,
                rcRow.Cy(),
                CWeaponPresets::arrWeaponsByType[iIndex].pszName,
                CColor::Mix(CTheme::clrInk, CTheme::clrWhite, fProgress),
                21.5f,
                0,
                nullptr,
                116);

            if (oItems.Click(rcRow))
            {
                CWeaponPresets::ToggleMember(oCfg, vGroups, oPopup.sKey, iIndex);
                fnRefresh(false);

                if ((uMask | CWeaponPresets::Member(iIndex)) == CWeaponPresets::SectionMembers(0, CWeaponPresets::iWeaponCount))
                    Close();
            }
        }

        oItems.EndClip();

        return;
    }

    if (oPopup.iIndex == CWeaponPresets::AddGroup)
    {
        constexpr float fLead = 47.f;
        SBox rcView{rcBounds.fX + 9, rcBounds.fY + 12, rcBounds.fWidth - 17, rcBounds.fHeight - 26};
        float fCategoryY =
            rcView.fY - oItems.Scroller(CWeaponPresets::szPickerScroll, rcView, fLead + CWeaponPresets::iCategoryCount * 38.85f);

        oItems.Clip(rcBounds.In(7));
        {
            SBox rcRow{rcView.fX, fCategoryY - 3, 181, 40};

            fnHighlight(rcRow, "create");
            oItems.Icon(rcBounds.fX + 34, rcRow.Cy(), 0xf5fd, CTheme::clrInk, 17);
            oItems.Icon(rcBounds.fX + 42, rcRow.Cy() - 6, 0xf067, CTheme::clrWhite, 9);
            oItems.Text(rcBounds.fX + 63, rcRow.Cy(), "Create Group", CTheme::clrInk, 21.5f, 0, nullptr, 127);
            oItems.Rule(rcView.fX + 3, fCategoryY + 39, 174);

            if (oItems.Click(rcRow))
            {
                CWeaponPresets::AddWeaponGroup(oCfg, vGroups, -1);
                ForgetKeys();
                fnRefresh(true);
                Close();
            }
        }

        for (int iIndex = 0; iIndex < CWeaponPresets::iCategoryCount; ++iIndex)
        {
            SBox rcRow{rcView.fX, fCategoryY + fLead - 3 + iIndex * 38.85f, 181, 40};

            if (rcRow.Bottom() <= rcBounds.fY + 7 || rcRow.fY >= rcBounds.Bottom() - 7)
                continue;

            float fProgress = fnHighlight(rcRow, "picker/" + to_string(iIndex));

            fnPicture(CWeaponPresets::arrCategories[iIndex], rcBounds.fX + 39, rcRow.Cy());
            oItems.Text(
                rcBounds.fX + 86,
                rcRow.Cy(),
                CWeaponPresets::arrCategories[iIndex].pszName,
                CColor::Mix(CTheme::clrInk, CTheme::clrWhite, fProgress),
                21.5f,
                0,
                nullptr,
                107);

            if (!oItems.Click(rcRow))
                continue;

            auto itExisting = std::ranges::find_if(
                vGroups,
                [&](const auto &oGroup)
                {
                    return CWeaponPresets::IsShortcutId(oGroup.sId, CWeaponPresets::arrCategories[iIndex].pszName);
                });

            if (itExisting == vGroups.end())
            {
                CWeaponPresets::AddWeaponGroup(oCfg, vGroups, iIndex);
                ForgetKeys();
                fnRefresh(true);
            }
            else
                fnErase(itExisting->sId);
        }

        oItems.EndClip();

        return;
    }

    auto fnPicker = [&](const string &sId, CWeaponPresets::EWeaponPanel eKind)
    {
        mScroll[CWeaponPresets::szPickerScroll] = mMotion["scroll" + string(CWeaponPresets::szPickerScroll)] = 0;
        Open({Weapons, {fX, fY, eKind == CWeaponPresets::Members ? 224.f : 212.f, 312}, {}, "", sId, "", {}, eKind});
    };

    oItems.Text(rcBounds.fX + 16, rcBounds.fY + 21, "Weapon Presets", CTheme::clrWhite, 22, 0, pBold);

    SBox rcPlus{rcBounds.Right() - 37, rcBounds.fY + 6, 30, 30};
    bool bChild = int(vPopups.size()) > iDepth + 1 && vPopups[iDepth + 1].eType == Weapons;
    float fAddHover = fnHighlight(rcPlus, "plus", bChild && vPopups[iDepth + 1].iIndex == CWeaponPresets::AddGroup);

    oItems.Icon(rcPlus.Mid(), rcPlus.Cy(), 0xf067, CColor::Mix(CTheme::clrInk, CTheme::clrWhite, fAddHover), 15);

    if (oItems.Click(rcPlus))
        fnPicker("weapon", CWeaponPresets::AddGroup);

    oItems.Rule(rcBounds.fX + 1, rcBounds.fY + 42, rcBounds.fWidth - 2);

    SBox rcView{rcBounds.fX + 7, rcBounds.fY + 49, rcBounds.fWidth - 15, rcBounds.fHeight - 56};
    float fTotal = CWeaponPresets::GroupHeight(vGroups) - 56;
    float fCardY = rcView.fY - oItems.Scroller(CWeaponPresets::szGroupScroll, rcView, fTotal);

    oItems.Clip(rcView);

    for (const auto &oPresetGroup : vGroups)
    {
        SBox rcCard{rcView.fX, fCardY, rcView.fWidth - 1, oPresetGroup.fHeight};

        fCardY += oPresetGroup.fHeight + 6;

        if (rcCard.Bottom() <= rcView.fY || rcCard.fY >= rcView.Bottom())
            continue;

        const auto &sId = oPresetGroup.sId;

        fnHighlight(rcCard, "card/" + sId);
        oItems.Border(rcCard, 8, sSelected == sId ? CColor::Alpha(CTheme::clrAccent, .53f) : CTheme::clrLine);

        if (sId == "Global")
            oItems.Text(rcCard.fX + 15, rcCard.Cy(), sId, CTheme::clrInk, 21.5f);
        else
        {
            SBox rcTitle{rcCard.fX + 8, rcCard.fY + 5, rcCard.fWidth - 45, 30};

            if (oPopup.sFilter == sId)
            {
                bool bFocusTitle = std::exchange(bFocus, false);

                bool bCommit = oItems.Input(
                    rcTitle,
                    "weapon-title",
                    sEdit,
                    "Group",
                    bFocusTitle,
                    ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);

                bool bCancel = ImGui::IsKeyPressed(ImGuiKey_Escape);

                if (!bFocusTitle && (bCancel || bCommit || ImGui::IsItemDeactivated()))
                {
                    FinishWeaponRename(oPopup, bCancel);
                    bUsed = true;
                }
            }
            else
            {
                oItems.Text(
                    rcCard.fX + 15,
                    rcCard.fY + 21,
                    CWeaponPresets::GroupLabel(oCfg, sId),
                    CTheme::clrInk,
                    21.5f,
                    0,
                    nullptr,
                    rcTitle.fWidth - 10);

                if (oItems.Click(rcTitle, 1))
                {
                    oPopup.sFilter = sId;
                    sEdit = CWeaponPresets::GroupLabel(oCfg, sId);
                    bFocus = true;
                }
            }

            SBox rcRemove{rcCard.Right() - 32, rcCard.fY + 4, 26, 26};
            float fHover = fnHighlight(rcRemove, "remove/" + sId);

            oItems.Icon(rcRemove.Mid(), rcRemove.Cy(), 0xf00d, CColor::Mix(CTheme::clrMuted, CTheme::clrRed, fHover), 13);

            if (oItems.Click(rcRemove))
                fnErase(sId);

            for (const auto &[iWeaponIndex, rcOffset] : oPresetGroup.vChips)
            {
                SBox rcChip{rcCard.fX + rcOffset.fX, rcCard.fY + rcOffset.fY, rcOffset.fWidth, rcOffset.fHeight};

                oItems.Panel(rcChip, 7, CTheme::clrField);

                bool bAddChip = iWeaponIndex == CWeaponPresets::iWeaponCount;
                float fChipHover = fnHighlight(
                    rcChip,
                    "chip/" + sId + "/" + to_string(iWeaponIndex),
                    bAddChip && bChild && vPopups[iDepth + 1].sKey == sId);

                if (bAddChip)
                {
                    oItems.Icon(rcChip.Mid(), rcChip.Cy(), 0xf067, CColor::Mix(CTheme::clrInk, CTheme::clrWhite, fChipHover), 12);

                    if (oItems.Click(rcChip))
                        fnPicker(sId, CWeaponPresets::Members);
                }
                else
                {
                    fnPicture(CWeaponPresets::arrWeaponsByType[iWeaponIndex], rcChip.Mid(), rcChip.Cy());

                    if (oItems.Hover(rcChip))
                    {
                        sHint = CWeaponPresets::arrWeaponsByType[iWeaponIndex].pszName;
                        rcHintBox = rcChip;
                    }

                    if (oItems.Click(rcChip))
                    {
                        CWeaponPresets::ToggleMember(oCfg, vGroups, sId, iWeaponIndex);
                        fnRefresh(false);
                    }
                }
            }
        }

        if (oPopup.sFilter.empty() && oItems.Click(rcCard))
        {
            sSelected = sId;
            ForgetKeys();
            Close();
        }
    }

    oItems.EndClip();
}
