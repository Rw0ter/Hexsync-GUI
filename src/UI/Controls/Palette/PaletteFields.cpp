#include "UI/Controls/Palette/PaletteFields.h"
#include "UI/Controls/Icons/SettingGlyph.h"

SSetting CPaletteFields::Skybox(std::string_view sKey) const
{
    const auto sParent = sKey.substr(0, sKey.size() - 4);

    return CControls::Mark()->Combo(
        "Skybox",
        "Default|Anubis|Aztec|Baggage|Cloudy|Dust 2|Inferno|Italy|Mirage|Nuke|Overpass|Office|Train|Vertigo",
        13,
        {.sKey = std::string(sParent) + "/Skybox"});
}

std::vector<SSetting> CPaletteFields::Rows(const SSetting &oSwatch) const
{
    const std::string_view sKey = oSwatch.sKey;

    if (!sKey.ends_with(".rgb"))
        return {};

    const auto pUi = CControls::Mark();
    std::vector<SSetting> vRows;

    if (sKey == "3//HUD/Scope Overlay.rgb")
        vRows = pUi->Rows(
            pUi->Combo("Mode", "Default|Gradient", 1),
            pUi->MultiCombo("Selection", "Left|Right|Top|Bottom", 11, {.iIcon = CSettingGlyph::Selection}),
            pUi->Combo("Rotation", "None|Tilted", {.iIcon = 0xf2f9}),
            pUi->Range("Offset", 3, 100, "%", {.iIcon = CSettingGlyph::Offset}),
            pUi->Range("Size", 18, 100, "%", {.iIcon = 0xf0b2}),
            pUi->Range("Aspect Ratio", 0, 100, "%", {.iIcon = 0xe4ba}),
            pUi->Range("Spread Scale", 0, 100, "%", {.iIcon = CSettingGlyph::DashedCircle}),
            pUi->Toggle("Glow", {.iColor = 0xeac2d6, .iIcon = CSettingGlyph::Glow}));
    else if (sKey == "3//MISCELLANEOUS/Bullet Impacts/Bullet Impacts.rgb")
        vRows = pUi->Rows(
            pUi->Range("Scale", 43, 100, "%", {.iIcon = CSettingGlyph::Scale}),
            pUi->Range("Rounding", 55, 100, "%", {.iIcon = CSettingGlyph::DashedCircle}),
            pUi->Range("Fill Opacity", 50, 100, "%", {.iIcon = 0xf042}),
            pUi->Range("Outline Opacity", 100, 100, "%", {.iIcon = CSettingGlyph::DashedCircle}),
            pUi->Range("Glow Opacity", 34, 100, "%", {.iIcon = CSettingGlyph::Glow}),
            pUi->Range("Glow", 50, 100, "%", {.iIcon = 0xf185}),
            pUi->Range("Duration", 1850, 5000, "ms", {.iIcon = CSettingGlyph::Timer}));
    else if (sKey == "3//MISCELLANEOUS/Bullet Impacts/Impact Sparks.rgb")
        vRows = pUi->Rows(
            pUi->Range("Radius", 0, 100, "%", {.iIcon = CSettingGlyph::DashedCircle}),
            pUi->Range("Count", 50, 100, "%", {.iIcon = CSettingGlyph::Sparkles}),
            pUi->Range("Spread", 20, 100, "%", {.iIcon = CSettingGlyph::Spread}),
            pUi->Range("Height", 56, 100, "%", {.iIcon = 0xf062}),
            pUi->Range("Lifetime", 550, 5000, "ms", {.iIcon = CSettingGlyph::Timer}));
    else if (sKey == "3//WORLD ESP/Grenades/Smoke Radius.rgb" || sKey == "3//WORLD ESP/Grenades/Inferno Radius.rgb")
        vRows = pUi->Rows(
            pUi->Range("Fade Offset", 47, 100, "%", {.iIcon = 0xf042}),
            pUi->Range("Gradient Opacity", 45, 100, "%", {.iIcon = 0xf042}),
            pUi->Range("Outline Opacity", 100, 100, "%", {.iIcon = CSettingGlyph::DashedCircle}),
            pUi->Range("Glow Opacity", 85, 100, "%", {.iIcon = CSettingGlyph::Glow}),
            pUi->Range("Glow", 37, 100, "%", {.iIcon = 0xf185}));
    else if (sKey == "3//WORLD ESP/Grenades/Colorize Molotov.rgb")
        vRows = pUi->Rows(pUi->Toggle("Disable Inferno Decals"));
    else if (sKey == sGrenadeEffects)
    {
        for (auto pszLabel : {"HE Grenade", "Flashbang", "Smoke", "Molotov", "Decoy"})
            vRows.push_back(pUi->Toggle(pszLabel, true, {.iColor = iEffectTint}));
    }
    else
        vRows = Ambience(sKey);

    if (vRows.empty())
        return {};

    pUi->AssignKeys(sKey.substr(0, sKey.size() - 4), vRows);
    vRows.insert(vRows.begin(), oSwatch);

    return vRows;
}

std::vector<SSetting> CPaletteFields::Ambience(std::string_view sKey) const
{
    if (!sKey.starts_with("map"))
        return {};

    const auto pUi = CControls::Mark();

    if (sKey.ends_with("/EFFECTS/Nightmode.rgb"))
        return pUi->Rows(
            pUi->Range("Overlay Transparency", 100, 100, "%", {.iIcon = CSettingGlyph::DashedSquare}),
            pUi->Toggle("Colorize Props", {.iColor = 0x8c8ca0, .iIcon = CSettingGlyph::Brick}));

    if (sKey.ends_with("/EFFECTS/Sunlight.rgb"))
        return pUi->Rows(
            pUi->Combo("Method", "Modulation|Override", {.iIcon = 0xf085}),
            pUi->Toggle("Override Rotation", {.iIcon = CSettingGlyph::RightAngle}),
            pUi->Range("Pitch", 0, 90, "°", {.iIcon = 0xf07d, .iMin = -90}),
            pUi->Range("Yaw", 0, 180, "°", {.iIcon = 0xf07e, .iMin = -180}),
            pUi->Range("Volumetric Brightness", 34, 100, "%", {.iIcon = CSettingGlyph::LowBrightness}));

    if (sKey.ends_with("/EFFECTS/Fog.rgb"))
        return pUi->Rows(
            pUi->Range("Distance", 25, 100, "u", {.iIcon = CSettingGlyph::Distance}),
            pUi->Range("Exponent", 25, 100, ".0x", {.iIcon = CSettingGlyph::Glow}),
            pUi->Toggle("Override Skybox Fog", {.iIcon = 0xf6c4}),
            pUi->Toggle("Override Fog Height", {.iIcon = 0xe4b5}),
            pUi->Range("Height", 50, 100, "u", {.iIcon = 0xf07d}),
            pUi->Range("Start", 0, 100, "u", {.iIcon = CSettingGlyph::AboveLine}),
            pUi->Range("End", 100, 100, "u", {.iIcon = CSettingGlyph::BelowLine}),
            pUi->Range("Exponent", 25, 100, ".0x", {.iIcon = CSettingGlyph::Glow}));

    if (sKey.ends_with("/EFFECTS/Vignette.rgb"))
        return pUi->Rows(
            pUi->Range("Strength", -25, 100, "%", {.iMin = -100}),
            pUi->Range("Radius", 70, 100, "%"),
            pUi->Range("Roundness", 50, 100, "%"),
            pUi->Range("Feather", 80, 160, "%"));

    if (sKey.ends_with("/EFFECTS/Weather/Thunder.rgb"))
        return pUi->Rows(
            pUi->Range("Interval", 15, 60, "s", {.iIcon = CSettingGlyph::Timer}),
            pUi->Range("Duration", 2, 10, "s", {.iIcon = CSettingGlyph::Timer}),
            pUi->Toggle("Lightning Sound", true, {.iIcon = 0xf028}),
            pUi->Toggle("Spawn on Kill", {.iIcon = 0xf54c}));

    if (sKey.ends_with("/EFFECTS/Weather/Rain.rgb"))
        return pUi->Rows(
            pUi->Range("Rain Speed", 50, 100, "%", {.iIcon = 0xf063}),
            pUi->Range("Radius", 50, 100, "%", {.iIcon = CSettingGlyph::Sparkles}),
            pUi->Range("Density", 50, 100, "%", {.iIcon = CSettingGlyph::Raindrops}),
            pUi->Range("Center Bias", 50, 100, "%", {.iIcon = 0xf05b}),
            pUi->Toggle("Rain Sound", true, {.iIcon = 0xf028}));

    if (sKey.ends_with("/EFFECTS/Weather/Snow.rgb"))
        return pUi->Rows(
            pUi->Range("Fall Speed", 50, 100, "%", {.iIcon = 0xf063}),
            pUi->Range("Radius", 50, 100, "%", {.iIcon = CSettingGlyph::Sparkles}),
            pUi->Range("Density", 50, 100, "%", {.iIcon = 0xf2dc}));

    return {};
}
