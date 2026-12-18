#include "UI/Language.h"
#include "UI/Menu.h"
#include "UI/Pages/Watermark.inl"
#include "UI/Pages/Indicators.inl"

Box CMenu::HudPosition(const string &id, Box bounds)
{
    // Save a fraction of the available travel so both edges survive a resize or a scale change.
    const string key = "hud/" + id;
    auto &ui = pConfig->Ui;
    const float right = std::max(0.f, PopupLimit.x - bounds.w);
    const float bottom = std::max(0.f, PopupLimit.y - bounds.h);
    auto place = [&](float fallback, float limit, const char *axis) {
        auto saved = ui.Numbers.find(key + axis);
        float value = saved == ui.Numbers.end() ? fallback : saved->second * .00001f * limit;
        return clamp(roundf(value * fScale) / fScale, 0.f, limit);
    };
    bounds.x = place(bounds.x, right, "/x");
    bounds.y = place(bounds.y, bottom, "/y");
    // On the press frame the last drawn HUD under the pointer wins an overlap.
    bool overlap = bInput && sDrag.starts_with("hud/") && ImGui::IsMouseClicked(0) && bounds.Has(fX, fY);
    if (overlap || Items.Click(bounds))
    {
        sDrag = key;
        Motion["hud/grabX"] = fX - bounds.x;
        Motion["hud/grabY"] = fY - bounds.y;
    }
    if (bInput && sDrag == key && ImGui::IsMouseDown(0))
    {
        bUsed = true;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        if (ImGui::IsMousePosValid() && ImGui::IsMouseDragging(0, 1.f))
        {
            auto move = [&](float pos, float limit, const char *axis) {
                float value = clamp(roundf(pos * fScale) / fScale, 0.f, limit);
                if (limit > 0) ui.N(key + axis) = int(roundf(value / limit * 100000));
                return value;
            };
            bounds.x = move(fX - Motion["hud/grabX"], right, "/x");
            bounds.y = move(fY - Motion["hud/grabY"], bottom, "/y");
        }
    }
    return bounds;
}

void CMenu::HudPanel(Box bounds, float radius, Color background, float opacity)
{
    opacity = clamp(opacity, 0.f, 1.f);
    float coverage = opacity * (background >> 24) / 255.f;
    if (coverage <= 0 || bounds.w <= 0 || bounds.h <= 0) return;
    radius = clamp(radius, 0.f, std::min(bounds.w, bounds.h) * .5f);
    auto a = Items.Pos(bounds.x, bounds.y), b = Items.Pos(bounds.Right(), bounds.Bottom());
    if (auto backdrop = pGraphics->Image("backdrop"))
    {
        // Match DrawBackdrop's center crop. The HUD precedes the menu, so the static scene can
        // be sampled directly without copying the entire frame once per panel.
        auto screen = ImGui::GetIO().DisplaySize;
        float aspect = (screen.x * 9) / (screen.y * 16);
        float du = std::min(1.f, aspect) / screen.x, dv = std::min(1.f, 1.f / aspect) / screen.y;
        auto uv = [&](ImVec2 p, float dx, float dy) {
            return ImVec2(.5f + (p.x - .5f * screen.x + dx) * du, .5f + (p.y - .5f * screen.y + dy) * dv);
        };
        // Normalized 5-tap Gaussian, sigma 1. For source-over blending each additional
        // sample is divided by the accumulated weight, including the scene underneath.
        constexpr float weights[] = {.054488685f, .244201342f, .402619947f, .244201342f, .054488685f};
        float blur = std::min(1.f, coverage * 1.8f) * fAlpha, accumulated = 1 - blur;
        float step = clamp(2 * fScale, 1.5f, 3.f);
        pDraw->PushTexture(backdrop);
        for (int j = 0; j < 5; ++j)
            for (int i = 0; i < 5; ++i)
            {
                float weight = blur * weights[i] * weights[j];
                accumulated += weight;
                float dx = (i - 2) * step, dy = (j - 2) * step;
                auto tint = Rgb(0xffffff, int(roundf(255 * weight / accumulated)));
                pDraw->AddImageRounded(backdrop, a, b, uv(a, dx, dy), uv(b, dx, dy), tint, radius * fScale);
            }
        pDraw->PopTexture();
    }
    else
        pGraphics->Blur(pDraw, a, b, radius * fScale, coverage * fAlpha);
    // Repeated backdrop samples erase the shadow at partially covered pixels.
    // Lay it over the blur, overlapping the fill by half a screen pixel.
    const float inset = std::min(.5f / fScale, .25f * std::min(bounds.w, bounds.h));
    // The root window clips off its outermost pixel. Let the shadow reach the screen edge.
    pDraw->PushClipRectFullScreen();
    Items.Shadow(bounds.In(inset), std::max(0.f, radius - inset), Alpha(Rgb(0, 156), coverage), 12);
    pDraw->PopClipRect();
    const float feather = .4f * inset;
    Items.Fill(bounds.In(feather), Alpha(background, .78f * opacity), std::max(0.f, radius - feather));
}

void CMenu::WindowsPreview(float z)
{
    const string win = "3//MISCELLANEOUS/Windows/";
    if (!bHidden && Effective(win + "Spectators", 1))
    {
        auto box = HudPosition("spectators", {PopupLimit.x - 153 * z, PopupLimit.y * (699.f / 1440), 140 * z, 34 * z});
        HudTitle(box, 16 * z, Rgb(0x090a0e), .90f);
        Items.Icon(box.x + 21 * z, box.Cy() - z, 0xf06e, Accent, 17 * z);
        Items.Text(box.x + 43 * z, box.Cy() + z, "Spectators", Rgb(0xa3a3a8), 22 * z, 0, pBold);
    }

    const Box watermark = DrawWatermark(z);

    DrawIndicators(z);

    // The offline preview is idle until the user opens either log settings panel.
    if (bHidden || !Effective(win + "Event Logs", 1))
    {
        Motion.erase("hud/logs/ready");
        return;
    }
    const string log = win + "Event Logs/", events = "5//FEATURES/Log Events";
    const int enabled = Effective(events, 63);
    constexpr int hit = 1, miss = 1 << 2, purchase = 1 << 3, vote = 1 << 4;

    constexpr float fontSize = 11.75f;
    if (!pLogFont)
    {
        auto atlas = ImGui::GetIO().Fonts;
        wchar_t dir[MAX_PATH]{};
        if (!atlas->Locked && GetWindowsDirectoryW(dir, MAX_PATH))
        {
            ImFontConfig config;
            config.OversampleH = config.OversampleV = 2;
            config.Flags = ImFontFlags_NoLoadError;
            auto path = std::filesystem::path(dir) / "Fonts" / "consolab.ttf";
            pLogFont = atlas->AddFontFromFileTTF(path.string().c_str(), fontSize, &config);
        }
        if (!pLogFont) pLogFont = pBold;
    }
    const Color damage = Effective(events + ".rgb", Rgb(0xb4c8ff)), missed = Effective(events + ".rgb2", Rgb(0xff9191));
    const Color bought = Effective(events + ".rgb3", Rgb(0xb4ffd2)), voted = Effective(events + ".rgb4", Rgb(0xf0b4ff));
    const Color text = Rgb(0xe0e0e5);
    struct Run
    {
        string label;
        Color tint;
    };
    const Run damageText[] = {{"Hit ", text}, {"Hexsync", damage}, {" in the ", text}, {"head", damage},
                              {" for 127 damage (0 health left)", text}};
    const Run purchaseText[] = {{"Hexsync bought ", text}};
    const Run missText[] = {{"Missed shot due to ", text}, {"spread", missed}, {" (hit chance: 86%)", text}};
    const Run callText[] = {{"You called a vote to ", text}, {"start timeout", voted}};
    const Run yesText[] = {{"You voted yes", text}}, passText[] = {{"Vote passed", text}};
    Run repeatText[] = {{"Hit ", text}, {"CS2_61", damage}, {" in the ", text}, {"head", damage}, {"", text}};
    const Run secondBuy[] = {{"弗兰克", text}, {" bought ", text}};
    struct Equipment
    {
        const char *key;
        float width;
    };
    constexpr Equipment gear[] = {{"esp/ak47", 42}, {"esp/armor", 12}, {"esp/helmet", 10}};
    constexpr Equipment smg[] = {{"esp/p90", 32}, {"esp/hegrenade", 11}};
    struct Entry
    {
        int flag;
        Color tint;
        std::span<const Run> runs;
        std::span<const Equipment> items{};
        float alpha = 0, width = 0, offset = 0;
    };
    Entry rows[] = {{hit, damage, damageText}, {purchase, bought, purchaseText, gear}, {miss, missed, missText},
                    {vote, voted, callText}, {vote, voted, yesText}, {vote, voted, passText},
                    {hit, damage, repeatText}, {purchase, bought, secondBuy, smg}};
    const auto popup = std::ranges::find_if(Stack, [&](const Popup &p) {
        return p.sKey == win + "Event Logs" || p.sKey == events || p.sKey == events + ".rgb";
    });
    const bool reduced = Effective(log + "Reduce Motion") != 0;
    const bool first = Motion.try_emplace("hud/logs/ready", 1.f).second;
    // Keep the resting preview to two distinct categories. While editing, play
    // the observed events in order, then retire them from the top of the stack.
    int available = 0;
    for (auto &row : rows)
        if (enabled & row.flag) ++available;
    const float elapsed = popup == Stack.end() ? 0.f : std::max(0.f, fTime - popup->fStart);
    constexpr float addInterval = .55f, removeInterval = .30f;
    const float retire = 1.8f + available * addInterval;
    const float clock = fmodf(elapsed, retire + available * removeInterval + 1);
    const int capacity = clamp(int((MenuOrigin.y / z - 4) / 33), 2, int(std::size(rows)));
    const int end = reduced ? available : std::min(available, 2 + int(clock / addInterval));
    const int expired = reduced ? 0 : std::max(0, int((clock - retire) / removeInterval));
    int seen = 0, ordinal = 0, resting = 0;
    float slots = 0, height = 0;
    for (size_t i = 0; i < std::size(rows); ++i)
    {
        auto &row = rows[i];
        bool present = false;
        if (enabled & row.flag)
        {
            if (popup == Stack.end())
            {
                present = !(seen & row.flag) && resting < 2;
                if (present) ++resting;
                seen |= row.flag;
            }
            else
                present = ordinal >= std::max(expired, end - capacity) && ordinal < end;
            ++ordinal;
        }
        float &phase = Motion["hud/logs/row/" + to_string(i)];
        if (first || reduced)
            phase = float(present);
        else
            phase = clamp(phase + fDelta / (present ? .18f : -.15f), 0.f, 1.f);
        row.alpha = phase * phase * (3 - 2 * phase);
        if (row.alpha <= 0) continue;
        if (row.runs.data() == repeatText)
        {
            // One capsule accumulates successive hits. Interpolate the offline
            // total to the observed 9,346 over 30 hits and retain it during exit.
            float &last = Motion["hud/logs/streak"];
            const float age = clock - std::max(0, ordinal - 2) * addInterval;
            if (present) last = reduced ? 30.f : clamp(1.f + floorf(age / .08f), 1.f, 30.f);
            const int count = int(last), total = (9346 * count + 15) / 30;
            auto &suffix = std::span(repeatText).back().label;
            suffix = format(" for {} damage (0 health left)", total);
            if (count > 1) suffix += format(" [x{}]", count);
        }
        // A retiring first row moves up with its successor so their baselines
        // stay one full pitch apart. Keep the trailing rows spaced on close.
        row.offset = slots * 33;
        if (popup != Stack.end() && !present && slots == 0) row.offset -= (1 - row.alpha) * 33;
        height = std::max(height, row.offset + 28);
        slots += popup == Stack.end() && resting == 2 ? 1.f : row.alpha;
    }
    if (height == 0) return;
    const float icon = Effective(log + "Hide Icons") ? 0.f : 1.f;
    if (reduced) Motion["hud/logs/icon"] = icon;
    const float show = Items.Animate("hud/logs/icon", icon, 24, icon);
    const float inset = 13 + show * 22;
    const float background = clamp(Effective(log + "Background Opacity", 100), 0, 100) * .006f;
    const float line = clamp(Effective(log + "Line Opacity", 100), 0, 100) * .01f;
    float scale = z, width = 0;
    auto measure = [&] {
        width = 0;
        for (auto &row : rows)
        {
            if (row.alpha <= 0) continue;
            row.width = (inset + 11) * scale;
            for (auto &run : row.runs)
                row.width += Items.Width(run.label, fontSize * scale, pLogFont);
            for (auto &item : row.items)
                row.width += (item.width + 4) * scale;
            width = std::max(width, row.width);
        }
    };
    measure();
    float x = 7 * z, y = 7 * z, room = PopupLimit.x - 14 * z;
    if (!pConfig->Ui.Numbers.contains("hud/logs/x") && watermark.w && watermark.y < (height + 7) * z)
    {
        if (watermark.x >= .65f * width + 14 * z)
            room = watermark.x - 14 * z;
        else if (watermark.Right() + width + 14 * z <= PopupLimit.x)
            x = PopupLimit.x - width - 7 * z;
        else if (watermark.Bottom() + (5 + height) * z <= MenuOrigin.y)
            y = watermark.Bottom() + 5 * z;
        else
        {
            // A wide watermark can fill the top margin on a short client.
            float below = PopupLimit.y - MenuOrigin.y - 766 - 7 * z;
            scale = std::min(z, std::max(.6f * z, below / height));
            y = PopupLimit.y - 7 * z - height * scale;
        }
    }
    scale = std::min(scale, z * std::max(.1f, room / width));
    if (scale != z) measure();
    // Compact the vertical padding first on short clients. Keep the type at its
    // normal scale and the same drag bounds on both sides of the initial press.
    float unit = scale;
    const float margin = 2 / fScale;
    if (x + width + margin > MenuOrigin.x && y < MenuOrigin.y && MenuOrigin.y > 2 * margin)
    {
        const float top = floorf(MenuOrigin.y * fScale) / fScale;
        y = clamp(floorf((top - height * scale) * fScale) / fScale - margin, std::min(y, margin), y);
        unit = std::min(scale, (top - margin - roundf(y * fScale) / fScale) / height);
    }
    auto box = HudPosition("logs", {x, y, width, height * unit});
    const float savedAlpha = fAlpha;
    for (auto &row : rows)
    {
        if (row.alpha <= 0) continue;
        fAlpha = savedAlpha * row.alpha;
        Box pill{box.x - 26 * (1 - row.alpha) * scale, box.y + row.offset * unit, row.width, 28 * unit};
        HudPanel(pill, 14 * unit, Rgb(0x0e0e12), background);
        for (int i = 3; i >= 0; --i)
        {
            float w = (2 + 4 * i) * unit;
            float left = pill.x + 4 * unit - w * .5f;
            Color glow = Alpha(row.tint, (i ? .19f / i : 1.f) * line);
            Items.Gradient({left, pill.Cy() - 10 * unit, w, 10 * unit}, Alpha(glow, 0), glow, 0, true);
            Items.Gradient({left, pill.Cy(), w, 10 * unit}, glow, Alpha(glow, 0), 0, true);
        }
        if (show > 0)
        {
            const float cx = pill.x + 20 * scale, cy = pill.Cy();
            const Color tint = Alpha(row.tint, show), dark = Rgb(0x111117, int(255 * show));
            const float px = scale * fScale;
            auto at = [&](float a, float b) { return Items.Pos(cx + a * scale, cy + b * scale); };
            auto stroke = [&](float a, float b, float c, float d, Color color) {
                pDraw->AddLine(at(a, b), at(c, d), Alpha(color, fAlpha), 1.25f * px);
            };
            if (row.flag == hit)
            {
                pDraw->AddCircle(at(0, 0), 6 * px, Alpha(tint, fAlpha), 32, 1.25f * px);
                for (float dir : {-1.f, 1.f})
                {
                    stroke(3 * dir, 0, 6 * dir, 0, tint);
                    stroke(0, 3 * dir, 0, 6 * dir, tint);
                }
            }
            else if (row.flag == miss)
            {
                Items.Dot(cx, cy, 6.5f * scale, tint);
                stroke(-2, -2, 2, 2, dark);
                stroke(-2, 2, 2, -2, dark);
            }
            else if (row.flag == vote)
            {
                stroke(-4, -3, -2, -1, tint);
                stroke(-2, -1, 3, -6, tint);
                stroke(-5, 0, -2, 4, tint);
                stroke(-2, 4, 5, -3, tint);
            }
            else
            {
                Items.Icon(cx, cy, 0xf07a, tint, 14 * scale);
                Items.Dot(cx + 5 * scale, cy + 3 * scale, 4 * scale, dark);
                Items.Dot(cx + 5 * scale, cy + 3 * scale, 3.3f * scale, tint);
                stroke(3, 3, 4, 4, dark);
                stroke(4, 4, 6, 2, dark);
            }
        }
        x = pill.x + inset * scale;
        for (auto &run : row.runs)
        {
            Items.Literal(x, pill.Cy(), run.label, run.tint, fontSize * scale, 0, pLogFont);
            x += Items.Width(run.label, fontSize * scale, pLogFont);
        }
        for (auto &item : row.items)
        {
            if (auto texture = pGraphics->Image(item.key, 15 * scale * fScale))
                pDraw->AddImage(texture, Items.Pos(x, pill.Cy() - 7.5f * scale), Items.Pos(x + item.width * scale, pill.Cy() + 7.5f * scale),
                                {0, 0}, {1, 1}, Alpha(row.tint, fAlpha));
            x += (item.width + 4) * scale;
        }
    }
    fAlpha = savedAlpha;
}
