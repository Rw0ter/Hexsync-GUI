#pragma once
#include "UI/HudTransitions.h"

namespace HudIndicators
{
// Logical pixels at the reference Windows Scale. The anchor uses the full viewport.
struct Layout
{
    float left = 21, top = .6f, width = 113, height = 45, gap = 7, radius = 18;
    float referenceWidth = 2560, referenceHeight = 1440, minScale = .68f, scale1080 = .82f;
    float symbolX = 27.5f, labelX = 76, font = 36, labelStretch = 1.075f, valueFont = 29;
    float background = .66f, lineWidth = 2.5f, lineHeight = 40;
    Hud::Style motion{.18f, .14f, .91f, -18, 0};
};
inline constexpr Layout layout{};

inline float ClientScale(ImVec2 client)
{
    // Fit the reference aspect inside the client. Extra ultrawide space should
    // not enlarge the HUD. Preserve legibility below the 1080p calibration.
    const float fit = std::min(client.x / layout.referenceWidth, client.y / layout.referenceHeight);
    return clamp(1.f - (1.f - fit) * (1.f - layout.scale1080) / .25f, layout.minScale, 1.f);
}

enum Index { Chance, Damage, DoubleTap, Duck, Slow, Jump, Count };
struct Description
{
    const char *option, *label;
    ImWchar glyph;
};
inline constexpr Description entries[Count] = {{"Hit Chance Override", "HC", 0xf05b}, {"Min Damage Override", "MD", 0xf54c},
                                                {"Double Tap", "DT", 0xf0e7},         {"Duck Peek Assist", "DP", 0xe538},
                                                {"Slowdown", "SD", 0xe097},           {"Jump Bug", "JB", 0xe539}};

struct Row
{
    Hud::Transition visibility;
    Hud::Scalar top, extra;
    Hud::Pose pose{};
    string value;
};

struct Animation
{
    const CMenu *owner = nullptr;
    ImGuiContext *context = nullptr;
    string preset;
    double last = 0;
    float viewportHeight = 0;
    Row rows[Count];
    Hud::ColorTrack start, end;
    Hud::Scalar background, line;
};

inline void Highlight(CItems &items, Box box, float unit, Color a, Color b, float opacity)
{
    if (opacity <= 0) return;
    const float x = box.x + 1.5f * unit, cy = box.Cy();
    const float half = layout.lineHeight * .5f * unit;
    const Color center = Mix(a, b, .15f);
    // A narrow highlight with a soft halo, brightest halfway down the left edge.
    for (int i = 3; i >= 0; --i)
    {
        const float w = (layout.lineWidth + i * 4) * unit;
        const Color peak = Alpha(center, opacity * (i ? .17f / i : .92f));
        items.Gradient({x - w * .5f, cy - half, w, half}, Alpha(a, 0), peak, 0, true);
        items.Gradient({x - w * .5f, cy, w, half}, peak, Alpha(b, 0), 0, true);
    }
}

inline void Symbol(CItems &items, ImDrawList *draw, ImFont *icons, int index, float x, float y, float z, float scale, Color ink, float alpha)
{
    auto center = items.Pos(x, y);
    if (index == Damage)
    {
        // The skull is the same Solid.ttf glyph used by the local sound panel.
        draw->AddCircle(center, 11.6f * z * scale, Alpha(ink, alpha), 32, 2.5f * z * scale);
        for (float side : {-1.f, 1.f})
        {
            items.Fill({x + (side * 9.7f - 1.6f) * z, y - 1.1f * z, 3.2f * z, 2.2f * z}, ink, z);
            items.Fill({x - 1.1f * z, y + (side * 9.7f - 1.6f) * z, 2.2f * z, 3.2f * z}, ink, z);
        }
    }
    const float size = (index == Damage ? 14 : 23) * z * scale;
    const auto code = entries[index].glyph;
    auto *font = icons->GetFontBaked(size);
    if (auto *g = font->FindGlyphNoFallback(code))
    {
        const float half = size * .5f / font->Size;
        center.x = roundf(center.x - (g->X0 + g->X1) * half);
        center.y = roundf(center.y - (g->Y0 + g->Y1) * half);
        icons->RenderChar(draw, size, center, Alpha(ink, alpha), code);
    }
}
} // namespace HudIndicators

inline void CMenu::DrawIndicators(float z)
{
    using namespace HudIndicators;
    if (z <= 0 || PopupLimit.x <= 0 || PopupLimit.y <= 0) return;
    const double now = ImGui::GetTime();
    // A single menu is rendered per thread. Keep only six slots, never any binding
    // pointers, and discard them when the owner, clock, context or preset changes.
    static thread_local Animation hud;
    const bool fresh = hud.owner != this || hud.context != ImGui::GetCurrentContext() || now < hud.last || hud.preset != pConfig->sPreset;
    if (fresh) hud = {this, ImGui::GetCurrentContext(), pConfig->sPreset};
    hud.last = now;

    const string win = "3//MISCELLANEOUS/Windows/";
    const auto selected = pConfig->Text.find("weapon");
    const string weapon = "0/" + (selected == pConfig->Text.end() ? string("Global") : selected->second) + "/";
    const string chance = weapon + "SELECTION/Hit Chance", damage = weapon + "SELECTION/Min Damage";
    const auto boundOn = [&](const string &key) { return Active.contains(key) && Effective(key) != 0; };
    // Match the offline preview in Hotkeys. Merely enabling a Windows option or
    // a base feature does not count as an active local override.
    const bool preview = PreviewHotkey();
    const bool present[Count] = {
        Active.contains(chance),
        preview || Active.contains(damage),
        boundOn(weapon + "OTHER/Double Tap") && (!Effective(win + "Double Tap/Hide If Restricted") || Effective(weapon + "MAIN/Enabled", 1)),
        boundOn(weapon + "OTHER/Duck Peek Assist"),
        boundOn("5//MOVEMENT/Slow Walk"),
        // The local UI has no jump failure event to display in fail-only mode.
        boundOn("5//MOVEMENT/Jump Bug") && !Effective(win + "Jump Bug/Show Only on Fail")};
    int count = 0;
    auto motion = layout.motion;
    if (fresh && preview) motion.enter = 0;
    for (int i = 0; i < Count; ++i)
    {
        auto &row = hud.rows[i];
        const bool on = present[i] && Effective(win + entries[i].option);
        row.pose = row.visibility.Update(on, now, motion);
        if (row.visibility.Finished(now))
        {
            row = {};
            continue;
        }
        // Preserve the last displayed override during release, including a zero value.
        if (on && i == Chance) row.value = to_string(clamp(Effective(chance), 0, 100)) + "%";
        if (on && i == Damage && Effective(win + "Min Damage Override/Display Value"))
            row.value = to_string(clamp(Effective(damage, 10), 0, 100));
        ++count;
    }
    if (!count)
    {
        hud.start.Reset();
        hud.end.Reset();
        hud.background.Reset();
        hud.line.Reset();
        return;
    }

    auto opacity = [&](const char *key) { return clamp(Effective(win + key, 100), 0, 100) * .01f; };
    const float background = hud.background.Update(opacity("Background"), now);
    const float line = hud.line.Update(opacity("Line Opacity"), now);
    const Color start = hud.start.Update(Effective(win + "Color", Rgb(0xe7fff1)), now);
    const Color end = hud.end.Update(Effective(win + "Color1", Rgb(0x78ffac)), now);
    const float pitch = layout.height + layout.gap;
    const float height = count * pitch - layout.gap;
    // The default tier may already have been squeezed to fit beside the menu.
    // This screen-edge stack has its own client fit, applied once to every tier.
    if (UiValue("$Windows Scale", 2) == 2) z = 1.f / fScale;
    const float spacing = std::min({z * ClientScale(ImGui::GetIO().DisplaySize), PopupLimit.y / (height + 8),
                                    PopupLimit.x / (layout.width + layout.left + 84)});
    const float viewportHeight = PopupLimit.y / spacing;
    const bool resized = hud.viewportHeight != viewportHeight;
    hud.viewportHeight = viewportHeight;
    float targetY = std::min(viewportHeight * layout.top, viewportHeight - height - 4);
    for (int i = 0; i < Count; ++i)
    {
        auto &row = hud.rows[i];
        if (row.visibility.Finished(now)) continue;
        const auto p = row.pose;
        // Animate the whole offset so removing rows on a short screen doesn't
        // jump the stack to its new anchor before the remaining slots move.
        const float top = row.top.Update(targetY, now, resized ? 0.f : .12f);
        targetY += pitch;
        if (p.alpha <= 0) continue;
        const bool number = i == Chance || (i == Damage && Effective(win + "Min Damage Override/Display Value"));
        const float pixels = z * fScale;
        float numberWidth = 0;
        if (!row.value.empty()) numberWidth = 10 + pBold->CalcTextSizeA(layout.valueFont * pixels, FLT_MAX, 0, row.value.c_str()).x / pixels;
        const float extra = row.extra.Update(number ? numberWidth : 0, now, .12f);
        const float unit = spacing * p.scale;
        const float cy = (top + p.y + layout.height * .5f) * spacing;
        Box box{(layout.left + p.x) * spacing, cy - layout.height * .5f * unit, (layout.width + extra) * unit, layout.height * unit};
        HudPanel(box, layout.radius * unit, Rgb(0x101016), layout.background * background * p.alpha);
        Highlight(Items, box, unit, start, end, line * p.alpha);

        // Bake only at the six Windows tiers. Resize and animate the vertices
        // about the left center without creating additional font atlas entries.
        const int first = pDraw->VtxBuffer.Size;
        for (bool shadow : {true, false})
        {
            const float x = box.x + (shadow ? 1.5f * z : 0), y = cy + (shadow ? 2 * z : 0);
            const Color ink = Alpha(shadow ? Rgb(0, 132) : Rgb(0xe0dfe2), p.alpha);
            Symbol(Items, pDraw, pIcons, i, x + layout.symbolX * z, y, z, fScale, ink, fAlpha);
            // Semibold.ttf needs a little extra width at the reference cap height.
            const int label = pDraw->VtxBuffer.Size;
            const float center = Items.Pos(x + layout.labelX * z, y).x;
            Items.Literal(x + layout.labelX * z, y - 2 * z, entries[i].label, ink, layout.font * z, .5f, pBold);
            for (int j = label; j < pDraw->VtxBuffer.Size; ++j)
            {
                auto &v = pDraw->VtxBuffer[j].pos;
                v.x = center + (v.x - center) * layout.labelStretch - .5f * pixels;
            }
            if (extra > 0 && numberWidth > 0)
            {
                if (extra < numberWidth) Items.Clip(box);
                Items.Literal(x + (layout.width - 8) * z, y - z, row.value, Alpha(ink, extra / numberWidth), layout.valueFont * z, 0, pBold);
                if (extra < numberWidth) Items.EndClip();
            }
        }
        const auto origin = Items.Pos(box.x, cy);
        const float contentScale = unit / z;
        for (int j = first; contentScale != 1 && j < pDraw->VtxBuffer.Size; ++j)
        {
            auto &v = pDraw->VtxBuffer[j].pos;
            v = {origin.x + (v.x - origin.x) * contentScale, origin.y + (v.y - origin.y) * contentScale};
        }
    }
}
