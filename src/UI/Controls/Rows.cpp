#include "UI/Menu.h"
namespace Ui = ImGui;
void CItems::Row(Box r, Setting s, bool compact)
{
    if (r.Bottom() < 0 || (!compact && r.y > Host.fCanvasHeight)) return;
    if (s.sKey.empty()) s.sKey = Host.Prefix() + "/" + s.sLabel;
    if (!s.sKey.starts_with("@")) Host.Fields[s.sKey] = s;
    bool item = compact && s.sKey.starts_with("loadout/");
    bool window = compact && s.iIcon > 0 && s.sKey.starts_with("3//MISCELLANEOUS/Windows/");
    bool filter = s.sKey == "5//FEATURES/Filter Chat Messages";
    bool purchase = s.sKey.starts_with("5//FEATURES/Automatic Purchase/");
    if (filter)
    {
        auto &timer = Host.Motion["marquee/" + s.sKey];
        timer = Hover(r) ? timer + Host.fDelta : 0;
        if (timer > .4f && !Host.bActive && Host.sDrag.empty())
        {
            Host.sHint = s.sLabel;
            Host.HintBox = r;
            Host.sHintBody = Host.UiValue("$Language") ? "选择服务器消息或无线电消息。\n可同时勾选多个类别。\n此选项仅保存在本地预设中。"
                                                       : "Choose server or radio messages.\nYou can select both categories.\nOnly this local "
                                                         "preset is updated.";
        }
    }
    float x = r.Right() - (item || window ? 23 : compact ? 21 : 17), cy = r.Cy();
    float left = r.x + (window ? 25 : item ? 23 : compact ? 22 : 17);
    if (s.iIcon == -2)
    {
        const auto key = s.sKey.substr(0, s.sKey.size() - 3);
        bool capturing = key == Host.sCapture;
        auto label = capturing ? "..." : Display(s, Value(s));
        float width = std::max(38.f, Width(label, 20) + 20);
        Box keycap{x - width, cy - 15, width, 30};
        if (Hover(r)) Fill(r.In(3), Field, 9);
        Text(left, cy, s.sLabel, Ink, 21.5f);
        Panel(keycap, 7, Field);
        Text(keycap.Mid(), cy, label, capturing ? Accent : Ink, 20, .5f);
        Host.RightClick(r, s);
        if (Click(r)) Host.sCapture = capturing ? "" : key;
        return;
    }
    if (s.Type == Switch && s.iIcon == -1)
    {
        bool checked = Value(s) != 0;
        float k = Animate("tick/" + s.sKey, float(checked), 25, float(checked));
        float hover = Animate("tick-hover/" + s.sKey, Hover(r) ? 1.f : 0.f, 22);
        Fill(r.In(2), Rgb(Light ? 0x142555 : 0xffffff, int(15 * hover)), 10);
        Icon(r.x + 29, cy, 0xf00c, Alpha(White, k), 14);
        Text(r.x + 51, cy, s.sLabel, Mix(Ink, White, k), 21.5f);
        Host.RightClick(r, s);
        if (Click(r)) Base(s) = !checked;
        return;
    }
    if (s.iIcon)
    {
        Icon(left + 10, cy, s.iIcon, Ink, 16);
        left += window ? 38 : 39;
    }
    bool expanded = compact && !Host.Stack.empty() && Host.Stack.back().Type == List && Host.Stack.back().sKey == s.sKey;
    bool shortBar = compact && s.Type == Slider;
    if (shortBar)
    {
        float highlight = Animate("slider-row/" + s.sKey, Hover(r) ? 1.f : 0.f, 28);
        Fill({r.x + 8, cy - 20, r.w - 16, 40}, Rgb(Light ? 0x243359 : 0xffffff, int(10.4f * highlight)), 11);
        if (s.sKey.starts_with("1/") && Hover(r) && Host.sDrag.empty() && !Host.Stack.empty())
        {
            bool cn = Host.UiValue("$Language") != 0;
            auto bounds = Host.Stack.back().Bounds;
            Host.GuideBox = {bounds.x, r.y, bounds.w, r.h};
            Host.sGuideTitle = s.sLabel;
            if (s.sLabel == "Target Switch Delay")
                Host.sHintBody = cn ? "该预设的切换延迟，单位为毫秒。\n拖动滑条可调整数值。"
                                    : "Delay for this preset, in milliseconds.\nDrag the bar to adjust the value.";
            else if (s.sUnit == "%")
                Host.sHintBody =
                    cn ? "拖动滑条调整百分比。\n右键可重置为预设默认值。" : "Drag to adjust the percentage.\nRight-click to restore the default.";
            else
                Host.sHintBody = cn ? "拖动滑条可调整数值。\n右键可重置为预设默认值。"
                                    : "Drag the bar to adjust the value.\nRight-click to restore the default.";
        }
    }
    if (Hover(r) || expanded)
    {
        if (!shortBar && (compact || (s.Type != Slider && s.Type != Switch)))
            Fill(r.In(3), Rgb(Light ? 0x243359 : 0xffffff, compact ? 15 : 5), 9);
        if (!compact && !Host.bActive && NumberEdit.sKey.empty() && Host.sDrag.empty() && (s.sLabel == "Enabled" || s.sLabel == "Hit Chance"))
        {
            bool cn = Host.UiValue("$Language") != 0;
            Host.sHint = s.sLabel;
            Host.HintBox = r;
            if (s.Type == Slider)
                Host.sHintBody =
                    cn ? "拖动滑条调整百分比，\n或单击数值直接输入。" : "Drag to adjust the percentage or\nclick the value to enter a number.";
            else
                Host.sHintBody = cn ? "在当前预设中启用或\n关闭这组设置。" : "Turn this group on or off\nin the current preset.";
        }
        if (!expanded && s.sKey.ends_with("/Mouse Override/Base"))
        {
            Host.sHint = "Select the reference for mouse movement.";
            Host.HintBox = r;
        }
    }
    if (s.Type == Switch)
    {
        x -= 40;
        Box toggle{x, cy - 12.5f, 40, 25};
        SwitchAt(toggle, s.sKey, Value(s) != 0);
    }
    else if (s.Type == Arrow)
    {
        x -= 20;
        Icon(x + 14, cy, 0xf054, Ink, 14);
    }
    else if (s.Type == Swatch)
    {
        x -= 22;
        if (s.sKey.ends_with("/Watermark/Additional Colors"))
        {
            PaintChip({x, cy - 10, 20, 20}, Value(s), 7, Host.Effective(s.sKey + "1", Rgb(0xe7eaff)));
            if (Click(r)) Host.Open({Colors, {r.Right() + 2, cy - 116, 330, 464}, s, s.sLabel, s.sKey});
        }
        else
            SwatchAt({x, cy - 10, 20, 20}, s);
    }
    else if (compact && !s.sKey.starts_with("@") && !s.sKey.starts_with("$") && (s.Type == Single || s.Type == Multi))
    {
        auto label = Display(s, Value(s));
        if (Value(s) && s.Type == Multi && !Host.UiValue("$Language") && !s.sKey.ends_with("/Watermark/Items") &&
            (s.sLabel == "Retreat Mode" || s.sLabel == "Expected Damage" || Width(label, 20) > 142))
        {
            label.clear();
            for (int i = 0; i < (int)s.Choices.size(); ++i)
                if ((Value(s) & (1 << i)) && !s.Choices[i].empty())
                {
                    if (!label.empty()) label += ", ";
                    label += s.Choices[i].front();
                }
        }
        float available = std::min(164.f, x - left - 12.f - Width(s.sLabel, 21.6f) - (s.iColor ? 32.f : 0.f));
        if (Host.UiValue("$Language") && s.Type == Multi && Value(s) && Width(label, 20) > available - 24) label = ShortSelection(s, Value(s));
        float w = clamp(Width(label, 20) + 24, 65.f, std::max(65.f, available));
        float size = 20 * clamp((w - 21) / std::max(1.f, Width(label, 20)), .84f, 1.f);
        Text(x - (item ? 16 : 20), cy, label, purchase ? Muted : Ink, size, 1, nullptr, w - 20);
        Icon(x - 6, cy, 0xf054, Ink, 13);
        x -= w;
        Box target{x - 3, cy - 18, w + 7, 36};
        if (!s.iColor) target = {r.Right() - 145, cy - 18, 128, 36};
        if (Click(s.iColor || s.bMore ? target : r))
        {
            float h = std::min(403.f, (s.Choices.size() == 3 ? 14 : 13) + 39.f * s.Choices.size());
            float popupWidth = 175;
            for (auto &name : s.Choices)
                popupWidth = std::max(popupWidth, Width(name, 21.5f) + (s.Type == Multi ? 65.f : 37.f));
            if (s.sLabel == "Retreat Mode") popupWidth = 218;
            if (s.sLabel == "Expected Damage") popupWidth = 175;
            if (s.sLabel == "Jump on Retreat") popupWidth = 198;
            bool windowList = s.sKey.starts_with("3//MISCELLANEOUS/Windows/");
            if (windowList)
            {
                bool items = s.sKey.ends_with("/Watermark/Items");
                popupWidth = items ? 251.f : 175.f;
                h = items ? 907.f : (s.Choices.size() == 6 ? 13.f : 14.f) + 39.f * s.Choices.size();
                if (items) Host.Scroll["drop" + s.sKey] = Host.Motion["scrolldrop" + s.sKey] = 0;
            }
            if (s.sKey.ends_with("/EFFECTS/Sunlight/Method")) h = 92;
            if (s.sKey.ends_with("/EFFECTS/Exposure/Adaptation") || s.sKey.contains("/EFFECTS/Depth of Field/") ||
                s.sKey.ends_with("/EFFECTS/Color Correction/Tone Curve"))
            {
                popupWidth = 176;
                h = s.Choices.size() == 3 ? 131.f : 92.f;
            }
            if (s.sKey.contains("/LOCAL PLAYER MODEL/") && s.Choices.size() == 8) popupWidth = 174;
            bool icon = s.sKey.contains("/ESP Items/Weapon/Icon/");
            if (icon) popupWidth = s.sLabel == "Dimming" ? 179.f : 174.f;
            if (item)
            {
                h = s.Choices.size() == 3 ? 132.f : 14.f + 39.f * s.Choices.size();
                popupWidth = 175;
            }
            if (purchase)
            {
                h = 13 + 39.f * s.Choices.size();
                popupWidth = s.sLabel == "Primary" ? 199.f : s.sLabel == "Secondary" ? 242.f : 187.f;
            }
            float offset = purchase || windowList ? 2.f : icon ? 6.f : item ? 0.f : 1.f;
            Box bounds{r.Right() + offset, cy - h * .25f, popupWidth, h};
            Host.Open({List, bounds, s, s.sLabel, s.sKey, "", {}, 39});
        }
    }
    else
    {
        float w = compact ? (r.w >= 339 ? 128.f : 118.f) : (s.iColor ? 134.f : std::min(169.f, r.w * .454f));
        if (s.sKey == "5//FEATURES/Log Events") w = 129;
        if (shortBar && r.w == 337)
        {
            if (s.sLabel == "Future Ticks") left = r.x + 23;
            x = r.Right() - 23;
            w = s.sLabel == "Future Ticks" ? 127.f : 128.f;
        }
        if (shortBar && s.sKey.contains("/EFFECTS/") && r.w < 335) w = 122;
        if (s.sLabel == "Filter Chat Messages") w = 162;
        x -= w;
        if (s.Type == Slider)
            Bar({x, cy - 15, w, 30}, s, compact);
        else
            Drop({x, cy - 15, w, 30}, s);
    }
    if (s.iColor && s.Type != Swatch)
    {
        x -= 32;
        SwatchAt({x, cy - 10, 20, 20}, {s.sKey + ".rgb", s.sLabel, Swatch, (int)Rgb(s.iColor)}, s.sLabel == "Log Events");
    }
    if (s.bMore)
    {
        x -= window ? 40 : 39;
        Box more{x + 1, cy - 15, 30, 30};
        bool open = std::ranges::any_of(Host.Stack, [&](auto &p) { return p.Type == Options && p.sKey == s.sKey; });
        float hover = Animate("more/" + s.sKey, open || Hover(more) ? 1.f : 0.f, 24);
        Fill(more, Rgb(Light ? 0x243359 : 0xffffff, int(18 * hover)), 7);
        Icon(more.Mid(), cy, 0xf141, Ink);
        if (Click(more)) Host.Submenu(s, more);
    }
    float room = std::max(1.f, x - left - 4);
    float fontSize = 21.6f * clamp((room - 1) / std::max(1.f, Width(s.sLabel, 21.6f)), .82f, 1.f);
    auto foreground = Value(s) || s.Type == Arrow ? Ink : (Light ? Rgb(0x474957) : Rgb(0xbebec5));
    if (filter)
        Marquee({left, r.y, std::min(room, 145.f), r.h}, s.sLabel, foreground, 21.6f, Host.Motion["marquee/" + s.sKey]);
    else if (s.sKey == "5//FEATURES/Automatic Grenade Release/Molotov Distance Threshold" ||
             ((s.sKey.starts_with("map") || s.sKey.starts_with("3//")) && Width(s.sLabel, 21.6f) > room))
    {
        auto &timer = Host.Motion["marquee/" + s.sKey];
        if (Hover(s.sLabel == "Overlay Transparency" ? Box{left, r.y, room, r.h} : r))
        {
            timer += Host.fDelta;
            float period = (Width(s.sLabel, 21.6f) + 24) / 46;
            if (timer > .35f + period) timer -= period;
        }
        else
        {
            timer = std::max(0.f, timer - .35f) * expf(-20 * Host.fDelta);
            timer = timer > .002f ? timer + .35f : 0;
        }
        Marquee({left, r.y, room, r.h}, s.sLabel, foreground, 21.6f, timer);
    }
    else
        Text(left, cy, s.sLabel, foreground, fontSize, 0, nullptr, room);
    if (s.Type != Arrow) Host.RightClick(r, s);
    if (s.Type == Arrow && Click(r)) Host.Submenu(s, r);
    if (s.Type == Switch && Click(r)) Base(s) = !Value(s);
}
float CItems::GroupBox(Box frame, const Group &group, const string &prefix)
{
    const auto section = (prefix.empty() ? Host.Prefix() : prefix) + "/" + group.sName + "/";
    Text(frame.x + 17, frame.y - 16, group.sName, Dim, 16.5f);
    frame.h = 48.3f * group.Rows.size() - 2;
    Panel(frame);
    int n = 0;
    for (auto field : group.Rows)
    {
        if (field.sKey.empty()) field.sKey = section + field.sLabel;
        Box row{frame.x, frame.y + n * 48.3f, frame.w, 47};
        if (n) Rule(frame.x + 8, row.y - 1, frame.w - 16);
        Row(row, std::move(field));
        ++n;
    }
    return frame.h + 46;
}
