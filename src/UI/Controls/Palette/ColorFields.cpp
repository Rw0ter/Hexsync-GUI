#include "UI/Menu/Menu.h"
#include "UI/Controls/Palette/PaletteFields.h"
#include "UI/Controls/Palette/PaletteStyle.h"

void CItems::PaintChip(SBox rcArea, Color clrStart, float fRadius, Color clrEnd)
{
    // The reference uses a flat #E0E0E0 backing for alpha. Compositing
    // endpoints before drawing keeps the rounded fringe and popup fade intact.
    auto fnOpaque = [](Color clrSource)
    {
        return (clrSource >> 24) == 255
                   ? clrSource
                   : CColor::Mix(CColor::Rgb(0xe0e0e0), clrSource | 0xff000000, float(clrSource >> 24) / 255.f);
    };

    if (clrEnd == clrStart)
        Fill(rcArea, fnOpaque(clrStart), fRadius);
    else
        Gradient(rcArea, fnOpaque(clrStart), fnOpaque(clrEnd), fRadius);
}

SPaletteStyle SPaletteStyle::For(const SSetting &oSetting, const CBindingStore &oBindings)
{
    if (!oSetting.sKey.starts_with('@') || !oSetting.sKey.ends_with("/value"))
        return For(oSetting);

    // A shortcut owns one RGBA value. Only the target's opacity support is inherited.
    SPaletteStyle oStyle;

    oStyle.arrColors[0] = Color(oSetting.iDefault);

    const auto sBindingId = oSetting.sKey.substr(0, oSetting.sKey.rfind('/') + 1);
    auto oTarget = oBindings.Describe(sBindingId);

    if (oTarget.eType != Swatch || oTarget.sKey.empty())
        return oStyle;

    oStyle.bAlpha = For(oTarget).bAlpha;

    // A secondary chip appends its index to the palette key, e.g. Scope Overlay.rgb1.
    const char chIndex = oTarget.sKey.back();

    if (!oStyle.bAlpha && chIndex >= '1' && chIndex <= '9')
    {
        oTarget.sKey.pop_back();

        const auto oPalette = For(oTarget);

        oStyle.bAlpha = chIndex - '0' < oPalette.iCount && oPalette.bAlpha;
    }

    return oStyle;
}

SPaletteStyle SPaletteStyle::Resolve(CItems &oItems, SSetting &oSetting, const CBindingStore &oBindings)
{
    // Effect colors follow the parent, including opacity, until the user
    // gives an individual effect its own value. No inherited value is saved.
    if (oSetting.sKey.starts_with("3//WORLD ESP/Grenades/Effects/") && oSetting.sKey.ends_with(".rgb"))
        oSetting.iDefault = oItems.Value(
            {string(CPaletteFields::sGrenadeEffects), "Effects", Swatch, int(CColor::Rgb(CPaletteFields::iEffectTint))});

    const auto oStyle = For(oSetting, oBindings);

    oSetting.iDefault = int(oStyle.arrColors[0]);

    return oStyle;
}

void CItems::SwatchAt(SBox rcArea, SSetting oSetting, bool bGradient)
{
    oSetting.eType = Swatch;

    const auto oStyle = SPaletteStyle::Resolve(*this, oSetting, oHost.HotkeyBindings());

    oHost.mFields[oSetting.sKey] = oSetting;

    const bool bOpen = std::ranges::any_of(
        oHost.vPopups,
        [&](const SPopup &oPopup)
        {
            return oPopup.eType == Colors && oPopup.sKey == oSetting.sKey;
        });

    const float fHover = Animate("chip-hover/" + oSetting.sKey, float(bOpen || Hover(rcArea.In(-5))), 24);

    Fill(rcArea.In(-5), CColor::Alpha(CColor::Themed(CColor::Rgb(0xffffff, 18), CColor::Rgb(0x243359, 18)), fHover), 7);

    const bool bSingleMode = oStyle.eHeader == SPaletteStyle::EHeader::Mode && !oHost.Effective("3//HUD/Scope Overlay/Mode", 1);
    const Color clrFirst = Value(oSetting);

    if (oStyle.iCount > 1 && !bSingleMode)
    {
        const int iLastColor = oStyle.iCount - 1;

        PaintChip(
            rcArea,
            clrFirst,
            7,
            Value({oSetting.sKey + to_string(iLastColor), oSetting.sLabel, Swatch, int(oStyle.arrColors[iLastColor])}));
    }
    else if (bGradient)
        PaintChip(rcArea, clrFirst, 7, Value({oSetting.sKey + "4", oSetting.sLabel, Swatch, int(CColor::Rgb(0xf0b4ff))}));
    else
        PaintChip(rcArea, clrFirst, 7);

    oHost.RightClick(rcArea.In(-4), oSetting);

    if (!oHost.FollowResult(oSetting, rcArea) && Click(rcArea.In(-4)))
        OpenPalette(rcArea, oSetting);
}

void CItems::OpenPalette(SBox rcArea, SSetting oSetting)
{
    const auto oStyle = SPaletteStyle::Resolve(*this, oSetting, oHost.HotkeyBindings());
    auto vRows = CPaletteFields::Mark()->Rows(oSetting);

    if (sNumberKey.starts_with("channel/"))
        sNumberKey.clear();

    for (int iIndex = 0; iIndex < oStyle.iCount; ++iIndex)
    {
        const string sId = oSetting.sKey + (iIndex ? to_string(iIndex) : "");

        oHost.mMotion.erase("tab/" + sId);
        oHost.mMotion.erase("tab-hover/" + sId);
    }

    const bool bPlayer = oSetting.sKey.starts_with("2/") && oSetting.sKey.contains(" MODEL/");

    const bool bWide = bPlayer || oSetting.sKey.contains("/Watermark/") || oSetting.sKey.ends_with("/Windows/Color") ||
                       oSetting.sKey.starts_with("3//HUD/") || oSetting.sKey.starts_with("3//MISCELLANEOUS/") ||
                       oSetting.sKey.starts_with("3//WORLD ESP/Grenades/") ||
                       oSetting.sKey.starts_with("3//WORLD ESP/Grenade Trajectory/") || oSetting.sKey.starts_with("1/") ||
                       oSetting.sKey.contains("/EFFECTS/");

    SPopup oPopup{Colors, {}, oSetting, oSetting.sLabel, oSetting.sKey, "", std::move(vRows)};
    const SPaletteRows oLayout(*this, oPopup);
    const float fHeight = oLayout.Height(oPopup, oStyle);
    const float fOffsetX = bPlayer ? 22.f : oSetting.sLabel == "Colorize Props" ? 24.f : 23.f;

    oPopup
        .rcBounds = {rcArea.Mid() + fOffsetX, rcArea.Cy() - fHeight * .25f - oLayout.Lift(oPopup), bWide ? 331.f : 330.f, fHeight};
    oHost.Open(std::move(oPopup));
}

void CItems::FitPalette(SPopup &oPopup)
{
    const SPaletteRows oLayout(*this, oPopup, oHost.sDrag);

    if (oLayout.iToggle >= 0)
        oPopup.fContent = oLayout.Height(oPopup, SPaletteStyle::For(oPopup.oValue, oHost.HotkeyBindings()));

    if (oPopup.fContent <= 0 || oPopup.fContent == oPopup.rcBounds.fHeight)
        return;

    oPopup.rcBounds.fHeight = oPopup.fContent;
    oHost.FitPopup(oPopup);
}
