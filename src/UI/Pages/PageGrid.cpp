#include "PageCatalog.h"
#include "UI/Language.h"
#include "UI/Menu.h"
string CMenu::Prefix()
{
    return to_string(iPage) + "/" + (iPage <= Legit ? pConfig->S("weapon", "Global") : iPage == Players ? to_string(pConfig->Ui.N("side")) : "");
}
namespace
{
struct PageLayout
{
    Column Left, Right;
};

PageLayout BuildLayout(Page page, bool teammate = false)
{
    PageLayout layout;
    auto &[a, b] = layout;
    auto hits = Choice("Hitboxes", "Head|Chest|Stomach|Arms|Legs|Feet", 7, true);
    auto chance = Range("Hit Chance", 65, 100, "%", true);
    auto reaction = Range("Reaction Time", 200, 500, "ms", true);
    auto quick = Toggle("Quick Stop", 0, true);
    if (page == Rage)
    {
        a = {{"MAIN",
              {Toggle("Enabled", 1), Toggle("Silent Aim", 1), Toggle("Automatic Fire", 1), Toggle("Limiters", 0, true), Toggle("Refine Shot", 1),
               Range("Field of View", 180, 180, ".0°")}},
             {"SELECTION", {hits, Range("Extrapolation", 50, 100, "%"), chance, Range("Min Damage", 10, 100), quick, Toggle("Quick Scope")}}};
        b = {{"OTHER",
              {Choice("History", "Low|Medium|High|Maximum", 3), Choice("Delay Shot", "Damage|Hit Chance", 3, true, true),
               Choice("Remove Spread", "Off|Seed Check|Full"), Toggle("Duck Peek Assist"), Toggle("Quick Peek Assist", 0, true),
               Toggle("Double Tap")}},
             {"ANTI AIM",
              {Toggle("Enabled", 0, true), Toggle("Suppress Breathing Animations"), Choice("Leg Movement", "Off|Sliding|Walking"), Next("Pitch"),
               Next("Yaw"), Next("Mouse Override")}}};
    }
    else if (page == Legit)
    {
        const string conditions = "Through Walls|Through Smokes|While Blind|While in Air|Only While Scoped";
        auto aim = Choice("Conditions", conditions + "|Only While Able to Shoot", 14, true, true);
        auto trigger = Choice("Conditions", conditions, 14, true, true);
        hits = Choice("Hitboxes", "Head|Chest|Stomach|Arms|Legs", 7, true, true);
        auto head = hits;
        head.iDefault = 1;
        chance.iDefault = 50;
        a = {{"MAIN", {Toggle("Enabled")}},
             {"AIMBOT",
              {Toggle("Enabled"), Choice("Activation", "Assisted|On Attack|Always on"), aim, head, Range("Field of View", 20, 180, "u"),
               Range("Smoothing", 15, 100, "%", true), reaction, Range("Min Damage", 1, 100), Toggle("Recoil Control", 0, true),
               Toggle("Quick Scope", 0, true), quick}}};
        b = {{"TRIGGERBOT",
              {Toggle("Enabled"), trigger, hits, chance, Range("Min Damage", 0, 100), reaction, Range("Burst Time", 50, 500, "ms"),
               Toggle("Quick Scope", 0, true)}},
             {"OTHER",
              {Toggle("Visualize", 0, true), Toggle("Automatic Weapons", 0, true), Toggle("Standalone Recoil Control", 0, true),
               Choice("Randomize", "None|Low|High", 1)}}};
    }
    else if (page == Players)
    {
        auto model = [](string label, int c) { return Choice(label, ModelStyles, 0, false, false, c); };
        string team = "ENEMY";
        if (teammate)
            a = {{"TEAMMATE", {Toggle("Enabled", 1)}},
                 {"TEAMMATE MODEL",
                  {model("Player", 0xd7dcff), model("Behind Walls", 0xffdbbd), Toggle("Disable Model Rendering"),
                   Toggle("Glow", 1, false, 0xceced6)}},
                 {"LOCAL PLAYER MODEL", {Next("Model"), Next("Weapon"), Next("Transparency")}}};
        else
            a = {{team, {Toggle("Enabled"), Toggle("Offscreen Arrow", 0, false, 0xffffff), Toggle("Sounds", 0, false, 0xff5899)}},
                 {team + " MODEL",
                  {model("Player", 0x95acff), model("Behind Walls", 0x5bfaf9), model("On Shot", 0xd5e2de), model("History", 0xbcbcbc),
                   model("Ragdolls", 0x8f90ac), Toggle("Kill Effect", 0, false, 0xff384f), Toggle("Glow", 0, false, 0xc9c2e7)}}};
    }
    else if (page == World)
    {
        a = {{"VIEW",
              {Next("View Options"), Next("Scope Options"), Next("Viewmodel Options"), Next("Perspective Options"),
               Choice("Unlock Spectating", "Perspective|Enemies", 0, true),
               Choice("Visual Recoil", "No Shake|No Recoil|No Viewmodel Recoil|No Burst Sway/dip", 0, true)}},
             {"WORLD ESP",
              {Next("Bomb"), Next("Weapons"), Next("Hostages"), Next("Grenades"), Toggle("Grenade Trajectory", 1, true),
               Toggle("Grenade Proximity Warnings", 1)}}};
        b = {{"HUD",
              {Choice("Radar", "Reveal Enemies|Reveal Hostages|Reveal Bomb|Override Player Angles", 0, true),
               Choice("Scope Overlay", "Default|Lines|None", 0, false, false, 0xc1c0e6), Toggle("Inaccuracy Overlay", 0, false, 0x757575),
               Next("Death Notices"), Next("Scoreboard"), Next("Crosshairs")}},
             {"MISCELLANEOUS",
              {Next("Windows"), Next("Removals"), Next("Ambience"), Next("Hit Marker"), Next("Bullet Tracers"), Next("Bullet Impacts")}}};
    }
    else if (page == Misc)
    {
        a = {{"MOVEMENT",
              {Toggle("Bunny Hop", 1), Toggle("Air Strafe", 1, true), Toggle("Jump Bug", 1, true), Toggle("Edge Quick Stop"),
               Toggle("Standalone Quick Stop", 1), Toggle("Strafe Assist", 1), Toggle("Edge Jump"), Toggle("Slow Walk", 0, true),
               Toggle("Fast Ladder", 1)}}};
        b = {{"FEATURES",
              {Toggle("Quick Switch", 1), Toggle("Super Toss", 1), Toggle("Knife Bot", 0, true), Toggle("Prevent AFK Kick", 1),
               Toggle("Hit Sound", 1, true), Toggle("Automatic Purchase", 0, true), Toggle("Automatic Grenade Release", 1, true),
               Toggle("Auto-Accept Matchmaking"), Toggle("Disable Profanity Filter", 1), Toggle("Reveal Enemy Chat", 1),
               Toggle("Filter Console Output"), Choice("Filter Chat Messages", "Server Messages|Radio Messages", 3, true),
               Choice("Log Events", "Damage Dealt|Damage Received|Missed Shots|Purchases|Votes|Lua Output", 63, true, false, 0xb4c8ff)}}};
    }
    return layout;
}
const PageLayout &Layout(int pageIndex, bool teammate)
{
    static const auto pages = [] {
        std::array<PageLayout, Extensions + 1> result;
        for (Page page : {Rage, Legit, Players, World, Misc})
            result[page] = BuildLayout(page);
        return result;
    }();
    static const auto teammates = BuildLayout(Players, true);
    return pageIndex == Players && teammate ? teammates : pages.at(pageIndex);
}
} // namespace

const Group &AmbienceGroup()
{
    static const Group group{"EFFECTS",
                             {Toggle("Nightmode", 0, false, 0x8080a8), Toggle("Fullbright", 0, false, 0xffffff), Toggle("Exposure", 0, true),
                              Toggle("Sunlight", 0, false, 0x5a5a73), Toggle("Sky", 0, false, 0x040003), Toggle("Fog", 0, false, 0xffffff),
                              Toggle("Bloom", 0, true), Toggle("Vignette", 0, false, 0xffffff), Toggle("Local Contrast", 0, true),
                              Toggle("Color Correction", 0, true), Toggle("Depth of Field", 0, true), Next("Weather"), Next("Removals")}};
    return group;
}

vector<CatalogEntry> PageCatalog(const string &weapon, int map)
{
    vector<CatalogEntry> entries;
    entries.reserve(720);
    for (Page page : {Rage, Legit, Players, World, Misc})
    {
        auto group = [&](const Group &section, const string &prefix, vector<string> path = {}) {
            auto visit = [&](auto &&self, const Setting &field) -> void {
                entries.push_back({page, section.sName, path, field});
                if (section.sName == "EFFECTS" && field.iColor)
                {
                    auto key = field.sKey + ".rgb";
                    auto rows = EnvironmentRows({key, field.sLabel, Swatch, int(Rgb(field.iColor))});
                    path.push_back(field.sLabel);
                    for (size_t i = 1; i < rows.size(); ++i)
                        entries.push_back({page, section.sName, path, rows[i]});
                    if (field.sLabel == "Sky") entries.push_back({page, section.sName, path, SkyboxField(key)});
                    path.pop_back();
                }
                if (field.Type != Arrow && !field.bMore) return;
                if (field.sLabel == "Hit Sound") return;
                path.push_back(field.sLabel);
                for (const auto &child : SubmenuRows(field))
                    self(self, child);
                path.pop_back();
            };
            for (auto field : section.Rows)
            {
                if (field.sKey.empty()) field.sKey = prefix + "/" + section.sName + "/" + field.sLabel;
                visit(visit, field);
            }
        };
        for (int side = 0; side < (page == Players ? 2 : 1); ++side)
        {
            string prefix = to_string(page) + "/" + (page <= Legit ? weapon : page == Players ? to_string(side) : "");
            const auto &[left, right] = Layout(page, side != 0);
            for (auto column : {&left, &right})
                for (const auto &section : *column)
                    group(section, prefix);
            if (page == Players) AddPlayerFields(entries, prefix);
        }
        if (page == Players) entries.push_back({page, "Preview settings", {}, SubmenuRows(Next("Preview settings")).front()});
        if (page == World) group(AmbienceGroup(), "map" + to_string(clamp(map, 0, 10)), {"Ambience"});
    }
    return entries;
}

void CMenu::PageGrid()
{
    const auto &[a, b] = Layout(iPage, iPage == Players && pConfig->Ui.N("side") != 0);
    if (iPage == Players) PlayerView(false);
    auto controls = CItems::Mark();
    float y = 106 + (1 - fPage) * 9;
    if (iPage == Misc) y -= controls->Scroller("misc", {225, 82, 762, 670}, 690);
    controls->Clip({214, 70, 786, 691});
    const auto prefix = Prefix();
    for (auto col : {&a, &b})
    {
        float top = y;
        for (auto &group : *col)
        {
            float w = iPage == Misc ? 363.f : 372.f;
            Box area{col == &a ? 227.f : 227.f + w + 14, top, w, 0};
            top += controls->GroupBox(area, group, prefix);
        }
    }
    controls->EndClip();
}
