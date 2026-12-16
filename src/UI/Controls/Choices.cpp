#include "UI/Language.h"
#include "UI/Menu.h"
namespace Ui = ImGui;
string CItems::ShortSelection(const Setting &s, int mask)
{
    string first;
    int count = 0;
    for (int i = 0; i < int(s.Choices.size()); ++i)
    {
        if (!(mask & (1 << i))) continue;
        if (!count) first = Localized(s.Choices[i]);
        ++count;
    }
    return count > 1 ? first + " +" + to_string(count - 1) : first;
}
void CItems::Marquee(Box area, const string &text, Color tint, float size, float seconds)
{
    float width = Width(text, size);
    if (width <= area.w)
    {
        Text(area.x, area.Cy(), text, tint, size);
        return;
    }
    float travel = width + 24;
    float offset = fmodf(std::max(0.f, seconds - .35f) * 46.f, travel);
    Clip(area);
    Text(area.x - offset, area.Cy(), text, tint, size);
    if (offset + area.w > travel) Text(area.x - offset + travel, area.Cy(), text, tint, size);
    EndClip();
}
void CItems::Drop(Box r, Setting s)
{
    float t = Animate("drop-hover/" + s.sKey, Hover(r) ? 1.f : 0.f, 22);
    Panel(r, 7, Mix(Field, Light ? Rgb(0xe3e7f4) : Rgb(0x272833), t));
    auto label = Display(s, Value(s));
    float textWidth = r.w - (r.w <= 108 ? 29.f : 37.f);
    float size = 21.5f;
    bool chinese = Host.UiValue("$Language") != 0;
    if (s.sKey == "5//FEATURES/Filter Chat Messages")
        Marquee({r.x + 8, r.y, textWidth, r.h}, label, Ink, size, Host.Motion["marquee/" + s.sKey]);
    else
    {
        if (chinese && s.Type == Multi && Value(s) && Width(label, size) > textWidth) label = ShortSelection(s, Value(s));
        if (s.Type == Single || chinese) size *= clamp((textWidth - 1) / std::max(1.f, Width(label, size)), .83f, 1.f);
        Text(r.x + 8, r.Cy(), label, Ink, size, 0, nullptr, textWidth);
    }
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
    bool purchase = s.sKey.starts_with("5//FEATURES/Automatic Purchase/");
    float step = p.iIndex == 39 ? 39.f : 36.f;
    Box view = p.Bounds.In(step == 39 ? 6.5f : 7.f);
    if (p.Bounds.h == 261 && p.Bounds.w == 143) view = p.Bounds.In(5.5f);
    if (s.sKey.starts_with("1/") && step == 39.f) view = p.Bounds.In(7);
    const string orderIds = WatermarkOrder;
    bool reorder = s.sKey.ends_with("/Watermark/Items") && s.Choices.size() == orderIds.size();
    if (reorder) view = p.Bounds.In(5);
    float total = s.Choices.size() * step;
    float y = view.y - Scroller("drop" + s.sKey, view, total);
    if (view.h < total) view.w -= 10;
    string order;
    if (reorder)
    {
        auto &saved = Host.pConfig->S(s.sKey + "/Order", orderIds);
        if (!std::ranges::is_permutation(saved, orderIds)) saved = orderIds;
        if (Host.bInput && Host.sDrag.starts_with("watermark/") && Ui::IsMouseDown(0))
        {
            int from = int(saved.find(Host.sDrag.back()));
            int to = clamp(int((Host.fY - y) / step), 0, int(saved.size()) - 1);
            if (from >= 0 && from < int(saved.size()) && from != to)
            {
                auto code = saved[from];
                saved.erase(from, 1);
                saved.insert(to, 1, code);
            }
        }
        order = saved;
    }
    Clip(view);
    for (int row = 0; row < (int)s.Choices.size(); ++row, y += step)
    {
        int i = reorder ? int(orderIds.find(order[row])) : row;
        string id = "choice/" + s.sKey + "/" + to_string(i);
        float top = reorder ? Animate(id + "/y", y - view.y, 32, y - view.y) + view.y : y;
        Box r{view.x, top, view.w, step};
        if (r.Bottom() <= view.y || r.y >= view.Bottom()) continue;
        bool selected = multi ? (value & (1 << i)) != 0 : value == i;
        float hover = Animate(id, Hover(r) ? 1.f : 0.f, 25);
        float active = Animate(id + "/on", float(selected), 27, float(selected));
        Fill(r, Rgb(Light ? 0x182245 : 0xffffff, int((Light ? 24 : 17) * hover)), 10);
        Color color = Mix(Light ? Rgb(0x464651) : Rgb(0xbebec5), White, std::max(hover, active));
        if (multi && active > .01f) Icon(p.Bounds.x + (purchase ? 81 : 28), r.Cy(), 0xf00c, Alpha(White, active), 14);
        float left = p.Bounds.x + (multi ? 50 : 22);
        if (s.sKey == "5//FEATURES/Log Events") left = p.Bounds.x + 49;
        if (purchase)
        {
            left = p.Bounds.x + (multi ? 102 : 85);
            if (multi || i)
            {
                const char *images[] = {"ak47", "ssg08", "awp"};
                const char *items[] = {"", "", "flashbang", "smokegrenade", "hegrenade", "molotov", "defuser"};
                if (multi && i < 2)
                    Icon(p.Bounds.x + 33, r.Cy(), i ? 0xf807 : 0xf3ed, White, 18);
                else
                {
                    string art;
                    if (!multi && s.sLabel == "Secondary")
                    {
                        constexpr int ids[] = {15, 12, 3, 51, 0, 9};
                        auto &finishes = Host.pCatalog->Items[ids[i - 1]];
                        art = "esp/shelf" + to_string(i);
                        if (!Host.pCatalog->Files.contains(art) && !finishes.empty())
                        {
                            auto icon = Host.pCatalog->Files.find(finishes.front().sIcon);
                            if (icon != Host.pCatalog->Files.end())
                            {
                                auto bytes = icon->second;
                                Host.pCatalog->Files.try_emplace(art, bytes);
                            }
                        }
                        if (!Host.pCatalog->Files.contains(art)) art = "esp/taser";
                    }
                    else
                        art = "esp/" + string(multi ? items[i] : images[i - 1]);
                    art += "@" + to_string(clamp(int(roundf(56 * Host.fScale)), 24, 128));
                    float width = multi ? 25.f : 52.f, height = multi ? 19.f : 21.f;
                    Host.Artwork(art, {p.Bounds.x + (multi ? 33 : 43) - width * .5f, r.Cy() - height * .5f, width, height});
                }
            }
        }
        if (multi && s.sKey.starts_with("1/")) left = p.Bounds.x + 22 + 27 * active;
        if (reorder)
        {
            constexpr int icons[] = {0xf1b2, 0xf54c, 0xf70c, 0xf3fd, 0xf108, 0xf2db, 0xf0e7, 0xf009, 0xf538, 0xf017, 0xf071, 0xf233,
                                     0xf1eb, 0xf127, 0xf1d8, 0xf201, 0xf11c, 0xf560, 0xf6ff, 0xf0ac, 0xf0c7, 0xf007, 0xf017};
            Icon(p.Bounds.x + 29 + 27 * active, r.Cy(), icons[i], color, 15);
            left = p.Bounds.x + 50 + 27 * active;
        }
        float available = r.Right() - left - (reorder ? 36.f : 5.f);
        float size = 21.5f * clamp((available - 1) / std::max(1.f, Width(s.Choices[i], 21.5f)), .8f, 1.f);
        Text(left, r.Cy(), s.Choices[i], color, size, 0, nullptr, available);
        if (reorder)
        {
            Box handle{r.Right() - 40, r.y + 1, 38, r.h - 2};
            bool moving = Drag(handle, "watermark/" + string(1, order[row]));
            if (Hover(handle) || moving) Ui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
            if (Hover(handle))
            {
                Host.sHint = "Drag to reorder";
                Host.HintBox = handle;
            }
            if (moving) Border(r.In(1), 10, Alpha(Accent, .6f));
            for (int dot = 0; dot < 6; ++dot)
                Dot(handle.Mid() - 3 + 6 * (dot % 2), handle.Cy() - 5 + 5 * (dot / 2), 1.3f, moving ? Accent : Muted);
        }
        if (!Click(r)) continue;
        if (multi)
            value ^= 1 << i;
        else
        {
            value = i;
            if (formatPicker) Host.Stack[Host.iDepth - 1].sFilter = i == 2 ? "hsv:" : i ? "rgb:" : "";
            Host.Close();
        }
    }
    EndClip();
}
