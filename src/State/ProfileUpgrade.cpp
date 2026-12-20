#include "State.h"
#include <algorithm>
#include <windows.h>

bool CConfig::UpgradeWatermark(CValues &oValues)
{
    // The serialized ImGui color has red in the least significant byte.
    constexpr auto fnOpaque = [](unsigned uRgb)
    {
        return int(0xff000000u | RGB(uRgb >> 16, uRgb >> 8, uRgb));
    };

    auto itMarker = oValues.mText.find("3//MISCELLANEOUS/Windows/Watermark/Items/Order");

    if (itMarker == oValues.mText.end() || itMarker->second != szOldWatermarkOrder)
        return false;

    // Consume the retired order even for a custom palette so a subsequent edit
    // back to the old colors cannot trigger a second migration.
    oValues.mText.erase(itMarker);

    const string sKey = "3//MISCELLANEOUS/Windows/Watermark/Additional Colors";
    auto &mColors = oValues.mNumbers;
    auto itStart = mColors.find(sKey), itEnd = mColors.find(sKey + "1"), itBackground = mColors.find(sKey + "2");

    if ((itStart != mColors.end() && itStart->second != fnOpaque(0x96a4ff)) ||
        (itEnd != mColors.end() && itEnd->second != fnOpaque(0xe7eaff)) ||
        (itBackground != mColors.end() && itBackground->second != fnOpaque(0x161822)))
        return true;

    if (itStart != mColors.end())
        itStart->second = fnOpaque(0xe1a587);

    if (itEnd != mColors.end())
        itEnd->second = fnOpaque(0xff3250);

    if (itBackground != mColors.end())
        mColors.erase(itBackground);

    return true;
}

// Legacy profiles used one seven-entry scale selector for all three controls.
int CConfig::ScaleIndex(bool bWindows, int iOld)
{
    if (iOld <= 0)
        return bWindows ? 2 : 0;

    return std::clamp(iOld - 1, bWindows ? 0 : 1, 5);
}

void CConfig::UpgradeBindings(CValues &oValues)
{
    for (const auto &[sId, sKey] : oValues.mText)
    {
        if (!sId.starts_with("@") || !sId.ends_with("/") || (sKey != "$Windows Scale" && sKey != "$ESP Scale"))
            continue;

        auto itChoices = oValues.mText.find(sId + "choices");

        if (itChoices == oValues.mText.end() || itChoices->second != "Auto|75%|100%|125%|150%|175%|200%")
            continue;

        const bool bWindows = sKey == "$Windows Scale";

        itChoices->second = bWindows ? "75%|100%|125%|150%|175%|200%" : "Auto|100%|125%|150%|175%|200%";
        oValues.EditNumber(sId + "max") = 5;
        oValues.EditNumber(sId + "default") = bWindows ? 2 : 0;

        auto &iValue = oValues.EditNumber(sId + "value");

        iValue = ScaleIndex(bWindows, iValue);
    }
}

bool CConfig::UpgradePreferences(CValues &oInputUi, CValues &oLive, std::map<string, CValues> &mProfiles)
{
    // Older files kept these controls in the shared display settings. Give every
    // snapshot and pending edit its own copy, preserving any explicit overrides.
    std::map<string, int> mPreferences;

    for (const auto &[sKey, iValue] : oInputUi.mNumbers)
    {
        if (sKey.starts_with('$') && !IsSharedPreference(sKey))
            mPreferences.emplace(sKey, iValue);
    }

    auto fnCopyPreferences = [&mPreferences](CValues &oValues)
    {
        oValues.mNumbers.insert(mPreferences.begin(), mPreferences.end());

        return oValues.mNumbers.size() <= uMaxEntries;
    };

    if (!fnCopyPreferences(oLive))
        return false;

    for (auto &[sName, oProfile] : mProfiles)
    {
        if (!fnCopyPreferences(oProfile))
            return false;
    }

    for (auto &[sKey, sData] : oInputUi.mText)
    {
        if (!sKey.starts_with(sDraftPrefix) && !sKey.starts_with(sDeletedPrefix) && !sKey.starts_with(sDeletedDraftPrefix))
            continue;

        if (mPreferences.empty() && !sData.contains(szOldWatermarkOrder))
            continue;

        CValues oArchive;

        if (!Decode(sData, oArchive) || !fnCopyPreferences(oArchive))
            return false;

        sData = Encode(oArchive);

        if (sData.empty())
            return false;
    }

    for (const auto &[sKey, iValue] : mPreferences)
        oInputUi.mNumbers.erase(sKey);

    oInputUi.EditNumber("profile/controls") = 1;

    return oInputUi.mNumbers.size() <= uMaxEntries;
}
