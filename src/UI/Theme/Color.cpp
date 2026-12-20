#include "UI/Theme/Color.h"
#include <algorithm>
#include <cmath>

Color CColor::Alpha(Color clrSource, float fAlpha)
{
    return (clrSource & 0xffffff) | (Color((clrSource >> 24) * std::clamp(fAlpha, 0.f, 1.f)) << 24);
}

Color CColor::Mix(Color clrStart, Color clrEnd, float fFactor)
{
    auto vX = ImGui::ColorConvertU32ToFloat4(clrStart), vY = ImGui::ColorConvertU32ToFloat4(clrEnd);

    return ImGui::ColorConvertFloat4ToU32(
        {std::lerp(vX.x, vY.x, fFactor),
            std::lerp(vX.y, vY.y, fFactor),
            std::lerp(vX.z, vY.z, fFactor),
            std::lerp(vX.w, vY.w, fFactor)});
}
