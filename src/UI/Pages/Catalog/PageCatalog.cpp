#include "UI/Pages/Catalog/PageCatalog.h"
#include "UI/Controls/Palette/PaletteFields.h"
#include <limits>

std::span<const CPageCatalog::SView> CPageCatalog::Views()
{
    static const SView arrViews[] = {
        {Rage, RagePage()},
        {Legit, LegitPage()},
        {Players, PlayerPage(false)},
        {Players, PlayerPage(true), true},
        {World, WorldPage()},
        {Misc, MiscPage()}
    };

    return arrViews;
}

const SPageLayout &CPageCatalog::Layout(int iPage, bool bTeammate) const
{
    for (const auto &oView : Views())
        if (oView.ePage == iPage && oView.bTeammate == bTeammate)
            return oView.oLayout;

    static const SPageLayout oEmpty{};

    return oEmpty;
}

std::span<const string> CPageCatalog::MapNames() const
{
    // Map indices are persisted as both key suffixes and bits in the selection mask.
    static const string arrMapNames[] =
        {"Global", "Main Menu", "Dust II", "Mirage", "Inferno", "Nuke", "Ancient", "Anubis", "Train", "Vertigo", "Overpass"};

    static_assert(std::size(arrMapNames) <= std::numeric_limits<int>::digits);

    return arrMapNames;
}

string CPageCatalog::Prefix(int iPage, string_view sWeapon, int iSide) const
{
    string sPrefix = to_string(iPage) + "/";

    if (iPage <= Legit)
        sPrefix += sWeapon;
    else if (iPage == Players)
        sPrefix += to_string(iSide);

    return sPrefix;
}

vector<SCatalogEntry> CPageCatalog::Entries(const string &sWeapon, int iMap) const
{
    const auto pUi = CControls::Mark();
    const auto pPalette = CPaletteFields::Mark();
    vector<SCatalogEntry> vEntries;

    vEntries.reserve(768);

    for (const auto &[ePage, oLayout, bTeammate] : Views())
    {
        const auto fnGroup = [&](const SGroup &oGroup, const string &sPrefix, vector<string> vPath = {})
        {
            const auto fnVisit = [&](auto &&fnSelf, const SSetting &oField) -> void
            {
                vEntries.push_back({ePage, oGroup.sName, vPath, oField});

                if (ePage == World && oField.iColor)
                {
                    const auto sKey = oField.sKey + ".rgb";
                    const auto vRows = pPalette->Rows(pUi->Swatch(oField.sLabel, CColor::Rgb(oField.iColor), {.sKey = sKey}));

                    if (!vRows.empty() || oField.sLabel == "Sky")
                    {
                        vPath.push_back(oField.sLabel);

                        // Row zero is the chip already attached to the parent.
                        for (size_t nIndex = 1; nIndex < vRows.size(); ++nIndex)
                            fnSelf(fnSelf, vRows[nIndex]);

                        if (oField.sLabel == "Sky")
                            vEntries.push_back({ePage, oGroup.sName, vPath, pPalette->Skybox(sKey)});

                        vPath.pop_back();
                    }
                }

                if ((oField.eType != Arrow && !oField.bMore) || oField.sLabel == "Hit Sound")
                    return;

                vPath.push_back(oField.sLabel);

                for (const auto &oChild : SubmenuRows(oField))
                    fnSelf(fnSelf, oChild);

                vPath.pop_back();
            };

            pUi->VisitGroup(
                oGroup,
                sPrefix,
                [&](const SSetting &oField)
                {
                    fnVisit(fnVisit, oField);
                });
        };

        const auto sPrefix = Prefix(ePage, sWeapon, bTeammate);

        for (const auto pColumn : {&oLayout.vLeft, &oLayout.vRight})
            for (const auto &oGroup : *pColumn)
                fnGroup(oGroup, sPrefix);

        if (ePage == Players)
        {
            AddPlayerFields(vEntries, sPrefix);

            if (bTeammate)
                for (auto &oField : SubmenuRows(pUi->Next("Preview settings")))
                    vEntries.push_back({ePage, "Preview settings", {}, std::move(oField)});
        }

        if (ePage == World)
            fnGroup(AmbienceGroup(), "map" + to_string(clamp(iMap, 0, int(MapNames().size()) - 1)), {"Ambience"});
    }

    return vEntries;
}
