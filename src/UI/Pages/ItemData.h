#pragma once
#include "UI/Menu.h"

namespace ItemData
{
inline constexpr int Default[2][21] = {
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 24, 86, 87, 22, 85, 23},
    {15, 1, 16, 3, 17, 18, 6, 7, 8, 19, 10, 20, 12, 21, 14, 34, 86, 87, 22, 85, 23},
};

inline constexpr const char *RarityNames[] = {"消费级", "工业级", "军规级", "受限级", "保密级", "隐秘级", "非凡级"};
inline constexpr const char *WearNames[] = {"Factory New", "Minimal Wear", "Field-Tested", "Well-Worn", "Battle-Scarred"};
inline constexpr const char *SortNames[] = {"Rarity", "Newest", "Name"};

constexpr Color Rarity(int rank)
{
    constexpr int colors[] = {0xd9d2c5, 0x5e98d9, 0x4b69ff, 0x8847ff, 0xd32ce6, 0xeb4b4b, 0xe4ae39};
    return Rgb(colors[clamp(rank, 0, 6)]);
}

constexpr int WearIndex(int wear)
{
    if (wear < 7) return 0;
    if (wear < 15) return 1;
    if (wear < 38) return 2;
    if (wear < 45) return 3;
    return 4;
}

inline string Subtitle(const Finish &f)
{
    if (!f.sCollection.empty() && !f.sCollection.starts_with("set_")) return f.sCollection;
    auto pos = f.sKey.find("phase");
    if (pos != string::npos && pos + 5 < f.sKey.size()) return "Phase " + f.sKey.substr(pos + 5, 1);

    constexpr std::pair<const char *, const char *> variants[] = {
        {"emerald", "翡翠"},
        {"sapphire", "蓝宝石"},
        {"ruby", "红宝石"},
        {"blackpearl", "黑珍珠"},
    };
    for (auto [key, name] : variants)
        if (f.sKey.contains(key)) return name;
    return {};
}
} // namespace ItemData
