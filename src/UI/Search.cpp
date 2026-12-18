#include "UI/Language.h"
#include "UI/Menu.h"
#include "UI/Pages/PageCatalog.h"
#include "imgui_internal.h"
#include <cctype>

namespace
{
const string Pages[] = {"Rage", "Legit", "Players", "World", "Inventory", "Miscellaneous", "Extensions"};

bool ExactLabel(const string &name, const string &word)
{
    return (name.size() == word.size() && Matches(name, word)) || Localized(name) == word;
}

// The inventory grid expects an item or finish name, without the page name or extra spaces.
string InventoryFilter(const vector<string> &words)
{
    string filter;
    for (const auto &word : words)
    {
        if (word.empty() || ExactLabel(Pages[Inventory], word)) continue;
        if (!filter.empty()) filter += ' ';
        filter += word;
    }
    return filter;
}

vector<string> Breadcrumbs(Page page, const string &section, const vector<string> &path)
{
    vector<string> names{page <= Legit ? "AIMBOT" : "COMMON"};
    if (page == Players || page == World) names.push_back("Visuals");
    names.push_back(Pages[page]);
    if (!section.empty()) names.push_back(section);
    names.insert(names.end(), path.begin(), path.end());
    return names;
}

string SectionTitle(string s)
{
    if (std::ranges::any_of(s, [](unsigned char c) { return std::islower(c); })) return s;
    bool first = true;
    for (auto &c : s)
    {
        if (!first) c = char(std::tolower(static_cast<unsigned char>(c)));
        first = (c == ' ');
    }
    if (s == "World Esp") return "World ESP";
    if (s == "Hud") return "HUD";
    return s;
}
} // namespace

void CMenu::CollectResults()
{
    // Looking up defaults must not mark the selected preset as modified.
    auto selection = pConfig->Text.find("weapon");
    const string weapon = selection == pConfig->Text.end() ? "Global" : selection->second;
    auto level = pConfig->Numbers.find("map");
    const int map = level == pConfig->Numbers.end() ? 0 : level->second;
    const int team = Team(), watermarkItems = WatermarkLayoutMask();
    const bool sameSearch = Results.query == sSearch && Results.weapon == weapon && Results.map == map && Results.team == team;
    if (sameSearch && Results.watermarkItems == watermarkItems) return;
    Results = {sSearch, weapon, map, team, watermarkItems};
    if (!sameSearch) Scroll["results"] = Motion["scrollresults"] = 0;
    auto &groups = Results.groups;
    auto tokens = Split(sSearch, ' ');
    std::erase(tokens, string{});
    if (tokens.empty())
    {
        Results.height = 66;
        return;
    }
    auto exactPage = [&](const string &name) { return tokens.size() == 1 && ExactLabel(name, tokens.front()); };
    bool pageOnly = std::ranges::any_of(Pages, exactPage);
    const auto catalog = PageCatalog(weapon, map);
    // Directly naming a submenu searches its branch before inventory or preview labels.
    const bool branch = !pageOnly && std::ranges::any_of(catalog, [&](const auto &e) {
        return e.path.empty() && e.field.Type == Arrow && exactPage(e.field.sLabel);
    });
    for (const auto &entry : catalog)
    {
        if (pageOnly && !exactPage(Pages[entry.page])) continue;
        if (!WatermarkRowVisible(entry.field, watermarkItems)) continue;
        if (branch && !(entry.path.empty() ? entry.field.Type == Arrow && exactPage(entry.field.sLabel) : exactPage(entry.path.front())))
            continue;
        auto path = Breadcrumbs(entry.page, entry.group, entry.path);
        path.push_back(entry.field.sLabel);
        if (!std::ranges::all_of(tokens, [&](const string &word) {
                return std::ranges::any_of(path, [&](const string &name) { return Matches(name, word) || Matches(Localized(name), word); });
            }))
            continue;
        auto group = std::ranges::find_if(groups, [&](const ResultGroup &g) {
            if (g.page != entry.page || g.section != entry.group || g.path != entry.path) return false;
            return g.page != Players || g.fields.front().sKey.starts_with("2/1/") == entry.field.sKey.starts_with("2/1/");
        });
        if (group == groups.end())
        {
            groups.push_back({entry.page, entry.group, entry.path, {}});
            group = groups.end() - 1;
        }
        group->fields.push_back(entry.field);
    }
    // Search the selected loadout's item names and finishes as well as the settings catalog.
    ResultGroup inventory{Inventory, {}, {}, {}};
    const auto filter = InventoryFilter(tokens);
    const bool allItems = filter.empty() || Matches(Pages[Inventory], filter) || Matches(Localized(Pages[Inventory]), filter);
    for (int slot = 0; slot < 21 && !branch && (!pageOnly || exactPage(Pages[Inventory])); ++slot)
    {
        int model = Model(slot);
        const auto &title = ItemName(model);
        const auto &items = pCatalog->Items[model];
        bool match = allItems || Matches(title, filter);
        if (match || std::ranges::any_of(items, [&](const auto &item) {
                return !item.sKey.starts_with("patch_") && (Matches(item.sName, filter) || Matches(item.sKey, filter));
            }))
            inventory.fields.push_back({to_string(slot), title, Arrow, int(match)});
    }
    if (!inventory.fields.empty()) groups.push_back(std::move(inventory));
    std::stable_sort(groups.begin(), groups.end(), [](const ResultGroup &a, const ResultGroup &b) { return a.path.size() < b.path.size(); });
    // A page-name match in the reference includes six groups, starting with its top-level panels.
    if (pageOnly && groups.size() > 6) groups.resize(6);
    for (const auto &group : groups)
        Results.height += 46 + group.Height();
    if (groups.empty())
        Results.height = 66;
    else if (groups.back().WorldItems())
        Results.height += 4;
}

void CMenu::LocateResult(const ResultGroup &group)
{
    Go(group.page);
    if (group.page == Players && !group.fields.empty()) pConfig->Ui.N("side") = group.fields.front().sKey.starts_with("2/1/");
    bSearch = group.path.empty();
    bFocus = false;
    ImGui::ClearActiveID();
    if (group.page == Misc) Scroll["misc"] = Motion["scrollmisc"] = 0;
    if (group.page == Players && group.section == "ESP Items")
    {
        bSearch = false;
        LocatePlayerItem(group.fields.front().sKey);
        return;
    }
    if (group.path.empty()) return;
    fPage = 1;
    vector<string> path;
    const auto catalog = PageCatalog(Results.weapon, Results.map);
    const auto &target = group.fields.front().sKey;
    for (const auto &name : group.path)
    {
        if (name == "Ambience" && group.page == World)
        {
            bSearch = false;
            Show(Ambience);
            path.push_back(name);
            continue;
        }
        auto entry = std::ranges::find_if(catalog, [&](const auto &e) {
            return group.page == e.page && group.section == e.group && e.path == path && name == e.field.sLabel &&
                   target.starts_with(e.field.sKey);
        });
        if (entry == catalog.end()) break;
        if (entry->field.iColor && entry->field.sKey.starts_with("map"))
        {
            const auto &f = entry->field;
            Setting color{f.sKey + ".rgb", name, Swatch, int(Rgb(f.iColor))};
            float h = name == "Sky" ? 708.f : name == "Nightmode" ? 533.f : name == "Sunlight" ? 621.f : name == "Fog" ? 619.f : 613.f;
            Open({Colors, {fX + 23, fY - h * .25f, 330, h}, color, name, color.sKey, "", EnvironmentRows(color)});
        }
        else
            pendingPath.push_back(entry->field.sKey);
        path.push_back(name);
    }
}

// Follow the live controls on the target page. Each parent supplies the position of its own child.
bool CMenu::FollowResult(const Setting &field, Box button)
{
    if (pendingPath.empty() || pendingPath.front() != field.sKey) return false;
    pendingPath.erase(pendingPath.begin());
    const auto depth = Stack.size();
    Submenu(field, button);
    if (field.Type == Arrow && depth == 0 && !Stack.empty())
    {
        auto &p = Stack.back();
        p.Bounds.x = button.Right() + 10;
        if (p.Bounds.Right() > PopupLimit.x - 7 && button.x - p.Bounds.w > 7 - Origin.x) p.Bounds.x = button.x - p.Bounds.w - 10;
        FitPopup(p);
    }
    return true;
}

void CMenu::SearchResults()
{
    CollectResults();
    const float height = std::min(564.f, Results.height);
    Box pane{226, 59, 760, height};
    Box outer{226, 14, 760, height + 45};
    Items.Clip(pane);
    Items.Shadow(outer, 13);
    pGraphics->Blur(pDraw, Items.Pos(outer.x, outer.y), Items.Pos(outer.Right(), outer.Bottom()), 13 * fScale, 1);
    Items.Panel(outer, 13, Themed(Rgb(0x14141c, 234), Rgb(0xf2f2f2, 234)));
    Items.Rule(pane.x, pane.y, pane.w);
    if (Results.groups.empty()) Items.Text(pane.Mid(), pane.Cy(), "No results", Muted, 21, .5f);
    bool scroll = Results.height > height;
    Box track = pane.In(13);
    float top = pane.y + 37 - Items.Scroller("results", track, Results.height - 26);
    const Color background = Themed(Rgb(0x17181f, 98), Rgb(0xe7e8eb, 125));
    const Color nested = Themed(Rgb(0x111219, 42), Rgb(0x111219, 4));
    for (const auto &group : Results.groups)
    {
        Box panel{239, top, scroll ? 716.f : 734.f, group.Height()};
        top = panel.Bottom() + 46;
        if (panel.Bottom() < pane.y || panel.y - 32 >= pane.Bottom()) continue;
        float cy = panel.y - 16;
        auto path = Breadcrumbs(group.page, group.section, group.path);
        float x = panel.x + 17;
        bool hovered = Items.Hover({x, cy - 13, panel.w - 34, 26});
        for (size_t n = 0; n < path.size(); ++n)
        {
            const auto &label = path[n];
            if (n)
            {
                Items.Icon(x + 11, cy, 0xf054, Dim, 10);
                x += 22;
            }
            string title = n && !UiValue("$Language") ? SectionTitle(label) : label;
            Items.Text(x, cy, title, hovered ? Ink : Dim, 16.5f);
            x += Items.Width(title, 16.5f);
        }
        Items.Icon(x + 15, cy, 0xf0c1, hovered ? Accent : Dim, 13);
        if (Items.Click({panel.x + 10, cy - 14, x + 30 - panel.x, 28}))
        {
            LocateResult(group);
            break;
        }
        Items.Panel(panel, 18, background);
        const bool compact = !group.path.empty();
        const bool world = group.WorldItems();
        const bool inner = world && group.path.size() == 1;
        float y = panel.y + (world ? 8.25f : 0);
        if (inner && !group.fields.front().iIcon)
        {
            const auto count = std::ranges::find_if(group.fields, [](const auto &f) { return f.iIcon != 0; }) - group.fields.begin();
            Items.Panel({panel.x, panel.y, panel.w, 16.5f + count * 39.5f}, 18, nested);
        }
        for (size_t n = 0; n < group.fields.size(); ++n)
        {
            auto &field = group.fields[n];
            bool inset = world && (!inner || !field.iIcon);
            if (inner && field.iIcon && n && !group.fields[n - 1].iIcon) y += 8.25f;
            if (group.GrenadeSections() && n == 4)
            {
                Items.Rule(panel.x + 9, y + 4, panel.w - 18);
                y += 8.5f;
            }
            if (group.GrenadeSections() && n == 6)
            {
                Items.Panel({panel.x, y, panel.w, 56}, 18, nested);
                y += 8.25f;
            }
            Box row{panel.x, y, panel.w, compact ? 39.5f : 47.f};
            if (inset) row = {row.x + 8.5f, y, row.w - 17, row.h};
            y += compact ? 39.5f : 48.3f;
            if (row.Bottom() <= pane.y || row.y >= pane.Bottom()) continue;
            if (!compact && row.y > panel.y) Items.Rule(row.x + 8, row.y - 1, row.w - 16);
            if (group.page == Inventory)
            {
                Items.Text(row.x + 17, row.Cy(), field.sLabel, Ink, 21.6f);
                Items.Icon(row.Right() - 23, row.Cy(), 0xf054, Ink, 14);
                if (Items.Click(row))
                {
                    string query = field.iDefault ? "" : InventoryFilter(Split(sSearch, ' '));
                    Go(Inventory);
                    iSlot = std::stoi(field.sKey);
                    Show(iSlot == 15 ? Agents : Skins);
                    sFilter = query;
                    break;
                }
            }
            else
            {
                if (compact)
                    DrawSubmenuRow(Items, row, field, bInput, fAlpha);
                else
                    Items.Row(row, field);
                if (Overlay != None)
                {
                    bSearch = false;
                    sSearch.clear();
                }
            }
        }
        if (!bSearch) break;
    }
    Items.EndClip();
}
