#include "UI/Menu.h"
#include "UI/Pages/PageCatalog.h"
namespace Ui = ImGui;
bool CItems::PairedColor(const string &key)
{
    if (key.ends_with("/Watermark/Additional Colors") || key.ends_with("/Watermark/CPU Core Colors")) return true;
    if (key == "3//HUD/Scope Overlay.rgb" || key.ends_with("/Mouse Override/Color")) return true;
    if (key.starts_with("3//WORLD ESP/Grenades/"))
        return key.ends_with("Inferno Radius.rgb") || key.ends_with("/Colorize Molotov.rgb") || key.ends_with("/Glow/Color") ||
               key.ends_with("/Trajectory/Color");
    if (key.starts_with("3//WORLD ESP/"))
        return key.ends_with("/Colorize Effects.rgb") || key.ends_with("/Bomb/Defuse Indicator.rgb") || key.ends_with("/Bomb/Defuser.rgb") ||
               key.ends_with("/Damage/Color");
    return key.ends_with("/Windows/Color") || key.ends_with("/EFFECTS/Sunlight.rgb") || key.ends_with("/EFFECTS/Sky.rgb") ||
           (key.starts_with("1/") && (key.ends_with("/OTHER/Visualize/Hitboxes.rgb") || key.ends_with("/OTHER/Visualize/Recoil.rgb")));
}
Color CItems::GradientEnd(const string &key)
{
    if (key.ends_with("/Watermark/Additional Colors")) return Rgb(0xff3250);
    if (key.ends_with("/Watermark/CPU Core Colors")) return Rgb(0xff6e82);
    if (key == "3//HUD/Scope Overlay.rgb") return Rgb(0xaba1ec);
    if (key.ends_with("/Mouse Override/Color")) return Rgb(0xc373ff);
    if (key.starts_with("3//WORLD ESP/Grenades/"))
    {
        if (key.ends_with("/Projectile Inferno Radius.rgb")) return Rgb(0xe3f2d2);
        if (key.ends_with("/Glow/Color") || key.ends_with("/Trajectory/Color")) return Rgb(0xb9a4fa);
        return Rgb(0x3bbd92);
    }
    if (key.starts_with("3//WORLD ESP/")) return Rgb(key.ends_with("/Weapons/Colorize Effects.rgb") ? 0x506ec8 : 0xff3250);
    if (key.ends_with("/EFFECTS/Sunlight.rgb")) return Rgb(0xffffff);
    if (key.ends_with("/EFFECTS/Sky.rgb")) return Rgb(0xfffdfd, 0);
    if (key.ends_with("/OTHER/Visualize/Hitboxes.rgb")) return Rgb(0x64e6ff);
    if (key.ends_with("/OTHER/Visualize/Recoil.rgb")) return Rgb(0xb482ff);
    return key.ends_with("/Windows/Color") ? Rgb(0x78ffac) : Rgb(0xdcd9e5);
}
Setting SkyboxField(const string &swatchKey)
{
    auto field = Choice("Skybox", "Default|Anubis|Aztec|Baggage|Cloudy|Dust 2|Inferno|Italy|Mirage|Nuke|Overpass|Office|Train|Vertigo", 13);
    field.sKey = swatchKey.substr(0, swatchKey.size() - 4) + "/Skybox";
    return field;
}
vector<Setting> EnvironmentRows(const Setting &s)
{
    if (!s.sKey.starts_with("map") || !s.sKey.ends_with("/EFFECTS/" + s.sLabel + ".rgb")) return {};
    vector<Setting> rows;
    if (s.sLabel == "Nightmode")
        rows = {Range("Overlay Transparency", 100, 100, "%"), Toggle("Colorize Props", 0, false, 0x8c8ca0)};
    else if (s.sLabel == "Sunlight")
    {
        rows = {Choice("Method", "Modulation|Override"), Toggle("Override Rotation"), Range("Volumetric Brightness", 50, 100, "%")};
        rows[0].iIcon = 0xf185;
        rows[1].iIcon = 0xf2f1;
        rows[2].iIcon = 0xf0eb;
    }
    else if (s.sLabel == "Fog")
        rows = {Range("Distance", 25, 100, "u"), Range("Exponent", 25, 100, ".0x"), Toggle("Override Skybox Fog"), Toggle("Override Fog Height")};
    else if (s.sLabel == "Vignette")
    {
        rows = {Range("Strength", -25, 100, "%"), Range("Radius", 70, 100, "%"), Range("Roundness", 50, 100, "%"),
                Range("Feather", 80, 160, "%")};
        rows[0].iMin = -100;
    }
    if (rows.empty()) return {};
    auto prefix = s.sKey.substr(0, s.sKey.size() - 4) + "/";
    for (auto &row : rows)
        row.sKey = prefix + row.sLabel;
    rows.insert(rows.begin(), s);
    return rows;
}
void CItems::PaintChip(Box r, Color color, float radius, Color end)
{
    bool transparent = (color >> 24) < 255 || (end >> 24) < 255;
    if (transparent)
    {
        Fill(r, Rgb(0xc5c6cf), radius);
        const int cells = r.w >= 24 ? 5 : 3;
        float w = r.w / cells, h = r.h / cells;
        for (int row = 0; row < cells; ++row)
            for (int col = 1 - row % 2; col < cells; col += 2)
                Fill({r.x + col * w, r.y + row * h, w, h}, Rgb(0x70717c));
    }
    if (end == color)
        Fill(r, color, radius);
    else
        Gradient(r, color, end, radius);
    if (transparent) Border(r, radius, Themed(Rgb(0xffffff, 52), Rgb(0x17172a, 52)));
}
void CItems::SwatchAt(Box r, Setting s, bool gradient)
{
    s.Type = Swatch;
    if (s.sKey.ends_with("/EFFECTS/Fog.rgb")) s.iDefault = int(Rgb(0xffffff, 128));
    Host.Fields[s.sKey] = s;
    if (Hover(r.In(-5))) Fill(r.In(-5), Rgb(0xffffff, 18), 7);
    bool pair = PairedColor(s.sKey);
    if (pair)
    {
        const auto last = s.sKey.ends_with("/Watermark/CPU Core Colors") ? "2" : "1";
        PaintChip(r, Value(s), 7, Value({s.sKey + last, s.sLabel, Swatch, (int)GradientEnd(s.sKey)}));
    }
    else if (gradient)
        PaintChip(r, Value(s), 7, Value({s.sKey + "4", s.sLabel, Swatch, (int)Rgb(0xf0b4ff)}));
    else
        PaintChip(r, Value(s), 7);
    Host.RightClick(r.In(-4), s);
    if (Click(r.In(-4)))
    {
        float h = s.sLabel == "Log Events" || pair ? 464.f : s.sKey.contains("/ESP Items/") ? 440.f : 416.f;
        bool playerColor = s.sKey.starts_with("2/") && s.sKey.contains(" MODEL/") && !pair;
        if (playerColor) h = 441;
        if (s.sKey.starts_with("3//WORLD ESP/") || s.sKey.ends_with("/Mouse Override/Color")) h = pair ? 489.f : 441.f;
        auto rows = EnvironmentRows(s);
        if (!rows.empty()) h += 13 + 40.f * (rows.size() - 1);
        if (s.sKey.ends_with("/EFFECTS/Sunlight.rgb"))
            h = 621;
        else if (s.sKey.contains("/EFFECTS/"))
            h = s.sLabel == "Sky" ? 708 : s.sLabel == "Nightmode" ? 533 : s.sLabel == "Fog" ? 619 : s.sLabel == "Vignette" ? 613 : 441;
        const bool watermark = pair && s.sKey.contains("/Watermark/");
        float offset = playerColor ? 22.f : s.sLabel == "Colorize Props" ? 24.f : 23.f;
        Box bounds{r.Mid() + offset, r.Cy() - h * .25f, playerColor || watermark ? 331.f : 330.f, h};
        Host.Open({Colors, bounds, s, s.sLabel, s.sKey, "", std::move(rows)});
    }
}
