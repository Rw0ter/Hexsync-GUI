#pragma once

#include "UI/Core/Types.h"

// A window captures the layers behind it. Its cards share that image.
struct CMenuStyle
{
    Color clrInk, clrBright, clrMuted, clrDim;
    Color clrRule, clrCard, clrField;

    // Keep sRGB endpoints and their alpha together. These are source colors,
    // before antialiasing and compositing with the blurred scene.
    static Color Frame()
    {
        return CColor::Themed(CColor::Rgb(0x05080f, 219), CColor::Rgb(0xf5f5f5, 179));
    }

    static Color Panel()
    {
        return CColor::Themed(CColor::Rgb(0x0f0f14, 112), CColor::Rgb(0xf2f2f2, 170));
    }

    static Color Sheet()
    {
        return CColor::Themed(CColor::Rgb(0x12121a, 209), CColor::Rgb(0xf2f2f2, 200));
    }

    static Color Overlay()
    {
        return CColor::Themed(CColor::Rgb(0x0f0f14, 161), CColor::Rgb(0xf2f2f2, 242));
    }

    static Color Shadow()
    {
        return CColor::Themed(CColor::Rgb(0, 204), CColor::Rgb(0, 77));
    }

    static Color CardBorder()
    {
        return CColor::Themed(CColor::Rgb(0x3c3c3c, 60), CColor::Rgb(0xd9d9d9));
    }

    static Color CardLine()
    {
        return CColor::Themed(CColor::Rgb(0x24262e, 120), CColor::Rgb(0x827d7d, 61));
    }

    static Color ItemText()
    {
        return CColor::Themed(CColor::Rgb(0xbdbdc2), CColor::Rgb(0x333333));
    }

    static Color Caption()
    {
        return CColor::Themed(CColor::Rgb(0x5c5e66), CColor::Rgb(0x7a7a7a, 230));
    }

    static Color FieldHovered()
    {
        return CColor::Themed(CColor::Rgb(0x373746, 120), CColor::Rgb(0xc7c7c7));
    }

    static Color Hover()
    {
        return CColor::Themed(CColor::Rgb(0x4d4d57, 46), CColor::Rgb(0xadadad, 51));
    }

    static Color ToggleOff()
    {
        return CColor::Themed(CColor::Rgb(0x05080f), CColor::Rgb(0xd9d9d9));
    }

    static Color ThumbOff()
    {
        return CColor::Themed(CColor::Rgb(0x7d8791), CColor::Rgb(0xffffff));
    }

    static Color SliderTrack()
    {
        return CColor::Themed(CColor::Rgb(0x333845, 74), CColor::Rgb(0xf2f2f2));
    }

    static Color AccentHovered()
    {
        return CColor::Mix(CTheme::clrAccent, CColor::Rgb(0xffffff), .15f);
    }

    // The extensions panel inherits the backdrop and divider but uses dark text fields.
    void ApplyTextAndFields() const
    {
        CTheme::clrInk = clrInk;
        CTheme::clrWhite = clrBright;
        CTheme::clrMuted = clrMuted;
        CTheme::clrDim = clrDim;
        CTheme::clrField = clrField;
    }

    static void Apply()
    {
        const auto oStyle = Current();

        oStyle.ApplyTextAndFields();
        CTheme::clrLine = oStyle.clrRule;
        CTheme::clrCard = oStyle.clrCard;
    }

    static CMenuStyle Current()
    {
        return {
            CColor::Themed(CColor::Rgb(0xd6d6db), CColor::Rgb(0x333333)),
            CColor::Themed(CColor::Rgb(0xf2f2f2), CColor::Rgb(0)),
            CColor::Themed(CColor::Rgb(0x898b94), CColor::Rgb(0x262626)),
            Caption(),
            CColor::Themed(CColor::Rgb(0xffffff, 12), CColor::Rgb(0, 24)),
            CColor::Themed(CColor::Rgb(0x15151d, 180), CColor::Rgb(0xe3e3e3)),
            CColor::Themed(CColor::Rgb(0x212132, 120), CColor::Rgb(0xd4d4d4)),
        };
    }
};
