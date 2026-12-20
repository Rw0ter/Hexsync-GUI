#pragma once

#include "UI/Core/Types.h"
#include "UI/Controls/Items.h"
#include <array>

// The chip on a row and the editor opened from it must resolve the same
// endpoints, including the original alpha. No configuration is touched here.
struct SPaletteStyle
{
    static SPaletteStyle Resolve(CItems &oItems, SSetting &oSetting, const CBindingStore &oBindings);
    static SPaletteStyle For(const SSetting &oSetting, const CBindingStore &oBindings);
    enum class EHeader
    {
        Single,
        Chips,
        Labels,
        Mode
    };
    EHeader eHeader = EHeader::Single;
    bool bAlpha = false;
    int iCount = 1;
    std::array<string_view, 5> arrNames{};
    std::array<Color, 5> arrColors{};

    static SPaletteStyle For(const SSetting &oSetting)
    {
        const string_view sKey = oSetting.sKey;
        const bool bWorld = sKey.starts_with("3//WORLD ESP/");
        const bool bAmbience = sKey.contains("/EFFECTS/");
        const bool bVisualize = sKey.starts_with("1/") && sKey.contains("/OTHER/Visualize/");
        const bool bMouse = sKey.ends_with("/Mouse Override/Color");
        const bool bModel = sKey.starts_with("2/") && sKey.contains(" MODEL/");
        const bool bIndicators = sKey.starts_with("3//MISCELLANEOUS/Hit Marker/") || sKey.starts_with("3//MISCELLANEOUS/Bullet ");
        const bool bScope = sKey == "3//HUD/Scope Overlay.rgb";
        SPaletteStyle oStyle;

        oStyle.arrColors[0] = Color(oSetting.iDefault);
        oStyle.bAlpha = bWorld || bAmbience || bVisualize || bModel || bMouse || bIndicators || bScope ||
                        sKey == "3//HUD/Scope Overlay/Glow.rgb" || sKey.contains("/ESP Items/");

        auto fnPair = [&](Color clrSecondary,
                          EHeader eHeader = EHeader::Chips,
                          string_view sPrimaryLabel = "Primary",
                          string_view sSecondaryLabel = "Secondary")
        {
            oStyle.eHeader = eHeader;
            oStyle.iCount = 2;
            oStyle.arrNames = {sPrimaryLabel, sSecondaryLabel};
            oStyle.arrColors[1] = clrSecondary;
        };

        if (bScope)
        {
            oStyle.arrColors[0] = CColor::Rgb(0x7b7bff, 0x26);
            fnPair(CColor::Rgb(0xaa9cec), EHeader::Mode);
        }
        else if (sKey == "3//HUD/Scope Overlay/Glow.rgb")
            oStyle.arrColors[0] = CColor::Rgb(0xeac2d6);
        else if (sKey == "3//HUD/Crosshairs/Penetration.rgb")
            oStyle = {
                EHeader::Labels,
                true,
                3,
                {"Base", "Penetrable", "On Target"},
                {oStyle.arrColors[0], CColor::Rgb(0x00ff00), CColor::Rgb(0x0080ff)}
            };
        else if (sKey == "3//WORLD ESP/Grenade Trajectory/Color")
            oStyle = {
                EHeader::Labels,
                true,
                3,
                {"Base", "Hit", "Team Damage"},
                {oStyle.arrColors[0], CColor::Rgb(0x50ff87), CColor::Rgb(0xff4664)}
            };
        else if (sKey == "3//MISCELLANEOUS/Bullet Impacts/Bullet Impacts.rgb")
        {
            oStyle.arrColors[0] = CColor::Rgb(0xff2350, 0x64);
            fnPair(CColor::Rgb(0x6987ff, 0xc8), EHeader::Labels, "Client", "Server");
        }
        else if (sKey == "3//MISCELLANEOUS/Bullet Impacts/Impact Sparks.rgb")
            fnPair(CColor::Rgb(0xffffff, 0xa0), EHeader::Labels, "Sparks", "Glow");
        else if (sKey.starts_with("3//MISCELLANEOUS/Bullet Tracers/") && sKey.ends_with(".rgb"))
        {
            const Color uAlpha = sKey.ends_with("/Local Player.rgb") ? 0x78 : 0xc8;

            oStyle.arrColors[0] = (oStyle.arrColors[0] & 0x00ffffff) | (uAlpha << 24);
        }
        else if (sKey.starts_with("3//MISCELLANEOUS/Hit Marker/"))
            oStyle.arrColors[0] = CColor::Rgb(0xffffff, 0xe6);
        else if (bVisualize && sKey.ends_with("/Visualize/Hitboxes.rgb"))
        {
            oStyle.arrColors[0] = CColor::Rgb(0xfff700, 0xd6);
            fnPair(CColor::Rgb(0x2dd0ff, 0xd6), EHeader::Labels, "High Priority", "Low Priority");
        }
        else if (bVisualize && sKey.ends_with("/Visualize/Recoil.rgb"))
        {
            oStyle.arrColors[0] = CColor::Rgb(0x00ffd9, 0xb4);
            fnPair(CColor::Rgb(0xee00ff, 0xe6), EHeader::Labels, "Original", "Compensated");
        }
        else if (sKey.ends_with("/Windows/Color"))
            oStyle = {
                EHeader::Chips,
                false,
                3,
                {"Primary", "Secondary", "Additional"},
                {CColor::Rgb(0xffffff), CColor::Rgb(0xff3250), CColor::Rgb(0x50ff87)}
            };
        else if (sKey.ends_with("/Watermark/CPU Core Colors"))
            oStyle = {
                EHeader::Chips,
                false,
                3,
                {"Low", "Medium", "High"},
                {oStyle.arrColors[0], CColor::Rgb(0xffd2be), CColor::Rgb(0xff6e82)}
            };
        else if (sKey.ends_with("/Watermark/Additional Colors"))
            fnPair(CColor::Rgb(0xff3250));
        else if (bMouse)
            fnPair(CColor::Rgb(0xc373ff));
        else if (sKey.starts_with("3//WORLD ESP/Grenades/"))
        {
            if (sKey.ends_with("/Enabled.rgb"))
                oStyle.arrColors[0] = CColor::Rgb(0xffffff, 0xdc);
            else if (sKey.ends_with("/Smoke Radius.rgb"))
                oStyle.arrColors[0] = CColor::Rgb(0x4b96ff, 0xb4);
            else if (sKey.ends_with("/Projectile Inferno Radius.rgb"))
                fnPair(CColor::Rgb(0xd2ffc8, 0x80), EHeader::Labels, "Lethal", "Safe");
            else if (sKey.ends_with("/Inferno Radius.rgb") || sKey.ends_with("/Colorize Molotov.rgb"))
                fnPair(CColor::Rgb(0x32ffc8), EHeader::Labels, "Lethal", "Safe");
            else if (sKey.ends_with("/Colorize Explosion.rgb"))
                oStyle.arrColors[0] = CColor::Rgb(0x6496ff, 0x96);
            else if (sKey.ends_with("/Colorize Smoke.rgb"))
                fnPair(CColor::Rgb(0xffca96), EHeader::Labels, "Counter-Terrorists", "Terrorists");
            else if (sKey.ends_with("/Glow/Color") || sKey.ends_with("/Trajectory/Color"))
            {
                oStyle.arrColors[0] = CColor::Rgb(0xff9191, 0xd2);
                fnPair(CColor::Rgb(0xb9a4fa));
            }
        }
        else if (bWorld && sKey.ends_with("/Bomb/Colorize Effects.rgb"))
            fnPair(CColor::Rgb(0xff3250), EHeader::Labels, "Explosion", "Light");
        else if (bWorld && sKey.ends_with("/Weapons/Colorize Effects.rgb"))
            fnPair(CColor::Rgb(0x506ec8));
        else if (bWorld && (sKey.ends_with("/Bomb/Defuse Indicator.rgb") || sKey.ends_with("/Bomb/Defuser.rgb") ||
                               sKey.ends_with("/Damage/Color")))
            fnPair(CColor::Rgb(0xff3250));
        else if (sKey.ends_with("/EFFECTS/Fog.rgb"))
            oStyle.arrColors[0] = CColor::Rgb(0xffffff, 128);
        else if (sKey.ends_with("/EFFECTS/Sunlight.rgb"))
            fnPair(CColor::Rgb(0xffffff), EHeader::Labels, "Illumination", "Reflection");
        else if (sKey.ends_with("/EFFECTS/Sky.rgb"))
            oStyle = {
                EHeader::Labels,
                true,
                3,
                {"Sky", "Clouds", "Sun"},
                {oStyle.arrColors[0], CColor::Rgb(0xffffff, 0), CColor::Rgb(0x404040)}
            };
        else if (sKey == "5//FEATURES/Log Events.rgb")
            oStyle = {
                EHeader::Labels,
                false,
                5,
                {"Damage Dealt", "Damage Received", "Missed Shots", "Purchases", "Votes"},
                {oStyle.arrColors[0], CColor::Rgb(0xff4169), CColor::Rgb(0xff9191), CColor::Rgb(0xb4ffd2), CColor::Rgb(0xf0b4ff)}
            };

        return oStyle;
    }
};

// The height and the drawing pass share the same visibility rules. A search
// can reveal one hidden section without changing its switch in the preset.
struct SPaletteRows
{
    bool bScope, bFog, bSunlight, bRadius, bImpacts, bTight;
    int iToggle = -1;
    bool bExpanded = false;

    SPaletteRows(CItems &oItems, const SPopup &oPopup, string_view sDrag = {})
        : bScope(oPopup.sKey == "3//HUD/Scope Overlay.rgb"), bFog(oPopup.sKey.ends_with("/EFFECTS/Fog.rgb")),
          bSunlight(oPopup.sKey.ends_with("/EFFECTS/Sunlight.rgb")),
          bRadius(
              oPopup.sKey == "3//WORLD ESP/Grenades/Smoke Radius.rgb" || oPopup.sKey == "3//WORLD ESP/Grenades/Inferno Radius.rgb"),
          bImpacts(oPopup.sKey.starts_with("3//MISCELLANEOUS/Bullet Impacts/")),
          bTight(bScope || bImpacts || oPopup.sKey.starts_with("3//WORLD ESP/Grenades/"))
    {
        if (bFog && oPopup.vRows.size() > 5)
            iToggle = 4;

        if (bSunlight && oPopup.vRows.size() > 4)
            iToggle = 2;

        if (bRadius && oPopup.vRows.size() > 5)
            iToggle = 5;

        if (iToggle < 0)
            return;

        if (bRadius && oPopup.vRows[iToggle].sKey == sDrag)
        {
            // The dependent row comes before Glow. Keep the track under
            // the pointer until release, including in a scrolled popup.
            bExpanded = std::max(oPopup.fContent, oPopup.rcBounds.fHeight) > Height(oPopup, SPaletteStyle::For(oPopup.oValue));

            return;
        }

        bExpanded = oItems.Value(oPopup.vRows[iToggle]) > 0;

        if (!oPopup.sReveal.empty())
            for (int iIndex = 1; iIndex < int(oPopup.vRows.size()) && !bExpanded; ++iIndex)
                if (Conditional(iIndex) && oPopup.vRows[iIndex].sKey == oPopup.sReveal)
                    bExpanded = true;
    }

    bool Conditional(int iIndex) const
    {
        return iToggle >= 0 && (bRadius ? iIndex == 4 : iIndex > iToggle && (bFog || iIndex <= 4));
    }

    bool Visible(int iIndex) const
    {
        return bExpanded || !Conditional(iIndex);
    }

    bool Divider(int iIndex) const
    {
        return (bFog && iIndex == 3) || (bScope && (iIndex == 4 || iIndex == 8));
    }

    float Step() const
    {
        return bImpacts ? 39.5625f : bTight ? 39.5f : 40.f;
    }

    float Lift(const SPopup &oPopup) const
    {
        if (bImpacts)
            return oPopup.sKey.ends_with("/Impact Sparks.rgb") ? 2.375f : .625f;

        return bScope ? 1.f : 0.f;
    }

    float Gap() const
    {
        return 9.f;
    }

    float Height(const SPopup &oPopup, const SPaletteStyle &oStyle) const
    {
        if (oPopup.sKey.ends_with("/EFFECTS/Sky.rgb"))
            return 708;

        if (oPopup.sKey.contains("/ESP Items/"))
            return 440;

        float fHeight = 416.f + (oStyle.bAlpha ? 25.f : 0.f) + (oStyle.iCount > 1 ? 48.f : 0.f);

        if (oPopup.vRows.size() > 1)
            fHeight += bTight ? 13.f : bFog ? 9.f : 12.f;

        for (int iIndex = bScope ? 2 : 1; iIndex < int(oPopup.vRows.size()); ++iIndex)
            if (Visible(iIndex))
                fHeight += Step() + (Divider(iIndex) ? Gap() : 0.f);

        return bScope ? floorf(fHeight) : roundf(fHeight);
    }
};
