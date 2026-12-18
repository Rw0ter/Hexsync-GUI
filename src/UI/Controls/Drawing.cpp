#include "UI/Language.h"
#include "UI/Menu.h"
#include <cctype>
namespace Ui = ImGui;
shared_ptr<CItems> CItems::Mark()
{
    auto owner = Current ? Current->shared_from_this() : CMenu::Mark();
    return {owner, &owner->Items};
}
vector<string> Split(string_view s, char sep)
{
    vector<string> out;
    if (s.empty()) return out;
    out.reserve(std::ranges::count(s, sep) + (s.back() != sep));
    while (!s.empty())
    {
        auto end = s.find(sep);
        out.emplace_back(s.substr(0, end));
        if (end == string_view::npos) break;
        s.remove_prefix(end + 1);
    }
    return out;
}
bool Matches(const string &s, const string &needle)
{
    auto equal = [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); };
    return needle.empty() || std::search(s.begin(), s.end(), needle.begin(), needle.end(), equal) != s.end();
}
Color Alpha(Color c, float a)
{
    return (c & 0xffffff) | (Color((c >> 24) * clamp(a, 0.f, 1.f)) << 24);
}
Color Mix(Color a, Color b, float k)
{
    auto x = Ui::ColorConvertU32ToFloat4(a), y = Ui::ColorConvertU32ToFloat4(b);
    return Ui::ColorConvertFloat4ToU32({std::lerp(x.x, y.x, k), std::lerp(x.y, y.y, k), std::lerp(x.z, y.z, k), std::lerp(x.w, y.w, k)});
}
float CItems::Animate(const string &id, float target, float speed, float initial)
{
    float &v = Host.Motion.try_emplace(id, initial).first->second;
    v = std::lerp(v, target, 1 - expf(-speed * Host.fDelta));
    if (fabsf(target - v) < .001f) v = target;
    return v;
}
ImVec2 CItems::Pos(float x, float y) const
{
    return {(x + Host.Origin.x) * Host.fScale, (y + Host.Origin.y) * Host.fScale};
}
void CItems::Clip(Box r)
{
    Ui::PushClipRect(Pos(r.x, r.y), Pos(r.Right(), r.Bottom()), true);
}
void CItems::EndClip()
{
    Ui::PopClipRect();
}
void CItems::Fill(Box r, Color c, float radius)
{
    if (r.w > 0 && r.h > 0) Host.pDraw->AddRectFilled(Pos(r.x, r.y), Pos(r.Right(), r.Bottom()), Alpha(c, Host.fAlpha), radius * Host.fScale);
}
void CItems::Border(Box r, float radius, Color c)
{
    Host.pDraw->AddRect(Pos(r.x, r.y), Pos(r.Right(), r.Bottom()), Alpha(c, Host.fAlpha), radius * Host.fScale);
}
void CItems::Panel(Box r, float radius, Color c)
{
    Fill(r, c, radius);
    Border(r, radius);
}
void CItems::Shadow(Box r, float radius, Color c, int width)
{
    for (int i = width; i > 0; --i)
    {
        auto b = r.In(-float(i));
        float alpha = Host.fAlpha * expf(-4.f * i * i / (width * width)) * .48f;
        Host.pDraw->AddRect(Pos(b.x, b.y), Pos(b.Right(), b.Bottom()), Alpha(c, alpha), Host.fScale * (radius + i), 0, 1.8f);
    }
}
void CItems::Dot(float x, float y, float r, Color c)
{
    Host.pDraw->AddCircleFilled(Pos(x, y), r * Host.fScale, Alpha(c, Host.fAlpha), 32);
}
void CItems::Rule(float x, float y, float w)
{
    Fill({x, roundf(y), w, 1}, Line);
}
void CItems::Gradient(Box r, Color a, Color b, float radius, bool vertical)
{
    auto start = Host.pDraw->VtxBuffer.Size;
    Fill(r, 0xffffffff, radius);
    for (int i = start; i < Host.pDraw->VtxBuffer.Size; i++)
    {
        auto &v = Host.pDraw->VtxBuffer[i];
        auto p = Pos(r.x, r.y);
        float t = vertical ? (v.pos.y - p.y) / (r.h * Host.fScale) : (v.pos.x - p.x) / (r.w * Host.fScale);
        v.col = Alpha(Mix(a, b, clamp(t, 0.f, 1.f)), float(v.col >> 24) / 255);
    }
}
float CItems::Width(const string &value, float size, ImFont *f)
{
    const auto &s = !bLiteral && Host.UiValue("$Language") ? Localized(value) : value;
    if (f != Host.pIcons && std::ranges::any_of(s, [](unsigned char c) { return c >= 128; })) f = Host.pFont;
    return (f ? f : Host.pFont)->CalcTextSizeA(size * Host.fScale, FLT_MAX, 0, s.c_str()).x / Host.fScale;
}
void CItems::Text(float x, float y, const string &value, Color c, float size, float align, ImFont *font, float max)
{
    const auto &s = !bLiteral && Host.UiValue("$Language") ? Localized(value) : value;
    if (font != Host.pIcons && std::ranges::any_of(s, [](unsigned char c) { return c >= 128; })) font = Host.pFont;
    if (s.empty()) return;
    if (!font) font = Host.pFont;
    if (ThemeLevel > 0 && (c & 0xffffff) == (Accent & 0xffffff)) c = Mix(c, Rgb(0x111338, c >> 24), .43f * ThemeLevel);
    float w = Width(s, size, font);
    float left = x - align * (max > 0 ? std::min(max, w) : w);
    if (max > 0) Clip({left, y - size, max, size * 2});
    auto pos = Pos(left, y - size * .5f);
    pos.x = roundf(pos.x);
    pos.y = roundf(pos.y);
    Host.pDraw->AddText(font, size * Host.fScale, pos, Alpha(c, Host.fAlpha), s.c_str());
    if (max > 0) EndClip();
}
void CItems::Monogram(float x, float y)
{
    const auto center = Pos(x, y);
    const float unit = 28.5f * Host.fScale;
    const float left = floorf(center.x - .5f * unit - .55f), right = ceilf(center.x + .5f * unit + .55f);
    const float top = floorf(center.y - .246f * unit - .55f), bottom = ceilf(center.y + .246f * unit + .55f);
    for (float py = top; py < bottom; ++py)
    {
        float b = (center.y - py - .5f) / unit;
        float cap = fabsf(b) - .246f;
        float start = left;
        Color run = 0;
        for (float px = left; px < right; ++px)
        {
            float a = (px + .5f - center.x) / unit;
            float h = std::max(cap, fabsf(fabsf(a + .274f) - .155f) - .071f);
            h = std::min(h, std::max(fabsf(b) - .062f, fabsf(a + .272f) - .16f));
            float u = fabsf(a - .244f + .68f * b) * .82693f;
            float v = fabsf(a - .244f - .68f * b) * .82693f;
            float main = std::min(h, std::max(u - .070f, cap));
            float cut = std::max(std::max(v - .070f, cap), .093f - u);
            float t = clamp(.5f - std::min(main, cut) * unit / 1.1f, 0.f, 1.f);
            Color ink = b >= 0 && cut <= main ? Rgb(0x11abf9) : Rgb(0xfafcff);
            Color color = Alpha(ink, Host.fAlpha * t * t * (3 - 2 * t));
            if (color == run) continue;
            if (run >> 24) Host.pDraw->AddRectFilled({start, py}, {px, py + 1}, run);
            run = color;
            start = px;
        }
        if (run >> 24) Host.pDraw->AddRectFilled({start, py}, {right, py + 1}, run);
    }
}
void CItems::Icon(float x, float y, int glyph, Color c, float size)
{
    char t[] = {char(0xe0 | (glyph >> 12)), char(0x80 | ((glyph >> 6) & 63)), char(0x80 | (glyph & 63)), 0};
    Text(x, y, t, c, size, .5f, Host.pIcons);
}
void CItems::Picture(const string &key, Box r, Color tint)
{
    if (auto tex = Host.pGraphics->Image(key))
        Host.pDraw->AddImage(tex, Pos(r.x, r.y), Pos(r.Right(), r.Bottom()), {0, 0}, {1, 1}, Alpha(tint, Host.fAlpha));
}
