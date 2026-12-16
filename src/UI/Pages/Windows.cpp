#include "UI/Language.h"
#include "UI/Menu.h"
using namespace std::string_literals;
void CMenu::WindowsPreview(float z)
{
    auto controls = CItems::Mark();
    if (bSearch) return;
    const string win = "3//MISCELLANEOUS/Windows/";
    float left = iPage <= Legit ? 525.f : 395.f;
    if (Effective(win + "Spectators"))
    {
        Box box{left, 35 - 16 * z, 130 * z, 32 * z};
        controls->Panel(box, 12, Field);
        controls->Icon(left + 17 * z, 35, 0xf06e, Accent, 14 * z);
        controls->Text(left + 32 * z, 35, "Sample · 1", Ink, 18 * z);
        if (controls->Hover(box))
        {
            sHint = "Spectators · Preview";
            HintBox = box;
        }
        left = box.Right() + 8;
    }
    const string mark = win + "Watermark/";
    if (Effective(win + "Watermark"))
    {
        int mask = Effective(mark + "Items", WatermarkDefault);
        auto &order = pConfig->S(mark + "Items/Order", WatermarkOrder);
        int fps = Effective(mark + "FPS Statistics"), ram = Effective(mark + "RAM Details");
        bool avatar = Effective(mark + "Display Avatar") != 0;
        string rate = format("{:.0f} FPS", ImGui::GetIO().Framerate);
        if (fps) rate = (fps == 2 ? rate + " / " : "") + "1% 115"s;
        if (Effective(mark + "Show FPS Instability")) rate += " ± 4";
        SYSTEMTIME now;
        GetLocalTime(&now);
        string values[] = {"Hexsync",
                           "K/D 1.25",
                           "220 u/s",
                           rate,
                           "GPU 48%",
                           Effective(mark + "Show Max CPU Load") ? "CPU 24 / 52%" : "CPU 24%",
                           Effective(mark + "Show Max CPU Frequency") ? "4.2 / 4.8 GHz" : "4.2 GHz",
                           "8 cores",
                           ram == 0   ? "RAM 50%"
                           : ram == 1 ? "RAM 8/16 GB"
                                      : "RAM 50% (8/16 GB)",
                           "18 ms",
                           "Delivery OK",
                           "Stable",
                           "Link OK",
                           "Loss 0%",
                           "Late 0",
                           "Jitter 0.4 ms",
                           "Input 4 ms",
                           "Lead 2",
                           "64 kB/s",
                           "Offline",
                           pConfig->sPreset,
                           ProfileName,
                           format("{:02}:{:02}", now.wHour, now.wMinute)};
        string text;
        for (char code : order)
        {
            auto index = string_view(WatermarkOrder).find(code);
            if (index >= std::size(values) || !(mask & (1 << index))) continue;
            if (!text.empty()) text += "   ·   ";
            text += values[index];
        }
        if (!text.empty())
        {
            int position = clamp(Effective(mark + "Position", 2), 0, 5);
            float density = clamp(Effective(mark + "Density", 1), 0, 2) - 1.f;
            bool sample =
                (mask & ~(WatermarkDefault | (1 << 20) | (1 << 22))) || ((mask & 8) && (fps || Effective(mark + "Show FPS Instability")));
            float pad = ((avatar ? 37 : 12) + 3 * density) * z;
            float tail = (sample ? 76 : 12) * z;
            float size = (18 + density) * z;
            Items.bLiteral = true;
            float extent = controls->Width(text, size);
            Items.bLiteral = false;
            float width = std::min(925 - left, extent + pad + tail);
            float align = position < 3 ? position / 2.f : (5 - position) / 2.f;
            float h = (34 + 4 * density) * z;
            Box box{left + (925 - left - width) * align, (position < 3 ? 35.f : 729.f) - h * .5f, width, h};
            auto colors = mark + "Additional Colors";
            Color fg = Effective(colors + "1", Rgb(0xe7eaff));
            controls->Fill(box, Alpha(Effective(colors + "2", Rgb(0x161822)), .94f), 13);
            controls->Fill({box.x + 2, box.y + 9, 2, box.h - 18}, Effective(colors, Rgb(0xa0adff)), 1);
            if (avatar) Avatar(box.x + 19 * z, box.Cy(), 10 * z);
            Box view{box.x + pad, box.y, width - pad - tail, box.h};
            if (sample) controls->Text(view.Right() + 10 * z, box.Cy(), "Sample", fg, 16 * z);
            controls->Clip(view);
            float over = std::max(0.f, extent - view.w);
            float offset = over * clamp(.5f - .62f * cosf(fTime * 62.f / std::max(100.f, over)), 0.f, 1.f);
            controls->Literal(view.x - offset, box.Cy(), text, fg, size);
            controls->EndClip();
        }
    }
    if (!Effective(win + "Event Logs")) return;
    const string log = win + "Event Logs/";
    float phase = Effective(log + "Reduce Motion") ? 0 : fmodf(fTime, 5.f) / 5;
    Box box{401, 87 - 11 * z, 209 * z, 22 * z};
    controls->Fill(box, Alpha(Rgb(0x121321), Effective(log + "Background Opacity", 100) * .01f), 10);
    auto marker = Alpha(Accent, Effective(log + "Line Opacity", 100) * .01f);
    controls->Fill({box.x + 7, box.Bottom() - 2, (box.w - 14) * (1 - phase), 1.5f}, marker, 1);
    float x = box.x + 11 * z;
    if (!Effective(log + "Hide Icons"))
    {
        controls->Icon(x + 8 * z, box.Cy(), 0xf120, marker, 13 * z);
        x += 25 * z;
    }
    controls->Text(x, box.Cy(), "Event Logs · Sample", Rgb(0xd9dbe8), 16 * z);
}
