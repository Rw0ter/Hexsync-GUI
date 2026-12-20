#include "UI/Pages/Inventory/ItemData.h"
#include "UI/Menu/Menu.h"
#include <cstring>

const string &CMenu::ItemName(int iIndex)
{
    if (CCatalog::Agent(iIndex) && iIndex != 24 && iIndex != 34)
    {
        const auto &oEntry = pCatalog->vItems.at(iIndex).at(0);

        if (oEntry.sName != "No Skin")
            return oEntry.sName;
    }

    constexpr char szItemNames[] =
        "USP消音版|新星|法玛斯|双持贝瑞塔|MAG-7|M4A1 消音型|R8 左轮手枪|MP5-SD|SSG 08|"
        "FN57|MP7|M4A4|沙漠之鹰|UMP-45|AWP|格洛克18型|加利尔 AR|截短霰弹枪|AK-47|Tec-9|G3SG1|MAC-10|M9 刺刀|宙斯 x27|"
        "Counter-Terrorist|潜水员 |联邦特工|海豹突击队|特警队|英国空军特别部队|潜水专家|特警队长|特别探员|突击队员|"
        "Terrorist|“医生”罗曼诺夫|克拉斯沃特|残酷的达里尔爵士|达里尔 · 蓝面具|达里尔 · 金面具|"
        "达里尔 · 小丑|精英穆哈里克先生|薇帕姐|专业人士|"
        "AUG|野牛|CZ75|P2000|M249|MP9|内格夫|P250|P90|SCAR-20|SG 553|XM1014|"
        "刺刀|鲍伊猎刀|蝴蝶刀|求生匕首|系绳匕首|海豹短刀|CT 匕首|T 匕首|弯刀|折叠刀|穿肠刀|"
        "爪子刀|廓尔喀刀|折刀|流浪者匕首|暗影双匕|骷髅匕首|短剑|猎杀者匕首|锯齿爪刀|熊刀|"
        "血猎手套|狂牙手套|裹手|九头蛇手套|摩托手套|驾驶手套|专业手套|运动手套|默认手套|胸章|音乐盒";

    static const auto vNames = CControls::Mark()->Split(szItemNames);

    return vNames.at(iIndex);
}

int CMenu::Team()
{
    return pConfig->oUi.EditNumber("team") & 1;
}

string CMenu::SlotKey()
{
    return "loadout/" + to_string(Team()) + "/";
}

string CMenu::ItemKey(int iModel)
{
    return SlotKey() + "item" + to_string(iModel) + "/";
}

int CMenu::Model(int iInputSlot)
{
    return CItemData::StoredModel(*pConfig, *pCatalog, Team(), iInputSlot);
}

int &CMenu::Skin(int iModel)
{
    int &iSkin = pConfig->EditNumber(ItemKey(iModel) + "skin");

    iSkin = CItemData::FinishIndex(*pCatalog, iModel, iSkin);

    return iSkin;
}

vector<int> CMenu::ModelOptions(int iInputSlot)
{
    vector<int> vModels;

    auto fnAdd = [&](int iStart, int iLast)
    {
        for (int iIndex = iStart; iIndex <= iLast; iIndex++)
            vModels.push_back(iIndex);
    };

    if (iInputSlot < 15)
    {
        if (iInputSlot % 3 == 0)
            vModels = {0, 3, 6, 9, 12, 15, 19, 46, 47, 51};
        else if (iInputSlot % 3 == 1)
            vModels = {1, 4, 7, 10, 13, 17, 21, 45, 48, 49, 50, 52, 55};
        else
            vModels = {2, 5, 8, 11, 14, 16, 18, 20, 44, 53, 54};
    }
    else if (iInputSlot == 15)
    {
        const int iTeam = Team();
        const int iBase = 24 + iTeam * 10;
        const char *pszPrefix = iTeam ? "tm_" : "ctm_";

        fnAdd(iBase + 1, iBase + 9);

        for (int iIndex = 88; iIndex < int(pCatalog->vItems.size()); ++iIndex)
            if (pCatalog->vItems[iIndex][0].sKey.starts_with(pszPrefix))
                vModels.push_back(iIndex);

        vModels.push_back(iBase);
    }
    else if (iInputSlot == 18)
    {
        vModels = {22};
        fnAdd(56, 76);
    }
    else if (iInputSlot == 19)
        vModels = {83, 80, 81, 78, 77, 79, 84, 82};
    else
        vModels = {Model(iInputSlot)};

    return vModels;
}

Color CMenu::ItemColor(int iId, int iSkin, int iChannel)
{
    auto &sKey = pCatalog->vItems.at(iId).at(iSkin).sKey;
    auto &mFiles = pCatalog->mFiles;

    if (auto itEntry = mFiles.find("weave/" + sKey); itEntry != mFiles.end() && itEntry->second.size() >= 128)
    {
        ImVec4 vColor;

        std::memcpy(&vColor, itEntry->second.data() + 16 * iChannel, 16);
        vColor.w = 1;

        return ImGui::ColorConvertFloat4ToU32(vColor);
    }

    if (auto itEntry = mFiles.find("paint/" + sKey); itEntry != mFiles.end() && itEntry->second.size() >= 13)
    {
        auto pRgb = itEntry->second.data() + 1 + (iChannel % 4) * 3;

        return IM_COL32(pRgb[0], pRgb[1], pRgb[2], 255);
    }

    return CColor::Rgb(0xc1c1c1);
}

void CMenu::Artwork(const string &sKey, SBox rcArea)
{
    if (auto hImage = pGraphics->Image(sKey))
    {
        auto [vUV, vSpan] = pGraphics->ArtBounds(sKey);
        float fHalfScale = std::min(rcArea.fWidth / vSpan.x, rcArea.fHeight / vSpan.y) * .5f;
        auto vTopLeft = oItems.Pos(rcArea.Mid() - vSpan.x * fHalfScale, rcArea.Cy() - vSpan.y * fHalfScale);
        auto vBottomRight = oItems.Pos(rcArea.Mid() + vSpan.x * fHalfScale, rcArea.Cy() + vSpan.y * fHalfScale);

        pDraw->AddImage(hImage, vTopLeft, vBottomRight, {vUV.x, vUV.y}, {vUV.z, vUV.w}, CColor::Alpha(0xffffffff, fAlpha));
    }
}

void CMenu::Loadout()
{
    constexpr const char *arrColumns[] = {"Pistols", "Mid-Tier", "Rifles"};
    int iTeam = Team();

    for (int iIndex = 0; iIndex < 2; iIndex++)
    {
        bool bSelected = iIndex == iTeam;
        float fTeamX = iTeam ? (iIndex ? 316.f : 264.f) : (iIndex ? 402.f : 259.f);
        SBox rcButton{fTeamX, 82, bSelected ? (iIndex ? 125.f : 135.f) : 46.f, 31};

        if (bSelected || oItems.Hover(rcButton))
            oItems.Fill(rcButton, CColor::Rgb(0xffffff, bSelected ? 13 : 10), 10);

        oItems.Picture(iIndex ? "t" : "ct", {fTeamX + 8, 86, 23, 23});

        if (bSelected)
        {
            Color clrCtLabel = CColor::Themed(CColor::Rgb(0x8fc6ff), CColor::Rgb(0x195687));
            Color clrTLabel = CColor::Themed(CColor::Rgb(0xeab447), CColor::Rgb(0x925500));

            oItems.Text(fTeamX + 38, 98, iIndex ? "T Loadout" : "CT Loadout", iIndex ? clrTLabel : clrCtLabel, 22.5f, 0, pBold);
        }

        if (oItems.Click(rcButton))
        {
            if (iIndex != iTeam)
                iHolding = -1;

            pConfig->oUi.EditNumber("team") = iIndex;
            fYaw = fPitch = 0;
        }
    }

    for (int iIndex = 0; iIndex < 3; ++iIndex)
        oItems.Text(577 + 165 * iIndex, 94, arrColumns[iIndex], CTheme::clrInk, 23.2f, .5f);

    SBox rcAgent{223, 128, 269, 450};

    if (oItems.Tap(rcAgent))
    {
        iSlot = 15;
        Show(Agents);
    }

    constexpr Color clrLightCard = CColor::Rgb(0xf1f1f1, 142), clrLightField = CColor::Rgb(0xcfcfd1, 175);
    const Color clrIdle = CColor::Themed(CColor::Rgb(0x1a1b24, 153), clrLightCard);
    const Color clrHovered = CColor::Themed(CColor::Rgb(0x22232c, 169), CColor::Mix(clrLightCard, clrLightField, .45f));

    for (int iIndex = 0; iIndex < 21; iIndex++)
    {
        bool bCompactSlot = iIndex >= 15;
        SBox rcArea = bCompactSlot ? SBox(226 + (iIndex - 15) % 3 * 87.5f, 598 + (iIndex - 15) / 3 * 81.f, 75, 75)
                                   : SBox(501 + iIndex % 3 * 165.f, 116 + iIndex / 3 * 129.f, 153, 123);
        int iId = Model(iIndex);
        auto &oFinish = pCatalog->vItems[iId][Skin(iId)];
        float fSlotHover = oItems.Animate("slot" + to_string(iIndex), oItems.Hover(rcArea) ? 1.f : 0.f, 19);

        oItems.Panel(rcArea, 12, CColor::Mix(clrIdle, clrHovered, fSlotHover));

        if (!bCompactSlot)
        {
            constexpr float fArtworkWidth = 130;

            SBox rcArtwork{
                rcArea.Mid() - fArtworkWidth * .5f,
                rcArea.Cy() - 2 - fArtworkWidth * .375f,
                fArtworkWidth,
                fArtworkWidth * .75f
            };

            oItems.Picture(oFinish.sIcon, rcArtwork);
        }
        else
        {
            constexpr ImVec2 arrIconSizes[] = {{62, 53}, {68, 54}, {64, 52}, {61, 54}, {59, 52}, {48, 46}};
            auto vIconSize = arrIconSizes[iIndex - 15];

            if (iIndex == 15)
            {
                oItems.Clip({rcArea.fX + 4, rcArea.fY + 9, rcArea.fWidth - 8, 61});

                if (auto hTexture = pGraphics->Image(oFinish.sIcon))
                {
                    auto [vUV, vPortrait] = pGraphics->ArtBounds(oFinish.sIcon);
                    float fPortraitScale = std::max(64 / vPortrait.x, 56 / vPortrait.y);
                    const float fHalfWidth = vPortrait.x * fPortraitScale * .5f;
                    auto vTopLeft = oItems.Pos(rcArea.Mid() - fHalfWidth, rcArea.fY + 14);
                    auto vBottomRight = oItems.Pos(rcArea.Mid() + fHalfWidth, rcArea.fY + 14 + vPortrait.y * fPortraitScale);

                    pDraw->AddImage(
                        hTexture,
                        vTopLeft,
                        vBottomRight,
                        {vUV.x, vUV.y},
                        {vUV.z, vUV.w},
                        CColor::Alpha(0xffffffff, fAlpha));
                }

                oItems.EndClip();
            }
            else
                Artwork(
                    oFinish.sIcon,
                    {rcArea.Mid() - .5f * vIconSize.x, rcArea.Cy() - .5f * vIconSize.y - 2, vIconSize.x, vIconSize.y});
        }

        int iRank = iIndex == 15 && iId != CItemData::arrDefault[iTeam][iIndex] ? 5 : oFinish.iRank;

        oItems.Fill({rcArea.fX, rcArea.Bottom() - 4, rcArea.fWidth, 4}, CItemData::Rarity(iRank));

        if (oItems.Hover(rcArea))
        {
            iHovered = iId;
            iHoverSkin = Skin(iId);

            if ((iIndex < 15 || iIndex == 18 || iIndex == 20) && iId <= 76 && !CCatalog::Agent(iId))
            {
                iHolding = iId;
                iHeldTeam = Team();
            }

            rcHintBox = rcArea;
        }

        if (oItems.Tap(rcArea))
        {
            iSlot = iIndex;
            Show(iIndex == 15 ? Agents : Skins);
        }
    }

    if (eOverlay == None)
        DrawModel(rcAgent, Model(15), 0, "portrait", false);
}
