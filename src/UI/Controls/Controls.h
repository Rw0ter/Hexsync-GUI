#pragma once

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <map>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// Descriptions own their labels and choices. They can be composed before
// creating a window, a renderer, or a menu instance.
enum EKind
{
    Switch,
    Slider,
    Single,
    Multi,
    Arrow,
    Swatch
};

struct SSetting
{
    std::string sKey, sLabel;
    EKind eType = Switch;
    int iDefault = 0, iMax = 1;
    std::string sUnit;
    std::vector<std::string> vChoices;
    bool bMore = false;
    int iColor = 0, iIcon = 0, iMin = 0;
    int iItemMask = 0; // A context action or binding for one bit of a multi-select.
};

struct SGroup
{
    std::string sName;
    std::vector<SSetting> vRows;
};

using Column = std::vector<SGroup>;

struct SPageLayout
{
    Column vLeft, vRight;
};

struct SControlOptions
{
    bool bMore = false;
    int iColor = 0; // Optional inline chip, 0xRRGGBB.
    int iIcon = 0;
    int iMin = 0;
    std::string sKey; // Explicit keys survive grouping and relabeling.
};

class CControls
{
    template <class T, class... Args> static std::vector<T> Collect(Args &&...oArguments)
    {
        std::vector<T> vItems;

        vItems.reserve(sizeof...(Args));
        (vItems.emplace_back(std::forward<Args>(oArguments)), ...);

        return vItems;
    }

    static SSetting Make(EKind eKind, std::string sLabel, int iValue, int iMax, SControlOptions oOptions)
    {
        return {
            std::move(oOptions.sKey),
            std::move(sLabel),
            eKind,
            iValue,
            iMax,
            {},
            {},
            oOptions.bMore,
            oOptions.iColor,
            oOptions.iIcon,
            oOptions.iMin
        };
    }

    static SSetting Select(EKind eKind, std::string sLabel, std::string_view sChoices, int iValue, SControlOptions oOptions)
    {
        auto vChoices = Split(sChoices);

        if (vChoices.empty() || (eKind == Multi && vChoices.size() > 31))
            throw std::invalid_argument("Invalid choice list: " + sLabel);

        const int iMax = eKind == Multi ? int((1u << vChoices.size()) - 1) : int(vChoices.size()) - 1;
        auto oField = Make(eKind, std::move(sLabel), iValue, iMax, std::move(oOptions));

        oField.vChoices = std::move(vChoices);

        return oField;
    }

  public:
    [[nodiscard]] static const CControls *Mark() noexcept
    {
        static constexpr CControls oControls{};

        return &oControls;
    }

    [[nodiscard]] static std::vector<std::string> Split(std::string_view sText, char chSeparator = '|')
    {
        std::vector<std::string> vParts;

        if (sText.empty())
            return vParts;

        vParts.reserve(std::ranges::count(sText, chSeparator) + (sText.back() != chSeparator));

        while (!sText.empty())
        {
            const auto nSeparator = sText.find(chSeparator);

            vParts.emplace_back(sText.substr(0, nSeparator));

            if (nSeparator == std::string_view::npos)
                break;

            sText.remove_prefix(nSeparator + 1);
        }

        return vParts;
    }

    [[nodiscard]] SSetting Toggle(std::string sLabel, int iValue = 0, SControlOptions oOptions = {}) const
    {
        return Make(Switch, std::move(sLabel), iValue, 1, std::move(oOptions));
    }

    [[nodiscard]] SSetting Toggle(std::string sLabel, SControlOptions oOptions) const
    {
        return Toggle(std::move(sLabel), 0, std::move(oOptions));
    }

    [[nodiscard]] SSetting Check(std::string sLabel, bool bOn = false, SControlOptions oOptions = {}) const
    {
        oOptions.iIcon = -1;

        return Toggle(std::move(sLabel), bOn, std::move(oOptions));
    }

    [[nodiscard]] SSetting Range(
        std::string sLabel, int iValue, int iMax, std::string sUnit = {}, SControlOptions oOptions = {}) const
    {
        const int iValueScale = sUnit == ".0°" ? 10 : 1;

        oOptions.iMin *= iValueScale;

        auto oField = Make(Slider, std::move(sLabel), iValue * iValueScale, iMax * iValueScale, std::move(oOptions));

        oField.sUnit = std::move(sUnit);

        return oField;
    }

    [[nodiscard]] SSetting Combo(std::string sLabel, std::string_view sChoices, int iValue = 0, SControlOptions oOptions = {}) const
    {
        return Select(Single, std::move(sLabel), sChoices, iValue, std::move(oOptions));
    }

    [[nodiscard]] SSetting Combo(std::string sLabel, std::string_view sChoices, SControlOptions oOptions) const
    {
        return Combo(std::move(sLabel), sChoices, 0, std::move(oOptions));
    }

    [[nodiscard]] SSetting MultiCombo(
        std::string sLabel, std::string_view sChoices, int iMask = 0, SControlOptions oOptions = {}) const
    {
        return Select(Multi, std::move(sLabel), sChoices, iMask, std::move(oOptions));
    }

    [[nodiscard]] SSetting MultiCombo(std::string sLabel, std::string_view sChoices, SControlOptions oOptions) const
    {
        return MultiCombo(std::move(sLabel), sChoices, 0, std::move(oOptions));
    }

    [[nodiscard]] SSetting Next(std::string sLabel, SControlOptions oOptions = {}) const
    {
        return Make(Arrow, std::move(sLabel), 0, 1, std::move(oOptions));
    }

    // A standalone swatch stores its packed RGBA value, including alpha.
    [[nodiscard]] SSetting Swatch(std::string sLabel, std::uint32_t uPacked, SControlOptions oOptions = {}) const
    {
        return Make(::Swatch, std::move(sLabel), int(uPacked), 1, std::move(oOptions));
    }

    template <class... Fields>
        requires(std::same_as<std::remove_cvref_t<Fields>, SSetting> && ...)
    [[nodiscard]] std::vector<SSetting> Rows(Fields &&...oFields) const
    {
        return Collect<SSetting>(std::forward<Fields>(oFields)...);
    }

    template <class... Fields> [[nodiscard]] SGroup Group(std::string sName, Fields &&...oFields) const
    {
        return {std::move(sName), Rows(std::forward<Fields>(oFields)...)};
    }

    [[nodiscard]] SGroup Group(std::string sName, std::vector<SSetting> vRows) const
    {
        return {std::move(sName), std::move(vRows)};
    }

    template <class... Groups>
        requires(std::same_as<std::remove_cvref_t<Groups>, SGroup> && ...)
    [[nodiscard]] ::Column Column(Groups &&...oGroups) const
    {
        return Collect<SGroup>(std::forward<Groups>(oGroups)...);
    }

    // Rendering and search both visit the same cached schema with the active
    // preset prefix. The cached descriptions never retain an instance's keys.
    template <class Visitor> void VisitGroup(const SGroup &oGroup, std::string_view sPrefix, Visitor &&fnVisit) const
    {
        const auto sSection = std::string(sPrefix) + "/" + oGroup.sName + "/";

        for (auto oField : oGroup.vRows)
        {
            if (oField.sKey.empty())
                oField.sKey = sSection + oField.sLabel;

            fnVisit(std::move(oField));
        }
    }

    // Popup rows are owned by the popup. Repeated labels share the same
    // numbering in a submenu, its palette and the search index.
    void AssignKeys(std::string_view sParent, std::span<SSetting> vRows) const
    {
        const auto sPrefix = std::string(sParent) + "/";
        std::map<std::string_view, int> mCounts;

        for (auto &oField : vRows)
        {
            if (!oField.sKey.empty())
                continue;

            const int iOrdinal = ++mCounts[oField.sLabel];

            oField.sKey = sPrefix + oField.sLabel;

            if (iOrdinal > 1)
                oField.sKey += " " + std::to_string(iOrdinal);

            if (oField.iIcon == -2)
                oField.sKey += "/key";
        }
    }
};
