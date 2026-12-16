#include "UI/Language.h"
#include "UI/Menu.h"
using namespace std::string_literals;
namespace
{
constexpr char WatermarkFields[] = "Logo|KD Ratio|Speed|Framerate|GPU Load|CPU Load|CPU Frequency|CPU Cores|Memory Load|Delay|"
                                   "Delivery Issues|Server Stability|Connection Status|Packet Loss|Late Packets|Network Jitter|"
                                   "Input Timing|Prediction Lead|Network Traffic|Server Address|Preset|Username|Time";
vector<int> Sections(const string &name)
{
    if (name == "Windows" || name == "Transparency" || name == "Mouse Override") return {4};
    if (name == "Yaw") return {4, 8};
    if (name == "Quick Peek Assist") return {1};
    if (name == "Model") return {4, 6};
    if (name == "Weapon") return {2, 4};
    if (name == "View Options") return {2, 5};
    if (name == "Scope Options" || name == "Grenades" || name == "Hit Marker" || name == "Bullet Impacts") return {2};
    if (name == "Viewmodel Options") return {1, 5};
    if (name == "Perspective Options" || name == "Bomb" || name == "Weapons" || name == "Hostages" || name == "Grenade Trajectory" ||
        name == "Death Notices" || name == "Scoreboard" || name == "Crosshairs" || name == "Bullet Tracers")
        return {3};
    return {};
}
} // namespace
#include "SoundPanel.inl"
void CMenu::Submenu(Setting field, Box r)
{
    auto title = field.sLabel;
    string parent = field.sKey.empty() ? title : field.sKey;
    bool trigger = parent.starts_with("1/") && parent.ends_with("/TRIGGERBOT/" + title);
    if (title == "Expand preview")
    {
        Close();
        Show(PlayerLarge);
        return;
    }
    if (title == "Ambience")
    {
        Show(Ambience);
        return;
    }
    vector<Setting> rows;
    auto style = [](string name, int color = 0xffffff) { return Choice(name, ModelStyles, 0, false, false, color); };
    if (title == "Model")
        rows = {style("Player", 0xdadce6),
                style("Overlay", 0xdadce6),
                Toggle("Skeleton", 0, false, 0xdadce6),
                Toggle("Glow", 0, false, 0xdadce6),
                style("Arms"),
                style("Overlay"),
                style("Gloves"),
                style("Overlay")};
    else if (title == "Weapon")
        rows = {style("Weapon"), style("Overlay"), style("Keychain"), style("Overlay"), Toggle("Colorize StatTrak", 0, false, 0xffffff)};
    else if (title == "Transparency")
        rows = {Choice("While Scoped", "Off|Always|First Person|Third Person"), Toggle("Held Grenade"), Toggle("Close to Wall"),
                Toggle("Teammates in View"), Range("Value", 80, 100, "%")};
    else if (title == "Windows")
    {
        rows = {Toggle("Watermark", 0, true),
                Toggle("Hotkeys", 1, true),
                Toggle("Spectators"),
                Toggle("Event Logs", 0, true),
                {"", "Color", Swatch, (int)Rgb(0xe7fff1)},
                Range("Line Opacity", 100, 100),
                Range("Background", 100, 100),
                Toggle("Hit Chance Override"),
                Toggle("Min Damage Override", 0, true),
                Toggle("Double Tap", 0, true),
                Toggle("Duck Peek Assist"),
                Toggle("Slowdown"),
                Toggle("Jump Bug", 0, true)};
        int icons[] = {0xf641, 0xf0ca, 0xf06e, 0xf120, 0xf53f, 0xf060, 0xf0c8, 0xf05b, 0xf11c, 0xf0e7, 0xf554, 0xf071, 0xf70c};
        for (int i = 0; i < 13; ++i)
            rows[i].iIcon = icons[i];
    }
    else if (title == "Removals" && parent.ends_with("/EFFECTS/Removals"))
    {
        constexpr char labels[] = "Fog|Sunlight|Viewmodel Sunlight|Barnlights|Baked Shadows|Dynamic Shadows|"
                                  "Post Processing|2D Skybox|3D Skybox|Cable Particles";
        for (auto &label : Split(labels))
        {
            auto row = Toggle(label);
            row.iIcon = -1;
            rows.push_back(row);
        }
    }
    else if (title == "Removals")
    {
        constexpr char labels[] = "Team Intro|HUD Panorama Dots|HUD Bottom Gradient|HUD Damage Indicator|HUD Server "
                                  "Advertisements|Flashbang Effect|Smoke Rendering|First Person Legs|Carried Hostage|Post "
                                  "Processing|Water Effects|Blood Effects|Decals";
        for (auto &n : Split(labels))
            rows.push_back(Toggle(n));
        rows.push_back(Choice("Ragdolls", "Default|Remove|Force"));
        rows.push_back(Range("Gravity", 65, 100));
        rows.push_back(Range("Friction", 60, 100));
    }
    else if (title == "Preview settings")
        rows = {Toggle("Shadow", 1), Next("Expand preview")};
    else if (title == "Watermark")
        rows = {Choice("Items", WatermarkFields, WatermarkDefault, true),
                Choice("Position", "Top-Left|Top-Center|Top-Right|Bottom-Right|Bottom-Center|Bottom-Left", 2),
                Choice("Density", "Compact|Default|Spacious", 1),
                {"", "Additional Colors", Swatch, int(Rgb(0xa0adff))},
                Toggle("Display Avatar"),
                Toggle("Show FPS Instability"),
                Toggle("Show Max CPU Load"),
                Toggle("Show Max CPU Frequency"),
                Choice("FPS Statistics", "Frame Rate|1% Low|Both"),
                Choice("RAM Details", "Percentage|Fraction|Both")};
    else if (title == "Hotkeys")
        rows = {Choice("Style", "Default|Inverted"), Toggle("Right-Aligned"), Toggle("Dynamic Header", 1)};
    else if (title == "Event Logs")
        rows = {Toggle("Hide Icons"), Toggle("Reduce Motion"), Range("Line Opacity", 100, 100, "%"), Range("Background Opacity", 100, 100, "%")};
    else if (title == "View Options")
        rows = {Toggle("Override FOV"),          Range("Value", 90, 140, "°"),
                Toggle("Override Aspect Ratio"), Choice("Scaling", "Horizontal|Vertical"),
                Range("Value", 50, 100, "%"),    Toggle("Disable Landing Bob")};
    else if (title == "Scope Options")
        rows = {Range("Zoom", 50, 100, "%"),
                Toggle("Smooth Zoom", 1, true),
                Toggle("Scope Lines", 1, false, 0xd2d8fa),
                Range("Thickness", 1, 8, "px"),
                Range("Length", 100, 100, "%"),
                Range("Gap", 0, 48, "px"),
                Toggle("Fade Edges")};
    else if (parent == "3//VIEW/Scope Options/Smooth Zoom")
        rows = {Choice("Easing", "Linear|Ease Out|Smooth", 2), Range("Zoom In", 150, 500, "ms"), Range("Zoom Out", 125, 500, "ms")};
    else if (title == "Viewmodel Options")
    {
        rows = {Range("Field of View", 68, 120, "°"), Range("Offset X", 0, 100), Range("Offset Y", 0, 100), Range("Offset Z", 0, 100),
                Range("Roll", 0, 180, "°"),           Toggle("Left Hand"),       Next("Model Motion")};
        for (int i = 1; i <= 4; ++i)
            rows[i].iMin = -rows[i].iMax;
    }
    else if (parent == "3//VIEW/Viewmodel Options/Model Motion")
        rows = {Range("Sway", 100, 100, "%"), Range("Vertical Bob", 100, 100, "%"), Range("Horizontal Bob", 100, 100, "%"),
                Toggle("Reduce Motion")};
    else if (title == "Perspective Options")
        rows = {Toggle("Third Person"), Range("Distance", 90, 200), Range("Height", 50, 100), Toggle("Collision", 1), Next("Animation")};
    else if (parent == "3//VIEW/Perspective Options/Animation")
        rows = {Choice("Easing", "Linear|Ease Out|Smooth", 2), Range("Duration", 200, 500, "ms"), Range("Return Duration", 150, 500, "ms")};
    else if (title == "Bomb")
        rows = {Toggle("Timer", 1, true, 0xb4c8ff),         Toggle("Icon", 1, false, 0xe7ebff),       Toggle("Distance", 0, false, 0xd3d6e6),
                Toggle("Progress Bar", 0, false, 0x97ffc9), Choice("Bar Position", "Above|Below", 1), Toggle("Background", 1, false, 0x181920)};
    else if (parent == "3//WORLD ESP/Bomb/Timer")
        rows = {Choice("Format", "Seconds|Minutes and Seconds"), Toggle("Show Decimals", 1), Toggle("Text Shadow", 1, false, 0x161720)};
    else if (title == "Weapons")
        rows = {Choice("Display", "Name|Icon|Ammo|Distance", 2, true),
                Toggle("Outline", 1, false, 0xcedaff),
                Range("Max Distance", 65, 100, "%"),
                Choice("Layout", "Stacked|Inline"),
                Next("Label Colors"),
                Toggle("Fade with Distance", 1)};
    else if (parent == "3//WORLD ESP/Weapons/Label Colors")
        rows = {{"", "Name", Swatch, int(Rgb(0xf7f7ff))},
                {"", "Icon", Swatch, int(Rgb(0xe0e5fc))},
                {"", "Ammo", Swatch, int(Rgb(0x9faeff))},
                {"", "Distance", Swatch, int(Rgb(0xbdc1d2))}};
    else if (title == "Hostages")
        rows = {Toggle("Name", 1, false, 0xb4c8ff), Toggle("Distance", 0, false, 0xe1e5fb), Toggle("Health Bar", 1, true, 0x79eaaf),
                Choice("Font", "Regular|Small|Monospace|Bold", 1), Choice("Case", "Default|Upper|Lower")};
    else if (parent == "3//WORLD ESP/Hostages/Health Bar")
        rows = {Choice("Position", "Left|Right|Above|Below"), Choice("Format", "Hidden|Absolute|Percentage", 1),
                Toggle("Background", 1, false, 0x171921), Toggle("Shadow", 0, false, 0x08090f)};
    else if (title == "Grenades")
        rows = {Choice("Types", "Smoke|Flash|Incendiary|HE|Decoy", 31, true), Toggle("Icon", 1, false, 0xeaeafe),
                Toggle("Duration Bar", 1, false, 0x9eb4ff), Toggle("Area", 0, true, 0xff9c88), Toggle("Show Seconds", 0, false, 0xe7e9f4)};
    else if (parent == "3//WORLD ESP/Grenades/Area")
        rows = {Choice("Shape", "Outline|Filled|Both", 2), Range("Line Opacity", 85, 100, "%"), Range("Fill Opacity", 20, 100, "%")};
    else if (title == "Grenade Trajectory")
        rows = {Toggle("Line", 1, false, 0xa3afff), Toggle("Bounces", 1, false, 0xffffff),       Toggle("Landing Point", 1, false, 0xb4ffd2),
                Range("Thickness", 2, 6, "px"),     Choice("Line Style", "Solid|Dashed|Dotted"), Choice("Marker Shape", "Circle|Square|Diamond")};
    else if (title == "Death Notices")
        rows = {Toggle("Preserve"),
                Range("Duration", 6, 20, "s"),
                Range("Max Entries", 5, 10),
                Toggle("Highlight", 1, false, 0xffcc83),
                Toggle("Display Avatar"),
                Choice("Names", "Default|Short|Hidden"),
                Toggle("Background", 1, false, 0x151722)};
    else if (title == "Scoreboard")
        rows = {Toggle("Avatars", 1),
                Toggle("Ranks"),
                Toggle("Team Colors", 1, true),
                Choice("Names", "Default|Short|Hidden"),
                Choice("Order", "Default|Name|Score"),
                Toggle("Highlight Row", 0, false, 0x94a6ff)};
    else if (parent == "3//HUD/Scoreboard/Team Colors")
        rows = {{"", "Teammates", Swatch, int(Rgb(0x98bfff))},
                {"", "Enemies", Swatch, int(Rgb(0xff819e))},
                {"", "Local Player", Swatch, int(Rgb(0xb8ffd7))}};
    else if (title == "Crosshairs")
        rows = {Choice("Style", "Classic|Dot|Circle"), Toggle("Center Dot", 0, true, 0xafbaff),
                Toggle("Outline", 0, false, 0x10101a), {"", "Line Color", Swatch, int(Rgb(0xf4f6ff))},
                Range("Length", 8, 30, "px"),          Range("Gap", 4, 16, "px"),
                Range("Thickness", 2, 8, "px")};
    else if (parent == "3//HUD/Crosshairs/Center Dot")
        rows = {Choice("Shape", "Circle|Square"), Range("Size", 2, 10, "px"), Range("Opacity", 100, 100, "%")};
    else if (title == "Hit Marker")
        rows = {Choice("Position", "Screen|World|Both"),
                Toggle("Lines", 1, false, 0xffffff),
                Range("Size", 8, 32, "px"),
                Range("Gap", 3, 16, "px"),
                Range("Duration", 350, 1000, "ms"),
                Choice("Transition", "None|Fade|Scale", 1)};
    else if (title == "Bullet Tracers")
        rows = {Toggle("Local", 0, false, 0xb4c8ff),
                Toggle("Enemy", 0, false, 0xff8097),
                Toggle("Ally", 0, false, 0x8affaf),
                Choice("Line Style", "Solid|Dashed|Dotted"),
                Range("Width", 2, 10, "px"),
                Range("Lifetime", 3, 10, "s"),
                Toggle("Fade Out", 1)};
    else if (title == "Bullet Impacts")
        rows = {Toggle("Client", 0, false, 0xe46e76), Toggle("Server", 0, false, 0x90a4ff), Choice("Shape", "Square|Circle|Box"),
                Range("Size", 4, 16, "px"),           Range("Duration", 4, 10, "s"),        Range("Fill Opacity", 50, 100, "%")};
    else if (title == "Weather")
    {
        rows = {Toggle("Wind", 0, true), Toggle("Model Wetness", 0, true), Toggle("Thunder", 0, false, 0xb4c8ff),
                Toggle("Rain", 0, false, 0xa9c5ed), Toggle("Snow", 0, false, 0xe7f1ff)};
        constexpr int icons[] = {0xf72e, 0xf043, 0xf0e7, 0xf73d, 0xf2dc};
        for (int i = 0; i < 5; ++i)
            rows[i].iIcon = icons[i];
    }
    else if (title == "Wind")
    {
        rows = {Range("Direction", 180, 360, "°"), Range("Strength", 35, 100, "%"), Range("Particle Strength", 40, 100, "%"),
                Range("Particle Turbulence", 30, 100, "%"), Range("Maximum Tilt", 15, 90, "°")};
        constexpr int icons[] = {0xf124, 0xf72e, 0xf0c2, 0xf074, 0xf1de};
        for (int i = 0; i < 5; ++i)
            rows[i].iIcon = icons[i];
    }
    else if (title == "Model Wetness")
        rows = {Range("Rain Strength", 50, 100, "%"), Range("Wetness Coverage", 50, 100, "%"), Range("Wetness Drying", 50, 100, "%"),
                Toggle("Ignore Sky Exposure")};
    else if (title == "Exposure")
        rows = {Choice("Adaptation", "Map|Adaptive|Fixed"), Range("Compensation", 50, 100, "%")};
    else if (title == "Bloom")
    {
        rows = {Range("Strength", 60, 100, "%"), Range("Screen Strength", 50, 100, "%"), Range("Blur Strength", 50, 100, "%"),
                Range("Threshold", 70, 100, "%"), Range("Threshold Width", 25, 100, "%")};
        for (int i = 1; i <= 5; ++i)
        {
            auto weight = Range("Blur Weight " + to_string(i), 50, 100, "%");
            weight.iColor = 0xffffff;
            rows.push_back(weight);
        }
    }
    else if (title == "Local Contrast")
        rows = {Range("Strength", 50, 100, "%"), Range("Edge Strength", 50, 100, "%"), Range("Vignette Start", 25, 100, "%"),
                Range("Vignette End", 75, 100, "%"), Range("Vignette Blur", 50, 100, "%")};
    else if (title == "Color Correction")
        rows = {Choice("Tone Curve", "Linear|Filmic"), Range("Contrast", 50, 100, "%"),   Range("Highlights", 50, 100, "%"),
                Range("Shadows", 50, 100, "%"),        Range("Saturation", 50, 100, "%"), Range("Vibrance", 50, 100, "%"),
                Range("Temperature", 50, 100, "%"),    Range("Tint", 50, 100, "%"),       Toggle("Grayscale")};
    else if (title == "Depth of Field")
        rows = {Choice("Mode", "Manual|Crosshair"), Choice("Quality", "Native|Balanced|Performance"), Range("Focus Distance", 60, 100),
                Range("Focus Range", 25, 100)};
    else if (title == "Pitch")
        rows = {Choice("Pitch", "Off|Down|Up|Zero|Jitter|Custom", 1), Range("Value", 90, 180, "°")};
    else if (title == "Yaw")
        rows = {Choice("Yaw", "Off|At Targets|Local View", 1),
                Toggle("Avoid Backstab"),
                Toggle("Auto Adjust"),
                Range("Offset", 50, 100),
                Toggle("Jitter"),
                Choice("Base", "Offset|Center|Random"),
                Choice("Disablers", "Moving|Airborne|Crouching", 0, true),
                Range("Offset", 50, 100),
                Toggle("Spin"),
                Range("Offset", 50, 100)};
    else if (title == "Mouse Override")
    {
        rows = {Range("Hotkey", 0, ImGuiKey_NamedKey_END - 1),
                Choice("Base", "At Targets|Local View|Static"),
                Range("Sensitivity", 50, 100, "%"),
                Range("Deadzone", 0, 100, "%"),
                {"", "Color", Swatch, (int)Rgb(0xffffff)},
                Choice("Style", "Default|Fade-Out")};
        rows[0].iIcon = -2;
        rows[4].iIcon = 0xf53f;
        rows[5].iIcon = 0xf0c1;
    }
    else if (title == "Limiters")
        rows = {Range("Aim FOV", 180, 180, "°"),
                Range("Aim Speed", 100, 100, "%"),
                Range("Reaction Time", 0, 500, "ms"),
                Range("Kill Delay", 0, 500, "ms"),
                Range("Max Walls", 4, 4),
                Range("Backtrack", 100, 100, "%"),
                Toggle("Selftrack", 1)};
    else if (title == "Hit Chance" && parent.starts_with("0/"))
        rows = {Toggle("Force Shot"), Range("Min. Hit Chance", 50, 100, "%")};
    else if (title == "Hit Chance" && trigger)
        rows = {Toggle("Ignore Spread")};
    else if (title == "Hit Chance" || title == "Hit Chance Override")
        rows = {Range("Override", 50, 100, "%"), Toggle("In Air"), Range("Airborne", 35, 100, "%")};
    else if (title == "Min Damage Override")
        rows = {Toggle("Display Value")};
    else if (title == "Quick Stop" && parent.starts_with("0/"))
    {
        rows = {Toggle("In Air"), Toggle("On Land"), Toggle("Between Shots")};
        for (auto &row : rows)
            row.iIcon = -1;
    }
    else if (title == "Quick Stop" && parent.starts_with("1/"))
        rows = {Toggle("Full Stop"), Range("Reaction Time", 0, 500, "ms")};
    else if (title == "Quick Stop")
        rows = {Choice("Options", "Early|Between Shots|In Air|Slow Walk", 0, true), Range("Speed", 25, 100, "%")};
    else if (title == "Quick Scope" && parent.starts_with("1/"))
        rows = {Toggle("Automatic Unzoom")};
    else if (title == "Quick Scope")
        rows = {Range("Delay", 50, 300, "ms"), Toggle("Unscope")};
    else if (title == "Quick Peek Assist")
        rows = {{"", "Color", Swatch, (int)Rgb(0x96a5ff)},
                Range("Max Distance", 50, 100, "%"),
                Choice("Retreat Mode", "On Shot|On Key Release|On Grenade Throw", 3, true),
                Choice("Jump on Retreat", "Off|Always|Only While Standing"),
                Toggle("Allow Movement")};
    else if (title == "Enabled")
        rows = {Toggle("Disable on Use"), Toggle("Fast Weapon Switch")};
    else if (title == "Double Tap")
        rows = {Toggle("Hide If Restricted")};
    else if (title == "Conditions")
        rows = {Range("Penetration Limit", 4, 4), Range("Smoke Threshold", 50, 100, "%"), Range("Flash Threshold", 50, 100, "%")};
    else if (title == "Hitboxes")
        rows = {trigger ? Toggle("Force Center") : Toggle("Prefer Center", 1)};
    else if (title == "Delay Shot")
        rows = {Range("Future Ticks", 0, 16)};
    else if (title == "Reaction Time")
        rows = {trigger ? Range("Capture Delay", 0, 1000, "ms") : Range("Target Switch Delay", 200, 1000, "ms")};
    else if (title == "Smoothing")
        rows = {Toggle("First Bullet Delay"), Range("Curve Factor", 0, 100, "%"), Range("Easing Out", 0, 100, "%")};
    else if (title == "Recoil Control" || title == "Standalone Recoil Control")
    {
        rows = {Range("Start Bullet", 0, 10), Range("Vertical", 50, 100, "%"), Range("Horizontal", 50, 100, "%"),
                Range("Dampening", 0, 100, "%")};
        if (title == "Standalone Recoil Control") rows.push_back(Toggle("Crosshair Recovery"));
    }
    else if (title == "Visualize" && parent.starts_with("1/"))
        rows = {Toggle("Target", 0, false, 0xff3250), Toggle("Field of View", 0, false, 0xb4ffd2), Toggle("Hitboxes", 0, false, 0xffdf4c),
                Toggle("Recoil", 0, false, 0x64e6ff), Toggle("Velocity", 0, true)};
    else if (title == "Velocity" && parent.starts_with("1/") && parent.ends_with("/OTHER/Visualize/Velocity"))
        rows = {Toggle("Speed", 1, false, 0xffb432), Toggle("Jump", 0, false, 0xffffff), Toggle("Ground", 0, false, 0xfff84a)};
    else if (title == "Automatic Weapons" && parent.starts_with("1/"))
        rows = {Range("Interval", 0, 1000, "ms")};
    else if (parent.starts_with("5//MOVEMENT/") && (title == "Air Strafe" || title == "Jump Bug"))
    {
        if (title == "Air Strafe")
            rows = {Toggle("Avoid Collisions", 1),     Toggle("View Angles", 1),          Toggle("Movement Keys", 1),
                    Toggle("Only While Holding Jump"), Toggle("Stop on Shift Key", 1),    Toggle("Stop on Key Release"),
                    Range("Subticks", 100, 100, "%"),  Range("Turn Speed", 20, 100, "%"), Range("Corner Distance", 25, 100, "%"),
                    Range("Wall Slide", 50, 100, "%")};
        else
            rows = {Toggle("High Jump"), Toggle("Ramp Boost", 1), Toggle("No Land Penalty"), Toggle("No Fall Damage", 1)};
        for (auto &row : rows)
            if (row.Type == Switch) row.iIcon = -1;
    }
    else if (title == "Jump Bug")
        rows = {Toggle("Show Only on Fail")};
    else if (title == "Slow Walk")
        rows = {Range("Speed", 60, 100, "%")};
    else if (title == "Hit Sound")
        rows = SoundSettings(parent);
    else if (title == "Knife Bot")
        rows = {Toggle("Swing"), Toggle("Stab")};
    else if (title == "Automatic Purchase")
        rows = {Choice("Primary", "None|Rifles|SMGs|Heavy"), Choice("Secondary", "None|Pistols|Heavy Pistols|Dual|Compact|Classic|Custom"),
                Choice("Items", "Armor|Helmet|Flash|Smoke|HE|Incendiary|Kit", 0, true)};
    else if (title == "Automatic Grenade Release")
        rows = {Range("Minimum Damage", 0, 100), Range("Molotov Distance Threshold", 0, 100, "%"), Toggle("Pin Pulled Only")};
    else
        return;
    float h = std::min(744.f, 73.f + rows.size() * 40 + Sections(title).size() * 24);
    if (title == "Windows") h = 624;
    if (title == "Exposure") h = 154;
    if (title == "Bloom") h = 496;
    if (title == "Local Contrast") h = 273;
    if (title == "Color Correction") h = 431;
    bool removals = parent.ends_with("/EFFECTS/Removals"), weather = parent.ends_with("/EFFECTS/Weather");
    if (title == "Depth of Field") h = 233;
    if (weather) h = 298;
    if (title == "Wind") h = 299;
    if (title == "Model Wetness") h = 232;
    if (removals) h = 472;
    if (field.bMore && (title == "Delay Shot" || parent.starts_with("1/"))) h = 74.f + 40.f * rows.size();
    if (field.bMore && parent.starts_with("1/") && rows.size() >= 4) h -= 2;
    if (parent.starts_with("5//MOVEMENT/")) h = title == "Air Strafe" ? 496.f : title == "Jump Bug" ? 232.f : 113.f;
    if (parent.starts_with("5//FEATURES/")) h = title == "Hit Sound" ? 502.f : 74.f + rows.size() * 40.f;
    if (title == "Limiters") h = 351;
    if (title == "Quick Stop" && parent.starts_with("0/")) h = 194;
    if (title == "Yaw") h = 522;
    if (title == "Model") h = 442;
    if (title == "Weapon") h = 324;
    if (title == "Mouse Override") h = 338;
    if (title == "Quick Peek Assist") h = 298;
    bool window = parent.starts_with("3//MISCELLANEOUS/Windows/");
    if (window) h = title == "Watermark" ? 496.f : title == "Hotkeys" ? 194.f : title == "Event Logs" ? 233.f : 113.f;
    float width = field.bMore ? 357.f : (title == "Windows" || removals) ? 331.f : 330.f;
    float x = field.bMore ? r.Mid() + (parent.starts_with("1/") ? 24 : 23) : fX + 6;
    float y = r.Cy() - (field.bMore ? h * .25f : std::min(h * .25f, 68.f));
    bool worldArrow = parent.starts_with("3//") && !field.bMore && Stack.empty() && title != "Removals" && title != "View Options";
    if (title == "Model" || title == "Weapon" || weather || removals || worldArrow)
    {
        x = fX + 13;
        y = r.Cy() - h * .25f;
    }
    if (title == "Windows")
    {
        x = r.Right() - 23 + 14;
        y = r.Cy() - 156;
    }
    if (!Stack.empty() && !window && !parent.contains("/EFFECTS/Weather/") && !(field.bMore && parent.starts_with("3//")))
        x = Stack.back().Bounds.Right() - 8;
    std::map<string, int> names;
    for (auto &v : rows)
    {
        if (!v.sKey.empty()) continue;
        int index = ++names[v.sLabel];
        v.sKey = parent + "/" + v.sLabel + (index == 1 ? string{} : " " + to_string(index));
        if (v.iIcon == -2) v.sKey += "/key";
    }
    Open({Options, {x, y, width, h}, field, title, parent, "", rows});
}
void CMenu::PaneRows(Popup &popup)
{
    auto controls = CItems::Mark();
    auto b = popup.Bounds;
    if (popup.sTitle == "Hit Sound") return SoundPanel(popup);
    if (popup.sTitle == "Delay Shot" || (popup.Value.bMore && popup.sKey.starts_with("1/")) || popup.sKey.starts_with("5//") ||
        popup.sKey.starts_with("3//MISCELLANEOUS/Windows/") ||
        (popup.sKey.starts_with("map") && popup.sKey.contains("/EFFECTS/") &&
         (popup.Value.bMore || popup.sTitle == "Weather" || popup.sTitle == "Removals")))
    {
        controls->Text(b.x + 18, b.y + 24, popup.sTitle, White, 23, 0, pBold);
        int split = popup.sTitle == "Air Strafe"                            ? 6
                    : popup.sTitle == "Watermark"                           ? 4
                    : popup.sTitle == "Bloom"                               ? 5
                    : (popup.sTitle == "Weather" || popup.sTitle == "Wind") ? 2
                                                                            : 0;
        float first = split ? 17 + split * 39.5f : b.h - 58;
        if (split == 6) first = 253;
        if (split == 5) first = 214;
        controls->Panel({b.x + 10, b.y + 49, b.w - 20, first}, 18, Light ? Card : Rgb(0x111219, 48));
        if (split) controls->Panel({b.x + 10, b.y + 59 + first, b.w - 20, b.h - 68 - first}, 18, Light ? Card : Rgb(0x111219, 48));
        float top = b.y + 57.5f;
        for (int i = 0; i < int(popup.Rows.size()); ++i)
        {
            if (split && i == split) top = b.y + 67.5f + first;
            controls->Row({b.x + 10, top, b.w - 20, 40}, popup.Rows[i], true);
            top += 39.5f;
        }
        return;
    }
    controls->Text(b.x + 17, b.y + 23, popup.sTitle, White, 23, 0, pBold);
    float y = b.y + 49;
    int n = (int)popup.Rows.size();
    auto breaks = Sections(popup.sTitle);
    bool weapon = popup.sTitle == "Weapon";
    breaks.push_back(n);
    size_t part = 0;
    for (int i = 0; i < n; i++)
    {
        if (i == 0 || i == breaks[part])
        {
            if (i)
            {
                y += weapon ? 18.f : 17.f;
                ++part;
            }
            float extra = popup.sTitle == "Windows" && i == 4 ? 7.f : 0.f;
            controls->Panel({b.x + 9, y, b.w - (weapon ? 17 : 18), 40.f * (breaks[part] - i) + 14 + extra}, 16, Light ? Card : Rgb(0x111219, 48));
            y += 7;
        }
        if (popup.sTitle == "Windows" && i == 7)
        {
            controls->Rule(b.x + 21, y + 3, b.w - 42);
            y += 7;
        }
        bool disabled =
            popup.sTitle == "Yaw" && (((i >= 5 && i <= 7) && !controls->Value(popup.Rows[4])) || (i == 9 && !controls->Value(popup.Rows[8])));
        if (popup.sTitle == "Pitch" && i == 1) disabled = controls->Value(popup.Rows[0]) != 5;
        bool input = bInput;
        float alpha = fAlpha;
        if (disabled)
        {
            bInput = false;
            fAlpha *= .43f;
        }
        controls->Row({b.x + 9, y, b.w - 18, 40}, popup.Rows[i], true);
        fAlpha = alpha;
        bInput = input;
        y += 40;
    }
}
