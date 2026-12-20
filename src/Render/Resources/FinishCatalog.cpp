#include "Render/Graphics.h"
#include "Render/Device/RenderSupport.h"
#include <sstream>

shared_ptr<CCatalog> CCatalog::Mark()
{
    static auto pCatalog = std::make_shared<CCatalog>();

    return pCatalog;
}

void CCatalog::Read()
{
    mFiles.emplace("avatar", CRenderSupport::Resource(108));
    mFiles.emplace("detach", CRenderSupport::Resource(109));

    for (int iResourceId : {101, 110, 111, 115, 116, 117, 118, 119, 120, 121, 122, 123, 130, 131})
    {
        CRenderSupport::CReader oReader{CRenderSupport::Resource(iResourceId)};

        while (!oReader.vBytes.empty())
        {
            auto sKey = oReader.Text();

            mFiles.insert_or_assign(sKey, oReader.Block());
        }
    }

    auto fnRequire = [&](const string &sKey, size_t nMinBytes)
    {
        auto itEntry = mFiles.find(sKey);

        if (itEntry == mFiles.end() || itEntry->second.size() < nMinBytes)
            throw std::runtime_error("Missing or outdated art resource: " + sKey + ". Rebuild with matching assets.");
    };

    fnRequire("catalog", 1);
    fnRequire("collectibles", 1);
    fnRequire("finish/rubber/pattern", 64);
    fnRequire("arm/layers", 64);

    for (int iSkyIndex = 0; iSkyIndex < 14; iSkyIndex++)
        fnRequire("sky/" + std::to_string(iSkyIndex), 64);

    fnRequire("landmarks", 23 * 12);
    fnRequire("gloveMask", 256);

    for (int iModelId = 77; iModelId <= 85; ++iModelId)
        fnRequire("gloveView" + std::to_string(iModelId), 12);

    fnRequire("gloveMotion", 8 + sizeof(CRenderSupport::SkinMatrices));

    for (int iModelId = 77; iModelId <= 85; ++iModelId)
        fnRequire("glove" + std::to_string(iModelId), 12);

    for (int iPose = 0; iPose < 35; iPose++)
    {
        fnRequire("pose" + std::to_string(iPose), 16);
        fnRequire("offset" + std::to_string(iPose), 64);
    }

    for (int iModelId = 0; iModelId <= 76; iModelId++)
        if (!Agent(iModelId))
            fnRequire("joint/model" + std::to_string(iModelId), 64);

    while (mFiles.contains("decal" + std::to_string(iDecals)))
        ++iDecals;

    auto fnReadItems = [&](const string &sTable)
    {
        auto vBytes = mFiles.at(sTable);
        std::istringstream oTable(string((char *)vBytes.data(), vBytes.size()));
        string sLine;

        while (std::getline(oTable, sLine))
        {
            if (sLine.empty())
                continue;

            std::istringstream oRow(sLine);
            string arrFields[9];

            for (auto &sText : arrFields)
                std::getline(oRow, sText, '\t');

            auto &[sModel, sGrade, sName, sKey, sIcon, sPattern, sLegacy, sCollection, sEmblem] = arrFields;
            size_t nModelId = std::stoul(sModel);

            if (sKey == "cu_ssg08_scorpion")
                sPattern = "fullColor";

            if (sKey == "aa_fade_m4a1s")
                sPattern = "fadeData";

            if (nModelId >= vItems.size())
                vItems.resize(nModelId + 1);

            auto &vFinishes = vItems.at(nModelId);
            int iRarity = std::stoi(sGrade);

            if (!vFinishes.empty())
            {
                const auto &sBase = vFinishes.front().sKey;
                auto itRank = mFiles.find("grade/" + sBase + "/" + sKey);

                if (itRank != mFiles.end() && !itRank->second.empty())
                    iRarity = itRank->second.front();

                if (nModelId == 22 || (nModelId >= 56 && nModelId <= 76 && nModelId != 62 && nModelId != 63))
                    iRarity = 5; // melee_unusual
            }

            vFinishes.push_back({iRarity, sName, sKey, sIcon, sPattern, sLegacy == "1", sCollection, sEmblem});
        }
    };

    fnReadItems("catalog");
    vItems[86].clear();
    vItems[87].clear();
    fnReadItems("collectibles");

    if (vItems[86].empty() || vItems[87].empty())
        throw std::runtime_error("Collectible catalog is empty.");
}
