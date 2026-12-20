#include "Backdrop.h"
#include <algorithm>

void CBackdrop::Draw(CGraphics &oGraphics, ImVec2 vSize)
{
    const float fAspectRatio = (vSize.x * 9) / (vSize.y * 16);
    ImVec2 vUvInset{.5f * (1 - std::min(1.f, fAspectRatio)), .5f * (1 - std::min(1.f, 1.f / fAspectRatio))};

    const auto hImage = oGraphics.Image("backdrop");

    oGraphics.Backdrop().UseStaticImage(hImage);
    ImGui::GetBackgroundDrawList()->AddImage(hImage, {0, 0}, vSize, vUvInset, {1 - vUvInset.x, 1 - vUvInset.y});
}
