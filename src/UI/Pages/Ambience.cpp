#include "UI/Language.h"
#include "UI/Menu.h"
void CMenu::WorldView()
{
    auto controls = CItems::Mark();
    auto &cfg = *pConfig;
    int &map = cfg.N("map");
    int &enabled = cfg.N("maps", 1);
    enabled |= 1;
    auto names = Split("Global|Main Menu|Dust II|Mirage|Inferno|Nuke|Ancient|Anubis|Train|Vertigo|Overpass");
    if (map < 0 || map > 10 || !(enabled & (1 << map))) map = 0;
    controls->Text(248, 53, "Map Selection", Dim, 16.5f);
    auto panorama = [&](Box rect, int index, float opacity) {
        auto image = pGraphics->Image("mapArt" + to_string(std::max(2, index)));
        if (!image) return;
        Color tint = Rgb(0xffffff);
        if ((enabled & (1 << index)) && Effective("map" + to_string(index) + "/Enabled", 1))
        {
            const auto prefix = "map" + to_string(index) + "/EFFECTS/";
            auto grade = [&](const string &effect, Color fallback, float amount) {
                if (!Effective(prefix + effect)) return;
                Color color = Effective(prefix + effect + ".rgb", fallback);
                tint = Mix(tint, color | IM_COL32_A_MASK, amount * float(color >> IM_COL32_A_SHIFT) / 255.f);
            };
            if (!Effective(prefix + "Removals/2D Skybox")) grade("Sky", Rgb(0x040003), .32f);
            if (!Effective(prefix + "Removals/Sunlight")) grade("Sunlight", Rgb(0x5a5a73), .12f);
            grade("Nightmode", Rgb(0x8080a8), .43f);
            if (Effective(prefix + "Fullbright")) opacity *= 1.13f;
        }
        auto first = pDraw->VtxBuffer.Size;
        auto start = controls->Pos(rect.x, rect.y);
        auto end = controls->Pos(rect.Right(), rect.Bottom());
        pDraw->AddImageRounded(image, start, end, {0, .32f}, {1, .58f}, Alpha(tint, opacity * fAlpha), 15 * fScale);
        for (int i = first; i < pDraw->VtxBuffer.Size; ++i)
        {
            auto &vertex = pDraw->VtxBuffer[i];
            float t = (vertex.pos.x - start.x) / (rect.w * fScale);
            vertex.col = Alpha(vertex.col, t * t);
        }
    };
    float y = 81;
    for (int i = 0; i < (int)names.size(); ++i)
    {
        if (!(enabled & (1 << i))) continue;
        Box r{249, y, 303, 44};
        float active = controls->Animate("map/" + to_string(i), float(i == map), 22, float(i == map));
        controls->Gradient(r, Light ? Card : Rgb(0x151620), Light ? Field : Rgb(0x191922), 15);
        panorama(r, i, i < 2 ? .11f : .25f);
        auto id = to_string(i);
        Setting toggle{"map" + id + "/Enabled", names[i], Switch, 1};
        float reveal = controls->Animate("map/hover" + id, controls->Hover(r) || !controls->Value(toggle) ? 1.f : 0.f, 22);
        if (controls->Hover(r)) controls->Fill(r, Alpha(Accent, .05f), 15);
        controls->Border(r, 15, Mix(Line, Light ? Rgb(0x7981ba) : Rgb(0x535c88), active));
        controls->Text(265, y + 22, names[i]);
        if (reveal > .01f)
        {
            Box area{476, y + 12, 32, 20};
            Fields[toggle.sKey] = toggle;
            float state = controls->Animate("active/" + toggle.sKey, float(controls->Value(toggle)), 22, float(controls->Value(toggle)));
            controls->Fill(area, Alpha(Mix(Field, Accent, state), reveal), 10);
            controls->Dot(area.x + 10 + 12 * state, area.Cy(), 8, Alpha(Rgb(0xf5f6ff), reveal));
            RightClick(area.In(-3), toggle);
            if (controls->Click(area.In(-3))) controls->Base(toggle) = !controls->Value(toggle);
        }
        if (controls->Tool(524, y + 22, 0xf141, "Map actions"))
        {
            bool paste = !sMapSource.empty() && sMapSource != id;
            Open({Action, {542, y + 31, 129, 95.f + 39 * ((i != 0) + int(paste))}, {}, "Map", id});
        }
        if (controls->Click(r)) map = i;
        y += 57;
    }
    if (enabled != 2047)
    {
        int next = 1;
        while (next < 11 && (enabled & (1 << next)))
            ++next;
        Box add{249, y, 303, 44};
        controls->Panel(add, 14);
        panorama(add, next, .13f);
        Color text = controls->Hover(add) ? White : Mix(Muted, Ink, .48f);
        if (controls->Hover(add)) controls->Fill(add, Alpha(Accent, .06f), 14);
        controls->Text(265, y + 22, names[next], text);
        for (int i = 0; i < 3; ++i)
        {
            float offset = 5.f * i;
            controls->Fill({468 + offset, y + 15, 3.5f, 1.5f}, text, .6f);
            controls->Fill({467, y + 16 + offset, 1.5f, 3.5f}, text, .6f);
            if (i < 2)
            {
                controls->Fill({468 + offset, y + 28, 3.5f, 1.5f}, text, .6f);
                controls->Fill({480, y + 16 + offset, 1.5f, 3.5f}, text, .6f);
            }
        }
        controls->Icon(481, y + 26, 0xf055, text, 10);
        controls->Text(497, y + 22, "Add", text);
        if (controls->Click(add)) Open({Maps, {428, y + 40, 230, 418}});
    }
    if (controls->Tool(922, 30, 0xf141, "Copy")) Open({Action, {940, 40, 126, 56}, {}, "Map Copy", to_string(map)});
    if (controls->Tool(960, 30, 0xf00d, "Close")) Back();
    const Group effectGroup{"EFFECTS",
                            {Toggle("Nightmode", 0, false, 0x8080a8), Toggle("Fullbright", 0, false, 0xffffff), Toggle("Exposure", 0, true),
                             Toggle("Sunlight", 0, false, 0x5a5a73), Toggle("Sky", 0, false, 0x040003), Toggle("Fog", 0, false, 0xffffff),
                             Toggle("Bloom", 0, true), Toggle("Vignette", 0, false, 0xffffff), Toggle("Local Contrast", 0, true),
                             Toggle("Color Correction", 0, true), Toggle("Depth of Field", 0, true), Next("Weather"), Next("Removals")}};
    CItems::Mark()->GroupBox({571, 69, 407, 0}, effectGroup, "map" + to_string(map));
}
