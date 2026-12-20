#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include <charconv>

int &CItems::Base(const SSetting &oSetting)
{
    if (oSetting.sUnit == ".0°" && oSetting.iMax == 1800 && oSetting.sKey.starts_with("0/"))
    {
        auto &oConfig = *oHost.pConfig;
        auto &iTenthsEncoded = oConfig.EditNumber(oSetting.sKey + "/Tenths");

        if (!iTenthsEncoded)
        {
            iTenthsEncoded = 1;

            if (auto itStoredValue = oConfig.mNumbers.find(oSetting.sKey); itStoredValue != oConfig.mNumbers.end())
                itStoredValue->second = clamp(itStoredValue->second, 0, 180) * 10;

            for (auto &[sBindingKey, sTargetKey] : oConfig.mText)
                if (sBindingKey.starts_with("@") && sBindingKey.ends_with("/") && sTargetKey == oSetting.sKey &&
                    oConfig.EditNumber(sBindingKey + "max") == 180)
                {
                    oConfig.EditNumber(sBindingKey + "max") = 1800;
                    oConfig.EditNumber(sBindingKey + "default") = oSetting.iDefault;

                    auto &iValue = oConfig.EditNumber(sBindingKey + "value");

                    iValue = clamp(iValue, 0, 180) * 10;
                }
        }
    }

    return oHost.pConfig->ValuesFor(oSetting.sKey).EditNumber(oSetting.sKey, oSetting.iDefault);
}

int CItems::Minimum(const SSetting &oSetting)
{
    return oSetting.sLabel == "Burst Time" && oSetting.iMax > 50 ? 50 : oSetting.iMin;
}

int CItems::Value(const SSetting &oSetting)
{
    if (oSetting.sUnit == ".0°" && oHost.pConfig->mNumbers.contains(oSetting.sKey))
        Base(oSetting);

    int iValue = oHost.Effective(oSetting.sKey, oSetting.iDefault);

    return oSetting.eType == Swatch ? iValue : clamp(iValue, oSetting.eType == Slider ? Minimum(oSetting) : 0, oSetting.iMax);
}

string CItems::Display(const SSetting &oSetting, int iValue, EValueView eView)
{
    if (eView != EValueView::Binding && oSetting.sKey.ends_with("/Watermark/Items"))
        return "Select";

    if (oSetting.eType == Switch)
        return iValue ? "On" : "Off";

    if (oSetting.eType == Slider && oSetting.sKey.ends_with("/Hotkey/key"))
        return iValue >= ImGuiKey_NamedKey_BEGIN && iValue < ImGuiKey_NamedKey_END ? ImGui::GetKeyName(ImGuiKey(iValue)) : "-";

    if (oSetting.eType == Slider && iValue == 0 && oSetting.sKey.ends_with("/TRIGGERBOT/Min Damage"))
        return "auto";

    if (oSetting.eType == Slider && iValue == -1 && oSetting.sKey.ends_with("/EFFECTS/Weather/Wind/Direction"))
        return "Smooth";

    if (oSetting.sUnit == ".0°" && oSetting.iMax == 1800)
        return format("{:.1f}°", .1 * iValue);

    if (oSetting.sUnit == ".0x")
        return format("{:.1f}x", .1 * iValue);

    if (oSetting.eType == Slider)
        return to_string(iValue) + oSetting.sUnit;

    if (oSetting.eType == Single)
        return oSetting.vChoices.at(clamp(iValue, 0, oSetting.iMax));

    if (oSetting.eType == Swatch)
        return format("#{:02X}{:02X}{:02X}", iValue & 255, (iValue >> 8) & 255, (iValue >> 16) & 255);

    const bool bChinese = oHost.Effective("$Language") != 0;
    const bool bMultiple = iValue > 0 && (iValue & (iValue - 1)) != 0;
    const bool bCompact = eView == EValueView::Compact &&
                          (oSetting.sLabel == "Retreat Mode" || oSetting.sLabel == "Expected Damage" ||
                              (bMultiple && (oSetting.sKey == "3//HUD/Scope Overlay/Selection" ||
                                                oSetting.sLabel == "Disable Overhead" || oSetting.sLabel == "Shimmer")));
    const bool bInitials = !bChinese && (bCompact || (bMultiple && (eView == EValueView::Binding || oSetting.sLabel == "Dimming")) ||
                                           oSetting.sKey == "5//FEATURES/Automatic Purchase/Items");
    string sSelection;

    for (size_t nIndex = 0; nIndex < oSetting.vChoices.size() && nIndex < 31; ++nIndex)
    {
        const auto &sChoice = oSetting.vChoices[nIndex];

        if (!(iValue & (1 << nIndex)) || sChoice.empty())
            continue;

        if (!sSelection.empty())
            sSelection += bChinese ? "、" : ", ";

        if (bInitials)
        {
            size_t nEnd = 1;

            while (nEnd < sChoice.size() && (sChoice[nEnd] & 0xc0) == 0x80)
                ++nEnd;

            sSelection.append(sChoice, 0, nEnd);
        }
        else
            sSelection += bChinese ? CLanguage::Text(sChoice) : sChoice;
    }

    return sSelection.empty() ? "Select" : sSelection;
}

void CItems::SwitchAt(SBox rcArea, const string &sKey, bool bOn)
{
    // Derive the cap, thumb and travel from the same rail even at non-integer scale.
    const float fSwitchScale = rcArea.fWidth / 32.f;
    const float fRadius = std::min(rcArea.fHeight * .5f, 9.853f * fSwitchScale);
    const SBox rcTrack{rcArea.fX, rcArea.Cy() - fRadius, rcArea.fWidth, 2 * fRadius};
    float fProgress = Ease("check" + sKey, float(bOn), float(bOn));
    float fHover = Ease("check-hover/" + sKey, float(Hover(rcArea)));

    Fill(rcTrack, CColor::Mix(CMenuStyle::ToggleOff(), CColor::Mix(CTheme::clrAccent, CMenuStyle::AccentHovered(), fHover), fProgress), fRadius);
    Dot(rcTrack.fX + fRadius + fProgress * (rcTrack.fWidth - 2 * fRadius), rcTrack.Cy(), fRadius - 2 * fSwitchScale, CColor::Mix(CMenuStyle::ThumbOff(), CColor::Rgb(0xffffff), fProgress));
}

void CItems::FinishNumber(bool bCancel)
{
    if (oNumberEdit.sKey.empty())
        return;

    auto &oSetting = oNumberEdit;

    if (!bCancel && sNumberKey == oSetting.sKey)
    {
        std::replace(sNumber.begin(), sNumber.end(), ',', '.');

        auto sText = string_view(sNumber);

        while (!sText.empty() && sText.front() == ' ')
            sText.remove_prefix(1);

        while (!sText.empty() && sText.back() == ' ')
            sText.remove_suffix(1);

        bool bTenths = oSetting.sUnit == ".0°" && oSetting.iMax == 1800;
        auto sUnit = bTenths ? string_view("°") : string_view(oSetting.sUnit);

        if (!sUnit.empty() && sText.ends_with(sUnit))
            sText.remove_suffix(sUnit.size());

        if (sText.starts_with('+') && !sText.starts_with("+-"))
            sText.remove_prefix(1);

        if (!sText.empty())
        {
            double dNumber = 0;
            auto pEnd = sText.data() + sText.size();
            auto oParsed = std::from_chars(sText.data(), pEnd, dNumber, std::chars_format::fixed);

            if (oParsed.ec == std::errc{} && oParsed.ptr == pEnd && std::isfinite(dNumber))
                Base(oSetting) =
                    int(std::round(clamp(dNumber * (bTenths ? 10 : 1), double(Minimum(oSetting)), double(oSetting.iMax))));
        }
    }

    oNumberEdit = {};
    rcNumberBox = {};
    bNumberFocus = false;
    sNumberKey.clear();

    sNumber.clear();
}

void CItems::Bar(SBox rcArea, const SSetting &oSetting, bool bCompact, float fTextOffset)
{
    int iMinimum = Minimum(oSetting);
    int iValue = Value(oSetting);
    auto sLabel = Display(oSetting, iValue);

    if (!bCompact)
    {
        constexpr float fNumberSize = SControlText::fNumber;
        ImFont *pNumberFont = oHost.pMedium ? oHost.pMedium : oHost.pFont;
        bool bEditing = oHost.bInput && oNumberEdit.sKey == oSetting.sKey && !oSetting.sKey.empty();
        const float fNumberWidth = Width(sLabel, fNumberSize, pNumberFont);
        float fEntryWidth = bEditing ? rcNumberBox.fWidth : std::max(23.f, std::round(fNumberWidth + 14));
        SBox rcEntry{rcArea.Right() - fEntryWidth, rcArea.Cy() - 15, fEntryWidth, 30};

        if (!bEditing && Click(rcEntry))
        {
            oNumberEdit = oSetting;
            sNumberKey = oSetting.sKey;
            sNumber = oSetting.sUnit == ".0°" && oSetting.iMax == 1800 ? format("{:.1f}", iValue * .1) : to_string(iValue);
            bEditing = bNumberFocus = true;

            oHost.sDrag.clear();
        }

        float fActive = Ease("number-hover/" + oSetting.sKey, float(bEditing || Hover(rcEntry)));

        FieldBox(rcEntry, fActive);

        if (bEditing)
        {
            rcNumberBox = rcEntry;

            bool bFocus = std::exchange(bNumberFocus, false);

            ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, CColor::Rgb(0x4568b5, 210));
            Input(rcEntry, "number" + oSetting.sKey, sNumber, "", bFocus, ImGuiInputTextFlags_AutoSelectAll);
            ImGui::PopStyleColor();

            bool bCancel = ImGui::IsKeyPressed(ImGuiKey_Escape);

            if (!bFocus && (ImGui::IsItemDeactivated() || ImGui::IsKeyPressed(ImGuiKey_Enter) ||
                               ImGui::IsKeyPressed(ImGuiKey_KeypadEnter) || bCancel))
            {
                FinishNumber(bCancel);
                iValue = Value(oSetting);
            }
        }
        else
        {
            const float fX = SCardRows::Snap(rcEntry.Right() - fNumberWidth - 7.f) + .19f;

            Text(fX, rcArea.Cy() + fTextOffset, sLabel, CColor::Mix(CTheme::clrInk, CTheme::clrWhite, .55f), fNumberSize, 0, pNumberFont);
        }

        rcArea.fWidth -= fEntryWidth + 8;
    }

    float fInset = bCompact ? 0.f : 6.2f;
    float fTravelWidth = std::max(rcArea.fWidth - 2 * fInset, 1.f);
    int iRange = std::max(oSetting.iMax - iMinimum, 1);
    bool bDragging = Drag(rcArea, oSetting.sKey);

    if (bDragging)
        iValue = Base(oSetting) =
            iMinimum + clamp(int(std::round((oHost.fX - rcArea.fX - fInset) / fTravelWidth * iRange)), 0, iRange);

    float fFraction = float(iValue - iMinimum) / iRange;

    if (bDragging)
        oHost.mMotion["bar" + oSetting.sKey] = fFraction;

    float fProgress = Animate("bar" + oSetting.sKey, fFraction, 20.f, fFraction);
    float fTrackHeight = bCompact ? 7.f : 5.f;
    SBox rcTrack{rcArea.fX, rcArea.Cy() - fTrackHeight / 2, rcArea.fWidth, fTrackHeight};
    float fRadius = bCompact ? 2.f : 1.5f;

    Fill(rcTrack, CMenuStyle::SliderTrack(), fRadius);

    const float fHover = Ease("track-hover/" + oSetting.sKey, float(bDragging || Hover(rcArea)));
    float fFillWidth = fInset + fProgress * fTravelWidth;

    if (fFillWidth > 0)
    {
        const CClipScope oClip(*this, {rcArea.fX, rcArea.fY, fFillWidth, rcArea.fHeight});

        Fill(rcTrack, CColor::Mix(CTheme::clrAccent, CMenuStyle::AccentHovered(), fHover), fRadius);
    }

    if (!bCompact)
        Dot(rcArea.fX + fInset + fTravelWidth * fProgress, rcArea.Cy(), fInset, CColor::Rgb(0xffffff));

    if (bCompact && (Hover({rcArea.fX, rcArea.Cy() - 7, rcArea.fWidth, 14}) || bDragging))
    {
        oHost.sHint = oSetting.sLabel == "Future Ticks" ? to_string(iValue) + "t" : Display(oSetting, iValue);
        oHost.rcHintBox = {rcTrack.fX + fFillWidth, rcTrack.Cy(), 0, 0};
        bBarHint = true;
    }
}
