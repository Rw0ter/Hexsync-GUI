#include "UI/Language.h"
#include "UI/Menu.h"
#include "UI/WatermarkIcons.inl"
namespace Ui = ImGui;
void CItems::Marquee(Box area, const string &text, Color tint, float size, float seconds)
{
    float width = Width(text, size);
    if (width <= area.w)
    {
        Text(area.x, area.Cy(), text, tint, size);
        return;
    }
    ScrollText(area, text, tint, size, width, std::max(0.f, seconds - .35f) * 46.f);
}
void CItems::ScrollText(Box area, const string &text, Color tint, float size, float width, float offset, float stretch)
{
    const float travel = width + 24;
    offset = fmodf(offset, travel);
    Clip(area);
    // The binding menu stretches text about the preview's left edge. Keep the clip and scroll speed in screen space.
    Text(area.x - offset / stretch, area.Cy(), text, tint, size);
    if (offset + area.w > travel) Text(area.x + (travel - offset) / stretch, area.Cy(), text, tint, size);
    EndClip();
}
void CItems::ChoicePreview(Box area, const string &key, const string &text, Color tint, float size, bool hovered, float align, float stretch)
{
    const float width = Width(text, size) * stretch;
    if (width <= area.w)
    {
        previews.erase(key);
        Text(area.x + area.w * align, area.Cy(), text, tint, size, align);
        return;
    }
    // Only the preview (including its chevron) scrolls. A label tooltip can
    // stay visible while the value glides back to the beginning.
    constexpr float delay = .30f, speed = 50.f;
    const int frame = Ui::GetFrameCount();
    if (hovered && Ui::IsMouseClicked(0))
    {
        previews.erase(key);
        hovered = false;
    }
    auto it = previews.find(key);
    if (hovered && it == previews.end())
    {
        std::erase_if(previews, [frame](const auto &p) { return p.second.frame < frame - 1; });
        it = previews.try_emplace(key).first;
    }
    float offset = 0;
    if (it != previews.end())
    {
        auto &track = it->second;
        if (track.frame != frame - 1 || track.text != text) track = {text};
        track.frame = frame;
        if (hovered)
        {
            track.seconds += Host.fDelta;
            const float period = (width + 24) / speed;
            if (track.seconds >= delay + period) track.seconds -= period;
            offset = std::max(0.f, track.seconds - delay) * speed;
        }
        else
        {
            offset = std::max(0.f, track.seconds - delay) * speed * expf(-22 * Host.fDelta);
            if (offset < .25f)
                previews.erase(it);
            else
                track.seconds = delay + offset / speed;
        }
    }
    ScrollText(area, text, tint, size, width, offset, stretch);
}
void CItems::Drop(Box r, Setting s)
{
    const bool hovered = Hover(r);
    float t = Animate("drop-hover/" + s.sKey, hovered ? 1.f : 0.f, 22);
    Panel(r, 7, Mix(Field, Themed(Rgb(0x272833), Rgb(0xe3e7f4)), t));
    auto label = Display(s, Value(s));
    float textWidth = r.w - (r.w <= 108 ? 29.f : 37.f);
    ChoicePreview({r.x + 8, r.y, textWidth, r.h}, s.sKey, label, Ink, 21.5f, hovered);
    Icon(r.Right() - 14, r.Cy(), 0xf078, Mix(Ink, White, t), 12);
    if (!Click(r)) return;
    float h = std::min(403.f, (s.Choices.size() == 3 ? 14 : 13) + 39.f * s.Choices.size());
    float width = r.w;
    for (auto &name : s.Choices)
        width = std::max(width, Width(name, 21.5f) + (s.Type == Multi ? 65.f : 37.f));
    if (s.sKey.starts_with("1/") && (s.sLabel == "Activation" || s.sLabel == "Randomize"))
    {
        width = 169;
        h = 131;
    }
    if (s.sKey.starts_with("1/") && s.sLabel == "Conditions")
    {
        width = s.Choices.size() == 5 ? 200.f : 232.f;
        h = 14 + 39.f * s.Choices.size();
    }
    if (s.sKey.starts_with("1/") && s.sLabel == "Hitboxes")
    {
        width = 169;
        h = 209;
    }
    if (s.sKey == "3//HUD/Radar")
    {
        width = 246;
        h = 169;
    }
    if (s.sKey == "3//VIEW/Unlock Spectating")
    {
        width = 169;
        h = 92;
    }
    if (s.sKey == "3//VIEW/Visual Recoil")
    {
        width = 232;
        h = 169;
    }
    if (s.sKey == "3//HUD/Scope Overlay")
    {
        width = 169;
        h = 131;
    }
    if (s.sKey == "5//FEATURES/Log Events")
    {
        width = 208;
        h = 247;
    }
    if (s.sKey == "5//FEATURES/Filter Chat Messages")
    {
        width = 199;
        h = 93;
    }
    if (s.sKey.starts_with("2/") && s.sKey.contains(" MODEL/") && s.Choices.size() == 8)
    {
        width = 143;
        h = 261;
        Host.Scroll["drop" + s.sKey] = Host.Motion["scrolldrop" + s.sKey] = 0;
    }
    if (s.sKey.contains("/ESP Items/") && s.sLabel == "Mode") width = s.Choices.size() == 3 ? 111.f : 108.f;
    Host.Open({List, {r.Mid() - width * .5f, r.Cy() - h * .5f, width, h}, s, s.sLabel, s.sKey, "", {}, 39});
}
void CItems::ChoicesPane(Popup &p)
{
    const auto &s = p.Value;
    bool formatPicker = s.sKey == "$Palette Format" && Host.iDepth && Host.Stack[Host.iDepth - 1].Type == Colors;
    int option = s.iDefault;
    int &value = formatPicker ? option : Base(s);
    bool multi = s.Type == Multi;
    const int shown = multi ? (s.sKey.starts_with('$') ? Host.UiValue(s.sKey, value) : Host.Effective(s.sKey, value)) : value;
    bool purchase = s.sKey.starts_with("5//FEATURES/Automatic Purchase/");
    float step = p.iIndex == 39 ? 39.f : 36.f;
    Box view = p.Bounds.In(step == 39 ? 6.5f : 7.f);
    if (p.Bounds.h == 261 && p.Bounds.w == 143) view = p.Bounds.In(5.5f);
    if (s.sKey.starts_with("1/") && step == 39.f) view = p.Bounds.In(7);
    const bool watermark = multi && s.sKey.ends_with("/Watermark/Items");
    const int initialMask = watermark ? value : 0;
    if (watermark)
    {
        // The popup follows the mask's bit order, independently of the order on the HUD.
        step = 38.75f;
        view = {p.Bounds.x + 8, p.Bounds.y + 8.625f, p.Bounds.w - 16, p.Bounds.h - 15.75f};
    }
    float total = s.Choices.size() * step;
    float y = view.y - Scroller("drop" + s.sKey, view, total);
    if (view.h < total) view.w -= 10;
    Clip(view);
    for (int i = 0; i < (int)s.Choices.size(); ++i, y += step)
    {
        Box r{view.x, y, view.w, step};
        const bool clipped = r.Bottom() <= view.y || r.y >= view.Bottom();
        if (clipped && !watermark) continue;
        string id = "choice/" + s.sKey + "/" + to_string(i);
        bool selected = multi ? (shown & (1 << i)) != 0 : value == i;
        float hover = Animate(id, !clipped && Hover(r) ? 1.f : 0.f, 25);
        float active = Animate(id + "/on", float(selected), 27, float(selected));
        if (clipped) continue;
        Box highlight = r;
        if (watermark) highlight.h = 39;
        Fill(highlight, Alpha(Themed(Rgb(0xffffff, 17), Rgb(0x182245, 24)), hover), 10);
        Color color = Mix(Themed(Rgb(0xbebec5), Rgb(0x464651)), White, std::max(hover, active));
        if (multi && active > .01f) Icon(p.Bounds.x + (purchase ? 81 : watermark ? 29 : 28), r.Cy(), 0xf00c, Alpha(White, active), 14);
        float left = p.Bounds.x + (multi ? 50 : 22);
        if (s.sKey == "5//FEATURES/Log Events") left = p.Bounds.x + 49;
        if (purchase)
        {
            left = p.Bounds.x + (multi ? 102 : 85);
            static constexpr string_view primary[] = {"", "ak47", "p90", "m249"};
            static constexpr string_view secondary[] = {"", "glock", "deagle", "elite", "p250", "usp_silencer", "fiveseven"};
            static constexpr string_view extras[] = {"armor", "helmet", "flashbang", "smokegrenade", "hegrenade", "molotov", "defuser"};
            std::span<const string_view> images = primary;
            if (multi)
                images = extras;
            else if (s.sLabel == "Secondary")
                images = secondary;
            if (size_t(i) < images.size() && !images[i].empty())
            {
                auto art = "esp/" + string(images[i]) + "@" + to_string(clamp(int(roundf(56 * Host.fScale)), 24, 128));
                float width = multi ? 25.f : 52.f, height = multi ? 19.f : 21.f;
                Host.Artwork(art, {p.Bounds.x + (multi ? 33 : 43) - width * .5f, r.Cy() - height * .5f, width, height});
            }
        }
        if (multi && s.sKey.starts_with("1/")) left = p.Bounds.x + 22 + 27 * active;
        if (watermark)
        {
            const float iconX = p.Bounds.x + 34 + 28 * active;
            WatermarkIcon(Host.pDraw, Pos(iconX, r.Cy()), Host.fScale, Alpha(color, Host.fAlpha), i, Host.pIcons);
            left = iconX + 28;
        }
        float available = r.Right() - left - 5.f;
        float size = 21.5f * clamp((available - 1) / std::max(1.f, Width(s.Choices[i], 21.5f)), .8f, 1.f);
        Text(left, r.Cy(), s.Choices[i], color, size, 0, nullptr, available);
        // Right-clicking an item leaves the parent dropdown open. Lists inside
        // a hotkey editor edit its value and must not create recursive bindings.
        if (multi && !s.sKey.starts_with('@') && Ui::IsMouseClicked(1) && Hover(r))
        {
            const int bit = 1 << i;
            auto field = Toggle(s.Choices[i], (s.iDefault & bit) != 0);
            field.sKey = s.sKey;
            field.iItemMask = bit;
            Host.RightClick(r, field);
            EndClip();
            return;
        }
        if (!Click(r)) continue;
        if (multi)
            value = (value & s.iMax) ^ (1 << i);
        else
        {
            value = i;
            if (formatPicker) Host.Stack[Host.iDepth - 1].sFilter = i == 2 ? "hsv:" : i ? "rgb:" : "";
            Host.Close();
        }
    }
    EndClip();
    if (watermark && value != initialMask)
    {
        // RenderPane has already drawn this frame's outer panel. Resize for the next frame.
        const float width = WatermarkItemsWidth(*this, s, value);
        if (Host.iDepth > 0)
        {
            const Box parent = Host.Stack[Host.iDepth - 1].Bounds;
            p.Bounds.x = p.Bounds.Mid() < parent.Mid() ? parent.x + 8 - width : parent.Right() - 8;
        }
        p.Bounds.w = width;
        Host.FitPopup(p);
    }
}
