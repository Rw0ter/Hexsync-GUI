#include "UI/Language.h"
#include "UI/Menu.h"
#include "UI/Bindings/BindingStore.h"
#include <charconv>
namespace Ui = ImGui;
#include "UI/HotkeyIcons.inl"
#include "UI/HudTransitions.h"
// Key names are display-only. Settings keep the original ImGui key codes.
static string HotkeyName(int code)
{
    switch (code)
    {
    case ImGuiKey_CapsLock: return "Caps";
    case ImGuiKey_NumLock: return "Num";
    case ImGuiKey_ScrollLock: return "Scroll";
    case ImGuiKey_LeftShift: return "LShift";
    case ImGuiKey_RightShift: return "RShift";
    case ImGuiKey_LeftCtrl: return "LCtrl";
    case ImGuiKey_RightCtrl: return "RCtrl";
    case ImGuiKey_LeftAlt: return "LAlt";
    case ImGuiKey_RightAlt: return "RAlt";
    case ImGuiKey_MouseLeft: return "Mouse 1";
    case ImGuiKey_MouseRight: return "Mouse 2";
    case ImGuiKey_MouseMiddle: return "Mouse 3";
    case ImGuiKey_MouseX1: return "Mouse 4";
    case ImGuiKey_MouseX2: return "Mouse 5";
    default: return code >= ImGuiKey_NamedKey_BEGIN && code < ImGuiKey_NamedKey_END ? Ui::GetKeyName(ImGuiKey(code)) : "-";
    }
}
static string HotkeyLabel(CConfig &cfg, const string &id, bool chinese)
{
    if (!cfg.N(id + "key")) return chinese ? Localized("Unbound") : "Unbound";
    string mode = cfg.N(id + "mode") ? "Hold" : "Toggle";
    return (chinese ? Localized(mode) : mode) + " \"" + HotkeyName(cfg.N(id + "key")) + "\"";
}
static vector<string> Keys(CConfig &c, const string &target = "", int item = 0)
{
    // The empty target is the complete binding set. A target filter keeps the
    // historic item=0 behavior used by whole-setting reset paths.
    return BindingStore(c).Keys(target, target.empty() ? std::nullopt : std::optional<int>(item));
}
static Setting Bound(CConfig &cfg, const string &id)
{
    Setting s{cfg.S(id),         cfg.S(id + "name"), Kind(clamp(cfg.N(id + "type"), 0, 5)), cfg.N(id + "default"),
              cfg.N(id + "max"), cfg.S(id + "unit"), Split(cfg.S(id + "choices"))};
    s.iItemMask = cfg.Number(id + "item");
    if (s.Type == Slider)
    {
        // Legacy shortcuts stored only the upper end of each symmetric range.
        constexpr string_view axes[] = {"X", "Y", "Z", "Offset X", "Offset Y", "Offset Z", "Pitch", "Yaw", "Roll"};
        if (auto minimum = cfg.Numbers.find(id + "min"); minimum != cfg.Numbers.end())
            s.iMin = minimum->second;
        else if (s.sKey.ends_with("/EFFECTS/Vignette/Strength") ||
                 (s.sKey.starts_with("3//VIEW/Viewmodel Options/") && std::ranges::find(axes, s.sLabel) != std::end(axes)))
            s.iMin = -s.iMax;
    }
    if ((s.Type == Single || s.Type == Multi) && s.Choices.empty()) s = Toggle(s.sLabel);
    return s;
}
int CMenu::Effective(const string &key, int initial)
{
    auto it = Active.find(key);
    return ApplyItems(key, it != Active.end() ? it->second : pConfig->Number(key, initial));
}
void CMenu::ReleaseKeys()
{
    Active.clear();
    Winners.clear();
    ItemWinners.clear();
}
void CMenu::ForgetKeys()
{
    ReleaseKeys();
    Toggled.clear();
    sCapture.clear();
}
void CMenu::ResetTarget(const string &key, int item)
{
    for (auto &other : Keys(*pConfig, key, item))
        Toggled.erase(other);
    if (item)
    {
        auto it = ItemWinners.find(key);
        if (it != ItemWinners.end() && it->second.erase(item) && it->second.empty()) ItemWinners.erase(it);
        return;
    }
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
    if (auto it = ItemWinners.find(k); it != ItemWinners.end())
    {
        std::erase_if(it->second, [&](const auto &entry) { return entry.second == id; });
        if (it->second.empty()) ItemWinners.erase(it);
    }
    if (Winners.contains(k) && Winners.at(k) == id)
    {
        Active.erase(k);
        Winners.erase(k);
    }
    std::erase_if(c.Numbers, [&](auto &e) { return e.first.starts_with(id); });
    std::erase_if(c.Text, [&](auto &e) { return e.first.starts_with(id); });
}
void CMenu::Hotkeys()
{
    auto &c = *pConfig;
    ReleaseKeys();
    // Right-click on the Key row clears just this key, even during capture.
    // Elsewhere in the editor the same button is a valid Mouse 2 binding.
    bool unbound = false;
    if (!Stack.empty() && Stack.back().Type == Bind && Ui::IsMouseClicked(1))
    {
        const auto &editor = Stack.back();
        const auto &b = editor.Bounds;
        if (Box{b.x + 8, b.y + 8.5f, b.w - 16, 39}.Has(fX, fY))
        {
            c.N(editor.sKey + "key") = 0;
            Toggled.erase(editor.sKey);
            sCapture.clear();
            bUsed = unbound = true;
        }
    }
    bool capture = unbound || !sCapture.empty();
    if (!sCapture.empty())
    {
        if (Ui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            sCapture.clear();
            bUsed = true;
        }
        else
            for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; k++)
            {
                if (k == ImGuiKey_Insert || k == ImGuiKey_Delete) continue;
                const bool mouse = k == ImGuiKey_MouseLeft || k == ImGuiKey_MouseRight;
                if (mouse && !sCapture.starts_with('@')) continue;
                if (Ui::IsKeyPressed((ImGuiKey)k, false))
                {
                    c.N(sCapture + "key") = k;
                    Toggled.erase(sCapture);
                    sCapture.clear();
                    // An outside mouse binding also dismisses the editor. Consume the click
                    // inside the editor so capturing a button never changes the hovered control.
                    bUsed = !mouse || Stack.empty() || Stack.back().Bounds.Has(fX, fY);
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
            const int item = c.Number(id + "item");
            if (item < 0 || (item && (item & (item - 1)))) continue;
            if (!capture && !hold && Ui::IsKeyPressed(key, false))
            {
                if (Toggled.contains(id))
                    Toggled.erase(id);
                else
                {
                    for (auto &other : keys)
                        if (c.S(other) == target && c.Number(other + "item") == item) Toggled.erase(other);
                    Toggled.insert(id);
                }
            }
            if (hold ? (!capture && Ui::IsKeyDown(key)) : Toggled.contains(id))
            {
                if (item)
                {
                    ItemWinners[target][item] = id;
                    continue;
                }
                Active[target] = c.N(id + "value");
                Winners[target] = id;
            }
        }
}
struct CMenu::HotkeyHud
{
    struct Row
    {
        string id, label, value;
        Setting setting;
        int active = 0;
        bool present = false;
        double highlightUntil = 0;
        Hud::Transition visibility;
        Hud::Pose pose{};
        Hud::Scalar labelSize, statusSize, toggle, highlight;
        Hud::ColorTrack statusColor;
        float statusWidth = 0, width = 0, offset = 0;
    };
    string preset;
    std::map<string, Row> rows;
    Hud::Scalar headerSize, headerAlpha, valueAlpha;
    Hud::ColorTrack background, accent;
    ImVec2 dragSize{};

    Box Position(CMenu &menu, Box bounds, bool rightAligned)
    {
        auto &ui = menu.pConfig->Ui;
        const float scale = menu.fScale;
        const bool moving = menu.bInput && menu.sDrag == "hud/hotkeys" && Ui::IsMouseDragging(0, 1.f) && Ui::IsMousePosValid();
        // HudPosition stores a fraction of the travel available at drag time.
        // Reconstruct that original rectangle in pixels, then grow away from
        // the aligned edge. The legacy x/y fractions still pin all four edges.
        if (dragSize.x == 0)
        {
            auto saved = [&](const char *key, float length) {
                auto it = ui.Numbers.find(key);
                return it == ui.Numbers.end() || it->second <= 0 ? length * scale : it->second * .001f;
            };
            dragSize = {saved("hud/hotkeys/w", bounds.w), saved("hud/hotkeys/h", bounds.h)};
        }
        auto delta = [&](const char *key, float viewport, float length, float original, bool trailing) {
            auto it = ui.Numbers.find(key);
            if (moving || it == ui.Numbers.end() || it->second <= 0 || it->second >= 100000) return 0.f;
            const float fraction = it->second * .00001f;
            const float limit = std::max(0.f, viewport - length);
            const float initial = roundf(fraction * (viewport * scale - original)) / scale;
            const float target = initial + (trailing ? original / scale - length : 0.f);
            return clamp(target, 0.f, limit) - clamp(roundf(fraction * limit * scale) / scale, 0.f, limit);
        };
        const float dx = delta("hud/hotkeys/x", menu.PopupLimit.x, bounds.w, dragSize.x, rightAligned);
        const float dy = delta("hud/hotkeys/y", menu.PopupLimit.y, bounds.h, dragSize.y, false);
        // Apply the same translation to ImGui hit testing and logical input.
        const auto origin = menu.Origin;
        const float mouseX = menu.fX, mouseY = menu.fY;
        menu.Origin = {origin.x + dx, origin.y + dy};
        menu.fX -= dx;
        menu.fY -= dy;
        auto panel = menu.HudPosition("hotkeys", bounds);
        menu.Origin = origin;
        menu.fX = mouseX;
        menu.fY = mouseY;
        panel.x += dx;
        panel.y += dy;
        if (moving)
        {
            // An overflowing list has no vertical travel. As with HudPosition,
            // retain its previous vertical anchor for when it fits again.
            if (bounds.w < menu.PopupLimit.x)
            {
                dragSize.x = bounds.w * scale;
                ui.N("hud/hotkeys/w") = int(roundf(dragSize.x * 1000));
            }
            if (bounds.h < menu.PopupLimit.y)
            {
                dragSize.y = bounds.h * scale;
                ui.N("hud/hotkeys/h") = int(roundf(dragSize.y * 1000));
            }
        }
        return panel;
    }
};

void CMenu::Indicators()
{
    const string win = "3//MISCELLANEOUS/Windows/";
    // Explicit Windows Scale values are independent of the menu's scale.
    int size = clamp(UiValue("$Windows Scale", 2), 0, 5);
    float z = (size + 3) * .2f / fScale;
    // Keep the default windows in the space around a centered menu on smaller clients.
    if (size == 2)
    {
        float fit = std::min((PopupLimit.x - 1000) / 308, (PopupLimit.y - 766) / 92);
        z = std::min(z, std::max(.75f, fit));
    }
    WindowsPreview(z);
    if (!Effective(win + "Hotkeys", 1))
    {
        pHotkeyHud.reset();
        return;
    }
    const double now = Ui::GetTime();
    const bool firstFrame = !pHotkeyHud || pHotkeyHud->preset != pConfig->sPreset;
    if (firstFrame)
    {
        Scroll["indicators"] = Motion["scrollindicators"] = 0;
        pHotkeyHud = std::make_shared<HotkeyHud>();
        pHotkeyHud->preset = pConfig->sPreset;
    }
    auto &hud = *pHotkeyHud;

    const string hk = win + "Hotkeys/";
    bool invert = Effective(hk + "Style") != 0, align = Effective(hk + "Right-Aligned") != 0;
    bool dynamic = Effective(hk + "Dynamic Header", 1) != 0;
    bool title = Effective(hk + "Header", 1) != 0, show = Effective(hk + "Show Value", 1) != 0;
    const float valueAlpha = hud.valueAlpha.Update(show ? 1.f : 0.f, now);
    bool key = Effective(hk + "Show Key") != 0;
    float alpha = clamp(Effective(hk + "Opacity", 90), 0, 100) * .01f;
    float rounding = clamp(Effective(hk + "Appearance/Roundness", 16), 0, 17) * z;
    Color bg = Effective(hk + "Appearance/Background", 1) ? Effective(hk + "Appearance/Background.rgb", Rgb(0x090a0e)) : 0;
    const string tintKey = hk + "Appearance/Accent.rgb";
    bool custom = Effective(hk + "Appearance/Accent", 1) && (Active.contains(tintKey) || pConfig->Numbers.contains(tintKey));
    // The theme already interpolates Accent. Track only an explicit local override.
    Color marker = hud.accent.Update(custom ? Color(Effective(tintKey)) : Accent, now, custom ? .15f : 0.f);
    bg = hud.background.Update(bg, now);

    // Keep the last rendered data until exit completes. A new winning binding for
    // the same setting changes the existing row instead of creating a duplicate.
    for (auto &[_, row] : hud.rows)
        row.present = false;
    auto put = [&](const string &target, const string &id, string label, string value, Setting setting, int active) {
        auto [it, fresh] = hud.rows.try_emplace(target);
        auto &row = it->second;
        if (!fresh && row.active != active) row.highlightUntil = now + .10;
        row.id = id;
        row.label = std::move(label);
        row.value = std::move(value);
        row.setting = std::move(setting);
        row.active = active;
        row.present = true;
    };
    auto showBinding = [&](const string &target, const string &id, int active) {
        if (!pConfig->Number(id + "visible")) return;
        auto s = Bound(*pConfig, id);
        string label = UiValue("$Language") ? Localized(s.sLabel) : s.sLabel == "Min Damage" ? "min damage" : s.sLabel;
        if (target.starts_with("2/0/")) label = "E · " + label;
        if (target.starts_with("2/1/")) label = "T · " + label;
        if (key) label = HotkeyName(pConfig->N(id + "key")) + "  " + label;
        string value = s.Type != Switch && s.Type != Swatch ? Items.Display(s, active) : "";
        const string rowKey = s.iItemMask ? target + "/#" + to_string(s.iItemMask) : target;
        put(rowKey, id, std::move(label), std::move(value), std::move(s), active);
    };
    for (const auto &[target, id] : Winners)
        showBinding(target, id, Active.at(target));
    for (const auto &[target, items] : ItemWinners)
        for (const auto &[bit, id] : items)
            showBinding(target, id, pConfig->Number(id + "value"));
    // A fresh offline profile previews the layout without creating a real binding.
    if (PreviewHotkey())
    {
        auto target = "0/" + pConfig->S("weapon", "Global") + "/SELECTION/Min Damage";
        const auto value = Effective(target, 10);
        put(target, "", UiValue("$Language") ? Localized("Min Damage") : "min damage", to_string(value), Range("Min Damage", 10, 100), value);
    }
    // A short slide keeps leading digits legible inside the aligned clip.
    const Hud::Style style{firstFrame ? 0.f : .18f, .14f, .96f, align ? 10.f : -10.f, -3.f};
    float desired = 117 * z, extent = 0;
    bool any = false;
    for (auto &[_, row] : hud.rows)
    {
        row.pose = row.visibility.Update(row.present, now, style);
        row.offset = extent;
        extent += row.pose.alpha * 34 * z;
        bool number = row.value.find_first_not_of("0123456789") == string::npos;
        float textWidth = number ? 10 * z * float(row.value.size()) : Items.Width(row.value, 20 * z);
        float status = row.value.empty() ? 35 * z : clamp(textWidth + 14 * z, 24 * z, 128 * z);
        float labelWidth = std::min(220 * z, Items.Width(row.label, 20 * z) + 17 * z);
        row.statusWidth = row.statusSize.Update(status / z, now) * z;
        row.width = row.labelSize.Update(labelWidth / z, now) * z + valueAlpha * (row.statusWidth + 6 * z);
        if (row.present)
        {
            any = true;
            desired = std::max(desired, labelWidth + (show ? status + 6 * z : 0));
        }
    }
    std::erase_if(hud.rows, [&](auto &item) { return item.second.visibility.Finished(now); });
    float width = hud.headerSize.Update(desired / z, now) * z;
    float header = hud.headerAlpha.Update(title && (any || !dynamic || !bHidden) ? 1.f : 0.f, now, .14f);
    float expansion = std::min(1.f, extent / (34 * z));
    float top = title ? (34 + 7 * expansion) * z : 0;
    float total = extent - 6 * z * expansion;
    float height = std::min(total, std::max(0.f, PopupLimit.y - top));
    float gutter = height < total && height > 36 ? 10.f : 0.f;
    if (!gutter) Scroll["indicators"] = Motion["scrollindicators"] = 0;
    if (hud.rows.empty() && header <= 0) return;
    float x = std::min(PopupLimit.x * (590.f / 2560), std::max(0.f, (PopupLimit.x - 1000) * .5f - width - 20 * z));
    // Reserve the scrollbar at the right edge without making it part of the drag handle.
    const float right = PopupLimit.x;
    PopupLimit.x -= gutter;
    auto panel = hud.Position(*this, {x, PopupLimit.y * (447.f / 1440), width, top + height}, align);
    PopupLimit.x = right;
    if (title && header > 0)
    {
        float saved = fAlpha;
        fAlpha *= header;
        // The empty title keeps its left-hand icon even when anchored at the right.
        const bool mirror = align && extent > 0;
        float w = dynamic && extent > 0 ? width : 117 * z;
        Box h{align ? panel.Right() - w : panel.x, panel.y, w, 34 * z};
        HudTitle(h, rounding, bg, alpha);
        float left = mirror ? h.Right() - 27 * z : h.x + 11 * z;
        Items.HotkeysGlyph(left, h.Cy(), z, marker);
        Items.Fill({left + (mirror ? -8 : 23) * z, h.y + 6 * z, z, 22 * z}, Rgb(0, 36));
        Items.Text(mirror ? h.Right() - 41 * z : h.x + 41 * z, h.Cy() - z, "Hotkeys", Rgb(0xa3a3a8), 22 * z, mirror ? 1.f : 0.f, pBold);
        fAlpha = saved;
        if (Items.Click(h, 1)) Open({Bindings});
    }
    if (height <= 0) return;
    Box view{panel.x, panel.y + top, panel.w, height};
    float y = view.y;
    if (gutter)
    {
        Box track = view;
        track.w += gutter;
        y -= Items.Scroller("indicators", track, total);
    }
    // A collapsing slot still draws its glyphs at full height while sliding
    // through the aligned edge. Never crop text to the animated slot height.
    Items.Clip({view.x, view.y - (title ? 3 * z * expansion : 0), view.w, height + 31 * z});
    for (auto &[_, row] : hud.rows)
    {
        auto pose = row.pose;
        float unit = z * pose.scale;
        float left = align ? panel.Right() - row.width * pose.scale : panel.x;
        Box r{left + pose.x * z, y + row.offset + pose.y * z, row.width * pose.scale, 28 * unit};
        if (r.Bottom() <= view.y || r.y >= PopupLimit.y || pose.alpha <= 0) continue;
        Box name = r;
        Color surface = Alpha(bg, alpha * .67f * pose.alpha), ink = Rgb(0xd2d2d7);
        float radius = std::min(rounding, 11 * z);
        if (valueAlpha > 0)
        {
            float w = row.statusWidth * pose.scale * valueAlpha;
            float gap = 6 * unit * valueAlpha;
            Box status{invert ? r.Right() - w : r.x, r.y, w, r.h};
            name.w -= status.w + gap;
            if (!invert) name.x = status.Right() + gap;
            Items.Fill(status, Alpha(surface, valueAlpha), radius);
            float opacity = pose.alpha * valueAlpha;
            if (valueAlpha < 1) Items.Clip(status);
            if (row.setting.Type == Switch)
            {
                float on = row.toggle.Update(row.active ? 1.f : 0.f, now, .12f);
                Color tint = Alpha(Mix(Rgb(0xff8896), marker, on), opacity);
                if (on < 1) Items.Icon(status.Mid(), r.Cy(), 0xf204, Alpha(tint, 1 - on), 15 * z);
                if (on > 0) Items.Icon(status.Mid(), r.Cy(), 0xf205, Alpha(tint, on), 15 * z);
            }
            else if (row.setting.Type == Swatch)
                Items.Fill(status.In(6 * unit), Alpha(row.statusColor.Update(row.active, now, .10f), opacity), 6 * unit);
            else if (status.w > 8 * unit)
            {
                float pulse = row.highlight.Update(now < row.highlightUntil ? 1.f : 0.f, now, .10f);
                // Fade the whole value before the shrinking bubble could display
                // a truncated number, such as the first digit of a two-digit value.
                float text = std::min(Items.Width(row.value, 20 * z), 120 * z);
                float fit = clamp((status.w - text - 2 * unit) / (6 * unit), 0.f, 1.f);
                Color tint = Alpha(Mix(ink, marker, pulse), opacity * fit);
                if (fit > 0) Items.Text(status.Mid(), r.Cy() - unit, row.value, tint, 20 * z, .5f, nullptr, text);
            }
            if (valueAlpha < 1) Items.EndClip();
        }
        Items.Fill(name, surface, radius);
        Items.Literal(align ? name.Right() - 8 * unit : name.x + 8 * unit, r.Cy() - unit, row.label, Alpha(ink, pose.alpha), 20 * z,
                      align ? 1.f : 0.f, nullptr, name.w - 14 * unit);
        if (row.present && Items.Click(r, 1))
        {
            if (row.id.empty())
                Open({Bindings});
            else
                Open({Bind, {354, 269, 292, 228}, row.setting, row.setting.sLabel, row.id});
        }
    }
    Items.EndClip();
}
// A removed row retains only its drawing data while the rest of the list slides up.
struct HotkeyList
{
    struct Row
    {
        string label;
        Hud::Scalar visibility;
        float alpha = 0;
        bool present = false;
    };
    struct BySerial
    {
        bool operator()(const string &a, const string &b) const
        {
            return a.size() != b.size() ? a.size() < b.size() : a < b;
        }
    };
    std::map<string, Row, BySerial> rows;
    Hud::Scalar width;
    float height = 0;
    string follow;
};
void CMenu::SizeHotkeyContext(Popup &p)
{
    const bool first = !p.hotkeyList;
    if (first) p.hotkeyList = std::make_shared<HotkeyList>();
    auto &list = *p.hotkeyList;
    const auto now = Ui::GetTime();
    for (auto &[_, entry] : list.rows) entry.present = false;
    const auto keys = Keys(*pConfig, p.sKey, p.Value.iItemMask);
    for (const string &id : keys)
    {
        auto [it, added] = list.rows.try_emplace(id);
        auto &entry = it->second;
        entry.present = true;
        entry.label = HotkeyLabel(*pConfig, id, UiValue("$Language") != 0);
        if (added && !first) entry.visibility.Update(0, now);
    }
    list.height = 0;
    for (auto &[_, entry] : list.rows)
    {
        entry.alpha = entry.visibility.Update(entry.present ? 1.f : 0.f, now, entry.present ? .16f : .14f);
        list.height += 39 * entry.alpha;
    }
    std::erase_if(list.rows, [](const auto &r) { return !r.second.present && r.second.alpha <= 0; });
    // Long labels scroll within the same 204 px panel as a short binding.
    float w = keys.empty() ? 180.f : 204.f + (keys.size() > 8 ? 9.f : 0.f);
    p.Bounds.w = list.width.Update(w, now, keys.empty() ? .14f : .16f);
    p.Bounds.h = 140 + std::min(312.f, list.height);
}
void CMenu::RightClick(Box r, const Setting &s)
{
    auto controls = CItems::Mark();
    if (s.sKey.starts_with("@") || s.Type == Arrow || !controls->Click(r, 1)) return;
    Popup context{Context, {fX, fY, 0, 0}, s, s.sLabel, s.sKey};
    SizeHotkeyContext(context);
    Scroll["context"] = Motion["scrollcontext"] = 0;
    Open(std::move(context));
}
void CMenu::BindEditor(Setting s, string id)
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    const bool create = id.empty();
    if (create)
    {
        int &serial = c.N("serial");
        // Imported profiles can have a counter older than the saved bindings.
        for (const auto &[key, target] : c.Text)
        {
            if (key.size() < 3 || key.front() != '@' || key.back() != '/' || target.empty()) continue;
            int existing;
            auto end = key.data() + key.size() - 1;
            auto parsed = std::from_chars(key.data() + 1, end, existing);
            if (parsed.ec == std::errc{} && parsed.ptr == end) serial = std::max(serial, existing);
        }
        do
        {
            serial = serial < 0 || serial == INT_MAX ? 1 : serial + 1;
            id = "@" + to_string(serial) + "/";
        } while (c.Text.contains(id) || c.Numbers.contains(id + "key"));
        c.S(id) = s.sKey;
        c.S(id + "name") = s.sLabel;
        c.N(id + "key") = 0;
        c.N(id + "mode") = 0;
        int initial = s.iDefault;
        if (s.iItemMask)
        {
            c.N(id + "item") = s.iItemMask;
            const int selected = s.sKey.starts_with('$') ? UiValue(s.sKey) : Effective(s.sKey);
            initial = (selected & s.iItemMask) != 0;
        }
        else if (s.Type == Multi || s.Type == Single)
            initial = controls->Value(s);
        else if (s.Type == Switch)
            initial = !controls->Value(s);
        c.N(id + "value") = initial;
        c.N(id + "visible") = 0;
        c.N(id + "type") = s.Type;
        c.N(id + "max") = s.iMax;
        if (s.Type == Slider) c.N(id + "min") = s.iMin;
        c.N(id + "default") = s.iDefault;
        c.S(id + "unit") = s.sUnit;
        string items;
        for (auto &label : s.Choices)
            items += (items.empty() ? "" : "|") + label;
        c.S(id + "choices") = items;
    }
    Popup editor{Bind, {fX + 8, fY - 58, 292, 228}, s, s.sLabel, id};
    if (!Stack.empty() && Stack.back().Type == Context)
    {
        // The click can land anywhere within the row. Attach to its center.
        auto &parent = Stack.back();
        editor.fContent = parent.fContent;
        editor.Bounds.x = parent.Bounds.Right();
        editor.Bounds.y = parent.Bounds.y + parent.fContent - 58;
        if (create)
        {
            // New Hotkey opens at the old action position, before the parent expands.
            editor.iIndex = int(roundf(parent.Bounds.w));
            SizeHotkeyContext(parent);
        }
    }
    Open(std::move(editor));
    if (create && !Stack.empty() && Stack.back().Type == Bind && Stack.back().sKey == id) sCapture = id;
}
void CMenu::HotkeyPane(Popup &p)
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    Box b = p.Bounds;
    const auto normal = Themed(Rgb(0xbdbdc2), Rgb(0x474957));
    const auto bright = Themed(Rgb(0xd6d6db), Rgb(0x151722));
    const auto danger = Themed(Rgb(0xdb6361), Rgb(0xb6353b));
    const auto chip = Themed(Rgb(0xffffff, 12), Rgb(0x243359, 18));
    auto row = [&](float cy) { return Box{b.x + 8, cy - 19.5f, b.w - 16, 39}; };
    // The parent menu uses slightly wider Latin lettering than the editor.
    auto caption = [&](auto draw) {
        const bool wider = p.Type == Context && !UiValue("$Language");
        const int start = pDraw->VtxBuffer.Size;
        draw(wider ? 1.03f : 1.f);
        if (!wider) return;
        const float left = roundf(controls->Pos(b.x + 63, 0).x);
        for (int i = start; i < pDraw->VtxBuffer.Size; ++i)
            pDraw->VtxBuffer[i].pos.x = left + (pDraw->VtxBuffer[i].pos.x - left) * 1.03f;
    };
    auto highlight = [&](Box strip, const string &name, Color base, bool selected = false) {
        float h = controls->Animate("bind-hover/" + name, selected || controls->Hover(strip) ? 1.f : 0.f, 23);
        const float recording = controls->Animate("bind-record/" + name, selected ? 1.f : 0.f, 23);
        controls->Fill(strip, Alpha(Mix(chip, Themed(Rgb(0xffffff, 22), Rgb(0x243359, 29)), recording), h), 10);
        return Mix(base, base == danger ? Red : bright, h);
    };
    auto action = [&](float cy, const string &name, int icon, Color base) {
        Box strip = row(cy);
        Color tint = highlight(strip, name, base);
        const float iconSize = icon == 0xf0ca ? 17.5f : icon == 0xf055 ? 17.f : 16.5f;
        const float dy = icon == 0xf055 ? -1.5f : p.Type == Context ? -.6f : 0.f;
        controls->Icon(b.x + (icon == 0xf0ca ? 34.5f : 35.f), cy + dy, icon, tint, iconSize);
        caption([&](float) { controls->Text(b.x + 63, cy, name, tint, 21.5f, 0, nullptr, b.w - 75); });
        return controls->Click(strip);
    };
    auto keyButton = [&](Box r, const string &id, bool compact = false) {
        bool capturing = sCapture == id;
        const int code = c.N(id + "key");
        auto label = capturing && !compact ? "..." : HotkeyName(code);
        if (!compact && !capturing && (code == ImGuiKey_LeftShift || code == ImGuiKey_LeftCtrl || code == ImGuiKey_LeftAlt))
            label.erase(0, 1);
        float size = compact ? 21.5f : 20.f;
        if (compact)
        {
            float width = clamp(roundf(controls->Width(label, size)) + 16, 27.f, r.w);
            r.x = r.Right() - width;
            r.w = width;
        }
        controls->Fill(r, compact ? chip : Field, 7);
        controls->Literal(r.Mid(), r.Cy(), label, compact ? normal : capturing ? Accent : Ink, size, .5f, nullptr, r.w - 6);
        if (controls->Click(compact ? row(r.Cy()) : r)) sCapture = capturing ? "" : id;
    };

    if (p.Type == Context)
    {
        auto &list = *p.hotkeyList;
        Box view{b.x + 8, b.y + 8.5f, b.w - 16, std::max(0.f, b.h - 140)};
        if (view.h > 0)
        {
            if (!list.follow.empty())
            {
                float bottom = 0;
                for (auto &[key, entry] : list.rows)
                {
                    bottom += 39 * entry.alpha;
                    if (key != list.follow) continue;
                    Scroll["context"] = Motion["scrollcontext"] = std::max(0.f, bottom - view.h);
                    if (!entry.present || entry.alpha >= 1) list.follow.clear();
                    break;
                }
            }
            const float scroll = view.h > 36 ? controls->Scroller("context", view, list.height) : 0;
            float top = view.y - scroll;
            controls->Clip(view);
            for (const auto &[key, entry] : list.rows)
            {
                Box strip{view.x, top, view.w, 39 * entry.alpha};
                top = strip.Bottom();
                if (top <= view.y || strip.y >= view.Bottom() || entry.alpha <= 0) continue;
                if (list.height > view.h + .01f) strip.w -= 9;
                const float cy = strip.Cy();
                const float savedAlpha = fAlpha;
                fAlpha *= entry.alpha;
                controls->Clip(strip);
                auto tint = highlight(strip, key, normal);
                HotkeyKeyIcon(b.x + 34.4f, cy - .5f, tint);
                caption([&](float stretch) {
                    controls->ChoicePreview({b.x + 63, strip.y, strip.w - 83, strip.h}, "bind/" + key, entry.label, tint, 21.5f,
                                            entry.present && controls->Hover(strip), 0, stretch);
                });
                controls->Icon(strip.Right() - 22, cy - .75f, 0xf054, bright, 14.5f);
                controls->EndClip();
                fAlpha = savedAlpha;
                if (entry.present && iDepth + 1 < int(Stack.size()))
                {
                    auto &child = Stack[iDepth + 1];
                    if (child.Type == Bind && child.sKey == key && child.iIndex == 0) child.fContent = cy - b.y;
                }
                if (entry.present && controls->Click(strip))
                {
                    list.follow.clear();
                    Scroll["context"] = Motion["scrollcontext"] = scroll;
                    p.fContent = cy - b.y;
                    BindEditor(p.Value, key);
                    break;
                }
            }
            controls->EndClip();
        }
        float y = b.y + 28 + view.h;
        if (action(y, "All Hotkeys", 0xf0ca, normal))
        {
            // The overview replaces the menu which launched it.
            Stack.pop_back();
            Open({Bindings});
            return;
        }
        if (action(y + 39, "New Hotkey", 0xf055, normal))
        {
            p.fContent = y + 39 - b.y;
            BindEditor(p.Value, "");
            list.follow = sCapture;
        }
        controls->Rule(b.x + 15, y + 61, b.w - 30);
        if (action(y + 86, "Reset", 0xf2ea, danger))
        {
            auto &base = controls->Base(p.Value);
            const int item = p.Value.iItemMask;
            if (item)
                base = p.Value.iDefault ? base | item : base & ~item;
            else
                base = p.Value.iDefault;
            ResetTarget(p.Value.sKey, item);
            Close();
        }
    }
    else if (p.Type == Bind)
    {
        auto id = p.sKey;
        const float x = b.x + 35, y = b.y + 28, right = b.Right() - 23;
        const Color keyTint = highlight(row(y), id + "key", normal, sCapture == id);
        HotkeyKeyIcon(x, y, keyTint);
        controls->Text(b.x + 64, y, "Key", keyTint, 21.5f);
        keyButton({right - 168, y - 15, 168, 30}, id, true);
        const float cy = y + 39;
        const auto modeTint = highlight(row(cy), id + "mode", normal);
        controls->Icon(x, cy, 0xf11c, modeTint, 18);
        controls->Text(b.x + 64, cy, "Mode", modeTint, 21.5f);
        int &mode = c.N(id + "mode");
        const float m = controls->Animate("km" + id, float(mode != 0), 21, float(mode != 0));
        auto modeButton = [&](Box button, bool hold, float selected) {
            Color tint = Mix(controls->Hover(button) ? White : bright, Accent, selected);
            controls->Fill(button, Alpha(chip, selected), 10);
            const float center = button.x + 18;
            if (hold)
                HotkeyHoldIcon(center, cy, tint);
            else
                controls->Icon(center, cy, 0xf205, tint, 17);
            if (selected > 0 && button.w > 38)
                controls->Text(button.x + 36, cy, hold ? "Hold" : "Toggle", Alpha(tint, selected), 21.5f, 0, nullptr, button.w - 38);
            if (controls->Click(button) && mode != int(hold))
            {
                mode = int(hold);
                Toggled.erase(id);
            }
        };
        float toggleWidth = 97 - 61 * m;
        float holdWidth = 36 + 46 * m;
        modeButton({right - holdWidth - toggleWidth, cy - 15, toggleWidth, 30}, false, 1 - m);
        modeButton({right - holdWidth, cy - 15, holdWidth, 30}, true, m);
        controls->Rule(b.x + 16, b.y + 90, b.w - 32);
        auto s = p.Value;
        s.sKey = id + "value";
        if (s.Type == Swatch && s.sLabel == "Log Events") s.sLabel = "Damage Dealt";
        s.bMore = false;
        s.iIcon = 0xf0c1;
        s.iColor = 0;
        controls->Row({b.x, b.y + 95, b.w, 39}, s, true);
        auto visible = Toggle("Visible");
        visible.sKey = id + "visible";
        visible.iIcon = 0xf06e;
        Box visibility{b.x, b.y + 134, b.w, 39};
        controls->Row(visibility, visible, true);
        if (controls->Hover(visibility))
        {
            HintBox = visibility;
            sHint = "Display in Hotkey List";
        }
        controls->Rule(b.x + 16, b.y + 176, b.w - 32);
        if (action(b.y + 201, "Delete", 0xf2ed, danger))
        {
            Discard(id);
            Close();
        }
    }
    else
    {
        controls->Text(b.Mid(), b.y + 24, "All Hotkeys", White, 23, .5f, pBold);
        if (controls->Tool(b.Right() - 26, b.y + 26, 0xf00d, "Close")) Close();

        // Group by the visible breadcrumb. A weapon preset is part of a binding's
        // identity, but not a path component in the overview.
        std::map<vector<string>, vector<string>> groups;
        for (auto &id : Keys(c))
        {
            auto parts = Split(c.S(id), '/');
            if (parts.empty()) continue;
            static const vector<string> roots[] = {{"AIMBOT", "Rage"}, {"AIMBOT", "Legit"}, {"COMMON", "Visuals", "Players"},
                {"COMMON", "Visuals", "World"}, {"COMMON", "Inventory"}, {"COMMON", "Miscellaneous"}, {"EXTENSIONS"}};
            vector<string> path;
            size_t start = 0;
            if (parts[0].size() == 1 && parts[0][0] >= '0' && parts[0][0] <= '6')
            {
                int page = parts[0][0] - '0';
                path = roots[page];
                start = 2;
                if (page == Players && parts.size() > 1) path.push_back(parts[1] == "1" ? "Teammates" : "Enemies");
            }
            for (size_t i = start; i + 1 < parts.size(); ++i)
            {
                auto part = parts[i];
                if (part.empty()) continue;
                if (!UiValue("$Language") && i == start && start)
                    for (size_t j = 1; j < part.size(); ++j)
                        if (part[j - 1] != ' ' && part[j] >= 'A' && part[j] <= 'Z') part[j] += 'a' - 'A';
                path.push_back(std::move(part));
            }
            if (c.Number(id + "item")) path.push_back(parts.back());
            if (path.empty()) path.push_back(parts[0]);
            groups[path].push_back(id);
        }
        constexpr float pitch = 29.5f;
        float total = 0;
        for (auto &[path, ids] : groups)
        {
            std::sort(ids.begin(), ids.end(), HotkeyList::BySerial{});
            total += 84 + pitch * ids.size();
        }
        // Card bottom + 14 px. Leave enough space for the empty-state message.
        p.fContent = total + 40;
        if (groups.empty())
        {
            controls->Text(b.Mid(), b.Cy() + 10, "Right-click a setting to add a hotkey", Muted, 22, .5f);
            return;
        }
        Box view{b.x + 12, b.y + 48, b.w - 24, b.h - 62};
        const float step = (b.w - 99) / 5;
        const float start = b.x + 30;
        const float end = start + 5 * step;
        const float content = total - 22;
        float y = view.y - controls->Scroller("allkeys", view, content);
        controls->Clip(view);
        for (auto &[path, ids] : groups)
        {
            const float height = 39 + ids.size() * pitch;
            const float top = y + 23;
            y += 84 + ids.size() * pitch;
            if (top + height < view.y || top - 23 >= view.Bottom()) continue;
            float x = start;
            controls->Clip({x, top - 23, end - x, 23});
            for (const auto &part : path)
            {
                if (x != start)
                {
                    controls->Icon(x + 8, top - 16, 0xf054, Dim, 11);
                    x += 18;
                }
                controls->Text(x, top - 16, part, Dim, 16);
                x += controls->Width(part, 16);
            }
            controls->EndClip();
            controls->Panel({view.x, top, b.w - 31, height}, 18, Themed(Rgb(0x15161f, 182), Rgb(0xf9f9fb, 199)));
            int j = 0;
            for (const auto &name : Split("Feature|Key|Mode|Visibility|New Value"))
            {
                controls->Text(start + (j + .5f) * step, top + 19, name, White, 21.5f, .5f, pBold, step - 8);
                ++j;
                controls->Fill({roundf(start + j * step), top + 8, 1, height - 16}, Line);
            }
            float rowY = top + 30;
            for (const auto &id : ids)
            {
                const float cy = rowY + pitch / 2;
                rowY += pitch;
                if (rowY < view.y || cy - pitch / 2 >= view.Bottom()) continue;
                auto cell = [&](int col) { return Box{start + col * step, cy - pitch / 2, step - 1, pitch - .5f}; };
                Setting s = Bound(c, id);
                const auto feature = cell(0);
                const bool over = controls->Hover(feature);
                controls->ChoicePreview(feature.In(2), id + "feature", s.sLabel, over ? White : Ink, 21.5f, over, .5f);
                if (controls->Click(feature)) BindEditor(s, id);
                keyButton(cell(1), id);
                auto mode = Choice("Mode", "Toggle|Hold");
                mode.sKey = id + "mode";
                controls->Drop(cell(2), mode);
                if (c.N(id + "mode")) Toggled.erase(id);
                auto visible = Choice("Visibility", "Hidden|Visible");
                visible.sKey = id + "visible";
                controls->Drop(cell(3), visible);
                auto r = cell(4);
                s.sKey = id + "value";
                if (s.Type == Switch)
                {
                    s.Type = Single;
                    s.Choices = {"Off", "On"};
                }
                if (s.Type == Slider)
                    controls->Bar(r, s, false);
                else if (s.Type == Swatch)
                    controls->SwatchAt({r.Mid() - 10, cy - 10, 20, 20}, s);
                else
                    controls->Drop(r, s);
                if (controls->Button({end, cy - 14, 25, 28}, id + "remove", "", 0xf2ed, Muted)) Discard(id);
            }
        }
        controls->EndClip();
    }
}
