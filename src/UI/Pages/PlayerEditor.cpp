#include "PageCatalog.h"
#include "UI/Language.h"
#include "UI/Menu.h"

namespace
{
constexpr char kEspNames[] =
    "Bounding Box|Name|Distance|Health Bar|Ammo Bar|Skeleton|"
    "Unarmored|Defuser|Blind|Scoped|Reload|Immunity|Slowed|Vulnerable|Bomb|Hostage|Defuse|Pin Pulled|Money|Order Priority|Delay|"
    "Text|Icon|Readiness Bar|Bomb|Defuser|Taser|Hit Chance|Hitboxes";
const auto EspNames = Split(kEspNames);

constexpr int SkeletonLinks[][2] = {
    {7, 6}, {6, 5}, {5, 1}, {5, 9}, {9, 10}, {10, 11}, {5, 13}, {13, 14}, {14, 15}, {1, 17}, {17, 18}, {18, 19}, {1, 20}, {20, 21}, {21, 22},
};

string EspGroup(int i)
{
    return i < 6 ? "Main" : i < 21 ? "Flags" : i < 27 ? "Weapon" : "Aimbot";
}

bool IsBar(int i)
{
    return i == 3 || i == 4 || i == 23;
}

bool IsMarker(int i)
{
    return i == 0 || i == 5 || i == 28;
}

bool IsIcon(int i)
{
    return i == 22 || (i >= 24 && i <= 26);
}

int EspEdge(int i)
{
    if (i == 3 || (i >= 24 && i <= 26)) return 0;
    if (i == 1) return 1;
    if ((i >= 6 && i <= 20) || i == 27) return 2;
    return 3;
}

Setting EspField(const string &prefix, int i)
{
    constexpr int defaults[] = {1, 3, 10, 12, 22, 24, 25, 26, 28};
    bool checked = prefix == "2/0" ? std::ranges::find(defaults, i) != std::end(defaults) : i == 1;
    auto s = Toggle(EspNames[i], checked);
    s.sKey = prefix + "/ESP Items/" + EspGroup(i) + "/" + s.sLabel;
    return s;
}

Color EspColor(int i, const string &key)
{
    if (i == 1 && key.starts_with("2/1/")) return Rgb(0xffffff, 184);
    if (i == 0) return Rgb(0xffffff, 200);
    if (i == 3) return Rgb(0xff4664, 200);
    if (i == 4) return Rgb(0x91aaff, 230);
    if (i == 6 || (i >= 12 && i <= 17) || i == 20 || i == 24) return Rgb(0xff3250, 210);
    if ((i >= 8 && i <= 11) || i == 25) return Rgb(0xa0c8ff, 210);
    if (i == 18) return Rgb(0x91f091, 210);
    if (i == 19) return Rgb(0xffb432, 210);
    if (i == 23) return Rgb(0xffc878);
    return Rgb(0xffffff, 210);
}

string EspText(int i)
{
    switch (i)
    {
    case 1:
        return "Hexsync";
    case 2:
        return "12 m";
    case 12:
        return "Slow";
    case 18:
        return "$3200";
    case 19:
        return "#1";
    case 20:
        return "45 ms";
    case 21:
        return "Preview";
    case 27:
        return "75%";
    default:
        return EspNames[i];
    }
}

Popup EspEditor(const Setting &s, int i, float x, float y)
{
    auto key = s.sKey + "/Color";
    Setting tint{key, s.sLabel, Swatch, int(EspColor(i, s.sKey))};
    Popup p{Colors, {x, y, 330, 669}, tint, s.sLabel, key};
    p.Rows = {s};
    if (i == 3 || i == 6 || i == 12) p.iIndex = 1;
    if (i == 20) p.iIndex = 2;
    auto add = [&](Setting setting) {
        setting.sKey = s.sKey + "/" + setting.sLabel;
        p.Rows.push_back(std::move(setting));
    };
    if (IsBar(i))
    {
        add(Choice("Mode", "Default|Static|Gradient", i == 3 ? 0 : 1));
        add(Toggle("Background", 1));
        add(Toggle("Shadow", 0, false, 0x282830));
        if (i != 23) add(Choice("Format", "Hidden|Absolute|Percentage", 1));
        if (i == 3)
            add(Choice("Expected Damage", "He Grenades|Bombs|Molotovs|Infernos", 15, true, false, 0xff4664));
        else
            p.Bounds.h = i == 23 ? 581 : 630;
    }
    else
    {
        p.Bounds.h = 440;
        if (i == 22)
        {
            add(Toggle("Inverted"));
            add(Choice("Selection", "Weapon|Grenades", 1, true));
            add(Choice("First Row", "Weapon|Grenades"));
            add(Choice("Dimming", "On Deploy|On Reload|On Empty Clip", 6, true));
            add(Toggle("Ammo Clip Rect"));
            add(Toggle("Show Numbers on Low Ammo"));
            add(Toggle("Show All Grenades"));
            add({"", "Pin Pulled", Swatch, int(Rgb(0xff3250, 210))});
            p.Bounds.h = 780;
        }
        else if (i == 26)
        {
            add(Toggle("Inverted"));
            add({"", "In-Hand Color", Swatch, int(Rgb(0xff3250, 210))});
            p.Bounds.h = 533;
        }
        else if (i == 28)
            p.Bounds.h = 489;
        else if (!IsIcon(i) && !IsMarker(i))
        {
            bool mode = i == 6 || i == 12 || i == 20;
            if (mode) add(Choice("Mode", i == 6 ? "Default|Separate" : "Default|Gradient", 1));
            add(Choice("Font", "Regular|Small|Monospace|Bold", i == 1 ? 0 : 1));
            add(Choice("Case", "Default|Upper|Lower", i == 1 || i == 18 ? 0 : 1));
            p.Bounds.h = mode ? 581 : 533;
            if (i == 1)
            {
                add(Toggle("Draw Avatar"));
                p.Bounds.h = 582;
            }
        }
    }
    return p;
}
} // namespace

void AddPlayerFields(vector<CatalogEntry> &entries, const string &prefix)
{
    const int count = prefix == "2/1" ? 27 : 29;
    for (int i = 0; i < count; ++i)
    {
        auto field = EspField(prefix, i);
        auto group = EspGroup(i);
        entries.push_back({Players, "ESP Items", {group}, field});
        auto editor = EspEditor(field, i, 0, 0);
        for (size_t j = 1; j < editor.Rows.size(); ++j)
            entries.push_back({Players, "ESP Items", {group, field.sLabel}, std::move(editor.Rows[j])});
    }
    entries.push_back({Players, "ESP Items", {}, {prefix + "/ESP Items/Scale together", "Scale together"}});
}

void CMenu::LocatePlayerItem(const string &key)
{
    const string prefix = Prefix();
    const bool teammate = prefix == "2/1";
    Open({EspItems, {619, 120, 370, teammate ? 598.f : 692.f}, {}, "ESP Items", prefix});
    for (int i = 0; i < (teammate ? 27 : 29); ++i)
    {
        const auto field = EspField(prefix, i);
        if (!key.starts_with(field.sKey + "/")) continue;
        const auto b = Stack.back().Bounds;
        Open(EspEditor(field, i, b.Right() - 8, b.y));
        return;
    }
}

void CMenu::EspPane(Popup &p)
{
    auto controls = CItems::Mark();
    auto b = p.Bounds;
    controls->Text(b.x + 17, b.y + 28, "ESP Items", White, 23);
    controls->Rule(b.x + 2, b.y + 55, b.w - 4);
    struct Section
    {
        int iFirst, iEnd;
        float y, h;
    };
    for (auto g : {Section{0, 6, 64, 127}, {6, 21, 200, 254}, {21, 27, 463, 128}, {27, 29, 599, 85}})
    {
        if (g.iFirst == 27 && p.sKey == "2/1") break;
        controls->Panel({b.x + 8, b.y + g.y, 353, g.h}, 14, Themed(Rgb(0x05070e, 67), Rgb(0x121c40, 8)));
        controls->Text(b.x + 22, b.y + g.y + 21, EspGroup(g.iFirst), Ink, 20, 0, pBold);
        auto chipWidth = [&](int i) {
            float text = controls->Width(EspNames[i], 21);
            return ceilf(text + (text > 90 ? 27 : 24));
        };
        for (int row = g.iFirst; row < g.iEnd; row += 3)
        {
            int end = std::min(g.iEnd, row + 3);
            float width = 0;
            for (int i = row; i < end; ++i)
                width += chipWidth(i);
            float scale = std::min(1.f, (322 - (end - row - 1) * 7) / width);
            float x = b.x + 24;
            for (int i = row; i < end; ++i)
            {
                auto item = EspField(p.sKey, i);
                Fields[item.sKey] = item;
                Box chip{x, b.y + g.y + 42 + (row - g.iFirst) / 3 * 42, chipWidth(i) * scale, 34};
                bool selected = controls->Value(item) != 0;
                float k = controls->Animate("esp/" + item.sKey, float(selected), 24, float(selected));
                float t = controls->Animate("chip/" + item.sKey, float(controls->Hover(chip)), 20);
                controls->Fill(chip, Alpha(Themed(Rgb(0xffffff), Rgb(0x243684)), .015f + k * .041f + t * .062f), 7);
                controls->Border(chip, 7, Mix(Alpha(Muted, .13f), Alpha(Accent, .50f), k));
                controls->Text(chip.Mid(), chip.Cy(), item.sLabel, Mix(Ink, White, k), 21 * scale, .5f);
                if (controls->Click(chip, 1)) Open(EspEditor(item, i, fX, fY));
                if (controls->Click(chip)) controls->Base(item) = !selected;
                x = chip.Right() + 7;
            }
        }
    }
}

void CMenu::PlayerView(bool large)
{
    auto controls = CItems::Mark();
    int &side = pConfig->Ui.N("side");
    string prefix = Prefix();
    auto uniform = Toggle("Scale together");
    uniform.sKey = prefix + "/ESP Items/Scale together";
    if (!large)
    {
        float slide = controls->Animate("relations", float(side), 20, float(side));
        float left = 692 - 12 * slide, right = 806 - 85 * slide;
        for (int i = 0; i < 2; ++i)
        {
            float x = i ? right : left, k = i ? slide : 1 - slide;
            Box button{x - 15, 82, 32 + (i ? 92.f : 70.f) * k, 32};
            auto name = i ? "Teammates" : "Enemies";
            if (controls->Hover(button)) controls->Fill(button, Alpha(Accent, .06f), 8);
            controls->Icon(x, 98, i ? 0xf503 : 0xf007, Mix(Muted, Accent, k), 16);
            if (k > .03f) controls->Text(x + (i ? 21 : 19), 98, name, Alpha(Accent, k), 21.5f, 0, pBold, (i ? 105 : 85) * k);
            if (controls->Click(button) && side != i)
            {
                side = i;
                iLastModel = -1;
                return;
            }
        }
        float lineX = 841 + 12 * slide;
        controls->Fill({lineX, 90, 1, 16}, Line);
        const char *hint = side ? "Customize Teammate ESP" : "Customize Enemy ESP";
        if (controls->Tool(lineX + 27 + slide, 98, 0xf022, hint))
            Open({EspItems, {619, 120, 370, side ? 598.f : 692.f}, {}, "ESP Items", prefix});
        Box arrow{lineX + 49, 82, 32, 32};
        Color tint = controls->Value(uniform) ? Accent : Mix(Muted, Accent, .52f);
        if (controls->Tool(lineX + 65, 98, 0xf424, "When disabled, ESP items are scaled individually", tint))
            controls->Base(uniform) = !controls->Value(uniform);
        RightClick(arrow, uniform);
    }
    else if (controls->Tool(965, 30, 0xf00d, "Close"))
        Back();
    if (!large && Overlay == PlayerLarge) return;
    Box frame = large ? Box{355, 85, 290, 590} : Box{687, 167, 224, 483};
    bool enabled = Effective(prefix + (side ? "/TEAMMATE/Enabled" : "/ENEMY/Enabled"), side) != 0;
    float enlarge = controls->Animate("player-scale/" + prefix, float(enabled), 21, float(enabled));
    Box r = large ? Box{0, 80, 1000, 600} : Box{614.5f, 217 - 30 * enlarge, 369, 402 + 66 * enlarge};
    int count = enabled ? (side ? 27 : 29) : 0;
    int preset = clamp(UiValue("$ESP Scale"), 0, 5);
    float display = (preset ? .2f * (preset + 3) : 1) * (large ? 1.25f : 1);
    struct Tag
    {
        int iId, iEdge, iOrder;
        Setting Item;
        float fSize;
        Color Tint;
        Box Bounds{};
    };
    vector<Tag> tags;
    tags.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        auto item = EspField(prefix, i);
        if (!controls->Value(item)) continue;
        auto &key = item.sKey;
        int edge = clamp(pConfig->N(key + "/Edge", EspEdge(i)), 0, 3);
        int order = pConfig->N(key + "/Order", i);
        float size = display * clamp(pConfig->N(key + "/Size", 100), 50, 200) * .01f;
        Color tint = Effective(key + "/Color", EspColor(i, key));
        tags.push_back({i, edge, order, item, size, tint});
    }
    for (int edge : {1, 3})
    {
        int labels = 0, bars = 0;
        for (auto &tag : tags)
        {
            if (edge != tag.iEdge || IsMarker(tag.iId)) continue;
            if (IsBar(tag.iId))
                ++bars;
            else
                ++labels;
        }
        if (!labels) continue;
        float space = edge == 1 ? frame.y - (large ? 8 : 118) : 758 - frame.Bottom();
        float inset = std::max(0.f, 4 + float((labels + 3) / 4) * 12 + bars * 11 - space);
        if (edge == 1)
        {
            frame.y += inset;
            r.y += inset;
        }
        frame.h -= inset;
        r.h -= inset;
    }
    DrawModel(r, side ? 34 : 24, 0, "player", false);
    auto point = [&](int i) {
        auto v = pGraphics->Landmarks[i];
        float extent = r.h * 1.023f * 1.5f;
        return ImVec2{r.Mid() + extent * v.x, r.Cy() + extent * v.y};
    };
    for (auto &tag : tags)
    {
        if (!IsMarker(tag.iId)) continue;
        auto a = point(tag.iId == 5 ? 5 : 7);
        tag.Bounds = {a.x - 7, a.y - 7, 14, 14};
        if (tag.iId == 0)
        {
            tag.Bounds = {frame.x, frame.y - 2, frame.w, 4};
            auto start = controls->Pos(frame.x, frame.y);
            auto end = controls->Pos(frame.Right(), frame.Bottom());
            pDraw->AddRect(start, end, Alpha(tag.Tint, fAlpha), 0, 0, std::max(1.f, fScale * tag.fSize));
        }
        else if (tag.iId == 5)
        {
            const float width = 1.3f * fScale * tag.fSize;
            const Color color = Alpha(tag.Tint, fAlpha);
            for (auto [first, last] : SkeletonLinks)
            {
                auto from = point(first), to = point(last);
                pDraw->AddLine(controls->Pos(from.x, from.y), controls->Pos(to.x, to.y), color, width);
            }
        }
        else if (controls->Hover(tag.Bounds) || (!Stack.empty() && Stack.back().sKey == tag.Item.sKey + "/Color"))
        {
            controls->Dot(a.x, a.y, 6 * tag.fSize, Effective(tag.Item.sKey + "/Color1", Rgb(0xff3250, 210)));
            for (int index : {5, 1})
            {
                auto pos = point(index);
                controls->Dot(pos.x, pos.y, 4 * tag.fSize, tag.Tint);
            }
        }
    }
    auto drawBar = [&](Tag &tag) {
        const auto &key = tag.Item.sKey;
        bool vertical = !(tag.iEdge % 2);
        auto b = tag.Bounds;
        bool health = tag.iId == 3;
        int mode = Effective(key + "/Mode", health ? 0 : 1);
        int formatId = tag.iId == 23 ? 0 : Effective(key + "/Format", 1);
        float fill = health ? .5f : tag.iId == 4 ? .8f : .65f;
        auto end = Color(Effective(key + "/Color1", Rgb(0x64ff64, 200)));
        if (Effective(key + "/Shadow")) controls->Shadow(b, 1, Effective(key + "/Shadow.rgb", Rgb(0x282830)), 5);
        if (Effective(key + "/Background", 1)) controls->Fill(b.In(-1), Rgb(0x050609, 186), 1);
        if (vertical)
        {
            b.y += b.h * (1 - fill);
            b.h *= fill;
        }
        else
            b.w *= fill;
        if (mode == 1)
            controls->Fill(b, tag.Tint);
        else
        {
            if (!mode) end = Mix(tag.Tint, end, fill);
            controls->Gradient(b, vertical ? tag.Tint : end, vertical ? end : tag.Tint, 0, vertical);
        }
        if (formatId)
        {
            string label = to_string(int(roundf(fill * 100)));
            if (formatId == 2)
                label += "%";
            else if (tag.iId == 4)
                label = "24";
            float tx = vertical ? b.Mid() : b.Right(), ty = vertical ? b.y : b.Cy();
            if (vertical)
            {
                float inset = std::max(0.f, controls->Width(label, 12 * tag.fSize) * .5f - b.w * .5f - 5.f);
                tx += tag.iEdge == 0 ? inset : -inset;
            }
            controls->Text(tx + 1, ty + 1, label, Rgb(0), 12 * tag.fSize, .5f);
            controls->Text(tx, ty, label, Rgb(0xffffff), 12 * tag.fSize, .5f);
        }
    };
    auto drawSymbol = [&](ImTextureID texture, ImVec2 start, ImVec2 end, bool flipped, Color tint) {
        ImVec2 uv0{flipped ? 1.f : 0.f, 0}, uv1{flipped ? 0.f : 1.f, 1};
        pDraw->AddImage(texture, start, end, uv0, uv1, Alpha(tint, fAlpha));
    };
    auto drawLabel = [&](Tag &tag) {
        auto &key = tag.Item.sKey;
        auto b = tag.Bounds;
        if (tag.iId == 22)
        {
            int selection = Effective(key + "/Selection", 1);
            bool both = selection == 3, all = Effective(key + "/Show All Grenades") != 0;
            bool swap = both && Effective(key + "/First Row");
            float h = b.h / (both ? 2 : 1);
            float limit = std::min(b.w, large ? 150.f : 66.f);
            float w = std::min(limit, h * 3.42f);
            if (tag.iEdge == 0) b.x = b.Right() - w;
            if (tag.iEdge % 2) b.x = b.Mid() - w * .5f;
            b.w = w;
            tag.Bounds = b;
            bool flipped = Effective(key + "/Inverted") != 0;
            auto symbol = [&](const char *name, Box area, Color color) {
                auto tex = pGraphics->Image(name, area.h * fScale);
                if (!tex) return;
                auto start = controls->Pos(area.x, area.y);
                auto end = controls->Pos(area.Right(), area.Bottom());
                drawSymbol(tex, start, end, flipped, color);
            };
            if (!selection) controls->Border(b, 4, Line);
            if (selection & 1)
            {
                float cy = b.y + h * (swap ? 1.5f : .5f);
                int dim = Effective(key + "/Dimming", 6);
                bool low = Effective(key + "/Show Numbers on Low Ammo") != 0;
                float opacity = 1.f;
                if ((dim & 2) && Effective(prefix + "/ESP Items/Flags/Reload", !side))
                    opacity = .68f;
                else if ((dim & 4) && low)
                    opacity = .38f;
                else if (dim & 1)
                    opacity = .65f + .25f * cosf(fTime * 2);
                symbol("esp/awp", {b.x, cy - w / 6.84f, w, w / 3.42f}, Alpha(tag.Tint, opacity));
                if (Effective(key + "/Ammo Clip Rect"))
                {
                    controls->Fill({b.x, cy + h * .39f, w, 2}, Rgb(0x080810, 150));
                    controls->Fill({b.x, cy + h * .39f, w * (low ? .15f : .8f), 2}, tag.Tint);
                }
                if (low)
                {
                    controls->Dot(b.Right() - 4, cy, 6, Rgb(0x181820, 208));
                    controls->Text(b.Right() - 4, cy, "3", tag.Tint, 13, .5f);
                }
            }
            if (selection & 2)
            {
                float cy = b.Bottom() - h * (swap ? 1.5f : .5f);
                const char *icons[] = {"esp/hegrenade", "esp/flashbang", "esp/smokegrenade", "esp/molotov"};
                constexpr float widths[] = {68.f / 90, 84.f / 90, 42.f / 90, 62.f / 90};
                float height = std::min(h * .9f, w / (all ? 3.5f : 1.f));
                float x = b.Mid() - .5f * height * (all ? 3.44f : widths[0]);
                bool show = Effective(prefix + "/ESP Items/Flags/Pin Pulled") || controls->Hover(b);
                for (int i = 0; i < (all ? 4 : 1); ++i)
                {
                    float width = widths[i] * height;
                    Color tint = i == 0 && show ? Effective(key + "/Pin Pulled", Rgb(0xff3250, 210)) : tag.Tint;
                    symbol(icons[i], {x, cy - height * .5f, width, height}, tint);
                    x += width + .2f * height;
                }
            }
            return;
        }
        if (IsIcon(tag.iId))
        {
            auto icon = tag.iId == 24 ? "esp/c4" : tag.iId == 25 ? "esp/defuser" : "esp/taser";
            float ratio = tag.iId == 24 ? 1.f : tag.iId == 25 ? 1.12f : 1.3f;
            float w = std::min({b.w, b.h * ratio * .73f, 14 * tag.fSize}), h = w / ratio;
            if (tag.iEdge == 0) b.x = b.Right() - w;
            if (tag.iEdge % 2) b.x = b.Mid() - w * .5f;
            b.w = w;
            tag.Bounds = b;
            bool flipped = tag.iId == 26 && Effective(key + "/Inverted");
            if (tag.iId == 26 && controls->Hover(b)) tag.Tint = Effective(key + "/In-Hand Color", Rgb(0xff3250, 210));
            if (auto tex = pGraphics->Image(icon, h * fScale))
            {
                auto start = controls->Pos(b.x, b.Cy() - h * .5f);
                auto end = controls->Pos(b.Right(), b.Cy() + h * .5f);
                drawSymbol(tex, start, end, flipped, tag.Tint);
            }
            return;
        }
        int font = Effective(key + "/Font", tag.iId == 1 ? 0 : 1);
        int mode = Effective(key + "/Case", tag.iId == 1 || tag.iId == 18 ? 0 : 1);
        auto text = pConfig->S(key + "/Text");
        bool custom = !text.empty();
        if (!custom) text = EspText(tag.iId);
        if (tag.iId == 6 && Effective(key + "/Mode", 1))
        {
            bool alternate = std::fmod(fTime, 6.f) > 3.f;
            if (!custom) text = alternate ? "No Helmet" : "No Armor";
            if (alternate) tag.Tint = Effective(key + "/Color1", Rgb(0xffb432, 210));
        }
        if ((tag.iId == 12 || tag.iId == 20) && Effective(key + "/Mode", 1))
        {
            float t = .5f + .5f * sinf(fTime * 1.27f);
            Color middle = Effective(key + "/Color1", Rgb(0xffb432, 210));
            if (tag.iId == 12)
                tag.Tint = Mix(tag.Tint, middle, t);
            else
            {
                tag.Tint = t < .5f ? Mix(tag.Tint, middle, 2 * t) : Mix(middle, Effective(key + "/Color2", Rgb(0xffffff, 210)), 2 * t - 1);
                if (!custom) text = to_string(int(120 - 105 * t)) + " ms";
            }
        }
        if (UiValue("$Language") && !custom) text = Localized(text);
        for (auto &ch : text)
        {
            if (mode == 1 && ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
            if (mode == 2 && ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
        }
        auto face = font == 3 ? pBold : pFont;
        float size = b.h * (font == 1 ? .82f : tag.iId == 1 && !custom ? 1.32f : 1.f);
        bool avatar = tag.iId == 1 && Effective(key + "/Draw Avatar");
        bool ascii = std::ranges::none_of(text, [](unsigned char ch) { return ch >= 128; });
        bool mono = font == 2 && ascii;
        float space = avatar ? b.h + 2 : 0;
        auto measure = [&] {
            if (mono) return text.size() * .58f * size;
            if (!custom) return controls->Width(text, size, face);
            auto fontFace = ascii ? face : pFont;
            return fontFace->CalcTextSizeA(size * fScale, FLT_MAX, 0, text.c_str()).x / fScale;
        };
        size *= clamp((b.w - space) / std::max(1.f, measure()), .65f, 1.f);
        float width = std::min(b.w, measure() + space);
        float x = tag.iEdge == 0 ? b.Right() - width : tag.iEdge == 2 ? b.x : b.Mid() - width * .5f;
        tag.Bounds = {x, b.y, width, b.h};
        if (avatar)
        {
            Avatar(x + b.h * .5f, b.Cy(), b.h * .5f);
            x += space;
        }
        if (mono)
        {
            controls->Clip(tag.Bounds);
            for (auto ch : text)
            {
                if (x > tag.Bounds.Right()) break;
                controls->Text(x + .29f * size, b.Cy(), string(1, ch), tag.Tint, size, .5f);
                x += .58f * size;
            }
            controls->EndClip();
        }
        else
            controls->Literal(x, b.Cy(), text, tag.Tint, size, 0, face, std::max(1.f, width - space));
    };
    auto rowHeight = [&](const Tag *tag) {
        if (tag->iId == 22 && Effective(tag->Item.sKey + "/Selection", 1) == 3) return tag->fSize * 34.f;
        return tag->fSize * (tag->iId == 22 ? 16.f : IsIcon(tag->iId) ? 18.f : 14.f);
    };
    for (int edge = 0; edge < 4; ++edge)
    {
        vector<Tag *> bars, labels;
        for (auto &tag : tags)
            if (tag.iEdge == edge && !IsMarker(tag.iId)) (IsBar(tag.iId) ? bars : labels).push_back(&tag);
        auto earlier = [](auto *a, auto *b) { return a->iOrder < b->iOrder; };
        std::ranges::stable_sort(bars, earlier);
        std::ranges::stable_sort(labels, earlier);
        bool vertical = !(edge % 2);
        float margin = bars.empty() && (edge == 1 || edge == 2) ? 1.f : 4.f;
        for (auto *bar : bars)
        {
            float width = std::min(7.f, 3 * bar->fSize);
            if (vertical)
                bar->Bounds = {edge == 0 ? frame.x - margin - width : frame.Right() + margin, frame.y, width, frame.h};
            else
                bar->Bounds = {frame.x, edge == 1 ? frame.y - margin - width : frame.Bottom() + margin, frame.w, width};
            drawBar(*bar);
            bool compactLeft = edge == 0 && bars.size() == 1 && labels.size() < 8;
            margin += width + (compactLeft ? 1 : bars.size() == 1 ? 7 : 4);
        }
        if (labels.empty()) continue;
        float space = vertical ? frame.h : edge == 1 ? frame.y - (large ? 8 : 118) : 758 - frame.Bottom();
        float total = 0;
        for (auto *item : labels)
            total += rowHeight(item);
        int columns = vertical ? 1 : clamp(int(ceilf(total / (space - margin))), 1, 4);
        float line = 0, offset = 0;
        for (int i = 0; i < int(labels.size()); ++i)
        {
            if (i % columns == 0) line = 0;
            line = std::max(line, rowHeight(labels[i]));
            if (i % columns == columns - 1 || i + 1 == int(labels.size())) offset += line;
        }
        float scale = std::min(1.f, (space - (vertical ? 0 : margin)) / std::max(1.f, offset));
        offset = 0;
        for (int i = 0; i < int(labels.size()); ++i)
        {
            auto &tag = *labels[i];
            float height = scale * rowHeight(&tag);
            if (i % columns == 0) line = 0;
            line = std::max(line, height);
            if (vertical)
            {
                float available = edge == 0 ? frame.x - (large ? 6 : 607) : 994 - frame.Right();
                float width = clamp(available - margin, 1.f, large ? 168.f : 79.f);
                float x = edge ? frame.Right() + margin : frame.x - margin - width;
                tag.Bounds = {x, frame.y + offset, width, height};
            }
            else
            {
                float width = frame.w / columns;
                float x = frame.x + (i % columns) * width;
                float y = edge == 1 ? frame.y - margin - offset - height : frame.Bottom() + margin + offset;
                tag.Bounds = {x, y, width, height};
            }
            drawLabel(tag);
            if (i % columns == columns - 1 || i + 1 == int(labels.size())) offset += line;
        }
    }
    bool overTag = false;
    for (auto &tag : tags)
    {
        auto &key = tag.Item.sKey;
        Box target = tag.Bounds;
        if (IsBar(tag.iId))
        {
            if (tag.iEdge % 2)
                target = {target.x, target.y - 3, target.w, target.h + 6};
            else
                target = {target.x - 3, target.y, target.w + 6, target.h};
        }
        bool moving = sDrag == key && ImGui::IsMouseDragging(0);
        bool editing = Items.sNumberKey.starts_with("caption/");
        bool hover = !editing && !overTag && controls->Hover(target) && (sDrag.empty() || sDrag == key);
        if (!hover && !moving) continue;
        overTag = true;
        if (IsBar(tag.iId))
        {
            for (int ring = 12; ring > 0; --ring)
                controls->Dot(fX, fY, ring * 1.65f, Rgb(0x62adff, 9 - ring / 2));
        }
        else if (moving)
            controls->Border(target.In(-1), 3, Alpha(Accent, .7f));
        else
            controls->Fill(target.In(-1), Alpha(Accent, .08f), 3);
        auto edit = "caption/" + key;
        bool caption = !IsBar(tag.iId) && !IsIcon(tag.iId) && !IsMarker(tag.iId);
        if (caption && hover && ImGui::IsMouseDoubleClicked(0))
        {
            Items.sNumberKey = edit;
            Items.sNumber = pConfig->S(key + "/Text");
            Items.bNumberFocus = bUsed = true;
        }
        if (hover && !moving)
        {
            auto name = UiValue("$Language") ? Localized(tag.Item.sLabel) : tag.Item.sLabel;
            for (char &ch : name)
                if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            sHint = IsMarker(tag.iId) ? tag.Item.sLabel : "ESP/" + name;
            HintBox = tag.Bounds;
            float wheel = ImGui::GetIO().MouseWheel;
            if (wheel && !ImGui::IsMouseDown(0))
            {
                int size = clamp(pConfig->N(key + "/Size", 100) + (wheel > 0 ? 25 : -25), 50, 200);
                pConfig->N(key + "/Size") = size;
                if (controls->Value(uniform))
                    for (int i = 0; i < count; ++i)
                        pConfig->N(EspField(prefix, i).sKey + "/Size") = size;
            }
            if (controls->Click(target, 1)) Open(EspEditor(tag.Item, tag.iId, fX, fY));
        }
        if (IsMarker(tag.iId) || !controls->Drag(target, key) || !moving) continue;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        std::array<float, 4> distance{fabsf(fX - frame.x), fabsf(fY - frame.y), fabsf(fX - frame.Right()), fabsf(fY - frame.Bottom())};
        int edge = int(std::ranges::min_element(distance) - distance.begin());
        auto a = edge == 2 ? frame.Right() : frame.x, top = edge == 3 ? frame.Bottom() : frame.y;
        auto end = controls->Pos(a + (edge % 2 ? frame.w : 0), top + (edge % 2 ? 0 : frame.h));
        pDraw->AddLine(controls->Pos(a, top), end, Accent, 2 * fScale);
        vector<Tag *> peers;
        for (auto &other : tags)
            if (&tag != &other && !IsMarker(other.iId) && other.iEdge == edge && IsBar(tag.iId) == IsBar(other.iId)) peers.push_back(&other);
        std::ranges::stable_sort(peers, [](Tag *x, Tag *y) { return x->iOrder < y->iOrder; });
        auto insertBefore = [&](Tag *other) {
            auto b = other->Bounds;
            if (!IsBar(tag.iId) && edge % 2 == 0) return fY < b.Cy();
            if (!IsBar(tag.iId) && b.Has(fX, fY) && b.w < frame.w * .5f) return fX < b.Mid();
            float x = edge == 0 ? frame.x : frame.Right();
            float y = edge == 1 ? frame.y : frame.Bottom();
            return distance[edge] < (edge % 2 ? fabsf(b.Cy() - y) : fabsf(b.Mid() - x));
        };
        auto position = std::ranges::find_if(peers, insertBefore);
        peers.insert(position, &tag);
        pConfig->N(key + "/Edge") = edge;
        int order = 0;
        for (auto *peer : peers)
            pConfig->N(peer->Item.sKey + "/Order") = order++;
    }
    if (bInput && Items.sNumberKey.starts_with("caption/"))
    {
        auto current = [&](const Tag &tag) { return Items.sNumberKey == "caption/" + tag.Item.sKey; };
        auto item = std::ranges::find_if(tags, current);
        if (item == tags.end())
            Items.sNumberKey.clear();
        else
        {
            const float x = clamp(item->Bounds.Mid() - 90, large ? 10.f : 608.f, 810.f);
            Box field{x, item->Bounds.Cy() - 17, 180, 34};
            controls->Panel(field, 9, Themed(Rgb(0x20212c), Rgb(0xf4f6fd)));
            bool focus = std::exchange(Items.bNumberFocus, false);
            controls->Input(field, Items.sNumberKey, Items.sNumber, EspText(item->iId), focus, ImGuiInputTextFlags_AutoSelectAll);
            bool cancel = ImGui::IsKeyPressed(ImGuiKey_Escape);
            if (!focus && (ImGui::IsItemDeactivated() || ImGui::IsKeyPressed(ImGuiKey_Enter) || cancel))
            {
                if (!cancel) pConfig->S(item->Item.sKey + "/Text") = Items.sNumber;
                Items.sNumberKey.clear();
            }
            overTag = true;
        }
    }
    if (!large && !overTag && controls->Hover(r))
    {
        if (controls->Tap(r) && ImGui::GetIO().MouseClickedLastCount[0] == 2) Show(PlayerLarge);
        if (controls->Click(r, 1)) Submenu(Next("Preview settings"), {fX, fY, 30, 30});
    }
}
