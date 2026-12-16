#include "UI/Menu.h"
namespace Ui = ImGui;
static vector<string> Keys(CConfig &c, const string &target = "")
{
    vector<string> result;
    for (auto &[key, name] : c.Text)
        if (key.starts_with("@") && key.ends_with("/") && !name.empty() && (target.empty() || target == name)) result.push_back(key);
    return result;
}
static Setting Bound(CConfig &cfg, const string &id)
{
    Setting s{cfg.S(id),         cfg.S(id + "name"), Kind(clamp(cfg.N(id + "type"), 0, 5)), cfg.N(id + "default"),
              cfg.N(id + "max"), cfg.S(id + "unit"), Split(cfg.S(id + "choices"))};
    if ((s.Type == Single || s.Type == Multi) && s.Choices.empty()) s = Toggle(s.sLabel);
    return s;
}
int CMenu::Effective(const string &key, int initial)
{
    if (auto it = Active.find(key); it != Active.end()) return it->second;
    return pConfig->N(key, initial);
}
void CMenu::ReleaseKeys()
{
    Active.clear();
    Winners.clear();
}
void CMenu::ForgetKeys()
{
    ReleaseKeys();
    Toggled.clear();
    sCapture.clear();
}
void CMenu::ResetTarget(const string &key)
{
    for (auto &other : Keys(*pConfig, key))
        Toggled.erase(other);
    Active.erase(key);
    Winners.erase(key);
}
void CMenu::Discard(const string &id)
{
    auto &c = *pConfig;
    if (id.empty() || id[0] != '@') return;
    if (sCapture == id) sCapture.clear();
    Toggled.erase(id);
    auto k = c.S(id);
    if (Winners.contains(k) && Winners.at(k) == id)
    {
        Active.erase(k);
        Winners.erase(k);
    }
    std::erase_if(c.Numbers, [&](auto &e) { return e.first.starts_with(id); });
    std::erase_if(c.Text, [&](auto &e) { return e.first.starts_with(id); });
}
void CMenu::CancelBlank()
{
    for (auto &id : Keys(*pConfig))
        if (!pConfig->N(id + "key")) Discard(id);
}
void CMenu::Hotkeys()
{
    auto &c = *pConfig;
    ReleaseKeys();
    bool capture = !sCapture.empty();
    if (capture)
    {
        if (Ui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            bool blank = !c.N(sCapture + "key");
            sCapture.clear();
            bUsed = true;
            if (blank && !Stack.empty() && Stack.back().Type == Bind) Close();
        }
        else
            for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; k++)
            {
                if (k == ImGuiKey_Insert || k == ImGuiKey_Delete || k == ImGuiKey_MouseLeft || k == ImGuiKey_MouseRight) continue;
                if (Ui::IsKeyPressed((ImGuiKey)k, false))
                {
                    c.N(sCapture + "key") = k;
                    Toggled.erase(sCapture);
                    sCapture.clear();
                    bUsed = true;
                    break;
                }
            }
    }
    auto keys = Keys(c);
    auto relevant = [&](const string &target) {
        if (target.starts_with("0/") || target.starts_with("1/")) return target.substr(2).starts_with(c.S("weapon", "Global") + "/");
        if (target.starts_with("2/")) return target.starts_with("2/" + to_string(c.Ui.N("side")) + "/");
        if (target.starts_with("loadout/")) return target.starts_with(SlotKey());
        if (target.starts_with("map")) return target.starts_with("map" + to_string(c.N("map")) + "/");
        return true;
    };
    for (int pass = 0; pass < 2; pass++)
        for (auto &id : keys)
        {
            int code = c.N(id + "key");
            if (code < ImGuiKey_NamedKey_BEGIN || code >= ImGuiKey_NamedKey_END) continue;
            auto &target = c.S(id);
            if (!relevant(target)) continue;
            auto key = ImGuiKey(code);
            bool hold = c.N(id + "mode") != 0;
            if (pass != int(hold)) continue;
            if (!capture && !hold && Ui::IsKeyPressed(key, false))
            {
                if (Toggled.contains(id))
                    Toggled.erase(id);
                else
                {
                    for (auto &other : keys)
                        if (c.S(other) == target) Toggled.erase(other);
                    Toggled.insert(id);
                }
            }
            if (hold ? (!capture && Ui::IsKeyDown(key)) : Toggled.contains(id))
            {
                Active[target] = c.N(id + "value");
                Winners[target] = id;
            }
        }
}
void CMenu::Indicators()
{
    auto controls = CItems::Mark();
    const string win = "3//MISCELLANEOUS/Windows/";
    int size = UiValue("$Windows Scale", 3);
    float z = size ? clamp((size + 2) * .2f, .62f, 1.48f) : 1;
    WindowsPreview(z);
    if (!Effective(win + "Hotkeys", 1)) return;
    string hk = win + "Hotkeys/";
    bool invert = Effective(hk + "Style") != 0, align = Effective(hk + "Right-Aligned") != 0;
    bool dynamic = Effective(hk + "Dynamic Header", 1) != 0;
    bool title = Effective(hk + "Header", 1) != 0, show = Effective(hk + "Show Value", 1) != 0;
    bool key = Effective(hk + "Show Key") != 0;
    float alpha = Effective(hk + "Opacity", 90) * .01f;
    float rounding = Effective(hk + "Appearance/Roundness", 10);
    Color bg = Effective(hk + "Appearance/Background", 1) ? Alpha(Effective(hk + "Appearance/Background.rgb", Rgb(0x121321)), alpha) : 0;
    Color marker = Effective(hk + "Appearance/Accent", 1) ? Effective(hk + "Appearance/Accent.rgb", Rgb(0xa0adff)) : Accent;
    vector<string> shown;
    for (auto &[target, id] : Winners)
        if (pConfig->N(id + "visible")) shown.push_back(id);
    if (shown.empty() && dynamic) return;
    Box h{15, 477 + 88 * fNav, 182, title ? 31 * z : 0};
    if (title)
    {
        controls->Fill(h, Light ? Rgb(0xffffff, 169) : bg, rounding);
        controls->Icon(align ? h.Right() - 18 : h.x + 18, h.Cy(), 0xf0ca, marker);
        controls->Text(align ? h.Right() - 37 : h.x + 37, h.Cy(), "Hotkeys", Ink, 20 * z, align ? 1.f : 0.f, pBold);
        controls->Text(align ? h.x + 13 : h.Right() - 13, h.Cy(), to_string(shown.size()), Muted, 18, align ? 0.f : 1.f);
        if (controls->Click(h)) Open({Bindings, {8, 12, 984, 742}});
    }
    Box view{14, h.Bottom() + 4, 191, 687 - h.Bottom()};
    float y = view.y + 15 * z - controls->Scroller("indicators", view, shown.size() * 30.f * z);
    controls->Clip(view);
    for (auto &id : shown)
    {
        auto s = Bound(*pConfig, id);
        Box r{16, y - 13 * z, 179, 27 * z};
        Color surface = Light ? Rgb(0xffffff, int(155 * alpha)) : bg;
        Color text = Light ? Ink : Rgb(0xd4d4d9);
        float status = invert ? r.Right() - 46 : r.x;
        Box name{show && !invert ? 66.f : 16.f, r.y, show ? 129.f : 179.f, r.h};
        if (show) controls->Fill({status, r.y, 46, r.h}, surface, rounding);
        controls->Fill(name, surface, rounding);
        if (show)
        {
            if (s.Type == Switch)
                controls->Icon(status + 23, y, Active[s.sKey] ? 0xf205 : 0xf204, text, 15 * z);
            else if (s.Type == Swatch)
                controls->Fill({status + 9, y - 7, 28, 14}, Active[s.sKey], 6);
            else
                controls->Text(status + 23, y, controls->Display(s, Active[s.sKey]), text, 15 * z, .5f, nullptr, 44);
        }
        string label = s.sLabel;
        if (s.sKey.starts_with("2/0/")) label = "E · " + label;
        if (s.sKey.starts_with("2/1/")) label = "T · " + label;
        if (key) label = string(Ui::GetKeyName(ImGuiKey(pConfig->N(id + "key")))) + "  " + label;
        controls->Text(align ? name.Right() - 10 : name.x + 10, y, label, text, 18 * z, align ? 1.f : 0.f, nullptr, name.w - 16);
        if (controls->Hover(r))
        {
            sHint = string(Ui::GetKeyName(ImGuiKey(pConfig->N(id + "key")))) + "  ·  " + s.sKey;
            HintBox = r;
        }
        if (controls->Click(r)) BindEditor(s, id);
        y += 30 * z;
    }
    controls->EndClip();
}
void CMenu::RightClick(Box r, const Setting &s)
{
    auto controls = CItems::Mark();
    if (s.sKey.starts_with("@") || s.Type == Arrow || !controls->Click(r, 1)) return;
    int count = (int)Keys(*pConfig, s.sKey).size();
    Open({Context, {fX, fY, 180, 142 + std::min(8, count) * 36.f}, s, s.sLabel, s.sKey});
}
void CMenu::BindEditor(Setting s, string id)
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    if (id.empty())
    {
        id = "@" + to_string(++c.N("serial")) + "/";
        c.S(id) = s.sKey;
        c.S(id + "name") = s.sLabel;
        c.N(id + "value") = s.Type == Switch ? !controls->Value(s) : controls->Value(s);
        c.N(id + "type") = s.Type;
        c.N(id + "max") = s.iMax;
        c.N(id + "default") = s.iDefault;
        c.S(id + "unit") = s.sUnit;
        string items;
        for (auto &label : s.Choices)
            items += (items.empty() ? "" : "|") + label;
        c.S(id + "choices") = items;
    }
    Open({Bind, {fX + 8, fY - 60, 306, 228}, s, s.sLabel, id});
}
void CMenu::HotkeyPane(Popup &p)
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    Box b = p.Bounds;
    auto keyButton = [&](Box r, const string &id) {
        int key = c.N(id + "key");
        bool capturing = sCapture == id;
        controls->Fill(r, Field, 7);
        string label = key >= ImGuiKey_NamedKey_BEGIN && key < ImGuiKey_NamedKey_END ? Ui::GetKeyName((ImGuiKey)key) : "-";
        controls->Text(r.Mid(), r.Cy(), capturing ? "..." : label, capturing ? Accent : Ink, 20, .5f, nullptr, r.w - 6);
        if (controls->Click(r)) sCapture = capturing ? "" : id;
    };

    if (p.Type == Context)
    {
        auto keys = Keys(c, p.sKey);
        p.Bounds.h = 142 + 36.f * std::min(8, (int)keys.size());
        p.Bounds.y = std::min((bLargeWindow ? fCanvasHeight : PopupLimit.y) - 7 - p.Bounds.h, p.Bounds.y);
        if (controls->Button({b.x + 12, b.y + 9, 158, 39}, "all", "All Hotkeys", 0xf0ca)) Open({Bindings, {8, 12, 984, 742}});
        if (controls->Button({b.x + 12, b.y + 49, 158, 39}, "new", "New Hotkey", 0xf055)) BindEditor(p.Value, "");
        Box view{b.x + 8, b.y + 89, 165, p.Bounds.h - 142};
        float y = view.y - controls->Scroller("context", view, keys.size() * 36.f);
        controls->Clip(view);
        for (auto &key : keys)
        {
            int code = c.N(key + "key");
            string name = code >= ImGuiKey_NamedKey_BEGIN && code < ImGuiKey_NamedKey_END ? Ui::GetKeyName((ImGuiKey)code) : "-";
            if (controls->Button({b.x + 12, y, 158, 35}, "edit" + key, name + "   " + (c.N(key + "mode") ? "Hold" : "Toggle"), 0xf11c, Accent))
                BindEditor(p.Value, key);
            y += 36;
        }
        controls->EndClip();
        y = view.Bottom();
        controls->Rule(b.x + 16, y, b.w - 32);
        if (controls->Button({b.x + 12, y + 6, 158, 38}, "reset", "Reset", 0xf2ea, Red))
        {
            controls->Base(p.Value) = p.Value.iDefault;
            ResetTarget(p.Value.sKey);
            Close();
        }
    }
    else if (p.Type == Bind)
    {
        auto id = p.sKey;
        float x = b.x + 36, y = b.y + 28;
        auto label = [&](float cy, int glyph, const string &s) {
            controls->Icon(x, cy, glyph, Ink, 16);
            controls->Text(x + 28, cy, s, Ink, 21, 0, nullptr, 115);
        };
        label(y, 0xf11c, "Key");
        keyButton({b.Right() - 100, y - 15, 76, 30}, id);
        label(y + 39, 0xf11c, "Mode");
        int &mode = c.N(id + "mode");
        float m = controls->Animate("km" + id, (float)mode, 21, (float)mode);
        if (controls->Button({b.Right() - 166, y + 24, 103 - 60 * m, 31}, id + "toggle", mode ? "" : "Toggle", 0xf205, Ink, !mode))
        {
            mode = 0;
            Toggled.erase(id);
        }
        if (controls->Button({b.Right() - 61 - 60 * m, y + 24, 39 + 60 * m, 31}, id + "hold", mode ? "Hold" : "", 0xf11c, Ink, mode != 0))
        {
            mode = 1;
            Toggled.erase(id);
        }
        controls->Rule(b.x + 15, y + 62, b.w - 30);
        auto s = p.Value;
        s.sKey = id + "value";
        if (s.Type == Swatch && s.sLabel == "Log Events") s.sLabel = "Damage Dealt";
        s.bMore = false;
        s.iIcon = 0xf0c1;
        s.iColor = 0;
        controls->Row({b.x + 4, y + 66, b.w - 8, 40}, s, true);
        auto visible = Toggle("Visible");
        visible.sKey = id + "visible";
        visible.iIcon = 0xf06e;
        controls->Row({b.x + 4, y + 106, b.w - 8, 40}, visible, true);
        if (controls->Hover({b.x + 4, y + 106, b.w - 8, 40}))
        {
            HintBox = b;
            sHint = "Display in Hotkey List";
        }
        controls->Rule(b.x + 15, b.y + 179, b.w - 30);
        if (controls->Button({b.x + 16, b.y + 184, b.w - 32, 37}, id + "del", "Delete", 0xf2ed, Red))
        {
            Discard(id);
            Close();
        }
    }
    else
    {
        controls->Text(b.Mid(), b.y + 24, "All Hotkeys", White, 23, .5f, pBold);
        if (controls->Tool(b.Right() - 26, b.y + 25, 0xf00d, "Close")) Close();
        std::map<string, vector<string>> groups;
        for (auto &id : Keys(c))
        {
            auto k = c.S(id);
            auto group = k.substr(0, k.find_last_of('/'));
            groups[group].push_back(id);
        }
        if (groups.empty()) controls->Text(b.Mid(), b.Cy(), "Right-click a setting to add a hotkey", Muted, 22, .5f);
        Box view = b.In(12);
        view.y += 38;
        view.h -= 38;
        float total = 0;
        for (auto &[_, ids] : groups)
            total += 82 + ids.size() * 32;
        float y = view.y - controls->Scroller("allkeys", view, total);
        controls->Clip(view);
        for (auto &[group, ids] : groups)
        {
            string title;
            for (auto &part : Split(group, '/'))
            {
                static constexpr const char *sections[] = {"AIMBOT  >  Rage", "AIMBOT  >  Legit", "Visuals  >  Players", "Visuals  >  World",
                                                           "Inventory",       "Miscellaneous",    "Extensions"};
                if (title.empty() && part.size() == 1 && part[0] >= '0' && part[0] <= '6') part = sections[part[0] - '0'];
                if (title == "Visuals  >  Players") part = part == "1" ? "Teammates" : "Enemies";
                title += (title.empty() ? "" : "   >   ") + part;
            }
            controls->Text(view.x + 18, y + 11, title, Muted, 16);
            y += 27;
            controls->Panel({view.x, y, view.w - 12, 42.f + ids.size() * 32});
            int j = 0;
            for (auto &name : Split("Feature|Key|Mode|Visibility|New Value"))
                controls->Text(view.x + 98 + 181.f * j++, y + 18, name, White, 20, .5f);
            y += 32;
            for (auto &id : ids)
            {
                Setting s = Bound(c, id);
                if (controls->Button({view.x + 6, y, 183, 30}, id + "feature", s.sLabel)) BindEditor(s, id);
                keyButton({view.x + 190, y, 177, 30}, id);
                auto mode = Choice("Mode", "Toggle|Hold");
                mode.sKey = id + "mode";
                controls->Drop({view.x + 370, y, 177, 30}, mode);
                if (c.N(id + "mode")) Toggled.erase(id);
                auto visible = Choice("Visibility", "Hidden|Visible");
                visible.sKey = id + "visible";
                controls->Drop({view.x + 551, y, 177, 30}, visible);
                Box r{view.x + 732, y, 177, 30};
                s.sKey = id + "value";
                if (s.Type == Switch)
                {
                    s.Type = Single;
                    s.Choices = {"Off", "On"};
                }
                if (s.Type == Slider)
                    controls->Bar(r, s, false);
                else if (s.Type == Swatch)
                    controls->SwatchAt({r.Mid() - 10, y + 5, 20, 20}, s);
                else
                    controls->Drop(r, s);
                if (controls->Button({view.x + 910, y, 34, 30}, id + "remove", "", 0xf2ed, Muted)) Discard(id);
                y += 32;
            }
            y += 23;
        }
        controls->EndClip();
    }
}
