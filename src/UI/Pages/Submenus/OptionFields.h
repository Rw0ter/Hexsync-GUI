#pragma once

#include "UI/Pages/Submenus/OptionGroups.h"
#include "UI/Controls/Icons/SettingGlyph.h"

class CSoundSettings
{
  public:
    struct SMarkInfo
    {
        const char *pszLabel;
        int iIcon;
        int iDefault;
    };

    static constexpr const char *arrSounds[] = {
        "Default",
        "Switch",
        "Killcard",
        "Body Damage",
        "Body Break",
        "Wood Plank",
        "Coin Pickup",
        "Rank Neutral",
        "Level Up",
        "Press"
    };
    static constexpr SMarkInfo arrMarks[] = {
        {"Profile", 0xe063, 1}, {"Player", 0xf007, 4}, {"Skull", 0xf54c, -1}, {"Injured", 0xf728, 5}, {"Alert", 0xf06a, 8}
    };

    static vector<SSetting> Rows(const string &sPrefix)
    {
        const auto pUi = CControls::Mark();
        vector<SSetting> vRows;

        vRows.reserve(std::size(arrSounds) * std::size(arrMarks));

        for (int iIndex = 0; iIndex < int(std::size(arrSounds)); ++iIndex)
            for (int iColumn = 0; iColumn < int(std::size(arrMarks)); ++iColumn)
                vRows.push_back(pUi->Toggle(
                    string(arrSounds[iIndex]) + " · " + arrMarks[iColumn].pszLabel,
                    arrMarks[iColumn].iDefault == iIndex,
                    {.sKey = sPrefix + "/" + arrSounds[iIndex] + "/" + to_string(iColumn + 1)}));

        return vRows;
    }
};

// The parent path distinguishes controls with identical captions. Empty paths
// are also valid when building a dependency table from a panel's title.
class COptionFields
{
    // The catalog consumes this borrowed view in the same call and only
    // returns the owned rows. Never retain references to a temporary field.
    friend class CPageCatalog;
    const CControls *pUi = CControls::Mark();
    const string &sTitle;
    const string &sParent;
    const bool bTrigger;

    vector<SSetting> Player() const
    {
        const auto fnStyle = [this](const char *pszLabel, int iColor = 0xffffff)
        {
            return pUi->Combo(pszLabel, CMenuDefaults::szModelStyles, {.iColor = iColor});
        };

        if (sTitle == "Model")
            return pUi->Rows(
                fnStyle("Player", 0xdadce6),
                fnStyle("Overlay", 0xdadce6),
                pUi->Toggle("Skeleton", {.iColor = 0xdadce6}),
                pUi->Toggle("Glow", {.iColor = 0xdadce6}),
                fnStyle("Arms"),
                fnStyle("Overlay"),
                fnStyle("Gloves"),
                fnStyle("Overlay"));

        if (sTitle == "Weapon")
            return pUi->Rows(
                fnStyle("Weapon"),
                fnStyle("Overlay"),
                fnStyle("Keychain"),
                fnStyle("Overlay"),
                pUi->Toggle("Colorize StatTrak", {.iColor = 0xffffff}));

        if (sTitle == "Transparency")
            return pUi->Rows(
                pUi->Combo("While Scoped", "Off|Always|First Person|Third Person"),
                pUi->Toggle("Held Grenade"),
                pUi->Toggle("Close to Wall"),
                pUi->Toggle("Teammates in View"),
                pUi->Range("Value", 80, 100, "%"));

        if (sTitle == "Preview settings")
            return pUi->Rows(pUi->Toggle("Shadow", true), pUi->Next("Expand preview"));

        return {};
    }

    vector<SSetting> Windows() const
    {
        static constexpr char szWatermarkFields[] =
            "Logo|KD Ratio|Speed|Framerate|GPU Load|CPU Load|CPU Frequency|CPU Cores|Memory Load|Delay|"
            "Delivery Issues|Server Stability|Connection Status|Packet Loss|Late Packets|Network Jitter|"
            "Input Timing|Prediction Lead|Network Traffic|Server Address|Preset|Username|Time";

        if (sTitle == "Windows")
            return pUi->Rows(
                pUi->Toggle("Watermark", true, {.bMore = true, .iIcon = 0xf641}),
                pUi->Toggle("Hotkeys", true, {.bMore = true, .iIcon = CSettingGlyph::Tree}),
                pUi->Toggle("Spectators", true, {.iIcon = 0xf06e}),
                pUi->Toggle("Event Logs", true, {.bMore = true, .iIcon = 0xf120}),
                pUi->Swatch("Color", CColor::Rgb(0xffffff), {.iIcon = 0xf53f}),
                pUi->Range("Line Opacity", 100, 100, "", {.iIcon = CSettingGlyph::ArrowToLine}),
                pUi->Range("Background", 100, 100, "", {.iIcon = CSettingGlyph::DashedSquare}),
                pUi->Toggle("Hit Chance Override", {.iIcon = CSettingGlyph::Reticle}),
                pUi->Toggle("Min Damage Override", {.bMore = true, .iIcon = CSettingGlyph::Keycap}),
                pUi->Toggle("Double Tap", {.bMore = true, .iIcon = 0xe19b}),
                pUi->Toggle("Duck Peek Assist", {.iIcon = CSettingGlyph::Downhill}),
                pUi->Toggle("Slowdown", {.iIcon = 0xf071}),
                pUi->Toggle("Jump Bug", {.bMore = true, .iIcon = CSettingGlyph::Jump}));

        if (sTitle == "Watermark")
            return pUi->Rows(
                pUi->MultiCombo("Items", szWatermarkFields, CMenuDefaults::iWatermarkDefault, {.iIcon = 0xf0ca}),
                pUi->Combo(
                    "Position",
                    "Top-Left|Top-Center|Top-Right|Bottom-Right|Bottom-Center|Bottom-Left",
                    2,
                    {.iIcon = 0xf276}),
                pUi->Combo("Density", "Compact|Default|Spacious", 1, {.iIcon = 0xf065}),
                pUi->Swatch("Additional Colors", CColor::Rgb(0xe1a587), {.iIcon = 0xf576}),
                pUi->Swatch("CPU Core Colors", CColor::Rgb(0xb4b9d2), {.iIcon = CSettingGlyph::Overlap}),
                pUi->Toggle("Display Avatar", true, {.iIcon = 0xf007}),
                pUi->Toggle("Show FPS Instability", true, {.iIcon = 0xf06a}),
                pUi->Toggle("Show Max CPU Load", {.iIcon = 0xf062}),
                pUi->Toggle("Show Max CPU Frequency", {.iIcon = 0xf062}),
                pUi->Combo("FPS Statistics", "Frame Rate|1% Low|Both", {.iIcon = 0xf160}),
                pUi->Combo("RAM Details", "Percentage|Fraction|Both", {.iIcon = 0xf538}),
                pUi->Combo("Prediction Units", "Milliseconds|Ticks|Both", {.iIcon = 0xf04e}));

        if (sTitle == "Hotkeys")
            return pUi->Rows(
                pUi->Combo("Style", "Default|Inverted"),
                pUi->Toggle("Right-Aligned"),
                pUi->Toggle("Dynamic Header", true));

        if (sTitle == "Event Logs")
            return pUi->Rows(
                pUi->Toggle("Hide Icons"),
                pUi->Toggle("Reduce Motion"),
                pUi->Range("Line Opacity", 100, 100, "%"),
                pUi->Range("Background Opacity", 100, 100, "%"));

        if (sTitle == "Min Damage Override")
            return pUi->Rows(pUi->Toggle("Display Value"));

        if (sTitle == "Double Tap")
            return pUi->Rows(pUi->Toggle("Hide If Restricted"));

        return {};
    }

    vector<SSetting> View() const
    {
        if (sTitle == "View Options")
            return pUi->Rows(
                pUi->Toggle("Override FOV"),
                pUi->Range("Value", 90, 140, "°"),
                pUi->Toggle("Override Aspect Ratio"),
                pUi->Combo("Scaling", "Horizontal|Vertical"),
                pUi->Range("Value", 50, 100, "%"),
                pUi->Toggle("Disable Landing Bob"));

        if (sTitle == "Scope Options")
            return pUi->Rows(
                pUi->Toggle("Override FOV"),
                pUi->Range("Scale (x1)", 0, 100, "%"),
                pUi->Range("Scale (x2)", 30, 100, "%"),
                pUi->Toggle("Instant Scope"),
                pUi->Toggle("Show Viewmodel"),
                pUi->Toggle("Force Viewmodel FOV"));

        if (sTitle == "Viewmodel Options")
            return pUi->Rows(
                pUi->Toggle("Override FOV"),
                pUi->Range("Value", 68, 120, "°"),
                pUi->Toggle("Override Position"),
                pUi->Range("X", 0, 100, "", {.iMin = -100}),
                pUi->Range("Y", 0, 100, "", {.iMin = -100}),
                pUi->Range("Z", 0, 100, "", {.iMin = -100}),
                pUi->Toggle("Override Angles"),
                pUi->Range("Pitch", 0, 180, "°", {.iMin = -180}),
                pUi->Range("Yaw", 0, 180, "°", {.iMin = -180}),
                pUi->Range("Roll", 0, 180, "°", {.iMin = -180}),
                pUi->Toggle("Override Modifiers"),
                pUi->Range("Bobbing", 50, 100, "%"),
                pUi->Range("Rotation Sway", 50, 100, "%"),
                pUi->Range("Velocity Sway", 50, 100, "%"),
                pUi->Range("In Air Offset", 100, 100, "%"),
                pUi->Range("Lower Weapon", 50, 100, "%"),
                pUi->Range("Ladder Bob", 50, 100, "%"));

        if (sTitle == "Perspective Options")
            return pUi->Rows(
                pUi->Toggle("Force Third Person"),
                pUi->MultiCombo("Disablers", "Close to Wall|Holding Grenade", 1),
                pUi->Range("Distance", 36, 200),
                pUi->MultiCombo("Disable Overhead", "Self|Teammates", 3));

        return {};
    }

    vector<SSetting> Overlay() const
    {
        if (sParent == "3//WORLD ESP/Bomb")
            return pUi->Rows(
                pUi->Toggle("Enabled", true, {.bMore = true, .iColor = 0x96ff96}),
                pUi->Swatch("Bomb Defused", CColor::Rgb(0xd2e6ff)),
                pUi->Toggle("Colorize Effects", true, {.iColor = 0x0f82ff, .iIcon = CSettingGlyph::Sparkles}),
                pUi->Toggle("Bomb Indicator", true, {.iIcon = 0xf1e2}),
                pUi->Toggle("Defuse Indicator", true, {.iColor = 0xd2e6ff, .iIcon = 0xf0c4}),
                pUi->Toggle("Defuser", true, {.iColor = 0xd2e6ff, .iIcon = 0xf0c4}));

        if (sParent == "3//WORLD ESP/Weapons")
            return pUi->Rows(
                pUi->Toggle("Enabled", true, {.bMore = true, .iColor = 0xffffff}),
                pUi->Toggle("Colorize Effects", true, {.iColor = 0xaa41be, .iIcon = CSettingGlyph::Sparkles}));

        if (sParent == "3//WORLD ESP/Hostages")
            return pUi->Rows(
                pUi->Toggle("Enabled", {.bMore = true, .iColor = 0xff8278}),
                pUi->Toggle("Rescue Indicator", {.iColor = 0xd2e6ff, .iIcon = 0xf4c4}));

        if (sParent == CMenuLayout::sGrenadePanel)
            return pUi->Rows(
                pUi->Toggle("Enabled", true, {.bMore = true, .iColor = 0xffffff}),
                pUi->Toggle("Smoke Radius", true, {.iColor = 0x4b96ff, .iIcon = CSettingGlyph::DashedCircle}),
                pUi->Toggle("Inferno Radius", true, {.iColor = 0xff0000, .iIcon = CSettingGlyph::Overlap}),
                pUi->Toggle("Projectile Inferno Radius", true, {.iColor = 0xff8050, .iIcon = CSettingGlyph::Overlap}),
                pUi->Toggle("Colorize Smoke", {.iColor = 0x78b0fa, .iIcon = CSettingGlyph::Smoke}),
                pUi->Toggle("Colorize Molotov", true, {.iColor = 0xff0000, .iIcon = CSettingGlyph::Flame}),
                pUi->Toggle("Colorize Explosion", true, {.iColor = 0x6496ff, .iIcon = 0xe4e9}),
                pUi->Toggle("Effects", true, {.iColor = 0xff69be}));

        if (sParent == "3//WORLD ESP/Bomb/Enabled")
            return pUi->Rows(
                pUi->Toggle("Icon", true, {.bMore = true}),
                pUi->Toggle("Text"),
                pUi->Toggle("Progress Bar", true, {.bMore = true}),
                pUi->Toggle("Time Remaining", true),
                pUi->Toggle("Damage", true, {.bMore = true}),
                pUi->Toggle("Distance"),
                pUi->Toggle("Glow", true));

        if (sParent == "3//WORLD ESP/Weapons/Enabled")
            return pUi->Rows(
                pUi->Toggle("Icon", true, {.bMore = true}),
                pUi->Toggle("Text"),
                pUi->Toggle("Ammo", {.bMore = true}),
                pUi->Toggle("Distance"),
                pUi->Toggle("Glow", true));

        if (sParent == "3//WORLD ESP/Hostages/Enabled")
            return pUi->Rows(
                pUi->Toggle("Bounding Box"),
                pUi->Toggle("Progress Bar", {.bMore = true}),
                pUi->Toggle("Text"),
                pUi->Toggle("Distance"),
                pUi->Toggle("Glow"));

        if (sParent == "3//WORLD ESP/Grenades/Enabled")
            return pUi->Rows(
                pUi->Toggle("Icon", true, {.bMore = true}),
                pUi->Toggle("Text"),
                pUi->Toggle("Progress Bar", true, {.bMore = true}),
                pUi->Toggle("Time Remaining", true),
                pUi->Toggle("Distance"),
                pUi->Toggle("Glow", true, {.bMore = true}),
                pUi->Toggle("Trajectory", true, {.bMore = true}));

        if (sParent == "3//WORLD ESP/Grenades/Enabled/Glow")
            return pUi->Rows(pUi->Swatch("Color", CColor::Rgb(0xff9191, 0xd2)));

        if (sParent == "3//WORLD ESP/Grenades/Enabled/Trajectory")
            return pUi->Rows(
                pUi->Range("Exponent", 30, 100, "%"),
                pUi->Range("Thickness", 0, 10, "px"),
                pUi->Range("Points Thickness", 0, 10, "px"),
                pUi->Range("Shimmer", 0, 100, "%"),
                pUi->Swatch("Color", CColor::Rgb(0xff9191, 0xd2)));

        if (sParent.starts_with("3//WORLD ESP/") && sParent.ends_with("/Enabled/Icon"))
            return pUi->Rows(pUi->Toggle("Inverted"));

        if (sParent.starts_with("3//WORLD ESP/") &&
            (sParent.ends_with("/Enabled/Progress Bar") || sParent.ends_with("/Enabled/Ammo")))
        {
            auto vRows = pUi->Rows(pUi->Toggle("Background", true), pUi->Toggle("Shadow", {.iColor = 0x282830}));

            if (sTitle == "Ammo")
                vRows.push_back(pUi->Combo("Format", "Hidden|Absolute|Percentage", 1));

            return vRows;
        }

        if (sParent == "3//WORLD ESP/Bomb/Enabled/Damage")
            return pUi->Rows(pUi->Swatch("Color", CColor::Rgb(0xffffff)));

        if (sTitle == "Grenade Trajectory")
            return pUi->Rows(
                pUi->Swatch("Color", CColor::Rgb(0xff4664), {.iIcon = 0xf53f}),
                pUi->Range("Exponent", 30, 100, "%", {.iIcon = CSettingGlyph::Brightness}),
                pUi->Range("Thickness", 0, 10, "px", {.iIcon = CSettingGlyph::Scale}),
                pUi->Range("Points Thickness", 0, 10, "px", {.iIcon = CSettingGlyph::DashedCircle}),
                pUi->MultiCombo("Shimmer", "Local Grenade|Thrown Grenades", 3, {.bMore = true, .iIcon = CSettingGlyph::Sparkles}),
                pUi->Toggle("Thrown Grenades", true),
                pUi->Toggle("Pin Pulled Only"),
                pUi->Toggle("Precise Trajectory", true));

        if (sParent == "3//WORLD ESP/Grenade Trajectory/Shimmer")
            return pUi->Rows(pUi->Range("Strength", 50, 100, "%", {.iIcon = CSettingGlyph::Brightness}));

        return {};
    }

    vector<SSetting> Hud() const
    {
        const auto fnDuration = [this](int iDuration)
        {
            return pUi->Range("Duration", iDuration, 5000, "ms", {.iIcon = CSettingGlyph::Timer});
        };

        if (sTitle == "Removals" && sParent.ends_with("/EFFECTS/Removals"))
            return pUi->Rows(
                pUi->Check("Fog"),
                pUi->Check("Sunlight"),
                pUi->Check("Viewmodel Sunlight"),
                pUi->Check("Barnlights"),
                pUi->Check("Baked Shadows"),
                pUi->Check("Dynamic Shadows"),
                pUi->Check("Post Processing"),
                pUi->Check("2D Skybox"),
                pUi->Check("3D Skybox"),
                pUi->Check("Cable Particles"));

        if (sTitle == "Removals")
            return pUi->Rows(
                pUi->Check("Team Intro", true),
                pUi->Check("HUD Panorama Dots", true),
                pUi->Check("HUD Bottom Gradient", true),
                pUi->Check("HUD Damage Indicator", true),
                pUi->Check("HUD Server Advertisements", true),
                pUi->Check("Flashbang Effect", true),
                pUi->Check("Smoke Rendering", true),
                pUi->Check("First Person Legs", true),
                pUi->Check("Carried Hostage", true),
                pUi->Check("Post Processing", true),
                pUi->Check("Water Effects"),
                pUi->Check("Blood Effects"),
                pUi->Check("Decals"),
                pUi->Combo("Ragdolls", "Default|Remove|Force"),
                pUi->Range("Gravity", 65, 100),
                pUi->Range("Friction", 60, 100));

        if (sTitle == "Death Notices")
            return pUi->Rows(
                pUi->Combo("Preserve Notices", "Off|Kills|Kills and Assists", 2),
                pUi->Toggle("Hide Teammate Assists", true));

        if (sTitle == "Scoreboard")
            return pUi->Rows(
                pUi->Range("Opacity", 88, 100, "%"),
                pUi->Range("Width", 0, 100, "%"),
                pUi->Toggle("Reveal Money", true),
                pUi->Combo("Equipment", "Off|Enemy Only|Everyone", 2),
                pUi->Check("Primary", true),
                pUi->Check("Secondary", true),
                pUi->Check("Knife"),
                pUi->Check("Taser"),
                pUi->Check("Grenades", true),
                pUi->Check("Bomb", true),
                pUi->Check("Defuse Kit", true),
                pUi->Check("Armor"),
                pUi->Check("Other"));

        if (sTitle == "Crosshairs")
            return pUi->Rows(
                pUi->Toggle("Force Sniper Crosshair", true),
                pUi->Toggle("Force While Scoped", true),
                pUi->Toggle("Force While Holding C4", true),
                pUi->Toggle("Hide While Holding Knife", true),
                pUi->Toggle("Hide While Holding Grenade", true),
                pUi->Toggle("Penetration", true, {.iColor = 0xff0000}));

        if (sTitle == "Hit Marker")
            return pUi->Rows(
                pUi->Toggle("2D Marker", true, {.iColor = 0xffffff, .iIcon = 0xf05b}),
                fnDuration(1400),
                pUi->Toggle("3D Marker", true, {.iColor = 0xffffff, .iIcon = 0xe54d}),
                fnDuration(550),
                pUi->Toggle("Damage Marker", true, {.iColor = 0xffffff, .iIcon = CSettingGlyph::Hundred}),
                fnDuration(400));

        if (sTitle == "Bullet Tracers")
            return pUi->Rows(
                pUi->Toggle("Enemies", true, {.iColor = 0xff3250, .iIcon = 0xf007}),
                fnDuration(800),
                pUi->Toggle("Teammates", {.iColor = 0xffc896, .iIcon = 0xf503}),
                fnDuration(800),
                pUi->Toggle("Local Player", {.iColor = 0x645ff5, .iIcon = CSettingGlyph::LocalPlayer}),
                fnDuration(800),
                pUi->Toggle("Use Shared Settings", true, {.bMore = true, .iIcon = 0xf1de}));

        if (sTitle == "Use Shared Settings")
            return pUi->Rows(
                pUi->Toggle("Use 3D Scale", true, {.iIcon = 0xf1b2}),
                pUi->Range("Glow Opacity", 55, 100, "%", {.iIcon = CSettingGlyph::Glow}),
                pUi->Range("Scale", 43, 100, "%", {.iIcon = CSettingGlyph::Scale}),
                pUi->Range("Glow Radius", 41, 100, "%", {.iIcon = 0xf185}));

        if (sTitle == "Bullet Impacts")
            return pUi->Rows(
                pUi->Toggle("Bullet Impacts", true, {.iColor = 0xff2350, .iIcon = 0xf05b}),
                pUi->Toggle("Impact Sparks", true, {.iColor = 0xffffff, .iIcon = CSettingGlyph::Sparkles}));

        return {};
    }

    vector<SSetting> Ambience() const
    {
        if (sTitle == "Weather")
            return pUi->Rows(
                pUi->Toggle("Wind", {.bMore = true, .iIcon = 0xf72e}),
                pUi->Toggle("Model Wetness", {.bMore = true, .iIcon = 0xf773}),
                pUi->Toggle("Thunder", {.iColor = 0xb4c8ff, .iIcon = 0xf0e7}),
                pUi->Toggle("Rain", {.iColor = 0xa9c5ed, .iIcon = CSettingGlyph::Raindrops}),
                pUi->Toggle("Snow", {.iColor = 0xe7f1ff, .iIcon = CSettingGlyph::Snowflakes}));

        if (sTitle == "Wind")
            return pUi->Rows(
                pUi->Range("Direction", 180, 360, "°", {.iIcon = 0xf14e, .iMin = -1}),
                pUi->Range("Strength", 35, 100, "%", {.iIcon = 0xf72e}),
                pUi->Range("Particle Strength", 40, 100, "%", {.iIcon = 0xf72e}),
                pUi->Range("Particle Turbulence", 30, 100, "%", {.iIcon = CSettingGlyph::SineWave}),
                pUi->Range("Maximum Tilt", 15, 90, "°", {.iIcon = CSettingGlyph::RightAngle}));

        if (sTitle == "Model Wetness")
            return pUi->Rows(
                pUi->Range("Rain Strength", 50, 100, "%", {.iIcon = 0xf043}),
                pUi->Range("Wetness Coverage", 50, 100, "%", {.iIcon = 0xf773}),
                pUi->Range("Wetness Drying", 50, 100, "%", {.iIcon = 0xf72e}),
                pUi->Toggle("Ignore Sky Exposure", {.iIcon = 0xf6c4}));

        if (sTitle == "Exposure")
            return pUi->Rows(
                pUi->Combo("Adaptation", "Map|Adaptive|Fixed"),
                pUi->Range("Compensation", 50, 100, "%"),
                pUi->Range("Minimum", 0, 100, "%"),
                pUi->Range("Maximum", 100, 100, "%"),
                pUi->Range("Adaptation Speed", 50, 100, "%"),
                pUi->Range("Fixed Exposure", 50, 100, "%"));

        if (sTitle == "Bloom")
        {
            auto vRows = pUi->Rows(
                pUi->Range("Strength", 60, 100, "%"),
                pUi->Range("Screen Strength", 50, 100, "%"),
                pUi->Range("Blur Strength", 50, 100, "%"),
                pUi->Range("Threshold", 70, 100, "%"),
                pUi->Range("Threshold Width", 25, 100, "%"));

            for (int iIndex = 1; iIndex <= 5; ++iIndex)
                vRows.push_back(pUi->Range("Blur Weight " + to_string(iIndex), 50, 100, "%", {.iColor = 0xffffff}));

            return vRows;
        }

        if (sTitle == "Local Contrast")
            return pUi->Rows(
                pUi->Range("Strength", 50, 100, "%"),
                pUi->Range("Edge Strength", 50, 100, "%"),
                pUi->Range("Vignette Start", 25, 100, "%"),
                pUi->Range("Vignette End", 75, 100, "%"),
                pUi->Range("Vignette Blur", 50, 100, "%"));

        if (sTitle == "Color Correction")
            return pUi->Rows(
                pUi->Combo("Tone Curve", "Linear|Filmic"),
                pUi->Range("Contrast", 50, 100, "%"),
                pUi->Range("Highlights", 50, 100, "%"),
                pUi->Range("Shadows", 50, 100, "%"),
                pUi->Range("Saturation", 50, 100, "%"),
                pUi->Range("Vibrance", 50, 100, "%"),
                pUi->Range("Temperature", 50, 100, "%"),
                pUi->Range("Tint", 50, 100, "%"),
                pUi->Toggle("Grayscale"));

        if (sTitle == "Depth of Field")
            return pUi->Rows(
                pUi->Combo("Mode", "Manual|Crosshair"),
                pUi->Combo("Quality", "Native|Balanced|Performance"),
                pUi->Range("Focus Distance", 60, 100),
                pUi->Range("Focus Speed", 50, 100, "%"),
                pUi->Range("Focus Range", 25, 100));

        return {};
    }

    vector<SSetting> Angles() const
    {
        if (sTitle == "Pitch")
            return pUi->Rows(pUi->Combo("Pitch", "Off|Down|Up|Zero|Jitter|Custom", 1), pUi->Range("Value", 90, 180, "°"));

        if (sTitle == "Yaw")
            return pUi->Rows(
                pUi->Combo("Yaw", "Off|At Targets|Local View", 1),
                pUi->Toggle("Avoid Backstab"),
                pUi->Toggle("Auto Adjust"),
                pUi->Range("Offset", 50, 100),
                pUi->Toggle("Jitter"),
                pUi->Combo("Base", "Offset|Center|Random"),
                pUi->MultiCombo("Disablers", "Moving|Airborne|Crouching"),
                pUi->Range("Offset", 50, 100),
                pUi->Toggle("Spin"),
                pUi->Range("Offset", 50, 100));

        if (sTitle == "Mouse Override")
            return pUi->Rows(
                pUi->Range("Hotkey", 0, ImGuiKey_NamedKey_END - 1, "", {.iIcon = -2}),
                pUi->Combo("Base", "At Targets|Local View|Static"),
                pUi->Range("Sensitivity", 50, 100, "%"),
                pUi->Range("Deadzone", 0, 100, "%"),
                pUi->Swatch("Color", CColor::Rgb(0xf16fff), {.iIcon = 0xf53f}),
                pUi->Combo("Style", "Default|Fade-Out", 1, {.iIcon = CSettingGlyph::Overlap}));

        return {};
    }

    vector<SSetting> Selection() const
    {
        if (sTitle == "Limiters")
            return pUi->Rows(
                pUi->Range("Aim FOV", 180, 180, "°"),
                pUi->Range("Aim Speed", 100, 100, "%"),
                pUi->Range("Reaction Time", 0, 500, "ms"),
                pUi->Range("Kill Delay", 0, 500, "ms"),
                pUi->Range("Max Walls", 4, 4),
                pUi->Range("Backtrack", 100, 100, "%"),
                pUi->Toggle("Selftrack", true));

        if (sTitle == "Hit Chance" && sParent.starts_with("0/"))
            return pUi->Rows(pUi->Toggle("Force Shot"), pUi->Range("Min. Hit Chance", 5, 100, "%"));

        if (sTitle == "Hit Chance" && bTrigger)
            return pUi->Rows(pUi->Toggle("Ignore Spread"));

        if (sTitle == "Hit Chance" || sTitle == "Hit Chance Override")
            return pUi->Rows(pUi->Range("Override", 50, 100, "%"), pUi->Toggle("In Air"), pUi->Range("Airborne", 35, 100, "%"));

        if (sTitle == "Quick Stop" && sParent.starts_with("0/"))
            return pUi->Rows(pUi->Check("In Air", true), pUi->Check("On Land", true), pUi->Check("Between Shots", true));

        if (sTitle == "Quick Stop" && sParent.starts_with("1/"))
            return pUi->Rows(pUi->Toggle("Full Stop"), pUi->Range("Reaction Time", 0, 500, "ms"));

        if (sTitle == "Quick Stop")
            return pUi->Rows(pUi->MultiCombo("Options", "Early|Between Shots|In Air|Slow Walk"), pUi->Range("Speed", 25, 100, "%"));

        if (sTitle == "Quick Scope" && sParent.starts_with("1/"))
            return pUi->Rows(pUi->Toggle("Automatic Unzoom"));

        if (sTitle == "Quick Scope")
            return pUi->Rows(pUi->Range("Delay", 50, 300, "ms"), pUi->Toggle("Unscope"));

        if (sTitle == "Quick Peek Assist")
            return pUi->Rows(
                pUi->Swatch("Color", CColor::Rgb(0x96a5ff)),
                pUi->Range("Max Distance", 50, 100, "%"),
                pUi->MultiCombo("Retreat Mode", "On Shot|On Key Release|On Grenade Throw", 3),
                pUi->Combo("Jump on Retreat", "Off|Always|Only While Standing"),
                pUi->Toggle("Allow Movement"));

        if (sTitle == "Enabled")
            return pUi->Rows(pUi->Toggle("Disable on Use"), pUi->Toggle("Fast Weapon Switch"));

        if (sTitle == "Delay Shot")
            return pUi->Rows(pUi->Range("Future Ticks", 0, 16));

        return {};
    }

    vector<SSetting> Legit() const
    {
        if (sTitle == "Conditions")
            return pUi->Rows(
                pUi->Range("Penetration Limit", 4, 4),
                pUi->Range("Smoke Threshold", 50, 100, "%"),
                pUi->Range("Flash Threshold", 50, 100, "%"));

        if (sTitle == "Hitboxes")
            return pUi->Rows(bTrigger ? pUi->Toggle("Force Center") : pUi->Toggle("Prefer Center", true));

        if (sTitle == "Reaction Time")
            return pUi->Rows(
                bTrigger ? pUi->Range("Capture Delay", 0, 1000, "ms") : pUi->Range("Target Switch Delay", 200, 1000, "ms"));

        if (sTitle == "Smoothing")
            return pUi->Rows(
                pUi->Toggle("First Bullet Delay"),
                pUi->Range("Curve Factor", 0, 100, "%"),
                pUi->Range("Easing Out", 0, 100, "%"));

        if (sTitle == "Recoil Control" || sTitle == "Standalone Recoil Control")
        {
            auto vRows = pUi->Rows(
                pUi->Range("Start Bullet", 0, 10),
                pUi->Range("Vertical", 50, 100, "%"),
                pUi->Range("Horizontal", 50, 100, "%"),
                pUi->Range("Dampening", 0, 100, "%"));

            if (sTitle == "Standalone Recoil Control")
                vRows.push_back(pUi->Toggle("Crosshair Recovery"));

            return vRows;
        }

        if (sTitle == "Visualize" && sParent.starts_with("1/"))
            return pUi->Rows(
                pUi->Toggle("Target", {.iColor = 0xf94747}),
                pUi->Toggle("Field of View", {.iColor = 0xace6ac}),
                pUi->Toggle("Hitboxes", {.iColor = 0xffdf4c}),
                pUi->Toggle("Recoil", {.iColor = 0x64e6ff}),
                pUi->Toggle("Velocity", {.bMore = true}));

        if (sTitle == "Velocity" && sParent.starts_with("1/") && sParent.ends_with("/OTHER/Visualize/Velocity"))
            return pUi->Rows(
                pUi->Toggle("Speed", true, {.iColor = 0xffb432}),
                pUi->Toggle("Jump", {.iColor = 0xffffff}),
                pUi->Toggle("Ground", {.iColor = 0xfff84a}));

        if (sTitle == "Automatic Weapons" && sParent.starts_with("1/"))
            return pUi->Rows(pUi->Range("Interval", 0, 1000, "ms"));

        return {};
    }

    vector<SSetting> Misc() const
    {
        if (sParent.starts_with("5//MOVEMENT/") && sTitle == "Air Strafe")
            return pUi->Rows(
                pUi->Check("Avoid Collisions", true),
                pUi->Check("View Angles", true),
                pUi->Check("Movement Keys", true),
                pUi->Check("Only While Holding Jump"),
                pUi->Check("Stop on Shift Key", true),
                pUi->Check("Stop on Key Release"),
                pUi->Range("Subticks", 100, 100, "%"),
                pUi->Range("Turn Speed", 20, 100, "%"),
                pUi->Range("Corner Distance", 25, 100, "%"),
                pUi->Range("Wall Slide", 50, 100, "%"));

        if (sParent.starts_with("5//MOVEMENT/") && sTitle == "Jump Bug")
            return pUi->Rows(
                pUi->Check("High Jump"),
                pUi->Check("Ramp Boost", true),
                pUi->Check("No Land Penalty"),
                pUi->Check("No Fall Damage", true));

        if (sTitle == "Jump Bug")
            return pUi->Rows(pUi->Toggle("Show Only on Fail"));

        if (sTitle == "Slow Walk")
            return pUi->Rows(pUi->Range("Speed", 60, 100, "%"));

        if (sTitle == "Hit Sound")
            return CSoundSettings::Rows(sParent);

        if (sTitle == "Knife Bot")
            return pUi->Rows(pUi->Toggle("Swing"), pUi->Toggle("Stab"));

        if (sTitle == "Automatic Purchase")
            return pUi->Rows(
                pUi->Combo("Primary", "None|Rifles|SMGs|Heavy"),
                pUi->Combo("Secondary", "None|Pistols|Heavy Pistols|Dual|Compact|Classic|Custom"),
                pUi->MultiCombo("Items", "Armor|Helmet|Flash|Smoke|HE|Incendiary|Kit"));

        if (sTitle == "Automatic Grenade Release")
            return pUi->Rows(
                pUi->Range("Minimum Damage", 0, 100),
                pUi->Range("Molotov Distance Threshold", 0, 100, "%"),
                pUi->Toggle("Pin Pulled Only"));

        return {};
    }

    explicit COptionFields(const SSetting &oField)
        : sTitle(oField.sLabel), sParent(oField.sKey.empty() ? oField.sLabel : oField.sKey),
          bTrigger(sParent.starts_with("1/") && sParent.ends_with("/TRIGGERBOT/" + sTitle))
    {
    }

    [[nodiscard]] vector<SSetting> Rows() const
    {
        for (const auto pSection :
            {&COptionFields::Player,
                &COptionFields::Windows,
                &COptionFields::View,
                &COptionFields::Overlay,
                &COptionFields::Hud,
                &COptionFields::Ambience,
                &COptionFields::Angles,
                &COptionFields::Selection,
                &COptionFields::Legit,
                &COptionFields::Misc})
        {
            auto vRows = (this->*pSection)();

            if (vRows.empty())
                continue;

            pUi->AssignKeys(sParent, vRows);

            return vRows;
        }

        return {};
    }
};
