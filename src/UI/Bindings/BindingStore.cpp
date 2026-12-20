#include "UI/Bindings/BindingStore.h"

string CBindingStore::Text(const string &sKey) const
{
    auto itValue = oConfig.mText.find(sKey);

    return itValue == oConfig.mText.end() ? string{} : itValue->second;
}

vector<string> CBindingStore::Keys(const string &sTarget, int iItem) const
{
    vector<string> vKeys;

    for (const auto &[sId, sField] : oConfig.mText)
    {
        if (sId.size() < 2 || sId.front() != '@' || sId.back() != '/' || sField.empty())
            continue;

        // Whole-control bindings have a zero mask. An empty target includes every item.
        if (!sTarget.empty() && (sField != sTarget || oConfig.Number(sId + "item") != iItem))
            continue;

        vKeys.push_back(sId);
    }

    return vKeys;
}

SSetting CBindingStore::Describe(const string &sId) const
{
    SSetting oSetting{
        Text(sId),
        Text(sId + "name"),
        EKind(std::clamp(oConfig.Number(sId + "type"), 0, 5)),
        oConfig.Number(sId + "default"),
        oConfig.Number(sId + "max"),
        Text(sId + "unit"),
        CControls::Mark()->Split(Text(sId + "choices"))
    };

    oSetting.iItemMask = oConfig.Number(sId + "item");

    if (oSetting.eType == Slider)
    {
        // Legacy shortcuts stored only the upper end of each symmetric range.
        constexpr std::string_view arrAxes[] = {"X", "Y", "Z", "Offset X", "Offset Y", "Offset Z", "Pitch", "Yaw", "Roll"};

        if (auto itMinimum = oConfig.mNumbers.find(sId + "min"); itMinimum != oConfig.mNumbers.end())
            oSetting.iMin = itMinimum->second;
        else if (oSetting.sKey.ends_with("/EFFECTS/Vignette/Strength") ||
                 (oSetting.sKey.starts_with("3//VIEW/Viewmodel Options/") &&
                     std::ranges::find(arrAxes, oSetting.sLabel) != std::end(arrAxes)))
            oSetting.iMin = -oSetting.iMax;
    }

    if ((oSetting.eType == Single || oSetting.eType == Multi) && oSetting.vChoices.empty())
        oSetting = CControls::Mark()->Toggle(oSetting.sLabel);

    return oSetting;
}

bool CBindingStore::IsToggled(const string &sId) const
{
    return oConfig.Number(sId + "toggled") != 0;
}

void CBindingStore::ClearToggle(const string &sId)
{
    oConfig.mNumbers.erase(sId + "toggled");
}

void CBindingStore::Toggle(const string &sId, const string &sTarget, int iItem)
{
    if (IsToggled(sId))
    {
        ClearToggle(sId);

        return;
    }

    // A bit of a multi-select is a different target from its whole mask.
    for (const auto &sOther : Keys(sTarget, iItem))
        ClearToggle(sOther);

    oConfig.EditNumber(sId + "toggled") = 1;
}
