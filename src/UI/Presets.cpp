#include "UI/Language.h"
#include "UI/Menu.h"
#include "imgui_internal.h"
#include <cctype>
namespace Ui = ImGui;
namespace
{
constexpr const char *SortNames[] = {"Newest First", "Recently Modified", "Alphabetical"};
constexpr float PresetPitch = 52.5f;
bool Alphabetical(const string &left, const string &right)
{
    auto lower = [](unsigned char c) { return std::tolower(c); };
    return std::ranges::lexicographical_compare(left, right, {}, lower, lower);
}
} // namespace
float CMenu::ConfigHeight(const Popup &p) const
{
    auto count = std::ranges::count_if(pConfig->Presets, [&](auto &entry) { return Matches(entry.first, p.sFilter); });
    return 95.f + PresetPitch * clamp(int(count), 1, 9);
}
void CMenu::FinishRename(Popup &p, bool cancel)
{
    if (p.Type == Weapons) return FinishWeaponRename(p, cancel);
    if (p.Type != Presets || p.sKey.empty()) return;
    if (!cancel && p.sKey != p.Value.sLabel)
    {
        if (pConfig->Rename(p.sKey, p.Value.sLabel))
            pConfig->Flush();
        else
            Toast("Choose a unique, shorter name");
    }
    p.sKey.clear();
}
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
    if (p.Type == Info && p.sTitle == "Chat")
    {
        controls->Text(b.x + 18, b.y + 22, "Chat", White, 23, 0, pBold);
        controls->Text(b.x + 18, b.y + 50, "Offline · Local draft only", Muted, 19);
        Box draft{b.x + 14, b.y + 68, b.w - 28, 38};
        controls->Panel(draft, 9, Field);
        controls->Input(draft, "local-chat", p.sFilter, "Message");
        return;
    }
    if (p.Type == Info)
    {
        controls->Text(b.x + 18, b.y + 22, "Hexsync", White, 23, 0, pBold);
        controls->Text(b.x + 18, b.y + 50, "Offline   ·   DirectX 11", Ink, 20);
        controls->Text(b.x + 18, b.y + 85, "Ins / Delete     Show or hide", Muted, 19);
        return;
    }
    auto resetList = [&] { Scroll["presets"] = Motion["scrollpresets"] = 0; };
    auto create = [&](Popup &list, const string &source) {
        if (!c.AddPreset(source))
        {
            Toast("Preset limit reached");
            return;
        }
        list.sFilter.clear();
        resetList();
        c.Flush();
    };
    if (p.Type == Presets)
    {
        auto tool = [&](float x, float y, int glyph, const string &hint, Color color, const string &id, bool enabled = true) {
            Box hit{x - 15, y - 15, 30, 30};
            bool hover = controls->Hover(hit);
            if (hover)
            {
                sHint = hint;
                HintBox = hit;
            }
            float t = controls->Animate("preset/" + id, float(hover && enabled), 21);
            controls->Fill(hit, Alpha(Themed(Rgb(0xffffff, 19), Rgb(0x11378a, 19)), t), 8);
            auto tint = Mix(color, White, .6f * t);
            if (glyph == 0xf093)
            {
                auto at = [&](float dx, float dy) { return controls->Pos(x + dx, y + dy); };
                ImVec2 tip[]{at(-1, -8), at(1, -8), at(5, -4), at(5, -3), at(4, -2), at(-4, -2), at(-5, -3), at(-5, -4)};
                ImVec2 tray[]{at(-6, 1.5f), at(-6, 5.5f), at(-4.5f, 7), at(4.5f, 7), at(6, 5.5f), at(6, 1.5f)};
                pDraw->AddConvexPolyFilled(tip, IM_ARRAYSIZE(tip), Alpha(tint, fAlpha));
                controls->Fill({x - 2, y - 2, 4, 5}, tint, 1);
                pDraw->AddPolyline(tray, IM_ARRAYSIZE(tray), Alpha(tint, fAlpha), ImDrawFlags_None, 2 * fScale);
            }
            else
                controls->Icon(x, y, glyph, tint);
            return enabled && controls->Click(hit);
        };
        float top = b.y + 22, right = b.Right();
        auto normal = Themed(Rgb(0xaeafb2), Rgb(0x28282a));
        controls->Fill({b.x + 8, b.y + 7, 110, 30}, Themed(Rgb(0xffffff, 14), Rgb(0x11378a, 14)), 9);
        controls->Icon(b.x + 25, top + .5f, 0xf0c2, Accent, 16.5f);
        controls->Text(b.x + 44, top + 1, "PRESETS", Accent, 22.5f);
        const bool reset = controls->Click({b.x + 8, b.y + 7, 110, 30});
        if (tool(right - 82, top + 1, 0xf093, "Automatic Save", c.AutoSave() ? Alpha(Accent, .75f) : Muted, "autosave"))
            c.AutoSave(!c.AutoSave());
        auto deleted = c.Removed();
        bool available = !deleted.empty();
        if (tool(right - 54, top + 1, 0xf1f8, "Recently deleted", available ? Ink : Alpha(Dim, .8f), "trash", available))
            Open({Action, {fX, fY, 245, 15 + 39.f * std::min(8, int(deleted.size()))}, {}, "Trash"});
        controls->Dot(right - 48, top + 4, 6, Themed(Rgb(0x10121a), Rgb(0xe6e6ed)));
        controls->Icon(right - 48, top + 4, 0xf017, available ? Ink : Dim, 9);
        const bool add = tool(right - 22, top + 1, 0xf067, "Create", normal, "new");
        controls->Rule(b.x + 3, b.y + 44, b.w - 6);
        Box search{b.x + 8, b.y + 51, b.w - 51, 30};
        auto tint = Themed(Rgb(0x191b28, 200), Rgb(0xcfcfd1, 175));
        float focus = controls->Animate("preset-search", controls->Hover(search) ? 1.f : 0.f, 22);
        controls->Panel(search, 7, Mix(tint, Themed(Rgb(0x20212c), Rgb(0xe7e8ee)), .8f * focus));
        controls->Icon(search.x + 15, search.Cy(), 0xf002, Dim);
        if (controls->Input({search.x + 24, search.y, search.w - 48, 30}, "preset-filter", p.sFilter)) resetList();
        if (p.sFilter.empty()) controls->Text(search.x + 31, search.Cy() - .5f, "Search", Dim, 22.5f);
        // A focused input writes its final text back when the toolbar click deactivates it.
        if (reset || (!p.sFilter.empty() && tool(search.Right() - 14, search.Cy(), 0xf00d, "Clear", Muted, "clear")))
        {
            p.sFilter.clear();
            Ui::ClearActiveID();
            resetList();
        }
        if (add) create(p, {});
        int sort = clamp(c.Ui.N("sort"), 0, 2);
        if (tool(right - 23, search.Cy() - 1, 0xf884, "Sort", normal, "sort")) Open({Action, {fX, fY, 185, 133}, {}, "Sort"});
        controls->Rule(b.x + 3, b.y + 87, b.w - 6);
        vector<string> names;
        for (auto &[name, values] : c.Presets)
            if (Matches(name, p.sFilter)) names.push_back(name);
        if (sort == 2)
            std::ranges::stable_sort(names, Alphabetical);
        else
            std::ranges::stable_sort(names, std::greater<>{}, [&](auto &name) { return c.PresetOrder(name, sort == 1); });
        Box view{b.x + 5, b.y + 92, b.w - 12, b.h - 95};
        float y = view.y + 2 - controls->Scroller("presets", view, PresetPitch * names.size());
        if (names.empty()) controls->Text(view.Mid(), view.Cy(), "No results", Muted, 21, .5f);
        if (!names.empty() && names.size() <= 9)
            controls->Fill({right - 14, view.y + 14, 6, view.h - 35}, Themed(Rgb(0x31313a), Rgb(0xc0c1ca)), 3);
        controls->Clip(view);
        for (auto &name : names)
        {
            Box row{b.x + 8, y, b.w - 24, 46};
            y += PresetPitch;
            bool current = name == c.sPreset;
            if ((row.Bottom() <= view.y || row.y >= view.Bottom()) && p.sKey != name) continue;
            bool actions = iDepth + 1 < int(Stack.size()) && Stack[iDepth + 1].sTitle == "Preset" && Stack[iDepth + 1].sKey == name;
            float t = controls->Animate("preset-hover/" + name, float(controls->Hover(row) || actions), 23);
            float selected = controls->Animate("preset-select/" + name, float(current), 19, float(current));
            controls->Fill(row, Alpha(Themed(Rgb(0xffffff, 6), Rgb(0x162048, 6)), std::max(selected, t)), 10);
            controls->Border(row, 10, Mix(Alpha(Line, 1 + 2 * t), Alpha(Accent, .50f), selected));
            Color color = Mix(Muted, Ink, std::max(selected, t));
            Box label{row.x + 7, row.y + 6, row.w - 83, 34};
            bool start = p.sKey.empty() && controls->Click(label);
            if (start) p.Value.sLabel = p.sKey = name;
            if (p.sKey == name && bInput)
            {
                bool submit = controls->Input(label, "rename/" + name, p.Value.sLabel, "Name", start,
                                              ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue);
                bool cancel = Ui::IsKeyPressed(ImGuiKey_Escape, false);
                if (!start && (cancel || submit || Ui::IsItemDeactivated()))
                {
                    FinishRename(p, cancel);
                    bUsed = true;
                }
            }
            else
                controls->Literal(row.x + 15, row.Cy() - .5f, name, Mix(normal, White, std::max(selected, t)), 22.5f, 0, nullptr, label.w - 12);
            if (tool(row.Right() - 53, row.Cy() + 2, 0xf141, "Preset actions", color, "actions/" + name))
                Open({Action, {fX, fY, 160, 142}, {}, "Preset", name});
            if (tool(row.Right() - 23, row.Cy() + 2, current ? 0xf0c7 : 0xf0ed, current ? "Save" : "Load", color, "load/" + name))
            {
                if (current)
                {
                    c.Save(name);
                    c.Flush();
                    Toast(c.bFailed ? "Save failed" : "Preset saved");
                }
                else if (c.Select(name))
                {
                    ForgetKeys();
                    c.Flush();
                    Close();
                }
                else
                    Toast("Could not save settings");
            }
        }
        controls->EndClip();
    }
    else if (p.Type == Action && p.sTitle == "Sort")
    {
        int &sort = c.Ui.N("sort");
        for (int i = 0; i < 3; ++i)
        {
            Box row{b.x + 8, b.y + 9 + i * 39.f, b.w - 16, 39};
            Color color = i == sort || controls->Hover(row) ? White : Ink;
            if (controls->Button(row, "presets/sort/" + to_string(i), SortNames[i], 0, color))
            {
                sort = i;
                resetList();
                c.Flush();
                Close();
            }
        }
    }
    else if (p.Type == Action && p.sTitle == "Trash")
    {
        auto names = c.Removed();
        Box view = b.In(7);
        float y = view.y - controls->Scroller("preset-trash", view, 39.f * names.size());
        controls->Clip(view);
        for (auto &name : names)
        {
            Box row{view.x, y, view.w - 9, 39};
            if (controls->Button(row, "restore/" + name))
            {
                if (c.Restore(name))
                {
                    c.Flush();
                    Toast("Restored");
                }
                else
                    Toast("Choose a unique, shorter name");
                Close();
            }
            controls->Literal(row.x + 10, row.Cy(), name, Ink, 21, 0, nullptr, row.w - 46);
            controls->Icon(row.Right() - 18, row.Cy(), 0xf2ea, Muted);
            y += 39;
        }
        controls->EndClip();
    }
    else if (p.Type == Action && p.sTitle == "Preset")
    {
        auto action = [&](float y, const string &label, int icon, Color color) {
            Box row{b.x + 7, b.y + y - 19, b.w - 14, 38};
            bool hover = controls->Hover(row);
            bool clicked = controls->Button(row, "preset-action/" + label);
            if (hover && color == Ink) color = White;
            controls->Icon(b.x + 36, row.Cy(), icon, color);
            controls->Text(b.x + 64, row.Cy(), label, color, 22.5f);
            return clicked;
        };
        controls->Rule(b.x + 3, b.y + 91, b.w - 6);
        if (action(29, "Share", 0xf064, Ink))
        {
            auto data = c.Export(p.sKey);
            if (!data.empty())
            {
                Ui::SetClipboardText(data.c_str());
                Toast("Preset copied");
            }
            Close();
        }
        else if (action(68, "Duplicate", 0xf0c5, Ink))
        {
            create(Stack[iDepth - 1], p.sKey);
            Close();
        }
        else if (action(116, "Delete", 0xf2ed, Red))
        {
            bool current = c.sPreset == p.sKey;
            if (c.Remove(p.sKey))
            {
                if (current) ForgetKeys();
                c.Flush();
            }
            else
                Toast("Keep at least one preset");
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
}
