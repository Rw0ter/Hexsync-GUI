#include "PageCatalog.h"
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
    if (name == "Windows" || name == "Transparency") return {4};
    if (name == "Quick Peek Assist") return {1};
    if (name == "Model") return {4, 6};
    if (name == "Weapon") return {2, 4};
    if (name == "View Options") return {2, 5};
    if (name == "Hit Marker" || name == "Bullet Impacts") return {2};
    if (name == "Viewmodel Options") return {2, 6, 10};
    if (name == "Grenade Trajectory") return {5};
    if (name == "Scope Options" || name == "Perspective Options" || name == "Death Notices" || name == "Scoreboard" || name == "Crosshairs" ||
        name == "Bullet Tracers")
        return {3};
    return {};
}
bool WorldOverlay(const string &key)
{
    for (string_view prefix : {"3//WORLD ESP/Bomb", "3//WORLD ESP/Weapons", "3//WORLD ESP/Hostages", "3//WORLD ESP/Grenades"})
        if (key.starts_with(prefix)) return true;
    return false;
}
} // namespace
#include "SoundPanel.inl"
vector<Setting> SubmenuRows(const Setting &field)
{
    const auto &title = field.sLabel;
    const auto &parent = field.sKey.empty() ? title : field.sKey;
    bool trigger = parent.starts_with("1/") && parent.ends_with("/TRIGGERBOT/" + title);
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
        rows = {Toggle("Watermark", 1, true),
                Toggle("Hotkeys", 1, true),
                Toggle("Spectators", 1),
                Toggle("Event Logs", 1, true),
                {"", "Color", Swatch, (int)Rgb(0xe7fff1)},
                Range("Line Opacity", 100, 100),
                Range("Background", 100, 100),
                Toggle("Hit Chance Override"),
                Toggle("Min Damage Override", 0, true),
                Toggle("Double Tap", 0, true),
                Toggle("Duck Peek Assist"),
                Toggle("Slowdown"),
                Toggle("Jump Bug", 0, true)};
        // The menu uses its own symbols. Row draws the keyboard caret and jumping silhouette.
        int icons[] = {0xf641, 0xf0ca, 0xf06e, 0xf120, 0xf53f, 0xf060, 0xf0c8, 0xf05b, 0xf11c, 0xe19b, 0xf7c5, 0xf071, 0xf70c};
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
    {
        rows = {Choice("Items", WatermarkFields, WatermarkDefault, true),
                Choice("Position", "Top-Left|Top-Center|Top-Right|Bottom-Right|Bottom-Center|Bottom-Left", 2),
                Choice("Density", "Compact|Default|Spacious", 1),
                {"", "Additional Colors", Swatch, int(Rgb(0xe1a587))},
                {"", "CPU Core Colors", Swatch, int(Rgb(0xb4b9d2))},
                Toggle("Display Avatar", 1),
                Toggle("Show FPS Instability", 1),
                Toggle("Show Max CPU Load"),
                Toggle("Show Max CPU Frequency"),
                Choice("FPS Statistics", "Frame Rate|1% Low|Both"),
                Choice("RAM Details", "Percentage|Fraction|Both"),
                Choice("Prediction Units", "Milliseconds|Ticks|Both")};
        rows[4].iIcon = 0xf0c1;
    }
    else if (title == "Hotkeys")
        rows = {Choice("Style", "Default|Inverted"), Toggle("Right-Aligned"), Toggle("Dynamic Header", 1)};
    else if (title == "Event Logs")
        rows = {Toggle("Hide Icons"), Toggle("Reduce Motion"), Range("Line Opacity", 100, 100, "%"), Range("Background Opacity", 100, 100, "%")};
    else if (title == "View Options")
        rows = {Toggle("Override FOV"),          Range("Value", 90, 140, "°"),
                Toggle("Override Aspect Ratio"), Choice("Scaling", "Horizontal|Vertical"),
                Range("Value", 50, 100, "%"),    Toggle("Disable Landing Bob")};
    else if (title == "Scope Options")
        rows = {Toggle("Override FOV"),  Range("Scale (x1)", 0, 100, "%"), Range("Scale (x2)", 30, 100, "%"),
                Toggle("Instant Scope"), Toggle("Show Viewmodel"),         Toggle("Force Viewmodel FOV")};
    else if (title == "Viewmodel Options")
    {
        rows = {Toggle("Override FOV"),
                Range("Value", 68, 120, "°"),
                Toggle("Override Position"),
                Range("X", 0, 100),
                Range("Y", 0, 100),
                Range("Z", 0, 100),
                Toggle("Override Angles"),
                Range("Pitch", 0, 180, "°"),
                Range("Yaw", 0, 180, "°"),
                Range("Roll", 0, 180, "°"),
                Toggle("Override Modifiers"),
                Range("Bobbing", 50, 100, "%"),
                Range("Rotation Sway", 50, 100, "%"),
                Range("Velocity Sway", 50, 100, "%"),
                Range("In Air Offset", 100, 100, "%"),
                Range("Lower Weapon", 50, 100, "%"),
                Range("Ladder Bob", 50, 100, "%")};
        for (int i : {3, 4, 5, 7, 8, 9})
            rows[i].iMin = -rows[i].iMax;
    }
    else if (title == "Perspective Options")
        rows = {Toggle("Force Third Person"), Choice("Disablers", "Close to Wall|Holding Grenade", 1, true), Range("Distance", 36, 200),
                Choice("Disable Overhead", "Self|Teammates", 3, true)};
    else if (parent == "3//WORLD ESP/Bomb")
    {
        rows = {Toggle("Enabled", 1, true, 0x96ff96),           {"", "Bomb Defused", Swatch, int(Rgb(0xd2e6ff))},
                Toggle("Colorize Effects", 1, false, 0x0f82ff), Toggle("Bomb Indicator", 1),
                Toggle("Defuse Indicator", 1, false, 0xd2e6ff), Toggle("Defuser", 1, false, 0xd2e6ff)};
        rows[2].iIcon = 0xf890;
        rows[3].iIcon = 0xf1e2;
        rows[4].iIcon = rows[5].iIcon = 0xf0c4;
    }
    else if (parent == "3//WORLD ESP/Weapons")
    {
        rows = {Toggle("Enabled", 1, true, 0xffffff), Toggle("Colorize Effects", 1, false, 0xaa41be)};
        rows[1].iIcon = 0xf890;
    }
    else if (parent == "3//WORLD ESP/Hostages")
    {
        rows = {Toggle("Enabled", 0, true, 0xff8278), Toggle("Rescue Indicator", 0, false, 0xd2e6ff)};
        rows[1].iIcon = 0xf4c4;
    }
    else if (parent == "3//WORLD ESP/Grenades")
    {
        rows = {Toggle("Enabled", 1, true, 0xffffff),           Toggle("Smoke Radius", 1, false, 0x78b0fa),
                Toggle("Inferno Radius", 1, false, 0xe12f26),   Toggle("Projectile Inferno Radius", 1, false, 0xffad80),
                Toggle("Colorize Molotov", 1, false, 0xe12f26), Toggle("Colorize Explosion", 1, false, 0x96b4ed),
                Toggle("Effects", 1, false, 0xff6fbf)};
        rows[1].iIcon = 0xf110;
        rows[2].iIcon = rows[3].iIcon = 0xf0c1;
        rows[4].iIcon = 0xf06d;
        rows[5].iIcon = 0xe4dc;
    }
    else if (parent == "3//WORLD ESP/Bomb/Enabled")
        rows = {
            Toggle("Icon", 1, true), Toggle("Text"),   Toggle("Progress Bar", 1, true), Toggle("Time Remaining", 1), Toggle("Damage", 1, true),
            Toggle("Distance"),      Toggle("Glow", 1)};
    else if (parent == "3//WORLD ESP/Weapons/Enabled")
        rows = {Toggle("Icon", 1, true), Toggle("Text"), Toggle("Ammo", 0, true), Toggle("Distance"), Toggle("Glow", 1)};
    else if (parent == "3//WORLD ESP/Hostages/Enabled")
        rows = {Toggle("Bounding Box"), Toggle("Progress Bar", 0, true), Toggle("Text"), Toggle("Distance"), Toggle("Glow")};
    else if (parent == "3//WORLD ESP/Grenades/Enabled")
        rows = {Toggle("Icon", 1, true), Toggle("Text"),          Toggle("Progress Bar", 1, true), Toggle("Time Remaining", 1),
                Toggle("Distance"),      Toggle("Glow", 1, true), Toggle("Trajectory", 1, true)};
    else if (parent == "3//WORLD ESP/Grenades/Enabled/Glow")
        rows = {{"", "Color", Swatch, int(Rgb(0xffa5b9))}};
    else if (parent == "3//WORLD ESP/Grenades/Enabled/Trajectory")
        rows = {Range("Exponent", 30, 100, "%"),
                Range("Thickness", 0, 10, "px"),
                Range("Points Thickness", 0, 10, "px"),
                Range("Shimmer", 0, 100, "%"),
                {"", "Color", Swatch, int(Rgb(0xffa5b9))}};
    else if (parent.starts_with("3//WORLD ESP/") && parent.ends_with("/Enabled/Icon"))
        rows = {Toggle("Inverted")};
    else if (parent.starts_with("3//WORLD ESP/") && (parent.ends_with("/Enabled/Progress Bar") || parent.ends_with("/Enabled/Ammo")))
    {
        rows = {Toggle("Background", 1), Toggle("Shadow", 0, false, 0x282830)};
        if (title == "Ammo") rows.push_back(Choice("Format", "Hidden|Absolute|Percentage", 1));
    }
    else if (parent == "3//WORLD ESP/Bomb/Enabled/Damage")
        rows = {{"", "Color", Swatch, int(Rgb(0xffffff))}};
    else if (title == "Grenade Trajectory")
    {
        rows = {{"", "Color", Swatch, int(Rgb(0xff3250))},
                Range("Exponent", 30, 100, "%"),
                Range("Thickness", 0, 10, "px"),
                Range("Points Thickness", 0, 10, "px"),
                Choice("Shimmer", "Local Grenade|Thrown Grenades", 3, true, true),
                Toggle("Thrown Grenades", 1),
                Toggle("Pin Pulled Only"),
                Toggle("Precise Trajectory", 1)};
        rows[0].iIcon = 0xf53f;
        rows[1].iIcon = 0xf185;
        rows[2].iIcon = 0xf161;
        rows[3].iIcon = 0xf110;
        rows[4].iIcon = 0xf890;
    }
    else if (parent == "3//WORLD ESP/Grenade Trajectory/Shimmer")
    {
        rows = {Range("Strength", 50, 100, "%")};
        rows[0].iIcon = 0xf185;
    }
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
                {"", "Color", Swatch, (int)Rgb(0xf16fff)},
                Choice("Style", "Default|Fade-Out", 1)};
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
    std::map<string, int> names;
    for (auto &v : rows)
    {
        if (!v.sKey.empty()) continue;
        int index = ++names[v.sLabel];
        v.sKey = parent + "/" + v.sLabel + (index == 1 ? string{} : " " + to_string(index));
        if (v.iIcon == -2) v.sKey += "/key";
    }
    return rows;
}

void CMenu::Submenu(Setting field, Box r)
{
    const auto &title = field.sLabel;
    const auto &parent = field.sKey.empty() ? title : field.sKey;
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
    auto rows = SubmenuRows(field);
    if (rows.empty()) return;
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
    if (parent.ends_with("/ANTI AIM/Enabled") || title == "Pitch") h = 154;
    if (title == "Yaw") h = 522;
    if (title == "Model") h = 442;
    if (title == "Weapon") h = 324;
    if (title == "Mouse Override") h = 338;
    if (title == "Quick Peek Assist") h = 298;
    bool window = parent.starts_with("3//MISCELLANEOUS/Windows/");
    if (window) h = title == "Watermark" ? 496.f : title == "Hotkeys" ? 194.f : title == "Event Logs" ? 233.f : 113.f;
    float width = field.bMore ? 357.f : (title == "Windows" || removals) ? 331.f : 330.f;
    bool view = parent.starts_with("3//VIEW/");
    bool trajectory = parent.starts_with("3//WORLD ESP/Grenade Trajectory");
    if (view)
    {
        width = 331;
        if (title == "View Options") h = 364;
        if (title == "Scope Options") h = 338;
        if (title == "Viewmodel Options") h = 823;
        if (title == "Perspective Options") h = 258;
    }
    if (trajectory)
    {
        width = 356;
        h = title == "Shimmer" ? 113.f : 418.f;
    }
    bool overlay = WorldOverlay(parent);
    if (overlay)
    {
        width = field.bMore ? 356.f : 331.f;
        if (!field.bMore)
            h = title == "Bomb" ? 330.f : title == "Grenades" ? 394.f : 171.f;
        else
            h = rows.size() == 1 ? 113.f : rows.size() == 7 ? 351.f : std::round(75.f + rows.size() * 39.5f);
    }
    float x = field.bMore ? r.Mid() + (parent.starts_with("1/") ? 24 : 23) : fX + 6;
    if ((overlay || trajectory) && field.bMore) x = r.Mid() + 24;
    float y = r.Cy() - (field.bMore ? h * .25f : std::min(h * .25f, 68.f));
    if (parent.contains("/ANTI AIM/"))
    {
        x = field.bMore ? r.Mid() + 24 : fX + 14;
        y = r.Cy() - h * .25f;
    }
    bool worldArrow = parent.starts_with("3//") && !field.bMore && Stack.empty() && title != "Removals";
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
    Popup popup{Options, {x, y, width, h}, field, title, parent, "", std::move(rows)};
    if (title == "Watermark") UpdateWatermarkPane(popup);
    if (view || trajectory)
    {
        popup.fContent = h;
        Scroll["options/" + parent] = Motion["scrolloptions/" + parent] = 0;
    }
    Open(std::move(popup));
}

namespace
{
// Each setting depends on an Items bit, independent of the order on the HUD.
constexpr std::pair<string_view, int> WatermarkDependencies[] = {{"CPU Core Colors", 7},
                                                                {"Show FPS Instability", 3},
                                                                {"Show Max CPU Load", 5},
                                                                {"Show Max CPU Frequency", 6},
                                                                {"FPS Statistics", 3},
                                                                {"RAM Details", 8},
                                                                {"Prediction Units", 17}};

int WatermarkSplit(const vector<Setting> &rows)
{
    auto section = std::ranges::find(rows, "Display Avatar", &Setting::sLabel);
    return section == rows.end() ? 0 : int(section - rows.begin());
}
} // namespace

int CMenu::WatermarkLayoutMask()
{
    constexpr int mask = [] {
        int bits = 0;
        for (auto &entry : WatermarkDependencies)
            bits |= 1 << entry.second;
        return bits;
    }();
    return Effective("3//MISCELLANEOUS/Windows/Watermark/Items", WatermarkDefault) & mask;
}

bool CMenu::WatermarkRowVisible(const Setting &row, int items)
{
    if (row.sKey.starts_with("3//MISCELLANEOUS/Windows/Watermark/"))
        for (const auto &[label, bit] : WatermarkDependencies)
            if (label == row.sLabel) return (items & (1 << bit)) != 0;
    return true;
}

void CMenu::UpdateWatermarkPane(Popup &popup)
{
    const int items = WatermarkLayoutMask();
    // Reserve zero for a newly opened pane. Rebuild only this pane and leave its open Items list in place.
    if (popup.iIndex == items + 1) return;
    if (popup.iIndex) popup.Rows = SubmenuRows(popup.Value);
    popup.iIndex = items + 1;
    std::erase_if(popup.Rows, [&](const Setting &row) { return !WatermarkRowVisible(row, items); });
    const float height = 101.f + 39.5f * popup.Rows.size();
    popup.Bounds.y -= (height - popup.Bounds.h) * .25f;
    popup.Bounds.h = height;
}

namespace
{
bool SubmenuDisabled(CItems &items, const Setting &field)
{
    string_view key = field.sKey;
    if (key.starts_with("3//VIEW/"))
        key.remove_prefix(string_view("3//VIEW/").size());
    else if (const auto pos = key.find("/ANTI AIM/"); pos != string_view::npos)
        key.remove_prefix(pos + string_view("/ANTI AIM/").size());
    else
        return false;

    // Search may omit the controller or other rows with the same label. Derive
    // dependencies from the complete submenu and retain its disambiguated keys.
    struct Dependency
    {
        Setting controller;
        int required;
    };
    static const auto dependencies = [] {
        std::map<string, Dependency, std::less<>> result;
        for (const string title : {"View Options", "Scope Options", "Viewmodel Options", "Pitch", "Yaw"})
        {
            auto rows = SubmenuRows(Next(title));
            auto link = [&](int first, int end, int required = 1) {
                for (int i = first + 1; i < end; ++i)
                    result.emplace(rows[i].sKey, Dependency{rows[first], required});
            };
            if (title == "Pitch")
                link(0, 2, 5);
            else if (title == "Yaw")
            {
                link(4, 8);
                link(8, 10);
            }
            else
            {
                int first = 0;
                auto ends = Sections(title);
                ends.push_back(int(rows.size()));
                for (int end : ends)
                {
                    if (rows[first].sLabel.starts_with("Override ")) link(first, end);
                    first = end;
                }
            }
        }
        return result;
    }();
    auto found = dependencies.find(key);
    if (found == dependencies.end()) return false;
    auto controller = found->second.controller;
    controller.sKey.insert(0, field.sKey, 0, field.sKey.size() - key.size());
    return items.Value(controller) != found->second.required;
}
} // namespace

void DrawSubmenuRow(CItems &items, Box bounds, const Setting &field, bool &input, float &alpha)
{
    if (!SubmenuDisabled(items, field)) return items.Row(bounds, field, true);
    const bool previousInput = std::exchange(input, false);
    const float previousAlpha = std::exchange(alpha, alpha * .43f);
    items.Row(bounds, field, true);
    alpha = previousAlpha;
    input = previousInput;
}
void CMenu::PaneRows(Popup &popup)
{
    auto controls = CItems::Mark();
    auto b = popup.Bounds;
    if (popup.sTitle == "Hit Sound") return SoundPanel(popup);
    const Color panel = Themed(Rgb(0x111219, 48), Rgb(0xf1f1f1, 142));
    if (popup.sKey.starts_with("3//VIEW/") || popup.sKey.starts_with("3//WORLD ESP/Grenade Trajectory"))
    {
        controls->Text(b.x + 17, b.y + 24, popup.sTitle, White, 23, 0, pBold);
        Box view{b.x + 9, b.y + 48, b.w - 18, b.h - 56};
        float top = b.y + 49;
        if (popup.fContent > b.h)
        {
            top -= controls->Scroller("options/" + popup.sKey, view, popup.fContent - 56);
            view.w -= 10;
        }
        controls->Clip(view);
        auto ends = Sections(popup.sTitle);
        ends.push_back(int(popup.Rows.size()));
        int first = 0;
        for (int last : ends)
        {
            float height = 16 + (last - first) * 39.5f;
            controls->Panel({view.x, top, view.w, height}, 18, panel);
            for (int i = first; i < last; ++i)
                DrawSubmenuRow(*controls, {view.x, top + 8 + (i - first) * 39.5f, view.w - 1, 40}, popup.Rows[i], bInput, fAlpha);
            top += height + 10;
            first = last;
        }
        controls->EndClip();
        return;
    }
    if (popup.sKey.contains("/ANTI AIM/"))
    {
        controls->Text(b.x + 17, b.y + 24, popup.sTitle, White, 23, 0, pBold);
        constexpr float sectionY[] = {49, 232, 416};
        for (int i = 0; i < int(popup.Rows.size()); ++i)
        {
            float y = b.y + sectionY[i / 4];
            if (i % 4 == 0) controls->Panel({b.x + 9, y, b.w - 18, i + 4 <= int(popup.Rows.size()) ? 174.f : 96.f}, 18, panel);
            float top = y + 8.5f + 39.5f * (i % 4);
            DrawSubmenuRow(*controls, {b.x + 9, top, b.w - 18, 40}, popup.Rows[i], bInput, fAlpha);
        }
        return;
    }
    if (WorldOverlay(popup.sKey))
    {
        controls->Text(b.x + 17, b.y + 24, popup.sTitle, White, 23, 0, pBold);
        controls->Panel({b.x + 9, b.y + 49, b.w - 18, b.h - 58}, 18, panel);
        int nested = popup.Value.bMore ? 0 : popup.sTitle == "Bomb" ? 2 : 1;
        if (nested) controls->Panel({b.x + 18, b.y + 58, b.w - 36, nested == 2 ? 95.f : 56.f}, 18, panel);
        bool grenades = popup.sTitle == "Grenades";
        if (grenades)
        {
            controls->Rule(b.x + 18, b.y + 238, b.w - 36);
            controls->Panel({b.x + 18, b.y + 321, b.w - 36, 56}, 18, panel);
        }
        for (int i = 0; i < int(popup.Rows.size()); ++i)
        {
            float inset = i < nested || (grenades && i == 6) ? 18.f : 9.f;
            float y = b.y + (nested == 0 ? 57.5f : i < nested ? 66.f : 74.5f) + 39.5f * i;
            if (grenades && i >= 4) y += i == 6 ? 17.5f : 8.5f;
            float width = b.w - 2 * inset;
            if (popup.Rows[i].Type == Slider) width -= 1;
            controls->Row({b.x + inset, y, width, 40}, popup.Rows[i], true);
        }
        return;
    }
    if (popup.sTitle == "Delay Shot" || (popup.Value.bMore && popup.sKey.starts_with("1/")) || popup.sKey.starts_with("5//") ||
        popup.sKey.starts_with("3//MISCELLANEOUS/Windows/") ||
        (popup.sKey.starts_with("map") && popup.sKey.contains("/EFFECTS/") &&
         (popup.Value.bMore || popup.sTitle == "Weather" || popup.sTitle == "Removals")))
    {
        controls->Text(b.x + 18, b.y + 24, popup.sTitle, White, 23, 0, pBold);
        int split = popup.sTitle == "Air Strafe"                            ? 6
                    : popup.sTitle == "Watermark"                           ? WatermarkSplit(popup.Rows)
                    : popup.sTitle == "Bloom"                               ? 5
                    : (popup.sTitle == "Weather" || popup.sTitle == "Wind") ? 2
                                                                            : 0;
        float first = split ? 17 + split * 39.5f : b.h - 58;
        if (split == 6) first = 253;
        if (split == 5 && popup.sTitle != "Watermark") first = 214;
        controls->Panel({b.x + 10, b.y + 49, b.w - 20, first}, 18, panel);
        if (split) controls->Panel({b.x + 10, b.y + 59 + first, b.w - 20, b.h - 68 - first}, 18, panel);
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
            controls->Panel({b.x + 9, y, b.w - (weapon ? 17 : 18), 40.f * (breaks[part] - i) + 14 + extra}, 16, panel);
            y += 7;
        }
        if (popup.sTitle == "Windows" && i == 7)
        {
            controls->Rule(b.x + 21, y + 3, b.w - 42);
            y += 7;
        }
        controls->Row({b.x + 9, y, b.w - 18, 40}, popup.Rows[i], true);
        y += 40;
    }
}
