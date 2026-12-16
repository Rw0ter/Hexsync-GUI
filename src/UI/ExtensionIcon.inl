#include "UI/Types.h"
#include "imgui_internal.h"

static void ExtensionIcon(ImDrawList *draw, ImVec2 origin, float scale, Color tint)
{
    for (int piece = 0; piece < 4; ++piece)
    {
        auto point = [&](float x, float y) {
            ImVec2 pos;
            switch (piece)
            {
            case 0:
                pos = {x, y + 2};
                break;
            case 1:
                pos = {16 - y, x};
                break;
            case 2:
                pos = {x, y + 9.5f};
                break;
            default:
                pos = {7.5f + y, 16 - x};
                break;
            }
            return ImVec2(origin.x + scale * pos.x, origin.y + scale * pos.y);
        };
        auto line = [&](float x, float y) { draw->PathLineTo(point(x, y)); };
        auto bend = [&](float x, float y, float u, float v) { draw->PathBezierQuadraticCurveTo(point(x, y), point(u, v), 3); };
        if (piece < 2)
        {
            line(6, 0);
            bend(6.5f, 0, 6.5f, .5f);
            line(6.5f, 1.6f);
            bend(6.5f, 2, 7, 2);
            bend(8, 2, 8, 3);
            bend(8, 4, 7, 4);
            bend(6.5f, 4, 6.5f, 4.4f);
            line(6.5f, 6);
            bend(6.5f, 6.5f, 6, 6.5f);
            line(5, 6.5f);
            bend(4.5f, 6.5f, 4.5f, 6);
            line(4.5f, 5.5f);
            bend(4.5f, 4.5f, 3.5f, 4.5f);
            bend(2.5f, 4.5f, 2.5f, 5.5f);
            line(2.5f, 6);
            bend(2.5f, 6.5f, 2, 6.5f);
            line(.5f, 6.5f);
            bend(0, 6.5f, 0, 6);
            line(0, 2);
            bend(0, 0, 2, 0);
        }
        else
        {
            line(6, 0);
            bend(6.5f, 0, 6.5f, .5f);
            line(6.5f, 1.5f);
            bend(6.5f, 2, 6, 2);
            line(5.5f, 2);
            bend(4.5f, 2, 4.5f, 3);
            bend(4.5f, 4, 5.5f, 4);
            line(6, 4);
            bend(6.5f, 4, 6.5f, 4.5f);
            line(6.5f, 6);
            bend(6.5f, 6.5f, 6, 6.5f);
            line(2, 6.5f);
            bend(0, 6.5f, 0, 4.5f);
            line(0, .5f);
            bend(0, 0, .5f, 0);
        }
        draw->PathFillConcave(tint);
    }
}

static void MiscIcon(ImDrawList *draw, ImVec2 center, float scale, Color tint)
{
    const float unit = 1.25f * scale;
    const float x0 = floorf(center.x - 5.5f * unit), x1 = ceilf(center.x + 5.5f * unit);
    const float y0 = floorf(center.y - 6 * unit), y1 = ceilf(center.y + 6 * unit);
    auto distance = [](float x, float y) { return sqrtf(x * x + y * y); };
    for (float py = y0; py < y1; ++py)
    {
        float y = (py + .5f - center.y) / unit;
        float track = fabsf(y) - 2;
        float knob = y < 0 ? -1.5f : 1.5f;
        for (float px = x0; px < x1; ++px)
        {
            float x = (px + .5f - center.x) / unit;
            float outer = 2 - distance(std::max(0.f, fabsf(x) - 3.5f), std::max(0.f, fabsf(y) - 4));
            float rail = distance(std::max(0.f, fabsf(x) - 2.5f), track) - 1;
            float thumb = distance(x - knob, std::max(0.f, fabsf(track) - 1)) - 1;
            float alpha = std::min({outer, rail, thumb}) * unit + .5f;
            if (alpha > 0) draw->AddRectFilled({px, py}, {px + 1, py + 1}, Alpha(tint, alpha));
        }
    }
}
