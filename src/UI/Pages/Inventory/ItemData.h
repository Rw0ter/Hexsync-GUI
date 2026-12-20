#pragma once

#include "UI/Menu/Menu.h"

class CItemData
{
  public:
    static constexpr int arrDefault[2][21] = {
        {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 24, 86, 87, 22, 85, 23},
        {15, 1, 16, 3, 17, 18, 6, 7, 8, 19, 10, 20, 12, 21, 14, 34, 86, 87, 22, 85, 23},
    };

    static int StoredModel(const CValues &oValues, const CCatalog &oCatalog, int iTeam, int iSlot)
    {
        const int iFallback = arrDefault[iTeam][iSlot];
        const int iId = oValues.Number("loadout/" + to_string(iTeam) + "/" + to_string(iSlot), iFallback);

        return iId >= 0 && iId < int(oCatalog.vItems.size()) ? iId : iFallback;
    }

    static int FinishIndex(const CCatalog &oCatalog, int iModel, int iRequested)
    {
        const int iFirst = iModel >= 77 && iModel < 85 ? 1 : 0;

        return clamp(iRequested, iFirst, int(oCatalog.vItems.at(iModel).size()) - 1);
    }

    static string StickerKey(const string &sPrefix, int iSlot)
    {
        return sPrefix + "sticker" + to_string(iSlot);
    }

    static void ClearSticker(CValues &oValues, const string &sKey)
    {
        oValues.EditNumber(sKey) = oValues.EditNumber(sKey + "x") = oValues.EditNumber(sKey + "y") = 0;
    }

    static const string &CounterText(const CValues &oValues, const string &sKey)
    {
        static const string sZero = "0";
        const auto itEntry = oValues.mText.find(sKey);

        return itEntry == oValues.mText.end() || itEntry->second.empty() ? sZero : itEntry->second;
    }

    static constexpr const char *arrRarityNames[] = {"消费级", "工业级", "军规级", "受限级", "保密级", "隐秘级", "非凡级"};
    static constexpr const char *arrWearNames[] = {"Factory New", "Minimal Wear", "Field-Tested", "Well-Worn", "Battle-Scarred"};
    static constexpr const char *arrSortNames[] = {"Rarity", "Newest", "Name"};

    static constexpr Color Rarity(int iRank)
    {
        constexpr int arrColors[] = {0xd9d2c5, 0x5e98d9, 0x4b69ff, 0x8847ff, 0xd32ce6, 0xeb4b4b, 0xe4ae39};

        return CColor::Rgb(arrColors[clamp(iRank, 0, 6)]);
    }

    static constexpr int WearIndex(int iWear)
    {
        if (iWear < 7)
            return 0;

        if (iWear < 15)
            return 1;

        if (iWear < 38)
            return 2;

        if (iWear < 45)
            return 3;

        return 4;
    }

    static string Subtitle(const SFinish &oFinish)
    {
        if (!oFinish.sCollection.empty() && !oFinish.sCollection.starts_with("set_"))
            return oFinish.sCollection;

        auto nPos = oFinish.sKey.find("phase");

        if (nPos != string::npos && nPos + 5 < oFinish.sKey.size())
            return "Phase " + oFinish.sKey.substr(nPos + 5, 1);

        constexpr std::pair<const char *, const char *> arrVariants[] = {
            {"emerald", "翡翠"},
            {"sapphire", "蓝宝石"},
            {"ruby", "红宝石"},
            {"blackpearl", "黑珍珠"},
        };

        for (auto [pszKey, pszName] : arrVariants)
            if (oFinish.sKey.contains(pszKey))
                return pszName;

        return {};
    }
};
