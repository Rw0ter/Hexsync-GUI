#include "UI/Entrance.h"
#include "UI/Menu.h"

// Each band shares a circular corner centre with the toast. Using vertex alpha
// across the bands keeps the rim continuous at fractional scales.
static void ToastGlow(ImDrawList *draw, CItems &items, Box r, float radius, float scale, const Entrance::Frame &frame)
{
    struct Band
    {
        float distance, opacity;
    };
    // Positive distances extend outside the panel. The inside falls off faster.
    constexpr Band bands[] = {{-10, 0}, {-7, .035f}, {-5, .115f}, {-3, .205f}, {-1, .30f}, {0, .36f},
                              {.75f, .55f}, {4, .51f}, {8, .35f}, {12, .18f}, {17, .045f}, {22, 0}};
    constexpr int count = int(std::size(bands));
    constexpr int arc = 16, straight = 12, points = 4 * (arc + straight);
    const ImVec2 centres[] = {{r.Right() - radius, r.y + radius}, {r.Right() - radius, r.Bottom() - radius},
                              {r.x + radius, r.Bottom() - radius}, {r.x + radius, r.y + radius}};
    const auto uv = ImGui::GetFontTexUvWhitePixel();
    draw->PrimReserve(points * (count - 1) * 6, points * count);
    const auto base = draw->_VtxCurrentIdx;
    for (int i = 0; i < points; ++i)
    {
        const int corner = i / (arc + straight), step = i % (arc + straight);
        const float angle = (corner - 1 + std::min(1.f, float(step) / arc)) * 1.57079633f;
        const float nx = cosf(angle), ny = sinf(angle);
        const auto a = centres[corner], b = centres[(corner + 1) % 4];
        const float t = std::max(0.f, float(step - arc) / straight);
        const float x = std::lerp(a.x, b.x, t) + radius * nx, y = std::lerp(a.y, b.y, t) + radius * ny;
        const float phase = atan2f((y - r.Cy()) / r.h, (x - r.Mid()) / r.w);
        const float intensity = frame.opacity * (.82f + .18f * cosf(phase - frame.glowAngle));
        const ImVec2 pos = items.Pos(x, y);
        for (auto band : bands)
        {
            float d = band.distance * scale;
            draw->PrimWriteVtx({pos.x + nx * d, pos.y + ny * d}, uv, Alpha(Rgb(0xb5bafd), band.opacity * intensity));
        }
        for (int j = 0; j < count - 1; ++j)
        {
            const auto u = base + i * count + j, v = base + (i + 1) % points * count + j;
            for (auto k : {u, u + 1, v, v, u + 1, v + 1})
                draw->PrimWriteIdx(ImDrawIdx(k));
        }
    }
}

void CMenu::DrawEntrance()
{
    const auto frame = Entrance::Sample(fIntro);
    if (frame.opacity <= 0) return;
    const auto origin = Origin;
    const float scale = fScale;
    fScale *= frame.scale;
    Origin = {frame.Left(ImGui::GetIO().DisplaySize.x / scale) / frame.scale, frame.Top() / frame.scale};
    Box r{0, 0, 388, 81};
    fAlpha = frame.opacity;
    pGraphics->Blur(pDraw, Items.Pos(0, 0), Items.Pos(r.w, r.h), 29 * fScale, frame.opacity);
    Items.Gradient(r, Rgb(0x29282c, 213), Rgb(0x3b3938, 195), 29);
    ToastGlow(pDraw, Items, r, 29, fScale, frame);
    Items.Fill({28, 15, 52, 51}, Rgb(0x0d1524, 236), 14);
    Items.Monogram(54, 40.5f);
    Items.Text(108, 27, "hexsync", Rgb(0xb4b5bb), 23, 0, pBold);
    Items.Text(108, 53, frame.step == 10 ? "Initialization complete" : "Initialization in progress", Rgb(0x808189), 22);
    Items.Text(358, 27, to_string(frame.step) + " of 10", Rgb(0x898a90), 22, 1, pBold);
    fAlpha = 1;
    Origin = origin;
    fScale = scale;
}
