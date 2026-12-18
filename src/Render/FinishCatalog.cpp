#include "Render/Graphics.h"
#include "Render/RenderSupport.h"
#include <sstream>

using RenderSupport::Reader;
using RenderSupport::Resource;

shared_ptr<CCatalog> CCatalog::Mark()
{
    static auto p = std::make_shared<CCatalog>();
    return p;
}

void CCatalog::Read()
{
    Files.emplace("avatar", Resource(108));
    Files.emplace("detach", Resource(109));
    for (int id : {101, 110, 111, 115, 116, 117, 118, 119, 120, 121, 122, 123, 130, 131})
    {
        Reader r{Resource(id)};
        while (!r.Bytes.empty())
        {
            auto key = r.Text();
            Files.insert_or_assign(key, r.Block());
        }
    }

    auto require = [&](const string &key, size_t min) {
        auto entry = Files.find(key);
        if (entry == Files.end() || entry->second.size() < min)
            throw std::runtime_error("Missing or outdated art resource: " + key + ". Rebuild with matching assets.");
    };
    require("catalog", 1);
    require("collectibles", 1);
    require("finish/rubber/pattern", 64);
    require("arm/layers", 64);
    for (int i = 0; i < 14; i++)
        require("sky/" + std::to_string(i), 64);
    require("landmarks", 23 * 12);
    require("gloveMask", 256);
    for (int id = 77; id <= 85; ++id)
        require("gloveView" + std::to_string(id), 12);
    require("gloveMotion", 8 + sizeof(RenderSupport::SkinMatrices));
    for (int id = 77; id <= 85; ++id)
        require("glove" + std::to_string(id), 12);
    for (int pose = 0; pose < 35; pose++)
    {
        require("pose" + std::to_string(pose), 16);
        require("offset" + std::to_string(pose), 64);
    }
    for (int id = 0; id <= 76; id++)
        if (!Agent(id)) require("joint/model" + std::to_string(id), 64);
    while (Files.contains("decal" + std::to_string(iDecals)))
        ++iDecals;

    auto readItems = [&](const string &table) {
        auto bytes = Files.at(table);
        std::istringstream in(string((char *)bytes.data(), bytes.size()));
        string line;
        while (std::getline(in, line))
        {
            if (line.empty()) continue;
            std::istringstream row(line);
            string field[9];
            for (auto &s : field)
                std::getline(row, s, '\t');
            auto &[model, grade, name, key, icon, pattern, legacy, collection, emblem] = field;
            size_t id = std::stoul(model);
            if (key == "cu_ssg08_scorpion") pattern = "fullColor";
            if (key == "aa_fade_m4a1s") pattern = "fadeData";
            if (id >= Items.size()) Items.resize(id + 1);
            auto &finishes = Items.at(id);
            int rarity = std::stoi(grade);
            if (!finishes.empty())
            {
                const auto &base = finishes.front().sKey;
                auto rank = Files.find("grade/" + base + "/" + key);
                if (rank != Files.end() && !rank->second.empty()) rarity = rank->second.front();
                if (id == 22 || (id >= 56 && id <= 76 && id != 62 && id != 63)) rarity = 5; // melee_unusual
            }
            finishes.push_back({rarity, name, key, icon, pattern, legacy == "1", collection, emblem});
        }
    };
    readItems("catalog");
    Items[86].clear();
    Items[87].clear();
    readItems("collectibles");
    if (Items[86].empty() || Items[87].empty()) throw std::runtime_error("Collectible catalog is empty.");
}
