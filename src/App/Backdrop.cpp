#include "Backdrop.h"

void DrawBackdrop(CGraphics &graphics, ImVec2 size)
{
    const float relative = (size.x * 9) / (size.y * 16);
    ImVec2 inset{.5f * (1 - std::min(1.f, relative)), .5f * (1 - std::min(1.f, 1.f / relative))};
    ImGui::GetBackgroundDrawList()->AddImage(graphics.Image("backdrop"), {0, 0}, size, inset, {1 - inset.x, 1 - inset.y});
}
