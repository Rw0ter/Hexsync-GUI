#pragma once
#include "UI/Controls/Items.h"
#include <algorithm>
#include <cmath>

// Evaluate the outlines in logical pixels. Fill applies the menu's opacity and clip.
template <class Outline>
static void HotkeySymbol(float x, float y, ImU32 color, float rx, float ry, Outline distance)
{
    if (!(color & IM_COL32_A_MASK)) return;
    auto items = CItems::Mark();
    const auto center = items->Pos(x, y);
    const float scale = (items->Pos(x + 32, y).x - center.x) / 32;
    if (scale <= 0) return;
    const float unit = 1 / scale;
    const int left = int(floorf(center.x - rx * scale)), right = int(ceilf(center.x + rx * scale));
    const int top = int(floorf(center.y - ry * scale)), bottom = int(ceilf(center.y + ry * scale));
    for (int py = top; py < bottom; ++py)
    {
        const float v = (py + .5f - center.y) * unit;
        int start = left;
        ImU32 run = 0;
        for (int px = left; px <= right; ++px)
        {
            const float u = (px + .5f - center.x) * unit;
            const float coverage = px == right ? 0.f : .5f - scale * distance(u, v);
            const ImU32 ink = coverage <= 0 ? 0 : Alpha(color, coverage);
            if (ink == run) continue;
            if (run) items->Fill({x + (start - center.x) * unit, y + (py - center.y) * unit, (px - start) * unit, unit}, run);
            start = px;
            run = ink;
        }
    }
}

static void HotkeyKeyIcon(float x, float y, ImU32 color)
{
    HotkeySymbol(x, y, color, 10.5f, 6, [](float u, float v) {
        u = fabsf(u + .05f);
        // Three short keys along the baseline, and three rounded rays.
        const float keys = std::min(u - 2.9f, fabsf(u - 8.04f) - .93f);
        const float base = hypotf(std::max(0.f, keys), v - 4.54f) - 1.02f;
        const float top = hypotf(u, std::max(0.f, fabsf(v + 3.18f) - 1.5f)) - .94f;
        const float a = u - 5.5f, b = v + 1.08f;
        const float ray = hypotf(std::max(0.f, fabsf(.693f * a - .721f * b) - 1.285f), .721f * a + .693f * b) - .985f;
        return std::min(base, std::min(top, ray));
    });
}

static void HotkeyHoldIcon(float x, float y, ImU32 color)
{
    HotkeySymbol(x, y, color, 10, 8.5f, [](float u, float v) {
        // Hollow keys leave the current button background visible, including during fades.
        if (v < 1.7f)
        {
            auto rounded = [](float dx, float dy, float radius) {
                dx += radius;
                dy += radius;
                return hypotf(std::max(dx, 0.f), std::max(dy, 0.f)) + std::min(0.f, std::max(dx, dy)) - radius;
            };
            const float body = rounded(fabsf(u - .03f) - 9.5f, fabsf(v + 3.7f) - 4.32f, 2);
            const float col = fabsf(u - .22f);
            constexpr float pitch = 3.09f;
            const float key = fabsf(col - std::min(2.f, roundf(col / pitch)) * pitch) - 1.045f;
            const float space = std::min(col - 4.15f, fabsf(col - 2 * pitch) - 1.045f);
            const float holes = std::min(rounded(key, fabsf(v + 5.5f) - .985f, .78f),
                                         rounded(space, fabsf(v + 2.385f) - .985f, .78f));
            return std::max(body, -holes);
        }
        const float ax = fabsf(u - .21f);
        const float edge = hypotf(std::max(0.f, ax - 3.23f), std::max(0.f, 3.765f - v)) - 1;
        return std::max(edge, (ax * .98f + v - 8.065f) * .714f);
    });
}
