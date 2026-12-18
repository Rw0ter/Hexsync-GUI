#include "UI/Menu.h"

void CMenu::DrawPointer()
{
    auto &io = ImGui::GetIO();
    const auto pos = io.MousePos;
    if (!ImGui::IsMousePosValid() || pos.x < 0 || pos.y < 0 || pos.x >= io.DisplaySize.x || pos.y >= io.DisplaySize.y) return;
    if (ImGui::GetMouseCursor() == ImGuiMouseCursor_TextInput) return;
    ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    const float z = clamp(fScale, .8f, 1.5f);
    const ImVec2 center{pos.x + 4 * z, pos.y + 5 * z};
    for (int i = 18; i > 0; --i)
    {
        float f = i / 18.f;
        pDraw->AddCircleFilled(center, f * 65 * z, Rgb(0x329afa, int(19 * f * expf(-3.8f * f * f))), 40);
    }
    const auto point = [&](float x, float y) { return ImVec2(pos.x + x * z, pos.y + y * z); };
    const ImVec2 outline[] = {point(0, 1),     point(1, 0),      point(2.5f, 0),   point(16.5f, 5), point(18, 6.5f),
                              point(18, 8.5f), point(16.5f, 10), point(11.5f, 12), point(9.5f, 17), point(8, 18.5f),
                              point(6, 18.5f), point(4.8f, 17),  point(0, 2.5f)};
    pDraw->AddConcavePolyFilled(outline, IM_ARRAYSIZE(outline), Rgb(0x070912));
    pDraw->AddPolyline(outline, IM_ARRAYSIZE(outline), Rgb(0xf0f4fa, 230), ImDrawFlags_Closed, 1.9f * z);
}
