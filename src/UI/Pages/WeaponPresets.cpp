#include "UI/Language.h"
#include "UI/Menu.h"

namespace
{
struct WeaponIcon
{
    const char *name, *icon;
    float width;
};
constexpr WeaponIcon Categories[] = {
    {"Autosnipers", "scar20", 50},   {"SSG-08", "ssg08", 47},         {"AWP", "awp", 52},     {"Desert Eagle", "deagle", 23},
    {"R8 Revolver", "revolver", 27}, {"Pistols", "usp_silencer", 35}, {"Rifles", "ak47", 47}, {"SMGs", "p90", 32},
    {"Shotguns", "nova", 62},        {"Machineguns", "m249", 46},     {"Taser", "taser", 19}};
constexpr int CategoryCount = int(std::size(Categories));
// Keep the picker order independent of the shortcuts. For example, the three sniper
// shortcuts all draw from the same Rifles section in the individual weapon picker.
constexpr WeaponIcon WeaponsByType[] = {{"P2000", "hkp2000", 16},
                                        {"USP消音版", "usp_silencer", 33},
                                        {"格洛克18型", "glock", 21},
                                        {"P250", "p250", 18},
                                        {"CZ75自动型", "cz75a", 23},
                                        {"FN57", "fiveseven", 19},
                                        {"Tec-9", "tec9", 25},
                                        {"双持贝瑞塔", "elite", 32},
                                        {"沙漠之鹰", "deagle", 23},
                                        {"R8左轮手枪", "revolver", 25},
                                        {"加利尔AR", "galilar", 42},
                                        {"法玛斯", "famas", 37},
                                        {"AK-47", "ak47", 42},
                                        {"M4A4", "m4a1", 37},
                                        {"M4A1消音版", "m4a1_silencer", 46},
                                        {"SG 553", "sg556", 43},
                                        {"AUG", "aug", 36},
                                        {"SSG 08", "ssg08", 47},
                                        {"AWP", "awp", 52},
                                        {"G3SG1", "g3sg1", 44},
                                        {"SCAR-20", "scar20", 46},
                                        {"MP7", "mp7", 24},
                                        {"MP9", "mp9", 35},
                                        {"MAC-10", "mac10", 20},
                                        {"UMP-45", "ump45", 40},
                                        {"MP5-SD", "mp5sd", 36},
                                        {"P90", "p90", 33},
                                        {"PP-野牛", "bizon", 42},
                                        {"新星", "nova", 47},
                                        {"XM1014", "xm1014", 46},
                                        {"MAG-7", "mag7", 31},
                                        {"截短霰弹枪", "sawedoff", 40},
                                        {"M249", "m249", 46},
                                        {"内格夫", "negev", 39},
                                        {"宙斯x27电击枪", "taser", 20}};
constexpr int WeaponCount = int(std::size(WeaponsByType));
using MembersMask = uint64_t;
static_assert(WeaponCount < 64);
constexpr MembersMask Member(int index)
{
    return MembersMask(1) << index;
}
struct WeaponSection
{
    const char *label;
    int first, end;
};
constexpr WeaponSection SectionsByType[] = {{"Pistols", 0, 10}, {"Rifles", 10, 21}, {"Mid-Tier", 21, 34}, {"OTHER", 34, WeaponCount}};
constexpr MembersMask SectionMembers(int first, int end)
{
    return Member(end) - Member(first);
}
constexpr MembersMask CategoryMembers[] = {SectionMembers(19, 21),
                                           Member(17),
                                           Member(18),
                                           Member(8),
                                           Member(9),
                                           SectionMembers(0, 9),
                                           SectionMembers(10, 17),
                                           SectionMembers(21, 28),
                                           SectionMembers(28, 32),
                                           SectionMembers(32, 34),
                                           Member(34)};
static_assert(std::size(CategoryMembers) == CategoryCount);
constexpr float GroupLimit = 369;
constexpr char GroupScroll[] = "weapon/groups";
constexpr char PickerScroll[] = "weapon/categories";
enum WeaponPanel
{
    Groups,
    AddGroup,
    Members
};
// Older profiles can have a custom label "AWP" and a generated shortcut id "AWP 2".
// Only the stable id owns the shortcut. A user-entered label must never own it.
bool IsShortcutId(string_view id, string_view category)
{
    if (id == category) return true;
    if (!id.starts_with(category)) return false;
    id.remove_prefix(category.size());
    if (id.size() < 2 || id.front() != ' ') return false;
    id.remove_prefix(1);
    return id.front() != '0' && id != "1" && id.find_first_not_of("0123456789") == string_view::npos;
}
MembersMask DefaultMembers(const string &name)
{
    for (int i = 0; i < CategoryCount; ++i)
        if (IsShortcutId(name, Categories[i].name)) return CategoryMembers[i];
    return 0;
}
string MemberKey(const string &id)
{
    return "weaponMembers/" + id;
}
MembersMask ReadMembers(const CValues &config, const string &id)
{
    auto key = MemberKey(id);
    MembersMask mask = 0;
    if (auto saved = config.Text.find(key); saved != config.Text.end())
    {
        for (const auto &icon : Split(saved->second))
            for (int i = 0; i < WeaponCount; ++i)
                if (icon == WeaponsByType[i].icon) mask |= Member(i);
        return mask;
    }
    if (auto legacy = config.Numbers.find(key); legacy != config.Numbers.end())
    {
        for (int i = 0; i < CategoryCount; ++i)
            if (legacy->second & (1 << i)) mask |= CategoryMembers[i];
        return mask;
    }
    return DefaultMembers(id);
}
void SaveMembers(CValues &config, const string &id, MembersMask mask)
{
    string names;
    for (int i = 0; i < WeaponCount; ++i)
        if (mask & Member(i))
        {
            if (!names.empty()) names += '|';
            names += WeaponsByType[i].icon;
        }
    config.Numbers.erase(MemberKey(id));
    config.S(MemberKey(id)) = std::move(names);
}
string LabelKey(const string &id)
{
    return "weaponLabel/" + id;
}
const string &GroupLabel(const CValues &config, const string &id)
{
    auto found = config.Text.find(LabelKey(id));
    return found == config.Text.end() || found->second.empty() ? id : found->second;
}
struct WeaponGroup
{
    string id;
    MembersMask mask;
    vector<std::pair<int, Box>> chips;
    float height;
};
vector<WeaponGroup> ReadGroups(const CValues &cfg)
{
    vector<WeaponGroup> result{{"Global", 0, {}, 40}};
    auto saved = cfg.Text.find("weaponNames");
    if (saved == cfg.Text.end()) return result;
    std::set<string> names{"Global"};
    for (const auto &name : Split(saved->second))
    {
        if (name.empty() || name.contains('/') || !names.insert(name).second) continue;
        auto mask = ReadMembers(cfg, name);
        auto &group = result.emplace_back(WeaponGroup{name, mask, {}, 75});
        float x = 15, y = 39;
        for (int i = 0; i <= WeaponCount; ++i)
        {
            if (i == WeaponCount && mask == SectionMembers(0, WeaponCount)) break;
            if (i != WeaponCount && !(mask & Member(i))) continue;
            float w = i == WeaponCount ? 27.f : WeaponsByType[i].width + 12;
            if (x + w > 256)
            {
                x = 15;
                y += 33;
                group.height += 33;
            }
            group.chips.push_back({i, {x, y, w, 27}});
            x += w + 6;
        }
    }
    return result;
}
float GroupHeight(const vector<WeaponGroup> &groups)
{
    float h = 50;
    for (const auto &group : groups)
        h += group.height + 6;
    return h;
}
bool GroupNameTaken(const CValues &config, const vector<WeaponGroup> &groups, const string &name, const string &except = {})
{
    auto same = [&](const string &other) { return name.size() == other.size() && Matches(name, other); };
    for (const auto &g : groups)
        if (g.id != except && (same(g.id) || same(GroupLabel(config, g.id)))) return true;
    if (except.empty()) return false;
    if (same(Localized("Global"))) return true;
    for (const auto &category : Categories)
        if (!IsShortcutId(except, category.name) && (same(category.name) || same(Localized(category.name)))) return true;
    return false;
}
string AddWeaponGroup(CValues &config, const vector<WeaponGroup> &groups, int index)
{
    string base = index < 0 ? "Group" : Categories[index].name;
    string id = base;
    for (int n = 2; GroupNameTaken(config, groups, id); ++n)
        id = base + " " + to_string(n);
    config.S("weaponNames", "Global") += "|" + id;
    SaveMembers(config, id, index < 0 ? 0 : CategoryMembers[index]);
    config.S("weapon") = id;
    return id;
}
void ToggleMember(CValues &config, const vector<WeaponGroup> &groups, const string &id, int index)
{
    auto group = std::ranges::find(groups, id, &WeaponGroup::id);
    if (id != "Global" && group != groups.end()) SaveMembers(config, id, group->mask ^ Member(index));
}
template <typename Unbind> void EraseWeaponGroup(CValues &config, const vector<WeaponGroup> &groups, const string &id, Unbind unbind)
{
    if (id.empty() || id == "Global") return;
    string names;
    for (const auto &group : groups)
        if (group.id != id) names += (names.empty() ? "" : "|") + group.id;
    config.S("weaponNames") = names;
    if (config.S("weapon", "Global") == id) config.S("weapon") = "Global";
    config.Numbers.erase(MemberKey(id));
    config.Text.erase(MemberKey(id));
    config.Text.erase(LabelKey(id));
    string rage = "0/" + id + "/", legit = "1/" + id + "/";
    auto scoped = [&](const string &key) { return key.starts_with(rage) || key.starts_with(legit); };
    vector<string> bindings;
    for (const auto &[key, target] : config.Text)
        if (key.starts_with('@') && key.ends_with('/') && scoped(target)) bindings.push_back(key);
    for (const auto &binding : bindings)
        unbind(binding);
    std::erase_if(config.Numbers, [&](auto &item) { return scoped(item.first); });
    std::erase_if(config.Text, [&](auto &item) { return scoped(item.first); });
}
} // namespace

void CMenu::FinishWeaponRename(Popup &p, bool cancel)
{
    if (p.Type != Weapons || p.iIndex != Groups || p.sFilter.empty()) return;
    const string id = std::exchange(p.sFilter, {});
    if (cancel || id == "Global") return;
    auto &cfg = *pConfig;
    auto groups = ReadGroups(cfg);
    if (std::ranges::find(groups, id, &WeaponGroup::id) == groups.end() || sEdit == GroupLabel(cfg, id)) return;
    if (sEdit.empty() || sEdit.size() > 54 || sEdit.find_first_not_of(" \t") != 0 || sEdit.find_last_not_of(" \t") != sEdit.size() - 1 ||
        GroupNameTaken(cfg, groups, sEdit, id))
    {
        Toast("Choose a unique, shorter name");
        return;
    }
    if (sEdit == id)
        cfg.Text.erase(LabelKey(id));
    else
        cfg.S(LabelKey(id)) = sEdit;
}

void CMenu::WeaponHeader(float x)
{
    auto controls = CItems::Mark();
    auto &cfg = *pConfig;
    const auto &selected = cfg.S("weapon", "Global");
    const auto &label = GroupLabel(cfg, selected);
    Items.bLiteral = label != selected;
    Box button{x, 17, clamp(controls->Width(label, 21.5f) + 59, 108.f, 210.f), 36};
    Items.bLiteral = false;
    headerEnd = button.Right();
    float hover = controls->Animate("weapon/header", controls->Hover(button) ? 1.f : 0.f, 24);
    controls->Panel(button, 7, Themed(Rgb(0x111219, 58), Rgb(0xe5e5e6, 120)));
    controls->Fill(button, Alpha(Themed(Rgb(0xffffff, 13), Rgb(0x243359, 13)), hover), 7);
    Items.bLiteral = label != selected;
    Items.ChoicePreview({x + 15, button.y, button.w - 49, button.h}, "header/weapon", label, Ink, 21.5f, controls->Hover(button));
    Items.bLiteral = false;
    controls->Icon(button.Right() - 22, button.Cy(), 0xf078, Ink, 12);
    if (controls->Click(button))
    {
        float h = std::min(GroupLimit, GroupHeight(ReadGroups(cfg)));
        Scroll[GroupScroll] = Motion["scroll" + string(GroupScroll)] = 0;
        Open({Weapons, {roundf(button.Mid() - 143.5f), -1, 287, h}, {}, "Weapon Presets", "weapon"});
    }
}

void CMenu::WeaponPane(Popup &p)
{
    auto controls = CItems::Mark();
    auto &cfg = *pConfig;
    auto groups = ReadGroups(cfg);
    auto b = p.Bounds;
    auto &selected = cfg.S("weapon", "Global");
    auto refresh = [&](bool reveal) {
        auto &parent = Stack[p.iIndex == Groups ? iDepth : iDepth - 1];
        float h = GroupHeight(ReadGroups(cfg));
        parent.Bounds.h = std::min(GroupLimit, h);
        FitPopup(parent);
        if (reveal) Scroll[GroupScroll] = std::max(0.f, h - parent.Bounds.h);
    };
    auto erase = [&](const string &id) {
        EraseWeaponGroup(cfg, groups, id, [&](const string &binding) { Discard(binding); });
        refresh(false);
    };
    const Color iconTint = Alpha(Themed(Rgb(0xffffff), Rgb(0x28282a)), fAlpha);
    auto picture = [&](const WeaponIcon &category, float x, float y) {
        string key = "esp/" + string(category.icon) + "@" + to_string(clamp(int(roundf(56 * fScale)), 24, 128));
        auto image = pGraphics->Image(key);
        if (!image) return;
        // Dark mode fits the opaque artwork. Light mode uses the full texture, including its padding.
        Box area{x - category.width / 2, y - 6.5f, category.width, 13};
        auto [uv, span] = pGraphics->ArtBounds(key);
        const float k = std::min(area.w / span.x, area.h / span.y) * .5f;
        auto blend = [](float dark, float light) { return std::lerp(dark, light, ThemeLevel); };
        auto start = controls->Pos(blend(area.Mid() - span.x * k, area.x), blend(area.Cy() - span.y * k, area.y));
        auto end = controls->Pos(blend(area.Mid() + span.x * k, area.Right()), blend(area.Cy() + span.y * k, area.Bottom()));
        pDraw->AddImage(image, start, end, {blend(uv.x, 0), blend(uv.y, 0)}, {blend(uv.z, 1), blend(uv.w, 1)}, iconTint);
    };
    const Color rowTint = Themed(Rgb(0xffffff, 15), Rgb(0x243359, 15));
    auto highlight = [&](Box r, const string &key, bool on = false) {
        float t = controls->Animate("weapon/hover/" + key, controls->Hover(r) || on ? 1.f : 0.f, 24);
        controls->Fill(r, Alpha(rowTint, t), 9);
        return t;
    };
    if (p.iIndex == Members)
    {
        auto mask = ReadMembers(cfg, p.sKey);
        vector<int> entries;
        for (int section = 0; section < int(std::size(SectionsByType)); ++section)
        {
            auto &category = SectionsByType[section];
            if (!(SectionMembers(category.first, category.end) & ~mask)) continue;
            entries.push_back(-1 - section);
            for (int i = category.first; i < category.end; ++i)
                if (!(mask & Member(i))) entries.push_back(i);
        }
        Box view{b.x + 8, b.y + 12, b.w - 16, b.h - 24};
        float y = b.y + 8 - controls->Scroller(PickerScroll, view, std::max(0.f, entries.size() * 38.85f - 14));
        controls->Clip(b);
        for (int i : entries)
        {
            Box row{view.x, y, 195, 40};
            y += 38.85f;
            if (row.Bottom() <= b.y || row.y >= b.Bottom()) continue;
            if (i < 0)
            {
                controls->Text(b.x + 23, row.Cy(), SectionsByType[-i - 1].label, White, 21.5f, 0, pBold);
                continue;
            }
            float t = highlight(row, "weapon/" + to_string(i));
            picture(WeaponsByType[i], b.x + 49, row.Cy());
            controls->Text(b.x + 90, row.Cy(), WeaponsByType[i].name, Mix(Ink, White, t), 21.5f, 0, nullptr, 116);
            if (controls->Click(row))
            {
                ToggleMember(cfg, groups, p.sKey, i);
                refresh(false);
                if ((mask | Member(i)) == SectionMembers(0, WeaponCount)) Close();
            }
        }
        controls->EndClip();
        return;
    }
    if (p.iIndex == AddGroup)
    {
        constexpr float lead = 47.f;
        Box view{b.x + 9, b.y + 12, b.w - 17, b.h - 26};
        float y = view.y - controls->Scroller(PickerScroll, view, lead + CategoryCount * 38.85f);
        controls->Clip(b.In(7));
        {
            Box row{view.x, y - 3, 181, 40};
            highlight(row, "create");
            controls->Icon(b.x + 34, row.Cy(), 0xf5fd, Ink, 17);
            controls->Icon(b.x + 42, row.Cy() - 6, 0xf067, White, 9);
            controls->Text(b.x + 63, row.Cy(), "Create Group", Ink, 21.5f, 0, nullptr, 127);
            controls->Rule(view.x + 3, y + 39, 174);
            if (controls->Click(row))
            {
                AddWeaponGroup(cfg, groups, -1);
                ForgetKeys();
                refresh(true);
                Close();
            }
        }
        for (int i = 0; i < CategoryCount; ++i)
        {
            Box row{view.x, y + lead - 3 + i * 38.85f, 181, 40};
            if (row.Bottom() <= b.y + 7 || row.y >= b.Bottom() - 7) continue;
            float t = highlight(row, "picker/" + to_string(i));
            picture(Categories[i], b.x + 39, row.Cy());
            controls->Text(b.x + 86, row.Cy(), Categories[i].name, Mix(Ink, White, t), 21.5f, 0, nullptr, 107);
            if (!controls->Click(row)) continue;
            auto existing = std::ranges::find_if(groups, [&](const auto &g) { return IsShortcutId(g.id, Categories[i].name); });
            if (existing == groups.end())
            {
                AddWeaponGroup(cfg, groups, i);
                ForgetKeys();
                refresh(true);
            }
            else
                erase(existing->id);
        }
        controls->EndClip();
        return;
    }
    auto picker = [&](const string &id, WeaponPanel kind) {
        Scroll[PickerScroll] = Motion["scroll" + string(PickerScroll)] = 0;
        Open({Weapons, {fX, fY, kind == Members ? 224.f : 212.f, 312}, {}, "", id, "", {}, kind});
    };
    controls->Text(b.x + 16, b.y + 21, "Weapon Presets", White, 22, 0, pBold);
    Box plus{b.Right() - 37, b.y + 6, 30, 30};
    bool child = int(Stack.size()) > iDepth + 1 && Stack[iDepth + 1].Type == Weapons;
    float over = highlight(plus, "plus", child && Stack[iDepth + 1].iIndex == AddGroup);
    controls->Icon(plus.Mid(), plus.Cy(), 0xf067, Mix(Ink, White, over), 15);
    if (controls->Click(plus)) picker("weapon", AddGroup);
    controls->Rule(b.x + 1, b.y + 42, b.w - 2);
    Box view{b.x + 7, b.y + 49, b.w - 15, b.h - 56};
    float total = GroupHeight(groups) - 56;
    float y = view.y - controls->Scroller(GroupScroll, view, total);
    controls->Clip(view);
    for (const auto &group : groups)
    {
        Box card{view.x, y, view.w - 1, group.height};
        y += group.height + 6;
        if (card.Bottom() <= view.y || card.y >= view.Bottom()) continue;
        const auto &id = group.id;
        highlight(card, "card/" + id);
        controls->Border(card, 8, selected == id ? Alpha(Accent, .53f) : Line);
        if (id == "Global")
            controls->Text(card.x + 15, card.Cy(), id, Ink, 21.5f);
        else
        {
            Box title{card.x + 8, card.y + 5, card.w - 45, 30};
            if (p.sFilter == id)
            {
                bool focus = std::exchange(bFocus, false);
                bool commit = controls->Input(title, "weapon-title", sEdit, "Group", focus,
                                              ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
                bool cancel = ImGui::IsKeyPressed(ImGuiKey_Escape);
                if (!focus && (cancel || commit || ImGui::IsItemDeactivated()))
                {
                    FinishWeaponRename(p, cancel);
                    bUsed = true;
                }
            }
            else
            {
                controls->Text(card.x + 15, card.y + 21, GroupLabel(cfg, id), Ink, 21.5f, 0, nullptr, title.w - 10);
                if (controls->Click(title, 1))
                {
                    p.sFilter = id;
                    sEdit = GroupLabel(cfg, id);
                    bFocus = true;
                }
            }
            Box remove{card.Right() - 32, card.y + 4, 26, 26};
            float hover = highlight(remove, "remove/" + id);
            controls->Icon(remove.Mid(), remove.Cy(), 0xf00d, Mix(Muted, Red, hover), 13);
            if (controls->Click(remove)) erase(id);
            for (const auto &[index, offset] : group.chips)
            {
                Box chip{card.x + offset.x, card.y + offset.y, offset.w, offset.h};
                controls->Panel(chip, 7, Field);
                bool add = index == WeaponCount;
                float t = highlight(chip, "chip/" + id + "/" + to_string(index), add && child && Stack[iDepth + 1].sKey == id);
                if (add)
                {
                    controls->Icon(chip.Mid(), chip.Cy(), 0xf067, Mix(Ink, White, t), 12);
                    if (controls->Click(chip)) picker(id, Members);
                }
                else
                {
                    picture(WeaponsByType[index], chip.Mid(), chip.Cy());
                    if (controls->Hover(chip))
                    {
                        sHint = WeaponsByType[index].name;
                        HintBox = chip;
                    }
                    if (controls->Click(chip))
                    {
                        ToggleMember(cfg, groups, id, index);
                        refresh(false);
                    }
                }
            }
        }
        if (p.sFilter.empty() && controls->Click(card))
        {
            selected = id;
            ForgetKeys();
            Close();
        }
    }
    controls->EndClip();
}
