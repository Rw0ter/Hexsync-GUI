#include "UI/Menu.h"
#include <cstdlib>
namespace Ui = ImGui;
void CItems::Skybox(Popup &p)
{
    const auto b = p.Bounds;
    auto field = Choice("Skybox", "Default|Anubis|Aztec|Baggage|Cloudy|Dust 2|Inferno|Italy|Mirage|Nuke|Overpass|Office|Train|Vertigo", 13);
    field.sKey = p.sKey.substr(0, p.sKey.size() - 4) + "/Skybox";
    Host.Fields[field.sKey] = field;
    auto key = "sky/" + field.sKey;
    Rule(b.x + 2, b.y + 485, b.w - 4);
    Icon(b.x + 35, b.y + 510, 0xf1ad, Ink, 17);
    Text(b.x + 64, b.y + 510, "Skybox", Ink, 21.5f);
    if (Tool(b.Right() - 67, b.y + 510, 0xf2f1, "Refresh")) Host.Scroll[key] = 0;
    if (Tool(b.Right() - 29, b.y + 510, 0xf07b, "Skybox")) Host.Scroll[key] = clamp(Value(field) * 50.f - 58, 0.f, 534.f);
    Host.RightClick({b.x + 12, b.y + 490, 205, 40}, field);
    Box view{b.x + 11, b.y + 540, 310, 159};
    float top = view.y - Scroller(key, view, 693);
    Clip(view);
    for (int i = 0; i < int(field.Choices.size()); i++)
    {
        Box r{view.x, top + i * 50, 299, 43};
        if (r.Bottom() < view.y || r.y > view.Bottom()) continue;
        bool hot = Hover(view) && Hover(r), selected = Value(field) == i;
        Panel(r, 11, hot ? Field : Card);
        auto first = Host.pDraw->VtxBuffer.Size;
        auto texture = Host.pGraphics->Image("sky/" + to_string(i));
        Color tint = Alpha(0xffffffff, Host.fAlpha);
        Host.pDraw->AddImageRounded(texture, Pos(r.x, r.y), Pos(r.Right(), r.Bottom()), {0, 0}, {1, 1}, tint, 11 * Host.fScale);
        for (int j = first; j < Host.pDraw->VtxBuffer.Size; ++j)
        {
            auto &v = Host.pDraw->VtxBuffer[j];
            float t = clamp((v.pos.x - Pos(r.x, r.y).x) / (r.w * Host.fScale), 0.f, 1.f);
            v.col = Alpha(v.col, t * t * (hot ? .8f : .62f));
        }
        Border(r, 11, selected ? Accent : hot ? Muted : Line);
        Text(r.x + 15, r.Cy(), field.Choices[i], selected ? Accent : Ink, 21.5f);
        if (hot && Click(r)) Base(field) = i;
    }
    EndClip();
}
void CItems::Palette(Popup &p)
{
    Box b = p.Bounds;
    auto names = p.sTitle == "Log Events" ? Split("Damage Dealt|Damage Received|Missed Shots|Purchases|Votes") : vector<string>{p.sTitle};
    Color defaults[8] = {Color(p.Value.iDefault), Rgb(0xff4169), Rgb(0xff9191), Rgb(0xb4ffd2), Rgb(0xf0b4ff)};
    if (PairedColor(p.sKey))
    {
        names = p.sKey.ends_with("/EFFECTS/Sunlight.rgb") ? Split("Illumination|Reflection") : Split("Primary|Secondary");
        defaults[1] = GradientEnd(p.sKey);
    }
    bool sky = p.sKey.ends_with("/EFFECTS/Sky.rgb");
    if (sky)
    {
        names = {"Sky", "Clouds", "Sun"};
        defaults[2] = Rgb(0x404040);
    }
    if (p.sKey.ends_with("/Watermark/Additional Colors"))
    {
        names = {"Accent", "Text", "Background"};
        defaults[1] = Rgb(0xe7eaff);
        defaults[2] = Rgb(0x161822);
    }
    auto key = [&](int i) { return p.sKey + (i ? to_string(i) : ""); };
    auto &cfg = p.sKey.starts_with("$") ? Host.pConfig->Ui : static_cast<CValues &>(*Host.pConfig);
    bool itemColors = p.sKey.starts_with("loadout/") && p.sKey.ends_with("/Colors");
    if (itemColors)
    {
        int model = Host.Model(Host.iSlot), skin = Host.Skin(model);
        names.clear();
        for (int i = 0; i < 8; ++i)
        {
            defaults[i] = Host.ItemColor(model, skin, i);
            names.push_back((Host.UiValue("$Language") ? "颜色 " : "Color ") + to_string(i + 1));
            Setting item{key(i), names.back(), Swatch, 0};
            Box tab{b.Mid() + 41.f * (i - 3.5f) - 15, b.y + 12, 30, 30};
            auto saved = Host.ReadValue(item.sKey);
            float k = Animate("item-tab/" + item.sKey, p.iIndex == i ? 1.f : Hover(tab) ? .5f : 0.f, 24, float(p.iIndex == i));
            Fill(tab, Rgb(Light ? 0x142555 : 0xffffff, int(k * 15)), 9);
            PaintChip(tab.In(6), saved ? Color(saved) : defaults[i], 5);
            Host.Fields[item.sKey] = item;
            Host.RightClick(tab, item);
            if (Click(tab))
            {
                p.iIndex = i;
                if (p.sFilter != "rgb:" && p.sFilter != "hsv:") p.sFilter.clear();
            }
        }
    }
    bool esp = p.sKey.contains("/ESP Items/");
    if (esp && p.sTitle == "Hitboxes")
    {
        names = {"Available", "Selected"};
        defaults[1] = Rgb(0xff3250, 210);
    }
    bool modeRow = esp && p.Rows.size() > 1 && p.Rows[1].sLabel == "Mode";
    bool bar = modeRow && p.Rows[1].Choices.size() == 3;
    bool armor = modeRow && p.Rows[1].Choices.back() == "Separate";
    if (modeRow)
    {
        auto &mode = p.Rows[1];
        Box drop{b.x + 12, b.y + 12, 95, 30};
        Host.RightClick(drop, mode);
        Drop(drop, mode);
        if ((bar && Value(mode) != 1) || (!bar && Value(mode) == 1))
        {
            if (armor) names[0] = "No Armor";
            names.push_back(armor ? "No Helmet" : "Secondary");
            defaults[1] = bar ? Rgb(0x64ff64, 200) : Rgb(0xffb432, 210);
            if (p.sTitle == "Delay")
            {
                names.push_back("Highlight");
                defaults[2] = Rgb(0xffffff, 210);
            }
            int count = int(names.size());
            for (int i = 0; !armor && i < count; ++i)
            {
                Box chip{b.x + 293 + (i - count + 1) * 41, b.y + 18, 18, 18};
                Setting item{key(i), names[i], Swatch, int(defaults[i])};
                PaintChip(chip, Value(item), 5);
                if (p.iIndex == i || Hover(chip.In(-6))) Border(chip.In(-4), 8, Alpha(Accent, .62f));
                Host.RightClick(chip.In(-6), item);
                if (Click(chip.In(-6)))
                {
                    p.iIndex = i;
                    if (p.sFilter.starts_with('#')) p.sFilter.clear();
                }
            }
        }
        else if (p.iIndex != 0)
        {
            p.iIndex = 0;
            if (p.sFilter.starts_with('#')) p.sFilter.clear();
        }
    }
    else if (names.size() == 1)
        b.y -= 48;
    if (!itemColors && names.size() > 1 && (!modeRow || armor))
    {
        float widths[5]{}, weights[5]{};
        float total = -8;
        for (int i = 0; i < (int)names.size(); ++i)
        {
            float selected = float(i == p.iIndex);
            weights[i] = Animate("tab/" + key(i), selected, 27.73f, selected);
            widths[i] = 33 + std::min(117.f, Width(names[i], 21.5f) + 9) * weights[i];
            total += widths[i] + 8;
        }
        float x = armor ? b.Right() - 12 - total : b.Mid() - total * .5f;
        for (int i = 0; i < (int)names.size(); ++i)
        {
            Box r{x, b.y + 12, widths[i], 30};
            float hover = Animate("tab-hover/" + key(i), Hover(r) ? 1.f : 0.f, 24);
            Fill(r, Rgb(Light ? 0x142555 : 0xffffff, int(13 * std::max(hover, weights[i]))), 10);
            Setting item{key(i), names[i], Swatch, (int)defaults[i]};
            Box chip{x + 8, r.y + 6, 18, 18};
            PaintChip(chip, Value(item), 5);
            if (r.w > 36)
            {
                float size = std::min(21.5f, 21.5f * 114 / std::max(1.f, Width(names[i], 21.5f)));
                Text(x + 33, r.Cy(), names[i], Alpha(Accent, weights[i]), size, 0, nullptr, r.w - 34);
            }
            Host.RightClick(r, item);
            if (Click(r))
            {
                p.iIndex = i;
                if (p.sTitle == "Log Events") Host.pConfig->Ui.N("LogTab") = i;
                if (!p.sFilter.starts_with("rgb:") && !p.sFilter.starts_with("hsv:")) p.sFilter.clear();
            }
            x += r.w + 8;
        }
    }
    if (names.size() > 1 || modeRow) Rule(b.x + 2, b.y + 49, b.w - 4);
    auto id = key(p.iIndex);
    int initial = int(defaults[p.iIndex]);
    if (itemColors)
        if (auto it = cfg.Numbers.find(id); it != cfg.Numbers.end() && it->second) initial = it->second;
    int edit = initial;
    int &color = itemColors ? edit : cfg.N(id, initial);
    auto rgb = Ui::ColorConvertU32ToFloat4(color);
    float h, s, v;
    Ui::ColorConvertRGBtoHSV(rgb.x, rgb.y, rgb.z, h, s, v);
    if (!s || (h == 0 && Host.Motion["hue" + id] > .99f)) h = Host.Motion["hue" + id];
    if (!v) s = Host.Motion["sat" + id];
    bool modelColor = p.sKey.starts_with("2/") && p.sKey.contains(" MODEL/") && names.size() == 1;
    bool hasAlpha = esp || modelColor || p.sKey.contains("/EFFECTS/");
    Box sv{b.x + (modelColor ? 13 : 12), b.y + (modelColor ? 61 : 60), itemColors || modelColor ? 305.f : 306.f, modelColor ? 305.f : 306.f},
        hue{sv.x, b.y + 381, sv.w, 10};
    bool dirty = false;
    float alpha = rgb.w;
    Box opacity{hue.x, hue.y + 25, hue.w, hue.h};
    if (hasAlpha && Drag(opacity.In(-7), "opacity"))
    {
        alpha = clamp((Host.fX - opacity.x) / opacity.w, 0.f, 1.f);
        dirty = true;
    }
    if (Drag(sv, "sv"))
    {
        s = clamp((Host.fX - sv.x) / sv.w, 0.f, 1.f);
        v = 1 - clamp((Host.fY - sv.y) / sv.h, 0.f, 1.f);
        dirty = true;
    }
    if (Drag(hue.In(-7), "hue"))
    {
        h = clamp((Host.fX - hue.x) / hue.w, 0.f, .9999f);
        dirty = true;
    }
    Host.Motion["hue" + id] = h;
    Host.Motion["sat" + id] = s;
    if (dirty)
    {
        color = ImColor::HSV(h, s, v, alpha);
        if (!p.sFilter.starts_with("rgb:") && !p.sFilter.starts_with("hsv:")) p.sFilter.clear();
    }
    Gradient(sv, 0xffffffff, ImColor::HSV(h, 1, 1), 11);
    Gradient(sv, 0, 0xff000000, 11, true);
    float px = clamp(sv.x + sv.w * s, sv.x + 3, sv.Right() - 3);
    float py = clamp(sv.y + sv.h * (1 - v), sv.y + 3, sv.Bottom() - 3);
    for (int i = 0; i < 5; i++)
        Dot(px + 1, py + 3, 14.f - i, Rgb(0, 22));
    Dot(px, py, 10, Rgb(0xffffff));
    Dot(px, py, 7.5f, color);
    Dot(hue.x + 5, hue.Cy(), 5, Rgb(0xff0010));
    Dot(hue.Right() - 5, hue.Cy(), 5, Rgb(0xff0010));
    for (int i = 0; i < 6; i++)
    {
        float a = i == 0 ? 5.f : 0.f;
        Box strip{hue.x + 51 * i + a, hue.y, 51 - a - (i == 5 ? 5.f : 0.f), hue.h};
        Gradient(strip, ImColor::HSV(i / 6.f, 1, 1), ImColor::HSV((i + 1) / 6.f, 1, 1));
    }
    px = hue.x + hue.w * h;
    Fill({px - 7.5f, hue.y - 7.5f, 15, 25}, Rgb(0xffffff), 7.5f);
    Fill({px - 3.5f, hue.y - 3.5f, 7, 17}, ImColor::HSV(h, 1, 1), 3.5f);
    if (hasAlpha)
    {
        for (int i = 0; i < 60; ++i)
        {
            float left = opacity.x + 3 + i * 5;
            Fill({left, opacity.y, 5, 5}, Rgb(i % 2 ? 0xbcbcc1 : 0x60606a));
            Fill({left, opacity.y + 5, 5, 5}, Rgb(i % 2 ? 0x60606a : 0xbcbcc1));
        }
        Gradient(opacity, color & 0xffffff, color | 0xff000000, 5);
        float marker = opacity.x + alpha * opacity.w;
        Dot(marker, opacity.Cy() + 1, 10, Rgb(0, 76));
        Dot(marker, opacity.Cy(), 8.5f, Rgb(0xffffff));
        Dot(marker, opacity.Cy(), 6, color | 0xff000000);
        Rule(b.x + 2, opacity.Cy() + 15, b.w - 4);
    }
    float y = b.y + (hasAlpha ? 451 : 426);
    bool hsv = p.sFilter == "hsv:", channels = hsv || p.sFilter == "rgb:";
    auto formatName = hsv ? "HSV" : channels ? "RGB" : "HEX";
    if (Button({b.x + 6, y - 15, 77, 31}, "format", formatName))
    {
        auto setting = Choice("Format", "HEX|RGB|HSV", hsv ? 2 : int(channels));
        setting.sKey = "$Palette Format";
        Box menu{b.x + 6, y - 65, modelColor ? 78.f : 77.f, 131};
        Host.Open({List, menu, setting, setting.sLabel, setting.sKey, "", {}, 39});
    }
    Icon(b.x + 60, y, 0xf078, Ink, 11);
    auto channel = [&](int i, Box r, int value, int maximum, auto set) {
        string keyId = "channel/" + id + "/" + to_string(i);
        Panel(r, 7, Field);
        if (Host.bInput && sNumberKey == keyId)
        {
            bool focus = std::exchange(bNumberFocus, false);
            Input(r, keyId, sNumber, "", focus, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_AutoSelectAll);
            bool cancel = Ui::IsKeyPressed(ImGuiKey_Escape);
            if (!focus && (Ui::IsItemDeactivated() || Ui::IsKeyPressed(ImGuiKey_Enter) || cancel))
            {
                if (!cancel && !sNumber.empty()) set(clamp(int(strtol(sNumber.c_str(), nullptr, 10)), 0, maximum));
                sNumberKey.clear();
            }
            return;
        }
        if (Hover(r) && Ui::IsMouseDoubleClicked(0))
        {
            sNumberKey = keyId;
            sNumber = to_string(value);
            bNumberFocus = Host.bUsed = true;
        }
        if (Drag(r, keyId))
        {
            value = clamp(int((Host.fX - r.x) / r.w * maximum), 0, maximum);
            set(value);
        }
        Text(r.Mid(), y, to_string(value) + (i == 3 && !channels ? "%" : ""), Ink, 18, .5f);
    };
    if (channels)
    {
        for (int i = 0; i < (hasAlpha ? 4 : 3); i++)
        {
            int maximum = 255;
            int value = hsv && i < 3 ? int(roundf((i == 0 ? h : i == 1 ? s : v) * maximum)) : (color >> (8 * i)) & 255;
            Box r = hasAlpha ? Box{b.x + 112 + i * 45, y - 14, 41, 29} : Box{b.x + 108 + 58 * i, y - 15, 54, 30};
            auto writeComponent = [&](int n) {
                if (!hsv || i == 3)
                    color = (color & ~(255u << (8 * i))) | (Color(n) << (8 * i));
                else
                {
                    (i == 0 ? h : i == 1 ? s : v) = float(n) / maximum;
                    color = ImColor::HSV(h, s, v, alpha);
                    Host.Motion["hue" + id] = h;
                    Host.Motion["sat" + id] = s;
                }
            };
            channel(i, r, value, maximum, writeComponent);
        }
    }
    else
    {
        Box field = hasAlpha ? Box{b.x + 102, y - 14, 129, 28} : Box{b.x + 185, y - 14, 103, 28};
        Panel(field, 7, Field);
        PaintChip({field.x + 7, y - 7.5f, 15, 15}, color, 4);
        auto asText = [&] {
            string text = Display({id, "", Swatch}, color);
            if (hasAlpha) text += format("{:02X}", Color(color) >> 24);
            return text;
        };
        if (p.sFilter.empty() && !Host.bActive) p.sFilter = asText();
        Box input{field.x + 24, field.y, field.w - 25, 28};
        string hint = hasAlpha ? "#RRGGBBAA" : "#RRGGBB";
        if (Input(input, "hex" + id, p.sFilter, hint, false, ImGuiInputTextFlags_AutoSelectAll))
        {
            string t = p.sFilter;
            if (t.starts_with('#')) t.erase(0, 1);
            if ((t.size() == 6 || (hasAlpha && t.size() == 8)) && t.find_first_not_of("abcdefABCDEF0123456789") == string::npos)
            {
                int opacityByte = t.size() == 8 ? std::stoi(t.substr(6), nullptr, 16) : int(Color(color) >> 24);
                color = Rgb(std::stoi(t.substr(0, 6), nullptr, 16), opacityByte);
            }
        }
        if (!Ui::IsItemActive() && Host.bInput && !dirty) p.sFilter = asText();
    }
    if (hasAlpha && !channels)
    {
        auto writeOpacity = [&](int amount) {
            color = (color & 0xffffff) | (Color(roundf(amount * 2.55f)) << 24);
            p.sFilter.clear();
        };
        channel(3, {b.x + 235, y - 14, 53, 28}, int(roundf(alpha * 100)), 100, writeOpacity);
    }
    Box library{b.Right() - 37, y - 15, 30, 30};
    for (int i = 0; i < 4; ++i)
    {
        float lx = library.x + 3 + i % 2 * 8, ly = y - 7 + i / 2 * 8;
        Color tint = Hover(library) ? Accent : Mix(Ink, Muted, .31f);
        if (i == 3)
            Icon(lx + 3, ly + 3, 0xf067, tint, 8);
        else
            Fill({lx, ly, 6, 6}, tint, 2);
    }
    if (Click(library)) Host.Open({Favorites, {library.Right() + 5, y - 106, 242, 155}, {id, names[p.iIndex], Swatch, color}});

    if (itemColors)
    {
        Host.RightClick(sv, {id, names[p.iIndex], Swatch, 0});
        if (edit != initial) cfg.N(id) = Color(edit) == defaults[p.iIndex] ? 0 : edit;
    }
    if (sky) Skybox(p);
    if (esp || !p.Rows.empty())
    {
        Host.RightClick(sv, {id, names[p.iIndex], Swatch, int(defaults[p.iIndex])});
        float rowY = y + 59;
        if (p.Rows.size() > 1) Rule(b.x + 2, rowY - 24, b.w - 4);
        for (int i = modeRow ? 2 : 1; i < int(p.Rows.size()); ++i)
        {
            auto &setting = p.Rows[i];
            bool icon = p.sKey.ends_with("/Weapon/Icon/Color");
            if ((esp && ((bar && i == 4) || (!modeRow && i == (icon ? 2 : 3)))) || (p.sTitle == "Fog" && i == 3))
            {
                Rule(b.x + 2, rowY - 16, b.w - 4);
                rowY += 9;
            }
            Box row{b.x + 9, rowY - 20, b.w - 18, 40};
            Row(row, setting, true);
            rowY += 40;
        }
        if (!p.Rows.empty()) Host.RightClick(p.Bounds, p.Rows[0]);
    }
}
void CItems::FavoritesPane(Popup &p)
{
    auto b = p.Bounds;
    auto &ui = Host.pConfig->Ui;
    bool item = p.Value.sKey.starts_with("loadout/") && p.Value.sKey.contains("/Colors");
    int color = item ? p.Value.iDefault : Base(p.Value);
    Text(b.x + 15, b.y + 20, "Saved colors", White, 20, 0, Host.pBold);
    for (int i = 0; i < 12; ++i)
    {
        Box box{b.x + 16 + 36 * (i % 6), b.y + 40 + 34 * (i / 6), 28, 28};
        string key = "palette/" + to_string(i);
        int &slot = ui.N(key);
        bool saved = slot != 0 || ui.Numbers.contains(key + "/zero");
        if (saved)
            PaintChip(box, slot, 6);
        else
        {
            Fill(box, Field, 6);
            Icon(box.Mid(), box.Cy(), 0xf067, Muted, 11);
        }
        if (Hover(box)) Border(box, 6, Accent);
        if (Click(box))
        {
            if (!saved)
            {
                slot = color;
                if (!slot) ui.N(key + "/zero") = 1;
            }
            else
            {
                Base(p.Value) = slot;
                if (Host.iDepth && !Host.Stack[Host.iDepth - 1].sFilter.starts_with("rgb:") &&
                    !Host.Stack[Host.iDepth - 1].sFilter.starts_with("hsv:"))
                    Host.Stack[Host.iDepth - 1].sFilter.clear();
                Host.Close();
            }
        }
        if (Click(box, 1))
        {
            slot = 0;
            ui.Numbers.erase(key + "/zero");
        }
    }
    if (Button({b.x + 12, b.y + 109, 218, 32}, "copy", "Copy HEX", 0xf0c5))
    {
        Ui::SetClipboardText(Display(p.Value, color).c_str());
        Host.Toast("Color copied");
        Host.Close();
    }
}
