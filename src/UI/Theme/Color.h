#pragma once

#include "imgui.h"

using Color = ImU32;

class CColor
{
  public:
    static constexpr Color Rgb(int iRgb, int iAlpha = 255)
    {
        return IM_COL32((iRgb >> 16) & 255, (iRgb >> 8) & 255, iRgb & 255, iAlpha);
    }

    static Color Alpha(Color clrSource, float fAlpha);
    static Color Mix(Color clrStart, Color clrEnd, float fFactor);
    static Color Themed(Color clrDark, Color clrLight);
};

class CTheme
{
  public:
    inline static thread_local Color clrAccent = CColor::Rgb(0x96a4ff), clrInk = CColor::Rgb(0xd6d6db),
                                     clrWhite = CColor::Rgb(0xf2f2f2), clrMuted = CColor::Rgb(0x898b94),
                                     clrDim = CColor::Rgb(0x60626e), clrLine = CColor::Rgb(0xffffff, 12),
                                     clrCard = CColor::Rgb(0x17181f, 181), clrField = CColor::Rgb(0x20212c, 177),
                                     clrRed = CColor::Rgb(0xf45b61);
    inline static thread_local bool bLight = false;
    inline static thread_local float fThemeLevel = 0.f;
};

inline Color CColor::Themed(Color clrDark, Color clrLight)
{
    if (CTheme::fThemeLevel <= 0.f)
        return clrDark;

    if (CTheme::fThemeLevel >= 1.f)
        return clrLight;

    return Mix(clrDark, clrLight, CTheme::fThemeLevel);
}
