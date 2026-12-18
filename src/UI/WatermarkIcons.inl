#pragma once
#include "UI/Controls/Items.h"
#include <cmath>

// The check moves both the icon and the label 28 px to the right.
inline float WatermarkItemsWidth(CItems &items, const Setting &s, int mask)
{
    float end = 0;
    for (int i = 0; i < int(s.Choices.size()); ++i)
    {
        const float left = (mask & (1 << i)) ? 90.f : 62.f;
        end = std::max(end, left + items.Width(s.Choices[i], 21.5f));
    }
    return roundf(end + 27);
}

// index is the bit position in the Items mask, independent of the order on the HUD.
// center and scale are in draw-list coordinates. The caller supplies the final alpha.
inline void WatermarkIcon(ImDrawList *draw, ImVec2 center, float scale, Color ink, int index, ImFont *icons)
{
    static constexpr ImWchar glyphs[] = {
        0xf641, 0,      0xf3fd, 0xe473, 0,      0xf2db, 0xf201, 0,
        0xf538, 0xf012, 0,      0xf233, 0xf127, 0xe097, 0xf017, 0xf83e,
        0xf11c, 0xf04e, 0,      0xf601, 0xf0c2, 0xf007, 0xf1da};
    if (!draw || scale <= 0 || !(ink & IM_COL32_A_MASK) || index < 0 || index >= IM_ARRAYSIZE(glyphs)) return;
    if (const ImWchar code = glyphs[index])
    {
        if (!icons) return;
        const float size = scale * 16;
        auto *baked = icons->GetFontBaked(size);
        if (auto *g = baked->FindGlyphNoFallback(code))
        {
            float half = .5f * size / baked->Size;
            icons->RenderChar(draw, size, {roundf(center.x - (g->X0 + g->X1) * half),
                                           roundf(center.y - (g->Y0 + g->Y1) * half)}, ink, code);
        }
        return;
    }

    auto p = [&](float x, float y) { return ImVec2(center.x + (x - 8) * scale, center.y + (y - 8) * scale); };
    switch (index)
    {
    case 1: // KD Ratio. Eight rounded lobes with a transparent percent sign.
    {
        constexpr float diagonal = .70710678f;
        center.y += .4f * scale;
        const ImVec2 lo = p(-.5f, -.5f), hi = p(16.5f, 16.5f);
        for (float py = floorf(lo.y); py < hi.y; ++py)
            for (float px = floorf(lo.x); px < hi.x; ++px)
            {
                float x = (px + .5f - center.x) / scale, y = (py + .5f - center.y) / scale;
                // Reflect into the nearest of the eight radial capsule axes.
                float u = std::max(fabsf(x), fabsf(y)), v = std::min(fabsf(x), fabsf(y));
                if ((u + v) * diagonal > u)
                {
                    float axis = (u + v) * diagonal;
                    v = (u - v) * diagonal;
                    u = axis;
                }
                float rim = 3.06f - hypotf(std::max(0.f, u - 4.77f), v);
                float dots = std::min(hypotf(x + 2, y + 2), hypotf(x - 2, y - 2)) - .9f;
                float slash = hypotf((x + y) * diagonal, std::max(0.f, fabsf(x - y) * diagonal - 2.7f)) - .72f;
                float coverage = std::min({rim, dots, slash}) * scale + .5f;
                if (coverage > 0) draw->AddRectFilled({px, py}, {px + 1, py + 1}, Alpha(ink, coverage));
            }
        return;
    }
    case 4: // GPU Load. Leave a gap in the bezel around the upward-pointing base.
    {
        const float corner = 1.8f * scale;
        draw->PathLineTo(p(3.35f, 12.25f));
        draw->PathArcToFast(p(1.9f, 10.45f), corner, 3, 6);
        draw->PathArcToFast(p(1.9f, 4.3f), corner, 6, 9);
        draw->PathArcToFast(p(14.1f, 4.3f), corner, 9, 12);
        draw->PathArcToFast(p(14.1f, 10.45f), corner, 0, 3);
        draw->PathLineTo(p(12.65f, 12.25f));
        draw->PathStroke(ink, 0, 2 * scale);
        const ImVec2 base[] = {p(7.35f, 9.6f), p(8, 9.4f), p(8.65f, 9.6f), p(12.9f, 13.9f), p(12.9f, 14.7f),
                               p(12.3f, 15.45f), p(3.7f, 15.45f), p(3.1f, 14.7f), p(3.1f, 13.9f)};
        draw->AddConvexPolyFilled(base, IM_ARRAYSIZE(base), ink);
        return;
    }
    case 7: // CPU Cores
    {
        const ImVec2 axes[] = {p(1, 1), p(1, 15), p(16, 15)};
        draw->AddPolyline(axes, IM_ARRAYSIZE(axes), ink, 0, 2 * scale);
        draw->AddRectFilled(p(3.5f, 7), p(6.5f, 12.5f), ink, .55f * scale);
        draw->AddRectFilled(p(8, 1), p(11, 12.5f), ink, .55f * scale);
        draw->AddRectFilled(p(12.5f, 4), p(15.5f, 12.5f), ink, .55f * scale);
        return;
    }
    case 10: // Delivery Issues
    {
        const ImVec2 origin = p(8, 14);
        for (float radius : {11.8f, 8.35f})
        {
            draw->PathArcTo(origin, radius * scale, -2.23f, -.911593f, 12);
            draw->PathStroke(ink, 0, 2.2f * scale);
        }
        draw->AddRectFilled(p(6.85f, 7.8f), p(9.15f, 11.7f), ink, .65f * scale);
        draw->AddCircleFilled(p(8, 14.1f), 1.25f * scale, ink, 12);
        return;
    }
    case 18: // Network Traffic
        for (float sign : {-1.f, 1.f})
        {
            auto q = [&](float x, float y) { return p(8 + sign * (x - 8), 8 + sign * (y - 8)); };
            const ImVec2 arrow[] = {q(0, 5), q(4, 1), q(8, 5), q(6.5f, 6.5f), q(5, 5), q(5, 15),
                                    q(3, 15), q(3, 5), q(1.5f, 6.5f)};
            draw->AddConcavePolyFilled(arrow, IM_ARRAYSIZE(arrow), ink);
        }
        return;
    }
}
