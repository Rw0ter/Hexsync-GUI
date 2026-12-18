#include "ItemData.h"
#include "UI/Menu.h"
#include <numeric>

using ItemData::Default;
using ItemData::Rarity;
using ItemData::Subtitle;

namespace
{
int AgentRank(int id)
{
    constexpr int first[] = {110, 115, 37, 38, 39, 40, 114, 41, 42};
    return int(std::ranges::find(first, id) - std::begin(first));
}

vector<int> FinishOrder(int id, const vector<Finish> &catalog)
{
    vector<int> order(catalog.size());
    std::iota(order.begin(), order.end(), 0);
    if (id == 86)
    {
        // Old presets may still contain a patch index. The selectable list is pins, medals and coins.
        std::erase_if(order, [&](int i) { return catalog[i].sKey.starts_with("patch_"); });
        std::ranges::stable_sort(order, std::greater<int>{}, [&](int i) { return catalog[i].iRank; });
    }
    if (id == 87) std::ranges::stable_sort(order, [&](int a, int b) { return catalog[a].sName < catalog[b].sName; });
    if (CCatalog::Hands(id) && id != 85) order.erase(order.begin());
    if (id == 79 && catalog.size() == 13) return {1, 3, 7, 9, 12, 2, 10, 11, 4, 6, 8, 5};
    if (id != 15 || order.size() <= 5) return order;
    if (!catalog[1].sKey.contains("phase1") || !catalog[5].sKey.contains("phase3")) return order;

    std::swap(order[1], order[5]);
    auto slot = std::ranges::find(catalog, "glock_jdpeek", &Finish::sKey);
    if (slot != catalog.end() && order.size() > 8 && catalog[8].sKey == "glock_shinobu") std::swap(order[8], order[slot - catalog.begin()]);
    return order;
}
} // namespace

const vector<int> &CMenu::ItemOrder(int model, bool agents)
{
    const int team = Team();
    const auto &last = Listing;
    if (last.iModel == model && last.bAgents == agents && last.iTeam == team && last.iSort == iSort && last.sFilter == sFilter) return last.Order;

    const auto &catalog = pCatalog->Items.at(model);
    auto order = agents ? ModelOptions(15) : FinishOrder(model, catalog);
    auto name = [&](int i) -> const string & { return agents ? ItemName(i) : catalog[i].sName; };
    if (agents && team) std::ranges::stable_sort(order, std::less<int>{}, AgentRank);
    if (!sFilter.empty())
    {
        std::erase_if(order, [&](int i) {
            const auto &entry = agents ? pCatalog->Items[i][0] : catalog[i];
            return !Matches(name(i), sFilter) && !Matches(entry.sKey, sFilter);
        });
    }
    if (iSort == 2) std::ranges::sort(order, [&](int a, int b) { return name(a) < name(b); });
    if (iSort == 1)
    {
        if (model == 86 || model == 87)
            std::ranges::stable_sort(order, [&](int a, int b) { return catalog[a].sPattern > catalog[b].sPattern; });
        else
            std::ranges::sort(order, std::greater<int>());
    }
    Listing = {model, team, iSort, agents, sFilter, std::move(order)};
    return Listing.Order;
}

void CMenu::Stamps(float x, float y, const string &prefix)
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    int &mode = c.N(prefix + "move");
    controls->Text(x, y - 46, "Moving Toggle", mode ? Accent : Dim, 16, 1);
    if (controls->Click({x - 124, y - 60, 126, 26})) mode ^= 1;
    auto sheet = [&](float cx, float cy, float k, bool hover) {
        controls->Dot(cx, cy, 18 * k, hover ? Accent : Rgb(0x3b474e));
        Box paper{cx - 16 * k, cy - 16 * k, 32 * k, 32 * k};
        controls->Gradient(paper, Rgb(0x364049), Rgb(0x11141a), 16 * k, true);
        auto point = [&](float dx, float dy) { return controls->Pos(cx + dx * k, cy + dy * k); };
        auto tri = [&](float ax, float ay, float bx, float by, float ux, float uy, Color col) {
            pDraw->AddTriangleFilled(point(ax, ay), point(bx, by), point(ux, uy), Alpha(col, fAlpha));
        };
        tri(-21, 2, -20, -21, 10, -20, Rgb(0x11131b));
        tri(-18, 0, 7, -17, 1, -4, Rgb(0x11141b));
        tri(-18, 0, 7, -17, 1, -6, Rgb(0x58646c));
        tri(-18, 0, 1, -6, -4, -2, Rgb(0x3b4951));
    };
    if (controls->Button({x - 106, y - 32, 106, 32}, "stickers", "", 0, Accent, true))
        Open({Sticker, {x - 266, y + 10, 266, 212}, {}, "Stickers", prefix});
    sheet(x - 87, y - 16, .55f, false);
    controls->Text(x - 69, y - 16, "Stickers", Accent, 21);
    controls->Picture("detach", {x - 135, y - 27, 22, 22}, Rgb(0xffce5b));
    controls->Picture("detach", {x - 310, y + 14, 32, 32}, Rgb(0xc29a47));
    for (int i = 0; i < 5; ++i)
    {
        Box r{x - 260 + i * 52.f, y + 11, 40, 39};
        string key = prefix + "sticker" + to_string(i);
        int &st = c.N(key);
        if (st > 0)
            controls->Picture("decal" + to_string(st - 1), r);
        else
            sheet(r.Mid(), r.Cy(), 1, controls->Hover(r));
        if (controls->Click(r))
        {
            iSticker = i;
            Open({Sticker, {r.x - 110, r.y + 42, 266, 212}, {}, "Stickers", prefix});
        }
        if (controls->Click(r, 1))
        {
            st = 0;
            c.N(key + "x") = c.N(key + "y") = 0;
        }
    }
}

void CMenu::ItemView(bool large)
{
    auto controls = CItems::Mark();
    bool agent = iSlot == 15;
    int id = Model(iSlot);
    bool gloves = CCatalog::Hands(id);
    bool collectible = !CCatalog::Mesh(id);
    auto &cat = pCatalog->Items[id];
    int &skin = Skin(id);
    string prefix = ItemKey(id);
    auto &finish = cat[skin];
    auto name = collectible ? string{} : pConfig->S(prefix + "name");
    string title = collectible ? finish.sName : ItemName(id);
    if (!agent && !collectible && skin) title += " | " + finish.sName;
    if (gloves && id != 85) title = "★ " + title;
    if (!name.empty()) title = name + "  ·  " + title;
    const float mid = large ? fCanvasWidth * .5f : 606.f;
    const float bar = large ? std::min(688.f, fCanvasWidth * .6f) : 375.f;
    bool decorated = !agent && !collectible && skin != 0;
    bool hasEmblem = !gloves && !finish.sEmblem.empty() && finish.sEmblem != "-";
    float k = large ? clamp(std::min(fCanvasHeight / 900.f, fCanvasWidth / 1450.f), .60f, 1.f) : 1;
    float line = large ? 135 * k : gloves ? 82 : 81;
    if (large)
    {
        auto description = ((decorated && !gloves) || collectible) ? Subtitle(finish) : string{};
        float badge = 0, gap = 0, size = 94 * k;
        if (decorated && hasEmblem && pGraphics->Image(finish.sEmblem))
        {
            auto span = pGraphics->ArtBounds(finish.sEmblem).second;
            badge = size * span.x / std::max(span.x, span.y);
            gap = 30 * k;
        }
        float room = std::max(1.f, fCanvasWidth - 152 - badge - gap);
        float heading = 55 * k, caption = 42 * k;
        auto measure = [&] { return std::max(controls->Width(title, heading), controls->Width(description, caption)); };
        float fit = clamp(room / std::max(1.f, measure()), .68f, 1.f);
        heading *= fit;
        caption *= fit;
        float width = std::min(room, measure());
        float left = mid - (badge + gap + width) * .5f;
        if (badge) Artwork(finish.sEmblem, {left, (line - size) * .5f, badge, size});
        float x = badge ? left + badge + gap : mid;
        float align = badge ? 0.f : .5f;
        float y = !description.empty() ? 46.f * k : decorated ? 52.f * k : line * .5f;
        controls->Text(x, y, title, White, heading, align, nullptr, room);
        controls->Text(x, 96 * k, description, Ink, caption, align, nullptr, room);
    }
    else if (decorated)
    {
        if (hasEmblem) Artwork(finish.sEmblem, {mid - 160, (line - 55) * .5f, 55, 55});
        float x = hasEmblem ? mid - 92 : mid;
        auto description = gloves ? string{} : Subtitle(finish);
        float space = hasEmblem ? 345 : 550;
        float align = hasEmblem ? 0 : .5f;
        float titleY = description.empty() ? (gloves ? 27.5f : 30.f) : 28.f;
        controls->Text(x, titleY, title, White, 31, align, nullptr, space);
        controls->Text(x, 58, description, Ink, 24, align, nullptr, space);
    }
    else
    {
        float fit = clamp(592.f / std::max(1.f, controls->Width(title, 31)), .65f, 1.f);
        auto subtitle = collectible ? Subtitle(finish) : string{};
        float x = mid - .5f * std::min(600.f, controls->Width(title, 31 * fit));
        controls->Text(x, 29, title, White, 31 * fit, 0, nullptr, 600);
        if (!subtitle.empty()) controls->Text(x, 57, subtitle, Ink, 23.5f);
    }
    int titleRank = agent && id != Default[Team()][15] ? 5 : finish.iRank;
    controls->Fill({mid - bar / 2, line, bar, gloves ? 6.f : 7.f}, Rarity(titleRank));
    if (controls->Tool((large ? fCanvasWidth : 1000) - 33, large ? 42.f : 30.f, 0xf00d, "Close"))
    {
        Back();
        return;
    }
    if (!large && skin && controls->Tool(922, 30, 0xf2ed, "Remove skin", Red))
    {
        if (gloves)
        {
            pConfig->N(SlotKey() + "19") = 85;
            fGloveStart = fTime;
            return;
        }
        skin = 0;
    }
    float left = large ? 30.f : 243.f, bot = large ? fCanvasHeight - 31 : 363.f;
    if (large && gloves)
    {
        float y = line + 16 + fCanvasHeight * .067f;
        DrawModel({0, y, fCanvasWidth, fCanvasHeight - y}, id, skin, prefix);
    }
    if (!agent && !collectible && controls->Tool(left, bot, 0xf1de, "Options"))
        Open({Options, {left + 27, bot - 186, 331, 747}, {}, "Options", prefix});
    if (large && !agent && iSlot < 15 && iSlot % 3 == 2 && CCatalog::Mesh(id))
    {
        auto hint = bInspectCloser ? "Fit to Window" : "Zoom In";
        if (controls->Tool(left + 37, bot, 0xf002, hint, bInspectCloser ? Accent : Ink)) bInspectCloser = !bInspectCloser;
    }
    if (!large || gloves)
    {
        if (!large && controls->Tool(left + (agent || collectible ? 0 : 37), bot + (agent ? 357 : 0), 0xf065, "Toggle Big Preview"))
            Show(Inspector);
        static constexpr int teamOnly[] = {0, 4, 5, 11, 15, 16, 18, 19, 20, 21, 44, 47, 49, 53, 54, 62, 63};
        bool both = !agent && !collectible && std::ranges::find(teamOnly, id) == std::end(teamOnly);
        const auto other = "loadout/" + to_string(1 - Team()) + "/";
        const auto dest = other + "item" + to_string(id) + "/";
        const auto otherSlot = other + to_string(iSlot);
        bool shared = ReadValue(otherSlot) == id && ReadValue(dest + "skin") == skin;
        if (both && controls->Tool(left + (large ? 37 : 75), bot, 0xf560, "Apply to Both Teams", shared ? Accent : Ink))
        {
            auto copyValues = [&](auto &values) {
                std::erase_if(values, [&](const auto &v) { return v.first.starts_with(dest); });
                auto source = values;
                for (auto &[key, value] : source)
                    if (key.starts_with(prefix)) values[dest + key.substr(prefix.size())] = value;
            };
            copyValues(pConfig->Numbers);
            copyValues(pConfig->Text);
            pConfig->N(otherSlot) = id;
            Toast("Applied to both teams");
        }
        if (agent && controls->Tool(left + 37, 720, 0xf2f1, "Replay entrance")) fAgentStart = fTime;
    }
    if (!agent && id < 77) Stamps((large ? fCanvasWidth : 1000) - 16, large ? fCanvasHeight - 89 : 330, prefix);
    if (large)
    {
        if (gloves) return;
        float h = agent ? std::min(fCanvasHeight - 262, 925.f) : fCanvasHeight - line - 116;
        float y = agent ? (fCanvasHeight - h) * .5f + std::min(26.f, fCanvasHeight * .02f) : line + 16;
        if (collectible)
            Artwork(cat[skin].sIcon, {40, y + .1f * h, fCanvasWidth - 80, h * .8f});
        else
            DrawModel({40, y, fCanvasWidth - 80, h}, id, skin, prefix);
        return;
    }
    if (agent)
        DrawModel({222, 128, 303, 577}, id, skin, prefix);
    else
    {
        if (collectible)
            Artwork(cat[skin].sIcon, id == 87 ? Box{487, 110, 266, 195} : Box{466, 123, 280, 225});
        else
            DrawModel({223, 90, 765, 298}, id, skin, prefix);
        controls->Rule(214, 394, 785);
    }
    float y = agent ? 100.f : 408.f, x = agent ? 538.f : 224.f;
    if (!agent && !collectible)
    {
        auto caption = (id == 85 ? "" : "★ ") + ItemName(id);
        Box pick = gloves ? Box{338, 343.5f, controls->Width(caption, 21.5f) + 15, 39} : Box{x, y, 156, 32};
        if (gloves)
        {
            if (controls->Hover(pick)) controls->Fill(pick, Field, 7);
            controls->Text(345, 362, caption, Ink, 21.5f);
        }
        else
        {
            controls->Panel(pick, 7, Field);
            Items.ChoicePreview({x + 8, y, 120, 32}, "inventory/model", ItemName(id), Ink, 21, controls->Hover(pick));
            controls->Icon(x + 138, y + 16, 0xf078, Ink, 12);
        }
        if (controls->Click(pick))
        {
            auto models = ModelOptions(iSlot);
            float h = std::min(442.f, 13 + 39.f * models.size()), w = pick.w;
            for (int model : models)
                w = std::max(w, controls->Width(ItemName(model), 21.5f) + 44);
            if (gloves)
                Open({PickModel, {pick.Right() + 3, 272, 375, 364}, {}, "Gloves"});
            else
                Open({PickModel, {pick.Mid() - w * .5f, pick.Cy() - h * .5f, w, h}});
        }
        if (!gloves) x += 162;
    }
    Box sort{x, y, 112, 32};
    controls->Panel(sort, 7, Field);
    controls->Text(x + 8, y + 16, ItemData::SortNames[iSort], Ink, 21);
    controls->Icon(x + 96, y + 16, 0xf078, Ink, 12);
    if (controls->Click(sort)) Open({PickModel, {sort.x, sort.Cy() - 65.5f, sort.w, 131}, {}, "Sort"});
    x += 119;
    Box search{x, y, 984 - x, 32};
    controls->Panel(search, 7, Field);
    if (controls->Input(search, "skinsearch", sFilter, "Search")) Scroll["skins"] = Motion["scrollskins"] = 0;

    const int cols = agent ? 3 : 5;
    Box grid = agent ? Box{538, 140, 447, 618} : collectible ? Box{224, 450, 761, 302} : Box{224, 452, 761, 306};
    const auto &order = ItemOrder(id, agent);
    if ((gloves || collectible) && !iSort && sFilter.empty() && fTime - fGloveStart <= fDelta + .0001f)
    {
        int lineIndex = int(std::ranges::find(order, skin) - order.begin()) / cols;
        Scroll["skins"] = Motion["scrollskins"] = std::max(0, lineIndex * 156 - 6);
    }
    const auto rows = (order.size() + cols - 1) / cols;
    float top = grid.y - controls->Scroller("skins", grid, 156.f * rows);
    controls->Clip(grid);
    if (order.empty()) controls->Text(grid.Mid(), grid.y + 72, "No results", Muted, 22, .5f);
    const Color hovered = Themed(Rgb(0x262837), Rgb(0xcfcfd1, 175));
    const Color idle = Themed(Rgb(0x1b1b25, 140), Rgb(0xf1f1f1, 142));
    const int first = std::max(0, int((grid.y - top) / 156.f)) * cols;
    const int end = std::min(int(order.size()), (int((grid.Bottom() - top) / 156.f) + 1) * cols);
    const float w = agent ? 149.f : 151.25f;
    for (int cell = first; cell < end; ++cell)
    {
        const int i = order[cell];
        Box r{grid.x + (cell % cols) * w, top + 156 * (cell / cols), w - 6, 126};
        const auto &f = agent ? pCatalog->Items[i][0] : cat[i];
        bool sel = agent ? i == id : i == skin;
        Box hit{r.x, r.y, r.w, 151};
        bool hover = controls->Hover(hit);
        float glow = controls->Animate("item-hover/" + to_string(cell), float(hover), 19);
        controls->Panel(r, 11, Mix(idle, hovered, glow));
        if (collectible)
            Artwork(f.sIcon, id == 87 ? Box{r.Mid() - 55, r.Cy() - 48, 110, 90} : Box{r.Mid() - 61, r.Cy() - 51, 122, 99});
        else
            controls->Picture(f.sIcon, agent ? r.In(10.f) : Box{r.Mid() - 66, r.Cy() - 51, 132, 99});
        if (sel)
        {
            controls->Dot(r.Right() - 12, r.y + 12, 6, Accent);
            controls->Dot(r.Right() - 12, r.y + 12, 4.6f, Rgb(0x16171c));
            controls->Dot(r.Right() - 12, r.y + 12, 2.6f, Accent);
        }
        int rank = agent ? (i == Default[Team()][15] ? 0 : 5) : f.iRank;
        controls->Fill({r.x, r.Bottom() - 4, r.w, 4}, Rarity(rank));
        auto &timer = Motion["item-label/" + to_string(cell)];
        timer = hover ? timer + fDelta : 0;
        controls->Marquee({r.x, r.Bottom(), r.w - 4, 30}, agent ? ItemName(i) : f.sName, White, 19, timer);
        if (hover)
        {
            iHovered = agent ? i : id;
            iHoverSkin = agent ? 0 : i;
            HintBox = hit;
        }
        if (controls->Click(hit))
        {
            if (agent)
            {
                pConfig->N(SlotKey() + "15") = i;
                fYaw = fPitch = 0;
            }
            else
                skin = i;
        }
    }
    controls->EndClip();
}

void CMenu::ItemPane(Popup &p)
{
    auto controls = CItems::Mark();
    auto b = p.Bounds;
    if (p.Type == Sticker)
    {
        controls->Text(b.x + 15, b.y + 20, "Stickers", White, 22, 0, pBold);
        if (controls->Tool(b.Right() - 24, b.y + 21, 0xf2ed, "Clear slot", Red))
        {
            pConfig->N(p.sKey + "sticker" + to_string(iSticker)) = 0;
            Close();
        }
        Box view{b.x + 4, b.y + 39, b.w - 8, b.h - 44};
        float offset = controls->Scroller("decals", view, 53 * ((pCatalog->iDecals + 4) / 5));
        controls->Clip(view);
        for (int i = 0; i < pCatalog->iDecals; i++)
        {
            Box r{b.x + 6 + 51 * (i % 5), b.y + 43 + 53 * (i / 5) - offset, 49, 49};
            if (r.Bottom() < view.y || r.y > view.Bottom()) continue;
            if (controls->Hover(r)) controls->Fill(r, Field, 8);
            controls->Picture("decal" + to_string(i), r);
            if (controls->Click(r))
            {
                pConfig->N(p.sKey + "sticker" + to_string(iSticker)) = i + 1;
                Close();
            }
        }
        controls->EndClip();
        return;
    }

    const bool wear = p.sTitle == "Wear", sort = p.sTitle == "Sort", gloves = p.sTitle == "Gloves";
    vector<int> values;
    if (wear)
        values = {0, 9, 19, 40, 60};
    else if (sort)
        values = {0, 1, 2};
    else
        values = ModelOptions(iSlot);
    int active = sort ? iSort : Model(iSlot);
    if (wear) active = values[ItemData::WearIndex(controls->Value(p.Value))];
    Box view = b.In(wear ? 7.f : 6.5f);
    if (gloves)
    {
        controls->Text(b.Mid(), b.y + 23, "Gloves", White, 22.5f, .5f, pBold);
        view = {b.x + 7.5f, b.y + 47.5f, b.w - 15, b.h - 52};
    }

    const auto key = "pick" + to_string(iSlot) + p.sTitle;
    const Color highlight = Themed(Rgb(0xffffff, 17), Rgb(0x182245, 24));
    const Color normal = Themed(Rgb(0xbebec5), Rgb(0x464651));
    float y = view.y - controls->Scroller(key, view, 39.f * values.size());
    if (39.f * values.size() > view.h) view.w -= 9;
    controls->Clip(view);
    for (int i = 0; i < int(values.size()); ++i, y += 39)
    {
        Box row{view.x, y, view.w, 39};
        if (row.Bottom() <= view.y || y >= view.Bottom()) continue;
        float hover = controls->Animate(key + "/" + to_string(i), controls->Hover(row) ? 1.f : 0.f, 25);
        controls->Fill(row, Alpha(highlight, hover), 10);
        auto color = Mix(normal, White, std::max(hover, float(values[i] == active)));
        string label;
        if (wear)
            label = ItemData::WearNames[i];
        else if (sort)
            label = ItemData::SortNames[i];
        else
            label = ItemName(values[i]);
        if (gloves)
            controls->Text(b.x + 87, row.Cy(), "★ " + label, color, 21.5f, 0, nullptr, row.w - 93);
        else
            controls->Text(b.x + 22, row.Cy(), label, color, 21.5f, 0, nullptr, row.w - 21);

        if (!controls->Click(row)) continue;
        if (wear)
            controls->Base(p.Value) = values[i];
        else if (sort)
            iSort = i;
        else
        {
            pConfig->N(SlotKey() + to_string(iSlot)) = values[i];
            fYaw = fPitch = fSwing = fIdle = 0;
            fGloveStart = fTime;
            sFilter.clear();
        }
        if (!wear) Scroll["skins"] = Motion["scrollskins"] = 0;
        Close();
    }
    controls->EndClip();
}

void CMenu::ItemOptions(Popup &p)
{
    auto controls = CItems::Mark();
    auto b = p.Bounds;
    const auto &key = p.sKey;
    float x = b.x + 9, y = b.y;
    auto &c = *pConfig;
    controls->Text(x + 8, y + 24, "Options", White, 23, 0, pBold);
    const Color panel = Themed(Rgb(0x111219, 84), Rgb(0xf1f1f1, 142));
    auto card = [&](float top, float height) { controls->Panel({x, y + top, 313, height}, 18, panel); };
    auto row = [&](float at, Setting field, string suffix = "") {
        field.sKey = key + (suffix.empty() ? field.sLabel : suffix);
        controls->Row({x, y + at - 20, 313, 40}, field, true);
    };
    auto input = [&](float at, string label, string id, bool numeric = false) {
        bool inactive = numeric && !ReadValue(key + "StatTrak");
        controls->Text(x + 23, y + at + 1, label, inactive ? Muted : Ink, 21.6f);
        Box r{x + 183, y + at - 15, 107, 30};
        controls->Fill(r, inactive ? Alpha(Field, .6f) : Field, 8);
        bool enabled = bInput;
        if (bUsed) bInput = false;
        const auto field = key + id;
        const auto flags = numeric ? ImGuiInputTextFlags_CharsDecimal : 0;
        controls->Input(r, field, c.S(field), numeric ? "0" : "", false, flags);
        bInput = enabled;
    };
    card(49, 136);
    input(76, "Name", "name");
    row(117, Range("Seed", 0, 1000));
    Setting colors{key + "Colors", "Colors", Swatch, 0};
    controls->Text(x + 23, y + 157, "Colors", Ink, 21.6f);
    Box swatch{x + 265, y + 146, 20, 20};
    if (controls->Hover(swatch.In(-5))) controls->Fill(swatch.In(-5), Rgb(0xffffff, 18), 8);
    int model = Model(iSlot), skin = Skin(model);
    auto chip = [&](int i) {
        int saved = ReadValue(colors.sKey + (i ? to_string(i) : ""));
        return saved ? Color(saved) : ItemColor(model, skin, i);
    };
    controls->Gradient(swatch, chip(0), chip(1), 7);
    Fields[colors.sKey] = colors;
    RightClick({x, y + 137, 313, 39}, colors);
    if (controls->Click(swatch.In(-7))) Open({Colors, {b.x + 307, y + 40, 331, 464}, colors, "Colors", colors.sKey});
    card(194.5f, 96);
    auto wear = Range("Wear", 0, 100, "%");
    wear.sKey = key + "Wear";
    int w = controls->Value(wear);
    Box wearRow{x + 8, y + 202.5f, 297, 40};
    if (controls->Hover(wearRow) || Stack.back().sTitle == "Wear")
        controls->Fill(wearRow, Themed(Rgb(0xffffff, 12), Rgb(0x243359, 12)), 11);
    controls->Text(x + 23, y + 223, "Wear", Ink, 21.6f);
    controls->Text(x + 274, y + 223, ItemData::WearNames[ItemData::WearIndex(w)], Ink, 20, 1);
    controls->Icon(x + 284, y + 222, 0xf054, Ink, 13);
    if (controls->Click(wearRow)) Open({PickModel, {b.Right() - 9, wearRow.Cy() - 52.25f, 175, 209}, wear, "Wear"});
    Box line{x + 23, y + 257, 266, 8};
    if (controls->Drag(line.In(-8), wear.sKey))
    {
        int percent = int(std::round(100 * (fX - line.x) / line.w));
        w = controls->Base(wear) = clamp(percent, 0, 100);
    }
    Fields[wear.sKey] = wear;
    RightClick({x, y + 195, 313, 95}, wear);
    constexpr float widths[] = {.07f, .08f, .23f, .07f, .55f};
    constexpr int palette[] = {0x198692, 0x9ec242, 0xffdd49, 0xff9546, 0xf15538};
    controls->Border(line.In(-1.5f), 5, Rgb(0xffffff, 23));
    float dx = line.x;
    for (int i = 0; i < 5; i++)
    {
        ImDrawFlags flags = ImDrawFlags_RoundCornersNone;
        if (i == 0) flags = ImDrawFlags_RoundCornersLeft;
        if (i == 4) flags = ImDrawFlags_RoundCornersRight;
        auto start = controls->Pos(dx, line.y);
        dx += line.w * widths[i];
        auto end = controls->Pos(dx + .35f, line.Bottom());
        pDraw->AddRectFilled(start, end, Alpha(Rgb(palette[i]), fAlpha), 4 * fScale, flags);
    }
    controls->Gradient(line, Rgb(0xffffff, 29), Rgb(0, 17), 4, true);
    float mark = line.x + line.w * w / 100;
    auto left = controls->Pos(mark - 4, y + 250);
    auto right = controls->Pos(mark + 4, y + 250);
    pDraw->AddTriangleFilled(left, right, controls->Pos(mark, y + 255), Alpha(White, fAlpha));
    card(300, 96);
    row(328, Choice("StatTrak", "None|Static|Increment"));
    input(367, "Value", "value", true);
    card(405.5f, 333);
    int i = 0;
    for (auto &name : Split("Model|Overlay|Arms|Overlay"))
    {
        row(434 + i * 39.5f, Choice(name, ModelStyles, 0, false, false, 0x303652), name + to_string(i));
        i++;
    }
    row(591.5f, Toggle("Colorize StatTrak", 0, false, 0xffffff));
    row(631, Toggle("Glow", 0, false, 0xecebf0));
    row(670.5f, Toggle("Cloth Physics", 1));
    row(710, Toggle("Remove Sleeves"));
}
