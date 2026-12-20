#pragma once

#include "UI/Core/Types.h"
#include <cmath>
#include <span>

class CMenuLayout
{
  public:
    static constexpr string_view sWorldRemovals = "3//MISCELLANEOUS/Removals";
    static constexpr float fOptionPitch = 39.5f;
    static constexpr float fWorldRowPitch = 39.5625f;
    static constexpr float fDividerSpace = 9.f;

    static constexpr string_view sGrenadePanel = "3//WORLD ESP/Grenades";
    static constexpr string_view sSmokeRemoval = "3//MISCELLANEOUS/Removals/Smoke Rendering";

    static constexpr float GrenadeHeight(size_t nCount)
    {
        return 118.f + nCount * fOptionPitch;
    }

    static bool WorldOverlay(string_view sKey)
    {
        for (string_view sPrefix : {"3//WORLD ESP/Bomb", "3//WORLD ESP/Weapons", "3//WORLD ESP/Hostages", "3//WORLD ESP/Grenades"})
            if (sKey.starts_with(sPrefix))
                return true;

        return false;
    }

    static bool WorldIndicators(string_view sKey)
    {
        return sKey.starts_with("3//MISCELLANEOUS/Hit Marker") || sKey.starts_with("3//MISCELLANEOUS/Bullet ");
    }

    static bool WorldSections(string_view sKey)
    {
        return WorldIndicators(sKey) || sKey.starts_with("3//HUD/") || sKey == sWorldRemovals;
    }

    static bool SelectionDetails(const SSetting &oField)
    {
        return oField.sKey.starts_with("0/") && (oField.sLabel == "Hit Chance" || oField.sLabel == "Quick Stop");
    }

    // Each setting depends on an Items bit, independent of the order on the HUD.
    static constexpr std::pair<string_view, int> arrWatermarkDependencies[] = {
        {"CPU Core Colors", 7},
        {"Show FPS Instability", 3},
        {"Show Max CPU Load", 5},
        {"Show Max CPU Frequency", 6},
        {"FPS Statistics", 3},
        {"RAM Details", 8},
        {"Prediction Units", 17}
    };

    template <int... End> static constexpr int arrBreakAfter[sizeof...(End)] = {End...};

    // Exclusive row boundaries. The last section always ends at the live row count.
    static constexpr std::span<const int> Sections(string_view sName, string_view sKey = {})
    {
        if (sKey == sWorldRemovals)
            return arrBreakAfter<5, 13>;

        if (sName == "Windows" || sName == "Transparency")
            return arrBreakAfter<4>;

        if (sName == "Quick Peek Assist")
            return arrBreakAfter<1>;

        if (sName == "Model")
            return arrBreakAfter<4, 6>;

        if (sName == "Weapon" || sName == "Hit Marker" || sName == "Scoreboard")
            return arrBreakAfter<2, 4>;

        if (sName == "View Options")
            return arrBreakAfter<2, 5>;

        if (sName == "Bullet Tracers")
            return arrBreakAfter<2, 4, 6>;

        if (sName == "Viewmodel Options")
            return arrBreakAfter<2, 6, 10>;

        if (sName == "Grenade Trajectory")
            return arrBreakAfter<5>;

        if (sName == "Scope Options" || sName == "Perspective Options")
            return arrBreakAfter<3>;

        return {};
    }

    // One coordinate model is shared by sizing, rendering and search navigation.
    class COptionGroups
    {
        std::span<const int> vBreaks;
        int iRows;
        float fInset, fPitch;
        bool bWindows, bWatermark;

      public:
        struct SSection
        {
            int iStoredFirst, iStoredEnd;
            float fY, fHeight;
        };

        COptionGroups(const SSetting &oField, std::span<const SSetting> vContent, float fRowInset = 8.5f)
            : vBreaks(Sections(oField.sLabel, oField.sKey)), iRows(int(vContent.size())), fInset(fRowInset),
              fPitch(oField.sKey.starts_with("3//HUD/") || oField.sKey == sWorldRemovals ? fWorldRowPitch : fOptionPitch),
              bWindows(oField.sLabel == "Windows"), bWatermark(oField.sLabel == "Watermark")
        {
            if (bWindows)
                fInset = 8.375f;

            if (bWatermark)
            {
                fInset = 8.25f;
                vBreaks = iRows > 4 && vContent[4].sLabel == "CPU Core Colors" ? arrBreakAfter<5> : arrBreakAfter<4>;
            }

            while (!vBreaks.empty() && vBreaks.back() >= iRows)
                vBreaks = vBreaks.first(vBreaks.size() - 1);
        }

        int Count() const
        {
            return int(vBreaks.size()) + 1;
        }

        float Height() const
        {
            const float fExtent = 49 + Count() * 26 + iRows * fOptionPitch;

            return bWindows ? roundf(fExtent + fDividerSpace) : bWatermark ? fExtent : floorf(fExtent);
        }

        SSection At(int iGroup) const
        {
            const int iFirst = iGroup ? vBreaks[iGroup - 1] : 0;
            const int iEnd = iGroup + 1 == Count() ? iRows : vBreaks[iGroup];
            const float fGap = bWindows || bWatermark ? 25.875f : 26.f;
            const float fTop = 49 + iGroup * fGap + iFirst * fPitch;
            const float fHeight = 16 + (iEnd - iFirst) * fPitch + (bWindows && iFirst == 4 ? fDividerSpace : 0.f);

            return {iFirst, iEnd, fTop, fHeight};
        }

        bool DividerBefore(int iRow) const
        {
            return bWindows && iRow == 7;
        }

        float RowTop(int iRow) const
        {
            int iGroup = 0;

            while (iGroup + 1 < Count() && vBreaks[iGroup] <= iRow)
                ++iGroup;

            const auto oPanel = At(iGroup);

            return oPanel.fY + fInset + (iRow - oPanel.iStoredFirst) * fPitch + (bWindows && iRow >= 7 ? fDividerSpace : 0.f);
        }
    };
};
