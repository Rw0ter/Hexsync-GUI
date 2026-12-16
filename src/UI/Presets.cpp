#include "UI/Language.h"
#include "UI/Menu.h"
#include "imgui_internal.h"
namespace Ui = ImGui;
void CMenu::PresetPane(Popup &p)
{
    auto controls = CItems::Mark();
    auto b = p.Bounds;
    auto &c = *pConfig;
    if (p.Type == Profile)
    {
        ProfilePane(p);
        return;
    }
    if (p.Type == Info)
    {
        controls->Text(b.x + 18, b.y + 22, "Hexsync", White, 23, 0, pBold);
        controls->Text(b.x + 18, b.y + 50, "Offline   ·   DirectX 11", Ink, 20);
        controls->Text(b.x + 18, b.y + 85, "Ins / Delete     Show or hide", Muted, 19);
        return;
    }
    bool weapons = p.Type == Weapons;
    bool clearFilter = false;
    if (p.Type == Presets || weapons)
    {
        float y = b.y + 7;
        if (weapons)
            controls->Text(b.x + 16, b.y + 21, "Weapon Presets", White, 22, 0, pBold);
        else
        {
            if (controls->Button({b.x + 7, y, 112, 31}, "cloud", "PRESETS", 0xf0c2, Accent, true))
            {
                clearFilter = true;
                Scroll["presets" + to_string(p.Type)] = Motion["scrollpresets" + to_string(p.Type)] = 0;
                Toast("Local presets");
            }
            if (controls->Tool(b.Right() - 82, y + 15, 0xf093, "Save current preset"))
            {
                c.Save(c.sPreset);
                c.Flush();
                Toast(c.bFailed ? "Save failed" : "Saved");
            }
            if (controls->Tool(b.Right() - 52, y + 15, 0xf2ea, "Restore saved values"))
            {
                c.Select(c.sPreset);
                ForgetKeys();
                Toast("Restored");
            }
        }
        if (controls->Tool(b.Right() - 22, y + 15, 0xf067, "New preset"))
        {
            sEdit.clear();
            bFocus = true;
            Open({NewPreset, {b.x + 94, b.y + 45, 285, 131}, {}, weapons ? "Weapon Preset" : "New Preset", weapons ? "weapon" : "preset"});
        }
        controls->Rule(b.x + 3, b.y + 43, b.w - 6);
        y += 43;
        vector<string> names;
        if (weapons)
            names = Split(c.S("weaponNames", "Global"));
        else
        {
            controls->Panel({b.x + 8, y, b.w - 48, 30}, 7, Field);
            controls->Input({b.x + 10, y, b.w - 52, 30}, "presetfilter", p.sFilter, "Search");
            if (clearFilter) p.sFilter.clear();
            if (controls->Tool(b.Right() - 20, y + 15, 0xf160, "Sort")) c.Ui.N("sort") ^= 1;
            y += 42;
            for (auto &[key, _] : c.Presets)
                if (Matches(key, p.sFilter)) names.push_back(key);
            if (c.Ui.N("sort")) std::ranges::reverse(names);
        }
        auto &selected = weapons ? c.S("weapon", "Global") : c.sPreset;
        Box view{b.x + 5, y, b.w - 10, b.Bottom() - y - 5};
        float h = weapons ? 45.f : 52.f;
        y -= controls->Scroller("presets" + to_string(p.Type), view, h * names.size());
        controls->Clip(view);
        for (auto name : names)
        {
            Box r{b.x + 8, y, b.w - 24, h - 6};
            controls->Panel(r, 10, controls->Hover(r) ? Field : Card);
            if (name == selected) controls->Border(r, 10, Rgb(0x535c89));
            if (weapons && name == "Global")
                controls->Text(r.x + 14, r.Cy(), name, Ink, 21, 0, nullptr, r.w - 102);
            else
                controls->Literal(r.x + 14, r.Cy(), name, Ink, 21, 0, nullptr, r.w - 102);
            if (!weapons || name != "Global")
            {
                if (controls->Tool(r.Right() - 53, r.Cy(), 0xf141, "Preset actions"))
                {
                    Open({Action, {r.Right() - 70, r.Cy() + 14, 186, 94}, {}, weapons ? "Weapon" : "Preset", name});
                }
                if (!weapons && controls->Tool(r.Right() - 22, r.Cy(), 0xf0c7, "Save as " + name))
                {
                    c.Save(name);
                    c.Flush();
                    Toast(c.bFailed ? "Save failed" : "Saved");
                }
            }
            if (controls->Click(r))
            {
                if (weapons)
                    selected = name;
                else
                    c.Select(name);
                ForgetKeys();
                Close();
            }
            y += h;
        }
        controls->EndClip();
    }
    else if (p.Type == NewPreset)
    {
        controls->Text(b.x + 15, b.y + 22, p.sTitle, White, 23, 0, pBold);
        controls->Panel({b.x + 11, b.y + 44, 263, 33}, 7, Field);
        bool enter = controls->Input({b.x + 11, b.y + 44, 263, 33}, "new", sEdit, "Name", bFocus, ImGuiInputTextFlags_EnterReturnsTrue);
        bFocus = false;
        if (controls->Button({b.x + 125, b.y + 83, 148, 38}, "create", "Create", 0xf067, Accent, true) || enter)
        {
            bool weap = p.sKey == "weapon";
            auto existing = Split(c.S("weaponNames", "Global"));
            if (sEdit.empty() || sEdit.size() > 54 || sEdit.find_first_of("|/") != string::npos ||
                (weap ? std::ranges::find(existing, sEdit) != existing.end() : c.Presets.contains(sEdit)) || c.Presets.size() > 250)
            {
                Toast("Choose a unique, shorter name");
                return;
            }
            if (weap)
            {
                auto from = c.S("weapon", "Global");
                if (p.sTitle == "Duplicate")
                    for (auto &[k, v] : c.Numbers)
                        if (k.starts_with("0/" + from + "/") || k.starts_with("1/" + from + "/"))
                            c.N(k.substr(0, 2) + sEdit + k.substr(2 + from.size())) = v;
                c.S("weaponNames") += "|" + sEdit;
                c.S("weapon") = sEdit;
                ForgetKeys();
            }
            else
                c.Save(sEdit);
            Close();
        }
    }
    else if (p.Type == Maps)
    {
        auto names = Split("Global|Main Menu|Dust II|Mirage|Inferno|Nuke|Ancient|Anubis|Train|Vertigo|Overpass");
        for (int i = 0; i < (int)names.size(); i++)
        {
            Box row{b.x + 6, b.y + 6 + i * 37.f, b.w - 12, 36};
            int icon = c.N("maps", 1) & (1 << i) ? 0xf00c : 0xf067;
            if (!controls->Button(row, "map" + names[i], names[i], icon, Ink, c.N("map") == i)) continue;
            c.N("map") = i;
            c.N("maps") |= 1 << i;
            Close();
        }
    }
    else if (p.Type == Action && (p.sTitle == "Map" || p.sTitle == "Map Copy"))
    {
        auto prefix = "map" + p.sKey + "/";
        auto reset = [&] {
            std::erase_if(c.Numbers, [&](auto &e) { return e.first.starts_with(prefix); });
            std::erase_if(c.Text, [&](auto &e) { return e.first.starts_with(prefix); });
        };
        auto item = [&](int i, string label, int icon) {
            return controls->Button({b.x + 7, b.y + 8 + i * 39, b.w - 14, 39}, "map/" + label, label, icon, label == "Remove" ? Red : Ink);
        };
        if (item(0, "Copy", 0xf0c5))
        {
            MapCopy = {};
            sMapSource = p.sKey;
            for (auto &[key, value] : c.Numbers)
                if (key.starts_with(prefix)) MapCopy.N(key.substr(prefix.size())) = value;
            for (auto &[key, value] : c.Text)
                if (key.starts_with(prefix)) MapCopy.S(key.substr(prefix.size())) = value;
            Toast("Copied");
            Close();
        }
        else if (p.sTitle == "Map")
        {
            if (item(1, "Reset", 0xf2ea))
            {
                reset();
                Close();
            }
            else if (p.sKey != "0" && item(2, "Remove", 0xf2ed))
            {
                c.N("maps") &= ~(1 << std::stoi(p.sKey));
                c.N("map") = 0;
                Close();
            }
            else if (!sMapSource.empty() && sMapSource != p.sKey && item(p.sKey == "0" ? 2 : 3, "Paste", 0xf0ea))
            {
                reset();
                for (auto &[key, value] : MapCopy.Numbers)
                    c.N(prefix + key) = value;
                for (auto &[key, value] : MapCopy.Text)
                    c.S(prefix + key) = value;
                Close();
            }
        }
    }
    else if (p.Type == Action)
    {
        bool weapon = p.sTitle == "Weapon";
        if (controls->Button({b.x + 6, b.y + 7, b.w - 12, 37}, "act", "Duplicate", 0xf0c5))
        {
            if (weapon)
                c.S("weapon") = p.sKey;
            else
                c.Select(p.sKey);
            sEdit = p.sKey + " copy";
            bFocus = true;
            Open({NewPreset, {b.x, b.y + 45, 285, 131}, {}, "Duplicate", weapon ? "weapon" : "preset"});
        }
        if (controls->Button({b.x + 6, b.y + 48, b.w - 12, 37}, "del", "Remove", 0xf2ed, Red))
        {
            if (weapon && p.sKey != "Global")
            {
                auto &names = c.S("weaponNames");
                auto all = Split(names);
                names = "Global";
                for (auto &n : all)
                    if (n != "Global" && n != p.sKey) names += "|" + n;
                auto scoped = [&](const string &key) { return key.starts_with("0/" + p.sKey + "/") || key.starts_with("1/" + p.sKey + "/"); };
                vector<string> ids;
                for (auto &[id, v] : c.Text)
                    if (id.starts_with("@") && id.ends_with("/") && scoped(v)) ids.push_back(id);
                for (auto &id : ids)
                    Discard(id);
                std::erase_if(c.Numbers, [&](const auto &e) { return scoped(e.first); });
                if (c.S("weapon") == p.sKey) c.S("weapon") = "Global";
            }
            else if (!weapon && p.sKey != "default")
            {
                if (c.sPreset == p.sKey) c.Select("default");
                c.Presets.erase(p.sKey);
            }
            else
                Toast("Default entry is protected");
            Close();
        }
    }
}
