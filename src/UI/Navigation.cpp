#include "ExtensionIcon.inl"
#include "UI/Language.h"
#include "UI/Menu.h"
#include "imgui_internal.h"
namespace Ui = ImGui;
void CMenu::Avatar(float x, float y, float radius)
{
    auto controls = CItems::Mark();
    auto texture = pGraphics->Image("avatar/" + to_string(int(roundf(radius * 2 * fScale))));
    auto start = controls->Pos(x - radius, y - radius);
    auto end = controls->Pos(x + radius, y + radius);
    pDraw->AddImageRounded(texture, start, end, {0, 0}, {1, 1}, Alpha(0xffffffff, fAlpha), radius * fScale);
    pDraw->AddCircle(controls->Pos(x, y), radius * fScale, Line, 64, 1);
}
void CMenu::ProfilePane(Popup &p)
{
    auto controls = CItems::Mark();
    auto b = p.Bounds;
    auto &c = *pConfig;
    float x = b.x, y = b.y;
    Avatar(x + 49, y + 42, 25);
    controls->Text(x + 86, y + 29, ProfileName, White, 22);
    controls->Text(x + 86, y + 51, "Till: 36500 Days Left", Ink, 21);
    controls->Text(x + 86, y + 73, "Hexsync", Accent, 20);
    controls->Rule(x + 16, y + 95, b.w - 32);
    auto option = [&](int at, int glyph, string name, string values, int initial = 0) {
        auto s = Choice(name, values, initial);
        s.sKey = "$" + name;
        Box r{x + 11, y + at - 19, b.w - 22, 38};
        if (controls->Hover(r)) controls->Fill(r, Field, 9);
        controls->Icon(x + 35, r.Cy(), glyph);
        controls->Text(x + 63, r.Cy(), name, Ink, 21.5f);
        controls->Text(b.Right() - 40, r.Cy(), controls->Display(s, controls->Value(s)), Ink, 21, 1);
        controls->Icon(b.Right() - 29, r.Cy(), 0xf054, Ink, 13);
        RightClick(r, s);
        if (controls->Click(r)) Open({List, {b.Right() + 2, r.Cy() - 72, 176, 16 + 36.f * s.Choices.size()}, s, name, s.sKey});
    };
    const string sizes = "Auto|75%|100%|125%|150%|175%|200%";
    option(121, 0xf0ac, "Language", "English|简体中文");
    option(160, 0xf424, "Menu Scale", sizes, 3);
    option(199, 0xf034, "ESP Scale", sizes);
    option(238, 0xf24d, "Windows Scale", sizes, 3);
    option(277, 0xf545, "Units", "Auto|Metric|Imperial");
    controls->Icon(x + 35, y + 316, 0xf576);
    controls->Text(x + 63, y + 316, "Style");
    RightClick({x + 205, y + 301, 30, 30}, {"$Light", "Light Mode", Switch, 0});
    if (controls->Button({x + 205, y + 301, 30, 30}, "themeSwitch", "", Light ? 0xf186 : 0xf185, Ink)) c.Ui.N("$Light") ^= 1;
    controls->SwatchAt({x + 239, y + 305, 20, 20}, {"$Accent", "Accent", Swatch, (int)Rgb(0x96a4ff)});
    controls->Rule(x + 16, y + 338, b.w - 32);
    option(362, 0xf3ed, "Safe Mode", "Automatic|Enabled|Disabled");
    auto toggle = [&](float cy, int glyph, string name, int initial) {
        auto s = Toggle(name, initial);
        s.iIcon = glyph;
        s.sKey = "$" + name;
        controls->Row({x + 3, y + cy - 19, b.w - 6, 38}, s, true);
    };
    toggle(400, 0xf2f1, "Synchronization", 1);
    toggle(439, 0xf121, "Developer Mode", 0);
    controls->Rule(x + 16, y + 462, b.w - 32);
    if (controls->Button({x + 15, y + 468, 154, 37}, "about", "About", 0xf05a)) Open({Info, {b.Right(), y + 389, 282, 122}});
    if (controls->Button({x + 15, y + 507, 170, 37}, "all", "All Hotkeys", 0xf0ca)) Open({Bindings, {8, 12, 984, 742}});
    if (controls->Tool(x + 212, y + 522, 0xf068, "Minimize"))
    {
        bMinimize = true;
        Close();
    }
    if (controls->Tool(x + 250, y + 522, 0xf011, "Exit Hexsync", Red)) bQuit = true;
}

void CMenu::Sidebar()
{
    auto controls = CItems::Mark();

    controls->Fill({21, 17, 42, 42}, Rgb(0x060c15), 9);
    controls->Monogram(42.58f, 38);
    controls->Text(73, 30, "Hexsync", White, 25, 0, pBold);
    controls->Text(74, 47, "Counter-Strike 2", Muted, 13.4f);
    controls->Rule(12, 69, 188);
    controls->Rule(12, 696, 188);
    auto nav = [&](int page, string label, int icon, float y, bool child = false) {
        float x = child ? 31.f : 12.f;
        Box r{x, y - 20, 200 - x, 40};
        bool selected = iPage == page;
        float k = controls->Animate("nav" + label, selected ? 1.f : 0.f, 20, selected ? 1.f : 0.f);
        float h = controls->Animate("roll" + label, controls->Hover(r) ? 1.f : 0.f);
        controls->Fill(r, Rgb(Light ? 0x22222a : 0xe1e4ff, int((Light ? 16 : 25) * k + 11 * h)), 10);
        auto tint = Mix(Muted, Accent, k);
        if (page == Extensions)
            ExtensionIcon(pDraw, controls->Pos(x + 14, y - 7), fScale, Alpha(tint, fAlpha));
        else if (page == Misc)
            MiscIcon(pDraw, controls->Pos(x + 22, y), fScale, Alpha(tint, fAlpha));
        else
            controls->Icon(x + 22, y, icon, tint, 17.5f);
        controls->Text(x + 46, y, label, Mix(Muted, White, std::max(k, h * .62f)), 22.6f);
        if (controls->Click(r))
        {
            if (page == -1)
            {
                if (bExpanded)
                    bExpanded = false;
                else
                    Go(iSub);
            }
            else
                Go(page);
        }
    };
    controls->Text(25, 91, "AIMBOT", Mix(Dim, Muted, .16f), 17.5f);
    nav(Rage, "Rage", 0xf05b, 126);
    nav(Legit, "Legit", 0xf8cc, 172);
    controls->Text(25, 225, "COMMON", Mix(Dim, Muted, .16f), 17.5f);
    nav(-1, "Visuals", 0xf03e, 261);
    fNav = controls->Animate("visuals", bExpanded ? 1.f : 0.f, 19, fNav);
    if (fNav > .01f)
    {
        controls->Clip({0, 281, 212, 93 * fNav});
        nav(Players, "Players", 0xf007, 306, true);
        nav(World, "World", 0xf57d, 353, true);
        controls->EndClip();
    }
    float d = 92 * fNav;
    nav(Inventory, "Inventory", 0xf5fd, 307 + d);
    nav(Misc, "Miscellaneous", 0, 353 + d);
    controls->Text(25, 406 + d, "EXTENSIONS", Mix(Dim, Muted, .16f), 17.5f);
    nav(Extensions, "Extensions", 0, 441 + d);
    Box r{11, 700, 190, 60};
    if (controls->Hover(r)) controls->Fill(r, Rgb(0xffffff, 9), 10);
    Avatar(41, 731, 22);
    controls->Text(75, 722, ProfileName, White, 21);
    controls->Text(75, 742, "36500 days left", Dim, 18);
    controls->Icon(188, 731, 0xf054, Ink, 14);
    if (controls->Click(r)) Open({Profile, {206, 203, 287, 553}});
}
void CMenu::Header()
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    controls->Rule(226, 69, 760);
    if (!bSearch)
    {
        controls->Panel({226, 17, 157, 37}, 7, Light ? Rgb(0xe5e5e6, 120) : Rgb(0x111219, 58));
        controls->Fill({270, 17, 1, 37}, Line);
        if (controls->Tool(247, 35, 0xf0c7, "Save preset"))
        {
            c.Save(c.sPreset);
            c.Flush();
            Toast(c.bFailed ? "Save failed" : "Preset saved");
        }
        controls->Literal(286, 36, c.sPreset, Ink, 21.5f, 0, nullptr, 69);
        controls->Icon(362, 35, 0xf078, Ink, 12);
        if (controls->Click({271, 17, 112, 37})) Open({Presets, {306, 19, 387, 214}});
        if (iPage <= Legit)
        {
            controls->Panel({403, 17, 111, 37}, 7, Light ? Rgb(0xe5e5e6, 120) : Rgb(0x111219, 68));
            auto &weapon = c.S("weapon", "Global");
            if (weapon == "Global")
                controls->Text(418, 36, weapon, Ink, 21.5f, 0, nullptr, 67);
            else
                controls->Literal(418, 36, weapon, Ink, 21.5f, 0, nullptr, 67);
            controls->Icon(492, 35, 0xf078, Ink, 12);
            if (controls->Click({403, 17, 111, 37})) Open({Weapons, {313, 6, 286, 104}});
        }
        if (controls->Tool(966, 35, 0xf002, "Search", Light ? Ink : Rgb(0xb8b9bd)))
        {
            bSearch = bFocus = true;
            fSearch = 0;
        }
    }
    else
    {
        fSearch = std::min(1.f, fSearch + fDelta * 7);
        float off = 400 * (1 - fSearch) * (1 - fSearch);
        Box bar{226 + off, 14, 760 - off, 45};
        controls->Shadow(bar, 13);
        controls->Panel(bar, 13, Rgb(Light ? 0xf2f2f2 : 0x14141c));
        controls->Input({bar.x + 5, bar.y, bar.w - 54, 45}, "search", sSearch, "Search", bFocus);
        bFocus = false;
        if (controls->Tool(960, 36, 0xf00d, "Close search", Muted))
        {
            sSearch.clear();
            bSearch = false;
        }
    }
}
void CMenu::Content()
{
    auto controls = CItems::Mark();
    Header();
    bool filter = bSearch && !sSearch.empty();
    auto enabled = bInput;
    if (filter) bInput = false;
    float a = fAlpha;
    fAlpha *= filter ? .08f : fPage;
    if (iPage == Inventory)
        Loadout();
    else if (iPage != Extensions)
        PageGrid();
    fAlpha = a;
    bInput = enabled;
    if (filter)
    {
        vector<Setting> matches;
        const auto prefix = Prefix() + "/";
        for (auto &[k, v] : Fields)
            if (k.starts_with(prefix) && (Matches(k, sSearch) || Matches(Localized(v.sLabel), sSearch))) matches.push_back(v);
        if (iPage == Inventory)
        {
            for (int i = 0; i < 21; i++)
            {
                auto id = Model(i);
                auto &cat = pCatalog->Items[id];
                const auto &title = ItemName(id);
                if (Matches(title, sSearch) ||
                    std::ranges::any_of(cat, [&](auto &f) { return Matches(f.sName, sSearch) || Matches(f.sKey, sSearch); }))
                    matches.push_back({to_string(i), title, Arrow});
            }
        }
        Box view{226, 83, 758, 662};
        float y = 92 - controls->Scroller("results", view, 50.f * matches.size() + 20);
        controls->Clip(view);
        if (matches.empty()) controls->Text(604, 174, "No results", Muted, 23, .5f);
        for (auto &field : matches)
        {
            Box r{237, y, 720, 47};
            controls->Panel(r, 9);
            if (iPage == Inventory)
            {
                controls->Text(253, y + 23, field.sLabel);
                if (controls->Click(r))
                {
                    iSlot = std::stoi(field.sKey);
                    Show(iSlot == 15 ? Agents : Skins);
                    sFilter = Matches(field.sLabel, sSearch) ? string{} : sSearch;
                    bSearch = false;
                }
            }
            else
                controls->Row(r, field);
            y += 50;
        }
        controls->EndClip();
    }
}
