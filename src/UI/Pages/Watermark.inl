#pragma once
#include "UI/WatermarkIcons.inl"
#include "UI/WatermarkPreview.h"
#include "UI/WatermarkStats.h"

// Mask bits follow the picker. Display order follows the on-screen strip.
inline Box CMenu::DrawWatermark(float z)
{
    constexpr char base[] = "3//MISCELLANEOUS/Windows/Watermark";
    if (!Effective(base, 1)) return {};
    const string mark = string(base) + "/";
    int mask = Effective(mark + "Items", WatermarkDefault);
    const auto &io = ImGui::GetIO();
    const auto net = WatermarkPreview::Read(WatermarkSampler::Frozen() ? 0 : fTime);
    mask = net.Visible(mask & 0x7fffff);
    if (!mask) return {};
    static const WatermarkStats empty;
    const auto &stats = mask & 0x1f8 ? WatermarkSampler::Sample(io.DeltaTime) : empty;
    if (stats.corePercent.empty()) mask &= ~(1 << 7);
    if (!mask) return {};

    // The default tier fits the menu on small clients. Keep its watermark at least as large as the previous tier.
    if (UiValue("$Windows Scale", 2) == 2) z = std::max(z, .8f / fScale);

    const int fpsMode = Effective(mark + "FPS Statistics");
    const int ramMode = Effective(mark + "RAM Details");
    const int prediction = Effective(mark + "Prediction Units");
    const bool avatar = Effective(mark + "Display Avatar", 1) != 0;
    const bool highLoad = Effective(mark + "Show Max CPU Load") != 0;
    const bool highFreq = Effective(mark + "Show Max CPU Frequency") != 0;
    const bool liveFps = (mask & (1 << 3)) && !WatermarkSampler::Frozen();
    if (liveFps)
        frameReadout.Step(ImGui::GetFrameCount(), io.DeltaTime, io.Framerate, stats.low1Fps, stats.unstable);
    const bool spike = liveFps ? frameReadout.unstable : stats.unstable;
    const bool unstable = Effective(mark + "Show FPS Instability", 1) && (spike || WatermarkPreview::demo == WatermarkPreview::All);
    const float fps = liveFps ? roundf(frameReadout.fps) : io.Framerate;
    const float lowFps = liveFps ? frameReadout.low : stats.low1Fps;
    const string low = lowFps > 0 ? format("{:.0f}", lowFps) : "--";
    string rate = format("{:.0f} FPS", fps);
    if (fpsMode == 1) rate = low + " FPS (1%L)";
    if (fpsMode == 2) rate += " " + low + " (1%L)";
    auto percent = [](int n) { return n < 0 ? string("--%") : to_string(n) + "%"; };
    auto ghz = [](int n) { return n < 0 ? string("--") : format("{:.2f}", n * .001); };
    string memory = percent(stats.ramPercent) + " MEM";
    if (ramMode)
    {
        const auto used = stats.ramTotalGiB ? format("{:.1f} / {:.1f} GB", stats.ramUsedGiB, stats.ramTotalGiB) : "-- / -- GB";
        memory = ramMode == 1 ? used : used + " (" + percent(stats.ramPercent) + ")";
    }
    string lead = format("PRED {:+} MS", net.lead);
    const float ticks = net.lead / 15.625f;
    if (prediction == 1) lead = format("PRED {:+.1f} T", ticks);
    if (prediction == 2) lead += format(" ({:+.1f}T)", ticks);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    const int cores = int(stats.corePercent.size());
    const float strip = std::max(0.f, 3.f * std::min(cores, 64) - 1);
    const int caution = 1, danger = 2;
    auto loadColor = [](int load, int lowLimit, int highLimit) { return int(load >= lowLimit) + int(load >= highLimit); };
    struct Cell
    {
        string label;
        float symbol = 15;
        int severity = 0;
        bool showArrow = false;
        string peak;
        float arrowOffset = 0;
        float width = 0;
    };
    // System counters come from Windows. Match, transport and server values are local examples.
    Cell cells[] = {
        {"", 29},
        {"0 KD"},
        {format("{} SPEED", net.speed)},
        {rate, 13, unstable || (fps > 0 && fps < 30) ? danger : fps < 60 ? caution : 0},
        {percent(stats.gpuPercent) + " GPU", 17, loadColor(stats.gpuPercent, 90, 98)},
        {percent(stats.cpuPercent) + (highLoad ? " / " : " CPU"), 15, loadColor(stats.cpuPercent, 70, 90), false,
         highLoad ? " " + percent(stats.maxCpuPercent) + " CPU" : ""},
        {ghz(stats.cpuMHz) + (highFreq ? " / " : " GHz"), 15, 0, false, highFreq ? " " + ghz(stats.maxCpuMHz) + " GHz" : ""},
        {"", strip},
        {memory, 17, loadColor(stats.ramPercent, 70, 86)},
        {format("{} MS", net.delay), 17, loadColor(net.delay, 80, 150)},
        {"0.0% DLV ", 17, caution, true},
        {format("VAR ±{} MS", net.deviation), 15, caution},
        {"DISCONNECTED", 17, danger},
        {"1.0% LOSS ", 17, danger, true},
        {"0.0% LATE ", 15, caution, true},
        {"JITTER 5 MS", 19, caution},
        {format("RCV {:+} MS", net.received), 17, net.received < 0 ? caution : 0},
        {lead},
        {format("↓{}K / ↑{}K", net.incoming, net.outgoing)},
        {net.remote ? "192.0.2.1:27015" : "Local Server"},
        {pConfig->sPreset, 18},
        {ProfileName, 13},
        {format("{}:{:02}", now.wHour, now.wMinute)}};
    constexpr string_view order = "0lk3m85674129abcdefghij";
    static_assert(std::size(cells) == order.size() && std::ranges::is_permutation(order, string_view(WatermarkOrder)));
    // The three reference strips keep the gaps between readouts nearly constant.
    // The glyphs, monogram and portrait change size along with the type.
    const int density = clamp(Effective(mark + "Density", 1), 0, 2);
    const float glyphScale = density == 0 ? .86f : density == 2 ? 1.1f : 1.f;
    const float portrait = density == 0 ? 20.f : density == 2 ? 30.f : 24.f;
    const float size = (density == 0 ? 17.f : density == 2 ? 22.f : 20.f) * z;
    const float gap = 14 * z, pad = 14 * z;
    // The regular font lacks U+2195. Keep the preceding space in the text run.
    const string arrow = "↕";
    const float arrowSize = size * .65f;
    // Only the up arrow needs the regular font. Keep both numeric runs in the same weight as other readings.
    const string up = "↑";
    const float upWidth = highLoad || highFreq ? Items.Width(up, size, pFont) : 0.f;
    float extent = 0;
    for (size_t i = 0; i < std::size(cells); ++i)
    {
        if (!(mask & (1 << i))) continue;
        auto &field = cells[i];
        if (i != 7) field.symbol = roundf(field.symbol * glyphScale);
        field.width = field.symbol * z;
        if (!field.label.empty())
        {
            const bool extended = field.showArrow || std::ranges::any_of(field.label, [](unsigned char c) { return c >= 128; });
            float w = (extended ? pFont : pBold)->CalcTextSizeA(size * fScale, FLT_MAX, 0, field.label.c_str()).x / fScale;
            if (field.showArrow)
            {
                field.arrowOffset = w;
                w += Items.Width(arrow, arrowSize, pIcons);
            }
            else if (!field.peak.empty())
            {
                field.arrowOffset = w;
                w += upWidth + pBold->CalcTextSizeA(size * fScale, FLT_MAX, 0, field.peak.c_str()).x / fScale;
            }
            field.width += 6 * z + roundf(w / z) * z;
        }
        extent += (extent ? gap : 0) + field.width;
    }
    const float tail = avatar ? gap + (portrait + 6) * z : pad;
    const float width = std::min(std::max(1.f, PopupLimit.x - 14 * z), pad + extent + tail);
    const float height = (portrait + 13) * z;
    const int position = clamp(Effective(mark + "Position", 2), 0, 5);
    const float align = position < 3 ? position / 2.f : (5 - position) / 2.f;
    float x = 7 * z + (PopupLimit.x - 14 * z - width) * align;
    const float y = position < 3 ? 5 * z : PopupLimit.y - height - 5 * z;
    const Box box = HudPosition("watermark/" + to_string(position), {x, y, width, height});
    const auto colors = mark + "Additional Colors", bars = mark + "CPU Core Colors";
    const Color normal = Rgb(0xa3a3a8);
    const Color warn = Effective(colors, Rgb(0xe1a587)), alert = Effective(colors + "1", Rgb(0xff3250));
    HudPanel(box, 16 * z, Effective(colors + "2", Rgb(0x090a0e)));
    if (avatar) Avatar(box.Right() - (6 + portrait * .5f) * z, box.Cy(), portrait * .5f * z);
    Box view{box.x + pad, box.y, std::max(1.f, box.w - pad - tail), box.h};
    const float ink = std::min(pad * .5f, 3 * z + 1 / fScale);
    Items.Clip({view.x - ink, view.y, view.w + 2 * ink, view.h});
    const float over = std::max(0.f, extent - view.w);
    x = view.x - over * clamp(.5f - .62f * cosf(fTime * 62.f / std::max(100.f, over / z)), 0.f, 1.f);
    const float cy = box.Cy() - 1.5f * z;
    for (char code : order)
    {
        const size_t i = string_view(WatermarkOrder).find(code);
        auto &field = cells[i];
        if (!field.width) continue;
        const float cx = x + field.symbol * .5f * z;
        if (i == 0)
        {
            const auto center = Items.Pos(cx, cy);
            const int start = pDraw->VtxBuffer.Size;
            Items.Monogram(cx, cy);
            const float logoScale = z * glyphScale;
            for (int j = start; logoScale != 1 && j < pDraw->VtxBuffer.Size; ++j)
            {
                auto &v = pDraw->VtxBuffer[j].pos;
                v = {center.x + (v.x - center.x) * logoScale, center.y + (v.y - center.y) * logoScale};
            }
        }
        else if (i == 7)
        {
            const Color idle = Effective(bars, Rgb(0xb4b9d2)), mid = Effective(bars + "1", Rgb(0xffd2be));
            const Color busy = Effective(bars + "2", Rgb(0xff6e82));
            const float pitch = (strip + 1) / cores;
            for (int k = 0; k < cores; ++k)
            {
                float load = .01f * stats.corePercent[k];
                load = Items.Animate("wm/bar/" + to_string(k), load, 18, load);
                const float h = std::max(2.f, 15 * load);
                const Color color = load <= .5f ? Mix(idle, mid, load * 2) : Mix(mid, busy, load * 2 - 1);
                Items.Fill({x + pitch * k * z, cy + (7 - h) * z, pitch * .66667f * z, h * z}, color, .45f * z);
            }
        }
        else
        {
            const string key = "wm/" + to_string(i);
            const float warm = float(field.severity > 0), red = float(field.severity == danger);
            const float warning = Items.Animate(key + "/warn", warm, 17, warm);
            const Color tint = Mix(warn, alert, Items.Animate(key + "/critical", red, 17, red));
            WatermarkIcon(pDraw, Items.Pos(cx, cy), fScale * z * .95f * glyphScale, Alpha(Mix(Accent, tint, warning), fAlpha), int(i), pIcons);
            const float left = x + (field.symbol + 6) * z;
            const Color text = Mix(normal, tint, warning);
            Items.Literal(left, cy, field.label, text, size, 0, field.showArrow ? pFont : pBold);
            if (field.showArrow)
                Items.Literal(left + field.arrowOffset, cy, arrow, text, arrowSize, 0, pIcons);
            else if (!field.peak.empty())
            {
                Items.Literal(left + field.arrowOffset, cy, up, text, size, 0, pFont);
                Items.Literal(left + field.arrowOffset + upWidth, cy, field.peak, text, size, 0, pBold);
            }
        }
        x += field.width + gap;
    }
    Items.EndClip();
    return box;
}
