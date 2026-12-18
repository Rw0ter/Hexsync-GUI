#include "UI/Menu.h"
#include "UI/WatermarkIcons.inl"
namespace Ui = ImGui;
void CItems::Row(Box r, Setting s, bool compact)
{
    if (!compact && (r.Bottom() < 0 || r.y > Host.fCanvasHeight)) return;
    if (s.sKey.empty()) s.sKey = Host.Prefix() + "/" + s.sLabel;
    if (s.sKey.ends_with("/Watermark/Prediction Units")) s.iIcon = 0xf04e;
    if (!s.sKey.starts_with("@")) Host.Fields[s.sKey] = s;
    if (s.sKey == "3//HUD/Scope Overlay" && Value(s) != 1) s.iColor = 0;
    bool item = compact && s.sKey.starts_with("loadout/");
    bool world = compact && s.sKey.starts_with("3//WORLD ESP/");
    bool angles = compact && s.sKey.contains("/ANTI AIM/");
    bool mouseOverride = compact && s.sKey.contains("/ANTI AIM/Mouse Override/");
    bool window = compact && s.iIcon > 0 && (world || mouseOverride || s.sKey.starts_with("3//MISCELLANEOUS/Windows/"));
    bool filter = s.sKey == "5//FEATURES/Filter Chat Messages";
    bool purchase = s.sKey.starts_with("5//FEATURES/Automatic Purchase/");
    bool hovered = Hover(r);
    const bool binding = compact && s.sKey.starts_with("@") && (s.sKey.ends_with("/value") || s.sKey.ends_with("/visible"));
    float bindingHover = 0;
    const auto bindingInk = Themed(Rgb(0xbdbdc2), Rgb(0x474957));
    const auto bindingOn = Themed(Rgb(0xf2f2f2), Rgb(0x151722));
    const auto bindingBright = Themed(Rgb(0xd6d6db), Rgb(0x262938));
    // Log appearance rows use inline feedback, including the small value bubble on the slider.
    bool inlineLog = compact && s.sKey.starts_with("3//MISCELLANEOUS/Windows/Event Logs/");
    bool limiters = s.sKey.starts_with("0/") && s.sKey.ends_with("/MAIN/Limiters");
    if (hovered && s.Type != Arrow && !inlineLog && !limiters) Describe(r, s, compact);
    if (filter)
    {
        auto &timer = Host.Motion["marquee/" + s.sKey];
        timer = hovered ? timer + Host.fDelta : 0;
    }
    float x = r.Right() - (item || window || world || angles ? 23 : compact ? 21 : 17), cy = r.Cy();
    float left = r.x + (window ? 25 : item || world || angles ? 23 : compact ? 22 : 17);
    if (binding)
    {
        x = r.Right() - 23;
        left = r.x + 25;
    }
    const bool wide = r.w > 600;
    if (wide)
    {
        left = r.x + 17;
        x = r.Right() - 17;
    }
    float arrowHover = 0;
    if ((compact || s.Type == Arrow) && s.iIcon != -1)
    {
        bool expanded = std::ranges::any_of(Host.Stack, [&](const Popup &popup) {
            return popup.sKey == s.sKey && (popup.Type == List || (s.Type == Arrow && popup.Type == Options));
        });
        float highlight = Animate("row-hover/" + s.sKey, hovered || expanded ? 1.f : 0.f, 25);
        if (s.Type == Arrow) arrowHover = highlight;
        if (compact)
        {
            Box strip{r.x + 8, cy - 19, r.w - 15, 39};
            if (wide) strip = r;
            if (binding)
            {
                bindingHover = highlight;
                strip = {r.x + 8, r.y, r.w - 16, r.h};
            }
            Fill(strip, Alpha(Themed(Rgb(0xffffff, binding ? 12 : 10), Rgb(0x243359, 17)), highlight), 10);
        }
    }
    if (s.iIcon == -2)
    {
        const auto key = s.sKey.substr(0, s.sKey.size() - 3);
        bool capturing = key == Host.sCapture;
        auto label = capturing ? "..." : Display(s, Value(s));
        float width = std::max(27.f, Width(label, 20) + 20);
        Box keycap{x - width, cy - 15, width, 30};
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
        Fill(r.In(2), Alpha(Themed(Rgb(0xffffff, 15), Rgb(0x142555, 15)), hover), 10);
        Icon(r.x + 29, cy, 0xf00c, Alpha(White, k), 14);
        Text(r.x + 51, cy, s.sLabel, Mix(Ink, White, k), 21.5f);
        Host.RightClick(r, s);
        if (Click(r)) Base(s) = !checked;
        return;
    }
    if (s.iIcon)
    {
        if (binding)
            Icon(left + (s.iIcon == 0xf0c1 ? 10.5f : 10.f), cy + (s.iIcon == 0xf0c1 ? .5f : -.5f), s.iIcon,
                 s.Type == Switch && Value(s) ? bindingOn : Mix(bindingInk, bindingBright, bindingHover), s.iIcon == 0xf0c1 ? 17.f : 16.5f);
        else if (s.sKey.ends_with("/Mouse Override/Style") || s.sKey.ends_with("/Watermark/CPU Core Colors") ||
            (world && s.sLabel.ends_with("Inferno Radius")))
        {
            Host.pDraw->AddCircle(Pos(left + 6, cy - 1), 5.f * Host.fScale, Alpha(Ink, Host.fAlpha), 24, 1.8f * Host.fScale);
            Host.pDraw->AddCircle(Pos(left + 13, cy + 1), 5.f * Host.fScale, Alpha(Ink, Host.fAlpha), 24, 1.8f * Host.fScale);
        }
        else if (s.sKey == "3//MISCELLANEOUS/Windows/Hotkeys")
            HotkeysGlyph(left + 2, cy, 1, Ink);
        else if (s.sKey == "3//MISCELLANEOUS/Windows/Line Opacity")
        {
            Fill({left, cy - 6, 2.5f, 12}, Ink, .8f);
            Fill({left + 9, cy - 2.5f, 11, 5}, Ink, 1);
            Host.pDraw->AddTriangleFilled(Pos(left + 3.5f, cy), Pos(left + 10, cy - 5), Pos(left + 10, cy + 5), Alpha(Ink, Host.fAlpha));
        }
        else if (s.sKey == "3//MISCELLANEOUS/Windows/Background")
        {
            // Broken outline, kept hollow on both light and dark themes.
            for (float d : {-1.f, 1.f})
            {
                Fill({left + 8, cy + d * 6 - 1, 4, 2}, Ink, .7f);
                Fill({left + 9 + d * 6, cy - 2, 2, 4}, Ink, .7f);
                for (float v : {-1.f, 1.f})
                {
                    const ImVec2 corner[] = {Pos(left + 10 + 3.5f * d, cy + 6 * v), Pos(left + 10 + 5 * d, cy + 6 * v),
                                             Pos(left + 10 + 6 * d, cy + 5 * v), Pos(left + 10 + 6 * d, cy + 3.5f * v)};
                    Host.pDraw->AddPolyline(corner, 4, Alpha(Ink, Host.fAlpha), 0, 1.8f * Host.fScale);
                }
            }
        }
        else if (s.sKey == "3//MISCELLANEOUS/Windows/Min Damage Override")
        {
            Icon(left + 10, cy - 2.5f, s.iIcon, Ink, 16);
            Host.pDraw->AddTriangleFilled(Pos(left + 6.5f, cy + 4.5f), Pos(left + 13.5f, cy + 4.5f), Pos(left + 10, cy + 8),
                                          Alpha(Ink, Host.fAlpha));
        }
        else if (s.sKey == "3//MISCELLANEOUS/Windows/Jump Bug")
        {
            auto point = [&](float u, float v) { return Pos(left + 1 + u, cy - 9 + v); };
            Color color = Alpha(Ink, Host.fAlpha);
            float scale = Host.fScale;
            auto stroke = [&](float x1, float y1, float x2, float y2, float w) {
                Host.pDraw->AddLine(point(x1, y1), point(x2, y2), color, w * scale);
            };
            Host.pDraw->AddCircleFilled(point(14, 3), 1.9f * scale, color, 16);
            stroke(11, 5, 6, 8, 3.7f);
            stroke(10, 5, 5, 4.2f, 1.8f);
            stroke(5, 4.2f, 2.5f, 5.5f, 1.8f);
            stroke(7, 8, 4, 14, 2.6f);
            stroke(7, 8, 11, 10.5f, 2.2f);
            stroke(1, 16, 15.5f, 9, 1.8f);
            stroke(15.5f, 9, 17, 7, 1.7f);
        }
        else if (s.iIcon == 0xf890)
        {
            auto sparkle = [&](float x, float y, float radius) {
                float d = radius * .29f;
                ImVec2 pts[] = {Pos(x, y - radius), Pos(x + d, y - d), Pos(x + radius, y), Pos(x + d, y + d),
                                Pos(x, y + radius), Pos(x - d, y + d), Pos(x - radius, y), Pos(x - d, y - d)};
                Host.pDraw->AddConcavePolyFilled(pts, int(std::size(pts)), Alpha(Ink, Host.fAlpha));
            };
            sparkle(left + 8, cy + 2, 6);
            sparkle(left + 14, cy - 5, 3.5f);
            sparkle(left + 3, cy - 4, 2.5f);
        }
        else
            Icon(left + 10, cy, s.iIcon, Ink, 16);
        left += window ? 38 : 39;
    }
    bool shortBar = compact && s.Type == Slider;
    if (s.Type == Switch)
    {
        x -= 40;
        Box toggle{x, cy - 12.5f, 40, 25};
        SwitchAt(toggle, s.sKey, Value(s) != 0);
    }
    else if (s.Type == Arrow)
    {
        x -= 20;
        Icon(x + 14, cy, 0xf054, Mix(Ink, White, arrowHover), 14);
    }
    else if (s.Type == Swatch)
    {
        x -= 22;
        SwatchAt({x, cy - 10, 20, 20}, s);
    }
    else if (compact && !s.sKey.starts_with("$") && (s.Type == Single || s.Type == Multi))
    {
        const bool watermarkItems = s.sKey.ends_with("/Watermark/Items");
        auto label = Display(s, Value(s));
        if (!watermarkItems && Value(s) && s.Type == Multi && !Host.UiValue("$Language") &&
            ((binding && label.contains(", ")) || s.sLabel == "Retreat Mode" || s.sLabel == "Expected Damage" ||
             ((s.sLabel == "Disable Overhead" || s.sLabel == "Shimmer") && label.contains(", "))))
        {
            label.clear();
            for (int i = 0; i < (int)s.Choices.size(); ++i)
                if ((Value(s) & (1 << i)) && !s.Choices[i].empty())
                {
                    if (!label.empty()) label += ", ";
                    label += s.Choices[i].front();
                }
        }
        // Allow a long selection to take space from the label. The two text
        // regions scroll separately and never draw over the chevron.
        const bool retreat = s.sKey.ends_with("/Quick Peek Assist/Jump on Retreat");
        float available = retreat ? x - left - 118.f : std::min(164.f, x - left - 12.f - Width(s.sLabel, 21.6f) - (s.iColor ? 32.f : 0.f));
        const float textSize = retreat || binding ? 21.5f : 20.f;
        const float padding = binding ? 16.f : 20.f;
        float w = clamp(Width(label, textSize) + padding + (retreat ? 0.f : 4.f), 65.f, std::max(65.f, available));
        Box preview{x - w + (item ? 4.f : 0.f), cy - 18, w - padding, 36};
        ChoicePreview(preview, s.sKey, label, binding ? bindingInk : purchase ? Muted : Ink, textSize, Hover({x - w, cy - 18, w, 36}), 1);
        Icon(x - 6, cy, 0xf054, Ink, 13);
        x -= w;
        Box target{x - 3, cy - 18, w + 7, 36};
        if (!s.iColor && !s.bMore) target = {r.Right() - 145, cy - 18, 128, 36};
        if (Click(s.iColor || s.bMore ? target : r))
        {
            float h = std::min(403.f, (s.Choices.size() == 3 ? 14 : 13) + 39.f * s.Choices.size());
            float popupWidth = 175;
            if (!watermarkItems)
                for (auto &name : s.Choices)
                    popupWidth = std::max(popupWidth, Width(name, 21.5f) + (s.Type == Multi ? 65.f : 37.f));
            if (s.sLabel == "Retreat Mode") popupWidth = 218;
            if (s.sLabel == "Expected Damage") popupWidth = 175;
            if (s.sLabel == "Jump on Retreat") popupWidth = 198;
            if (angles && s.Choices.size() == 2) h = 92;
            if (s.sKey.starts_with("3//VIEW/") && (s.sLabel == "Disablers" || s.sLabel == "Disable Overhead"))
            {
                h = 92;
                popupWidth = s.sLabel == "Disablers" ? 201.f : 175.f;
            }
            if (world && s.sLabel == "Shimmer")
            {
                h = 92;
                popupWidth = 208;
            }
            bool windowList = s.sKey.starts_with("3//MISCELLANEOUS/Windows/");
            if (windowList)
            {
                popupWidth = watermarkItems ? WatermarkItemsWidth(*this, s, Base(s)) : 175.f;
                h = watermarkItems ? 907.f : (s.Choices.size() == 6 ? 13.f : 14.f) + 39.f * s.Choices.size();
                if (watermarkItems)
                {
                    Host.Scroll["drop" + s.sKey] = Host.Motion["scrolldrop" + s.sKey] = 0;
                    // Reopen with the current preset's checks and no hover from the previous popup.
                    const auto prefix = "choice/" + s.sKey + "/";
                    for (size_t i = 0; i < s.Choices.size(); ++i)
                    {
                        const auto id = prefix + to_string(i);
                        Host.Motion.erase(id);
                        Host.Motion.erase(id + "/on");
                    }
                }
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
            float offset = binding ? 0.f : purchase || windowList ? 2.f : icon ? 6.f : item ? 0.f : 1.f;
            Box bounds{r.Right() + offset, cy - h * .25f, popupWidth, h};
            Host.Open({List, bounds, s, s.sLabel, s.sKey, "", {}, 39});
        }
    }
    else
    {
        float w = compact ? (r.w >= 339 ? 128.f : 118.f) : (s.iColor ? 134.f : std::min(169.f, r.w * .454f));
        if (s.sKey == "5//FEATURES/Log Events") w = 129;
        if (s.sKey == "3//HUD/Scope Overlay") w = 169;
        if (shortBar && r.w == 337)
        {
            if (s.sLabel == "Future Ticks") left = r.x + 23;
            x = r.Right() - 23;
            w = s.sLabel == "Future Ticks" ? 127.f : 128.f;
        }
        if (shortBar && s.sKey.contains("/EFFECTS/") && r.w < 335) w = 122;
        if (shortBar && (angles || s.sKey.starts_with("3//VIEW/"))) w = 117;
        if (shortBar && world) w = 127;
        if (binding && shortBar) w = 110;
        if (s.sLabel == "Filter Chat Messages") w = 162;
        if (wide) w = compact ? 286.f : (s.iColor ? 292.f : 324.f);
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
        x -= world && s.iColor ? 44 : window ? 40 : 39;
        Box more{x + 1, cy - 15, 30, 30};
        bool open = std::ranges::any_of(Host.Stack, [&](auto &p) { return p.Type == Options && p.sKey == s.sKey; });
        float hover = Animate("more/" + s.sKey, open || Hover(more) ? 1.f : 0.f, 24);
        Fill(more, Alpha(Themed(Rgb(0xffffff, 18), Rgb(0x243359, 18)), hover), 7);
        Icon(more.Mid(), cy, 0xf141, Ink);
        if (!Host.FollowResult(s, more) && Click(more)) Host.Submenu(s, more);
    }
    const float labelGap = compact && s.sKey.ends_with("/Quick Peek Assist/Jump on Retreat") ? 6.f : 4.f;
    float room = std::max(1.f, x - left - labelGap);
    float normal = compact ? 21.6f : 22.5f;
    float fontSize = normal * clamp((room - 1) / std::max(1.f, Width(s.sLabel, normal)), .82f, 1.f);
    const Color inactive = Themed(Rgb(0xbebec5), Rgb(0x474957));
    auto foreground = s.Type == Arrow ? Mix(Ink, White, arrowHover) : Value(s) ? Ink : inactive;
    if (!compact && s.Type == Switch) foreground = Value(s) ? White : Ink;
    if (!compact && (s.Type == Multi || s.Type == Single)) foreground = inactive;
    if (binding)
    {
        // Hovering the label, icon or value moves only the clipped label.
        const Color text = s.Type == Switch && Value(s) ? bindingOn : Mix(bindingInk, bindingBright, bindingHover);
        ChoicePreview({left, r.y, std::max(1.f, x - left - 10), r.h}, "bind-label/" + s.sKey, s.sLabel, text, 21.5f, hovered);
    }
    else if (filter)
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
    else if (Width(s.sLabel, normal) > room)
        ChoicePreview({left, r.y, room, r.h}, "row-label/" + s.sKey, s.sLabel, foreground, normal, hovered);
    else
        Text(left, cy + (compact ? 0.f : .5f), s.sLabel, foreground, fontSize, 0, nullptr, room);
    if (s.Type == Slider && !compact)
        Host.RightClick({r.Right() - 17 - std::min(169.f, r.w * .454f), cy - 15, std::min(169.f, r.w * .454f), 30}, s);
    else if (s.Type != Arrow)
        Host.RightClick(r, s);
    if (s.Type == Arrow && !Host.FollowResult(s, r) && Click(r)) Host.Submenu(s, r);
    if (s.Type == Switch && Click(r)) Base(s) = !Value(s);
}
float CItems::GroupBox(Box frame, const Group &group, const string &prefix)
{
    const auto section = (prefix.empty() ? Host.Prefix() : prefix) + "/" + group.sName + "/";
    Text(frame.x + 17, frame.y - 16, group.sName, Dim, 17.2f);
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
