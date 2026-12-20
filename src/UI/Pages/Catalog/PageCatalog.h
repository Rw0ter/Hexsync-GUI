#pragma once

#include "UI/Core/Types.h"

struct SCatalogEntry
{
    EPage ePage;
    string sGroup;
    vector<string> vPath;
    SSetting oField;
};

class CItems;

// Search and the visible grid use the same immutable declarations. Bind keys
// when visiting a group so a weapon or team switch never rewrites this cache.
class CPageCatalog
{
    struct SView
    {
        EPage ePage;
        SPageLayout oLayout;
        bool bTeammate = false;
    };

    static SPageLayout RagePage();
    static SPageLayout LegitPage();
    static SPageLayout PlayerPage(bool bTeammate);
    static SPageLayout WorldPage();
    static SPageLayout MiscPage();
    static std::span<const SView> Views();
    static void AddPlayerFields(vector<SCatalogEntry> &vEntries, const string &sPrefix);
    static bool SubmenuDisabled(CItems &oItems, const SSetting &oField);

  public:
    [[nodiscard]] static const CPageCatalog *Mark() noexcept
    {
        static constexpr CPageCatalog oCatalog{};

        return &oCatalog;
    }

    [[nodiscard]] string Prefix(int iPage, string_view sWeapon, int iSide) const;
    [[nodiscard]] const SPageLayout &Layout(int iPage, bool bTeammate) const;
    [[nodiscard]] std::span<const string> MapNames() const;
    [[nodiscard]] const SGroup &AmbienceGroup() const;
    [[nodiscard]] vector<SCatalogEntry> Entries(const string &sWeapon, int iMap = 0) const;
    [[nodiscard]] vector<SSetting> SubmenuRows(const SSetting &oField) const;
    void DrawSubmenuRow(CItems &oItems, SBox oBounds, const SSetting &oField, bool &bInput, float &fAlpha) const;
};
