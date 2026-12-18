#include "ItemData.h"
#include "UI/Menu.h"
#include <cstring>

namespace Ui = ImGui;
using ItemData::Default;
using ItemData::Rarity;

namespace
{
constexpr char kNames[] = "USP消音版|新星|法玛斯|双持贝瑞塔|MAG-7|M4A1 消音型|R8 左轮手枪|MP5-SD|SSG 08|"
                          "FN57|MP7|M4A4|沙漠之鹰|UMP-45|AWP|格洛克18型|加利尔 AR|截短霰弹枪|AK-47|Tec-9|G3SG1|MAC-10|M9 刺刀|宙斯 x27|"
                          "Counter-Terrorist|潜水员 |联邦特工|海豹突击队|特警队|英国空军特别部队|潜水专家|特警队长|特别探员|突击队员|"
                          "Terrorist|“医生”罗曼诺夫|克拉斯沃特|残酷的达里尔爵士|达里尔 · 蓝面具|达里尔 · 金面具|"
                          "达里尔 · 小丑|精英穆哈里克先生|薇帕姐|专业人士|"
                          "AUG|野牛|CZ75|P2000|M249|MP9|内格夫|P250|P90|SCAR-20|SG 553|XM1014|"
                          "刺刀|鲍伊猎刀|蝴蝶刀|求生匕首|系绳匕首|海豹短刀|CT 匕首|T 匕首|弯刀|折叠刀|穿肠刀|"
                          "爪子刀|廓尔喀刀|折刀|流浪者匕首|暗影双匕|骷髅匕首|短剑|猎杀者匕首|锯齿爪刀|熊刀|"
                          "血猎手套|狂牙手套|裹手|九头蛇手套|摩托手套|驾驶手套|专业手套|运动手套|默认手套|胸章|音乐盒";
const auto Names = Split(kNames);
constexpr const char *Columns[] = {"Pistols", "Mid-Tier", "Rifles"};
} // namespace

const string &CMenu::ItemName(int index)
{
    if (CCatalog::Agent(index) && index != 24 && index != 34)
    {
        auto &entry = CCatalog::Mark()->Items[index][0];
        if (entry.sName != "No Skin") return entry.sName;
    }
    return Names.at(index);
}

int CMenu::Team()
{
    return pConfig->Ui.N("team") & 1;
}

string CMenu::SlotKey()
{
    return "loadout/" + to_string(Team()) + "/";
}

string CMenu::ItemKey(int model)
{
    return SlotKey() + "item" + to_string(model) + "/";
}

int CMenu::Model(int slot)
{
    const int fallback = Default[Team()][slot];
    auto it = pConfig->Numbers.find(SlotKey() + to_string(slot));
    if (it == pConfig->Numbers.end()) return fallback;
    int index = it->second;
    return index >= 0 && index < int(pCatalog->Items.size()) ? index : fallback;
}

int &CMenu::Skin(int model)
{
    int &skin = pConfig->N(ItemKey(model) + "skin");
    const int first = model >= 77 && model < 85 ? 1 : 0;
    skin = clamp(skin, first, int(pCatalog->Items.at(model).size()) - 1);
    return skin;
}

vector<int> CMenu::ModelOptions(int slot)
{
    vector<int> models;
    auto add = [&](int start, int last) {
        for (int i = start; i <= last; i++)
            models.push_back(i);
    };
    if (slot < 15)
    {
        if (slot % 3 == 0)
            models = {0, 3, 6, 9, 12, 15, 19, 46, 47, 51};
        else if (slot % 3 == 1)
            models = {1, 4, 7, 10, 13, 17, 21, 45, 48, 49, 50, 52, 55};
        else
            models = {2, 5, 8, 11, 14, 16, 18, 20, 44, 53, 54};
    }
    else if (slot == 15)
    {
        const int team = Team();
        const int base = 24 + team * 10;
        const char *prefix = team ? "tm_" : "ctm_";
        add(base + 1, base + 9);
        for (int i = 88; i < int(pCatalog->Items.size()); ++i)
            if (pCatalog->Items[i][0].sKey.starts_with(prefix)) models.push_back(i);
        models.push_back(base);
    }
    else if (slot == 18)
    {
        models = {22};
        add(56, 76);
    }
    else if (slot == 19)
        models = {83, 80, 81, 78, 77, 79, 84, 82};
    else
        models = {Model(slot)};
    return models;
}

Color CMenu::ItemColor(int id, int skin, int channel)
{
    auto &key = pCatalog->Items.at(id).at(skin).sKey;
    auto &files = pCatalog->Files;
    if (auto it = files.find("weave/" + key); it != files.end() && it->second.size() >= 128)
    {
        ImVec4 color;
        std::memcpy(&color, it->second.data() + 16 * channel, 16);
        color.w = 1;
        return Ui::ColorConvertFloat4ToU32(color);
    }
    if (auto it = files.find("paint/" + key); it != files.end() && it->second.size() >= 13)
    {
        auto p = it->second.data() + 1 + (channel % 4) * 3;
        return IM_COL32(p[0], p[1], p[2], 255);
    }
    return Rgb(0xc1c1c1);
}

int CMenu::ReadValue(const string &key) const
{
    auto i = Active.find(key);
    return ApplyItems(key, i == Active.end() ? pConfig->Number(key) : i->second);
}

void CMenu::Artwork(const string &key, Box area)
{
    auto controls = CItems::Mark();
    if (auto image = pGraphics->Image(key))
    {
        auto [uv, span] = pGraphics->ArtBounds(key);
        float k = std::min(area.w / span.x, area.h / span.y) * .5f;
        auto start = controls->Pos(area.Mid() - span.x * k, area.Cy() - span.y * k);
        auto end = controls->Pos(area.Mid() + span.x * k, area.Cy() + span.y * k);
        pDraw->AddImage(image, start, end, {uv.x, uv.y}, {uv.z, uv.w}, Alpha(0xffffffff, fAlpha));
    }
}

void CMenu::Loadout()
{
    auto controls = CItems::Mark();
    int team = Team();
    for (int i = 0; i < 2; i++)
    {
        bool on = i == team;
        float x = team ? (i ? 316.f : 264.f) : (i ? 402.f : 259.f);
        Box button{x, 82, on ? (i ? 125.f : 135.f) : 46.f, 31};
        if (on || controls->Hover(button)) controls->Fill(button, Rgb(0xffffff, on ? 13 : 10), 10);
        controls->Picture(i ? "t" : "ct", {x + 8, 86, 23, 23});
        if (on)
        {
            Color ct = Themed(Rgb(0x8fc6ff), Rgb(0x195687));
            Color t = Themed(Rgb(0xeab447), Rgb(0x925500));
            controls->Text(x + 38, 98, i ? "T Loadout" : "CT Loadout", i ? t : ct, 22.5f, 0, pBold);
        }
        if (controls->Click(button))
        {
            if (i != team) iHolding = -1;
            pConfig->Ui.N("team") = i;
            fYaw = fPitch = 0;
        }
    }
    for (int i = 0; i < 3; ++i)
        controls->Text(577 + 165 * i, 94, Columns[i], Ink, 23.2f, .5f);

    Box agent{223, 128, 269, 450};
    if (controls->Tap(agent))
    {
        iSlot = 15;
        Show(Agents);
    }
    constexpr Color lightCard = Rgb(0xf1f1f1, 142), lightField = Rgb(0xcfcfd1, 175);
    const Color idle = Themed(Rgb(0x1a1b24, 153), lightCard);
    const Color hovered = Themed(Rgb(0x22232c, 169), Mix(lightCard, lightField, .45f));
    for (int i = 0; i < 21; i++)
    {
        bool bSmall = i >= 15;
        Box r =
            bSmall ? Box(226 + (i - 15) % 3 * 87.5f, 598 + (i - 15) / 3 * 81.f, 75, 75) : Box(501 + i % 3 * 165.f, 116 + i / 3 * 129.f, 153, 123);
        int id = Model(i);
        auto &finish = pCatalog->Items[id][Skin(id)];
        float v = controls->Animate("slot" + to_string(i), controls->Hover(r) ? 1.f : 0.f, 19);
        controls->Panel(r, 12, Mix(idle, hovered, v));
        if (!bSmall)
        {
            constexpr float span = 130;
            Box pic{r.Mid() - span * .5f, r.Cy() - 2 - span * .375f, span, span * .75f};
            controls->Picture(finish.sIcon, pic);
        }
        else
        {
            constexpr ImVec2 sizes[] = {{62, 53}, {68, 54}, {64, 52}, {61, 54}, {59, 52}, {48, 46}};
            auto size = sizes[i - 15];
            if (i == 15)
            {
                controls->Clip({r.x + 4, r.y + 9, r.w - 8, 61});
                if (auto texture = pGraphics->Image(finish.sIcon))
                {
                    auto [uv, portrait] = pGraphics->ArtBounds(finish.sIcon);
                    float k = std::max(64 / portrait.x, 56 / portrait.y);
                    const float halfWidth = portrait.x * k * .5f;
                    auto start = controls->Pos(r.Mid() - halfWidth, r.y + 14);
                    auto end = controls->Pos(r.Mid() + halfWidth, r.y + 14 + portrait.y * k);
                    pDraw->AddImage(texture, start, end, {uv.x, uv.y}, {uv.z, uv.w}, Alpha(0xffffffff, fAlpha));
                }
                controls->EndClip();
            }
            else
                Artwork(finish.sIcon, {r.Mid() - .5f * size.x, r.Cy() - .5f * size.y - 2, size.x, size.y});
        }
        int rank = i == 15 && id != Default[team][i] ? 5 : finish.iRank;
        controls->Fill({r.x, r.Bottom() - 4, r.w, 4}, Rarity(rank));
        if (controls->Hover(r))
        {
            iHovered = id;
            iHoverSkin = Skin(id);
            if ((i < 15 || i == 18 || i == 20) && id <= 76 && !CCatalog::Agent(id))
            {
                iHolding = id;
                iHeldTeam = Team();
            }
            HintBox = r;
        }
        if (controls->Tap(r))
        {
            iSlot = i;
            Show(i == 15 ? Agents : Skins);
        }
    }
    if (Overlay == None) DrawModel(agent, Model(15), 0, "portrait", false);
}
