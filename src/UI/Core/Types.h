#pragma once

#include "UI/Controls/Controls.h"
#include "UI/Theme/Color.h"
#include "UI/Core/Defaults.h"
#include "UI/Localization/Language.h"
#include "Render/Graphics.h"
#include "State/State.h"
#include "UI/Bindings/BindingStore.h"
#include <format>
#include <ranges>
#include <set>
#include <string_view>
#include <utility>

using std::format;
using std::string_view;
using std::to_string;

struct SBox
{
    float fX, fY, fWidth, fHeight;

    constexpr SBox(float fLeft = 0, float fTop = 0, float fWidthValue = 0, float fHeightValue = 0)
        : fX(fLeft), fY(fTop), fWidth(fWidthValue), fHeight(fHeightValue)
    {
    }

    float Right() const
    {
        return fX + fWidth;
    }

    float Bottom() const
    {
        return fY + fHeight;
    }

    float Mid() const
    {
        return fX + fWidth * .5f;
    }

    float Cy() const
    {
        return fY + fHeight * .5f;
    }

    SBox In(float fDistance) const
    {
        return {fX + fDistance, fY + fDistance, fWidth - 2 * fDistance, fHeight - 2 * fDistance};
    }

    bool Has(float fPointX, float fPointY) const
    {
        return fPointX >= fX && fPointY >= fY && fPointX < Right() && fPointY < Bottom();
    }
};

enum EPage
{
    Rage,
    Legit,
    Players,
    World,
    Inventory,
    Misc,
    Extensions
};

enum ELayer
{
    None,
    Ambience,
    Agents,
    Skins,
    Inspector,
    PlayerLarge
};

enum EPane
{
    Options,
    List,
    Colors,
    Context,
    Bindings,
    Bind,
    Presets,
    Profile,
    Weapons,
    Maps,
    Action,
    Sticker,
    PickModel,
    NewPreset,
    Confirm,
    Info,
    EspItems,
    Favorites
};
struct SHotkeyList;

struct SPopup
{
    EPane eType;
    SBox rcBounds;
    SSetting oValue{};
    string sTitle, sKey, sFilter;
    vector<SSetting> vRows;
    int iIndex = 0;
    float fStart = 0, fContent = 0;
    shared_ptr<SHotkeyList> pHotkeyList;
    // A search result can reveal a conditional field without modifying the preset.
    string sReveal;
};
