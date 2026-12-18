#include "ExtensionIcon.inl"
#include "ProfileIcons.inl"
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
    Box renew{x + 84, y + 62, 67, 22};
    controls->Text(x + 86, y + 73, "Renew", Alpha(Accent, controls->Hover(renew) ? 1.f : .62f), 21);
    if (controls->Click(renew)) Open({Info, {b.Right(), y + 42, 282, 122}});
    controls->Rule(x + 16, y + 95, b.w - 32);
    auto option = [&](int at, int glyph, string name, string values, int initial = 0) {
        auto s = Choice(name, values, initial);
        s.sKey = "$" + name;
        Box r{x + 8, y + at - 19.5f, b.w - 16, 39};
        if (controls->Hover(r)) controls->Fill(r, Field, 9);
        if (glyph)
            controls->Icon(x + 35, r.Cy(), glyph);
        else
            ProfileIcon(pDraw, controls->Pos(x + 35, r.Cy()), fScale, Alpha(Ink, fAlpha), name);
        controls->Text(x + 63, r.Cy(), name, Ink, 21.5f);
        controls->Text(b.Right() - 40, r.Cy(), controls->Display(s, controls->Value(s)), Ink, 21, 1);
        controls->Icon(b.Right() - 29, r.Cy(), 0xf054, Ink, 13);
        RightClick(r, s);
        float height = 14 + 39.f * s.Choices.size();
        if (controls->Click(r)) Open({List, {b.Right(), r.Cy() - height * .25f - 1, 175, height}, s, name, s.sKey, "", {}, 39});
    };
    option(121, 0xf0ac, "Language", "English|简体中文");
    option(160, 0, "Menu Scale", "Auto|75%|100%|125%|150%|175%|200%", 3);
    option(199, 0, "ESP Scale", "Auto|100%|125%|150%|175%|200%");
    option(238, 0, "Windows Scale", "75%|100%|125%|150%|175%|200%", 2);
    option(277, 0, "Units", "Auto|Metric|Imperial");
    controls->Icon(x + 35, y + 316, 0xf576);
    controls->Text(x + 63, y + 316, "Style");
    Box theme{x + 205, y + 301, 30, 30};
    RightClick(theme, {"$Light", "Light Mode", Switch, 0});
    if (controls->Button(theme, "themeSwitch")) c.Ui.N("$Light") ^= 1;
    controls->Icon(theme.Mid(), theme.Cy(), 0xf185, Alpha(Ink, 1 - ThemeLevel));
    controls->Icon(theme.Mid(), theme.Cy(), 0xf186, Alpha(Ink, ThemeLevel));
    controls->SwatchAt({x + 239, y + 305, 20, 20}, {"$Accent", "Accent", Swatch, (int)Rgb(0x96a4ff)});
    controls->Rule(x + 16, y + 338, b.w - 32);
    option(362, 0, "Safe Mode", "Disabled|Automatic|Forced on", 1);
    auto toggle = [&](float cy, string name, int initial) {
        auto s = Toggle(name, initial);
        s.sKey = "$" + name;
        Box row{x + 8, y + cy - 19.5f, b.w - 16, 39};
        if (controls->Hover(row)) controls->Fill(row, Field, 10);
        ProfileIcon(pDraw, controls->Pos(x + 35, row.Cy()), fScale, Alpha(Ink, fAlpha), name);
        controls->Text(x + 63, row.Cy(), name, Ink, 21.5f);
        controls->SwitchAt({b.Right() - 64, row.Cy() - 12.5f, 40, 25}, s.sKey, controls->Value(s) != 0);
        RightClick(row, s);
        if (controls->Click(row)) controls->Base(s) = !controls->Value(s);
    };
    toggle(400, "Synchronization", 1);
    toggle(439, "Developer Mode", 0);
    controls->Rule(x + 16, y + 462, b.w - 32);
    auto action = [&](float cy, int icon, const string &name) {
        Box r{x + 8, y + cy - 19.5f, b.w - 16, 39};
        if (controls->Hover(r)) controls->Fill(r, Field, 10);
        controls->Icon(x + 35, r.Cy(), icon);
        controls->Text(x + 63, r.Cy(), name, Ink, 21.5f);
        return controls->Click(r);
    };
    if (action(487, 0xf1f9, "About")) Open({Info, {b.Right(), y + 389, 282, 122}});
    if (action(526, 0xf086, "Chat")) Open({Info, {b.Right() + 2, y + 466, 282, 122}, {}, "Chat"});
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
        controls->Fill(r, Themed(Rgb(0xe1e4ff, int(25 * k + 11 * h)), Rgb(0x22222a, int(16 * k + 11 * h))), 10);
        auto tint = Mix(Muted, Accent, k);
        if (page == Extensions)
            ExtensionIcon(pDraw, controls->Pos(x + 14, y - 7), fScale, Alpha(tint, fAlpha));
        else if (page == Misc)
            MiscIcon(pDraw, controls->Pos(x + 22, y), fScale, Alpha(tint, fAlpha));
        else
            controls->Icon(x + 22, y, icon, tint, 17.5f);
        controls->Text(x + 44, y - .5f, label, Mix(Muted, White, std::max(k, h * .62f)), 22.6f);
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
        nav(World, "World", 0xf7a2, 353, true);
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
    if (controls->Click(r)) Open({Profile, {r.Right() + 6, r.Cy() - 276.5f, 287, 553}});
}
void CMenu::Header()
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    controls->Rule(226, 69, 760);
    if (!bSearch)
    {
        Items.bLiteral = true;
        float width = clamp(roundf(controls->Width(c.sPreset, 21.5f)) + 105, 122.f, 226.f);
        Items.bLiteral = false;
        controls->Panel({226, 17, width, 37}, 7, Themed(Rgb(0x111219, 58), Rgb(0xe5e5e6, 120)));
        controls->Fill({270, 17, 1, 37}, Line);
        if (controls->Tool(247, 35, fTime < savedUntil ? 0xf00c : 0xf0c7, "Save preset"))
        {
            c.Save(c.sPreset);
            c.Flush();
            if (!c.bFailed) savedUntil = fTime + 1.2f;
        }
        Box name{270, 17, width - 44, 37};
        Items.bLiteral = true;
        Items.ChoicePreview({286, 18, width - 88, 36}, "header/preset", c.sPreset, Ink, 21.5f, controls->Hover(name));
        Items.bLiteral = false;
        controls->Icon(226 + width - 21, 35, 0xf078, Ink, 12);
        if (controls->Click(name)) Open({Presets, {name.Mid() - 193.5f, -2, 387, 200}});
        headerEnd = 226 + width;
        if (iPage <= Legit) WeaponHeader(headerEnd + 19);
        if (controls->Tool(966, 35, 0xf002, "Search", Themed(Rgb(0xb8b9bd), Rgb(0x28282a))))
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
        controls->Panel(bar, 13, Themed(Rgb(0x14141c), Rgb(0xf2f2f2)));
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
    const bool enabled = bInput;
    if (bSearch && enabled && !bUsed && (Ui::IsMouseClicked(0) || Ui::IsMouseClicked(1)))
    {
        float height = sSearch.empty() ? 45.f : 45.f + std::min(564.f, Results.height);
        if (!Box{226, 14, 760, height}.Has(fX, fY))
        {
            Items.FinishNumber(false);
            bSearch = bFocus = false;
            sSearch.clear();
            bUsed = true;
            Ui::ClearActiveID();
        }
    }
    const bool searching = bSearch;
    if (!searching) Header();
    bInput = enabled && !bSearch && !bUsed;
    const float a = fAlpha;
    fAlpha *= fPage;
    if (iPage == Inventory)
        Loadout();
    else if (iPage != Extensions)
        PageGrid();
    fAlpha = a;
    bInput = enabled;
    if (searching)
    {
        Header();
        if (bSearch && !sSearch.empty())
            SearchResults();
        else
            Results.query.clear();
    }
}
