#pragma once
#include "UI/Types.h"
#include <algorithm>
#include <cmath>
#include <iterator>

static void ProfileIcon(ImDrawList *draw, ImVec2 center, float scale, Color ink, std::string_view name)
{
    if (!draw || scale <= 0 || !(ink & IM_COL32_A_MASK)) return;
    auto p = [&](float x, float y) { return ImVec2(center.x + (x - 8) * scale, center.y + (y - 8) * scale); };
    auto line = [&](float x, float y) { draw->PathLineTo(p(x, y)); };
    auto bend = [&](float x, float y, float u, float v) { draw->PathBezierQuadraticCurveTo(p(x, y), p(u, v), 4); };

    if (name == "Menu Scale")
    {
        line(3.25f, 1.05f);
        bend(4, .25f, 4.75f, 1.05f);
        line(7.75f, 4.4f);
        bend(8.35f, 5.15f, 7.65f, 5.85f);
        bend(7, 6.5f, 6.2f, 5.8f);
        line(5.15f, 4.65f);
        line(5.15f, 14.2f);
        bend(5.15f, 15.4f, 4, 15.4f);
        bend(2.85f, 15.4f, 2.85f, 14.2f);
        line(2.85f, 4.65f);
        line(1.8f, 5.8f);
        bend(1, 6.5f, .35f, 5.85f);
        bend(-.35f, 5.15f, .25f, 4.4f);
        draw->PathFillConcave(ink);
        draw->AddRectFilled(p(9, 1), p(16, 8), ink, 1.1f * scale);
        draw->AddRectFilled(p(9, 10), p(14, 15), ink, scale);
    }
    else if (name == "ESP Scale")
    {
        auto letter = [&](float x, float y, float w, float h, float weight) {
            const float l = x + (w - weight) * .5f, r = l + weight;
            line(x, y);
            line(x + w, y);
            line(x + w, y + weight * 1.9f);
            line(x + w - weight * .85f, y + weight * 1.9f);
            line(x + w - weight * .85f, y + weight);
            line(r, y + weight);
            line(r, y + h - weight);
            line(r + weight, y + h - weight);
            line(r + weight, y + h);
            line(l - weight, y + h);
            line(l - weight, y + h - weight);
            line(l, y + h - weight);
            line(l, y + weight);
            line(x + weight * .85f, y + weight);
            line(x + weight * .85f, y + weight * 1.9f);
            line(x, y + weight * 1.9f);
            draw->PathFillConcave(ink);
        };
        letter(-3, .5f, 12, 14, 2);
        letter(7, 6.5f, 10, 8, 1.8f);
    }
    else if (name == "Windows Scale")
    {
        line(6, 3.6f);
        line(6, 2.8f);
        bend(6, 1, 7.8f, 1);
        line(13.2f, 1);
        bend(15, 1, 15, 2.8f);
        line(15, 8.2f);
        bend(15, 10, 13.2f, 10);
        line(12.4f, 10);
        draw->PathStroke(ink, 0, 2 * scale);
        draw->AddRectFilled(p(0, 5), p(11, 16), ink, 2.25f * scale);
    }
    else if (name == "Units")
    {
        // Split the ruler at a pixel boundary, leaving its triangular opening transparent.
        center.x = std::round(center.x);
        line(0, 1.35f);
        bend(.15f, -.2f, 1.65f, .85f);
        auto notch = [&](float x, float depth) {
            line(x, x - .8f);
            line(x - depth, x - .8f + depth);
            line(x - depth + .8f, x + depth);
            line(x + .8f, x);
        };
        notch(3.2f, 1.1f);
        notch(5.85f, 1.65f);
        line(8, 7.2f);
        line(8, 11.45f);
        line(4.2f, 7.65f);
        bend(3.55f, 7, 3.55f, 8);
        line(3.55f, 11.85f);
        bend(3.55f, 12.5f, 4.2f, 12.5f);
        line(8, 12.5f);
        line(8, 16);
        line(1.35f, 16);
        bend(0, 16, 0, 14.65f);
        draw->PathFillConcave(ink);
        line(8, 7.2f);
        notch(9.3f, 1.05f);
        notch(11.95f, 1.65f);
        line(15.25f, 14.45f);
        bend(16.45f, 15.95f, 14.7f, 16);
        line(8, 16);
        line(8, 12.5f);
        line(8.45f, 12.5f);
        bend(9.05f, 12.5f, 8.6f, 12.05f);
        line(8, 11.45f);
        draw->PathFillConcave(ink);
    }
    else if (name == "Safe Mode")
    {
        // Align the shared edge between pixels so both cutouts reveal the actual background.
        center.x = std::round(center.x);
        ImVec2 half[] = {
            p(8, 0),          p(8, 3.7f),       p(7.2f, 3.7f),    p(6.8f, 4.1f),
            p(7, 8.4f),       p(7.35f, 8.8f),   p(8, 8.8f),       p(8, 10),
            p(7.4f, 10.16f),  p(6.96f, 10.6f),  p(6.8f, 11.2f),   p(6.96f, 11.8f),
            p(7.4f, 12.24f),  p(8, 12.4f),      p(8, 16),         p(6.1f, 15.05f),
            p(4.4f, 13.8f),   p(2.95f, 12.15f), p(1.8f, 10.05f),  p(1.05f, 7.6f),
            p(.75f, 4.8f),    p(.75f, 3.4f),    p(1.05f, 2.85f),  p(1.6f, 2.5f)};
        draw->AddConcavePolyFilled(half, IM_ARRAYSIZE(half), ink);
        for (auto &v : half) v.x = 2 * center.x - v.x;
        std::reverse(std::begin(half), std::end(half));
        draw->AddConcavePolyFilled(half, IM_ARRAYSIZE(half), ink);
    }
    else if (name == "Synchronization")
    {
        line(1, 5);
        line(1, 3.4f);
        bend(1, 2, 2.4f, 2);
        line(13.6f, 2);
        bend(15, 2, 15, 3.4f);
        line(15, 12.1f);
        bend(15, 13.5f, 13.6f, 13.5f);
        line(10.25f, 13.5f);
        draw->PathStroke(ink, 0, 2 * scale);
        const auto origin = p(0, 15);
        for (float radius : {2.f, 5.f, 8.f})
        {
            draw->PathArcTo(origin, radius * scale, -1.57079633f, 0, 12);
            draw->PathStroke(ink, 0, 1.7f * scale);
        }
    }
    else if (name == "Developer Mode")
    {
        const auto middle = center;
        for (float side : {-1.f, 1.f})
        {
            center.x = middle.x - side * scale;
            // Rotate the second outline by 180 degrees to keep clockwise winding.
            auto q = [&](float x, float y) { return p(8 + side * (x - 8), 8 + side * (y - 8)); };
            auto curve = [&](float a, float b, float c, float d, float x, float y) {
                draw->PathBezierCubicCurveTo(q(a, b), q(c, d), q(x, y), 6);
            };
            draw->PathLineTo(q(6.25f, 0));
            draw->PathLineTo(q(6.25f, 2.15f));
            curve(4.8f, 2.15f, 4.6f, 2.7f, 4.6f, 4.5f);
            curve(4.6f, 6.3f, 4.3f, 7.3f, 3, 8);
            curve(4.3f, 8.7f, 4.6f, 9.7f, 4.6f, 11.5f);
            curve(4.6f, 13.3f, 4.8f, 13.85f, 6.25f, 13.85f);
            draw->PathLineTo(q(6.25f, 16));
            curve(2.8f, 16, 2.3f, 14.5f, 2.3f, 11.7f);
            curve(2.3f, 9.6f, 1.9f, 9.1f, .25f, 9);
            draw->PathLineTo(q(.25f, 7));
            curve(1.9f, 6.9f, 2.3f, 6.4f, 2.3f, 4.3f);
            curve(2.3f, 1.7f, 2.7f, .2f, 5.65f, .02f);
            draw->PathFillConcave(ink);
        }
    }
}
