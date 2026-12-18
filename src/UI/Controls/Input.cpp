#include "UI/Language.h"
#include "UI/Menu.h"
#include "imgui_stdlib.h"
namespace Ui = ImGui;
bool CItems::Hover(Box r) const
{
    return Host.bInput && !Host.bUsed && r.Has(Host.fX, Host.fY) && Ui::IsMouseHoveringRect(Pos(r.x, r.y), Pos(r.Right(), r.Bottom()));
}
bool CItems::Click(Box r, int b)
{
    if (!Hover(r)) return false;
    Ui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (!Ui::IsMouseClicked(b)) return false;
    Host.bUsed = true;
    return true;
}
bool CItems::Tap(Box r)
{
    if (!Hover(r)) return false;
    Ui::SetMouseCursor(ImGuiMouseCursor_Hand);
    auto &io = Ui::GetIO();
    auto point = io.MouseClickedPos[0];
    if (!Ui::IsMouseReleased(0) || !r.Has(point.x / Host.fScale - Host.Origin.x, point.y / Host.fScale - Host.Origin.y) ||
        io.MouseDragMaxDistanceSqr[0] >= io.MouseDragThreshold * io.MouseDragThreshold)
        return false;
    Host.bUsed = true;
    return true;
}
bool CItems::Drag(Box r, const string &id)
{
    if (Click(r)) Host.sDrag = id;
    return Host.bInput && Host.sDrag == id && Ui::IsMouseDown(0);
}
bool CItems::Button(Box r, const string &id, const string &text, int glyph, Color color, bool selected)
{
    float v = Animate("hover" + id, Hover(r) ? 1.f : 0.f, 22);
    const int opacity = (selected ? 14 : 0) + int(15 * v);
    Fill(r, Themed(Rgb(0xffffff, opacity), Rgb(0x11378a, opacity)), 9);
    if (glyph) Icon(r.x + (text.empty() ? r.w / 2 : 19), r.Cy(), glyph, selected ? Accent : color);
    if (!text.empty()) Text(r.x + (glyph ? 39 : 14), r.Cy(), text, selected ? Accent : color, 21.5f, 0, nullptr, r.w - (glyph ? 44 : 18));
    return Click(r);
}
bool CItems::Tool(float x, float y, int glyph, string hint, Color c)
{
    Box r{x - 18, y - 18, 36, 36};
    if (Hover(r))
    {
        Host.sHint = hint;
        Host.HintBox = r;
    }
    return Button(r, format("{}{}{}", hint, (int)x, (int)y), "", glyph, c);
}
bool CItems::Input(Box r, const string &id, string &s, const string &hint, bool focus, int flags)
{
    const float size = id == "search" ? 25.f : 21.f;
    const float padding = id == "search" ? 9.f : 7.f;
    if (!Host.bInput)
    {
        if (s.empty())
            Text(r.x + padding, r.Cy(), hint, Dim, size, 0, nullptr, r.w - 2 * padding);
        else
            Literal(r.x + padding, r.Cy(), s, Ink, size, 0, nullptr, r.w - 2 * padding);
        return false;
    }
    Ui::SetCursorScreenPos(Pos(r.x, r.y));
    Ui::SetNextItemWidth(r.w * Host.fScale);
    Ui::PushFont(Host.pFont, size * Host.fScale);
    Ui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding * Host.fScale, (r.h - size) * Host.fScale / 2});
    Ui::PushStyleColor(ImGuiCol_Text, Ink);
    Ui::PushStyleColor(ImGuiCol_TextDisabled, Dim);
    Ui::PushStyleColor(ImGuiCol_FrameBg, 0u);
    if (focus) Ui::SetKeyboardFocusHere();
    bool change = Ui::InputTextWithHint(("##" + id).c_str(), (Host.UiValue("$Language") ? Localized(hint) : hint).c_str(), &s, flags);
    if (Ui::IsItemActive())
    {
        Host.bActive = true;
        if (id != "search") Border(r, 7, Rgb(0x99a7ff, 92));
    }
    Ui::PopStyleColor(3);
    Ui::PopStyleVar();
    Ui::PopFont();
    return change;
}
float CItems::Scroller(const string &id, Box view, float total)
{
    float limit = std::max(0.f, total - view.h);
    auto &pos = Host.Scroll[id];
    if (Hover(view)) pos -= Ui::GetIO().MouseWheel * (id.starts_with("sky/") ? 50 : 82);
    if (limit > 0)
    {
        float h = std::max(36.f, view.h * view.h / total);
        Box track{view.Right() - 7, view.y, 7, view.h};
        if (Drag(track.In(-2), "scroll" + id)) pos = (Host.fY - view.y - h * .5f) / (view.h - h) * limit;
        pos = clamp(pos, 0.f, limit);
        float v = clamp(Animate("scroll" + id, pos, 21, pos), 0.f, limit);
        Fill({track.x, track.y + (view.h - h) * v / limit, 6, h}, Rgb(0x363642), 3);
        return roundf(v);
    }
    pos = Host.Motion["scroll" + id] = 0;
    return 0;
}
