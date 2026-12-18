#include "UI/Language.h"
#include "UI/Menu.h"
#include <charconv>
namespace Ui = ImGui;
Setting Toggle(string label, int value, bool more, int color)
{
    return {"", std::move(label), Switch, value, 1, "", {}, more, color};
}
Setting Range(string label, int value, int top, string unit, bool more)
{
    int scale = unit == ".0°" ? 10 : 1;
    return {"", std::move(label), Slider, value * scale, top * scale, std::move(unit), {}, more};
}
Setting Choice(string label, string_view opts, int value, bool multi, bool more, int color)
{
    auto v = Split(opts);
    if (v.empty() || (multi && v.size() > 31)) throw std::invalid_argument("Invalid choice list: " + label);
    const int maximum = multi ? int((1u << v.size()) - 1) : int(v.size()) - 1;
    return {"", std::move(label), multi ? Multi : Single, value, maximum, "", std::move(v), more, color};
}
Setting Next(string label)
{
    return {"", std::move(label), Arrow};
}
int &CItems::Base(const Setting &s)
{
    if (s.sUnit == ".0°" && s.iMax == 1800 && s.sKey.starts_with("0/"))
    {
        auto &cfg = *Host.pConfig;
        auto &encoded = cfg.N(s.sKey + "/Tenths");
        if (!encoded)
        {
            encoded = 1;
            if (auto old = cfg.Numbers.find(s.sKey); old != cfg.Numbers.end()) old->second = clamp(old->second, 0, 180) * 10;
            for (auto &[id, target] : cfg.Text)
                if (id.starts_with("@") && id.ends_with("/") && target == s.sKey && cfg.N(id + "max") == 180)
                {
                    cfg.N(id + "max") = 1800;
                    cfg.N(id + "default") = s.iDefault;
                    auto &v = cfg.N(id + "value");
                    v = clamp(v, 0, 180) * 10;
                }
        }
    }
    return s.sKey.starts_with("$") ? Host.pConfig->Ui.N(s.sKey, s.iDefault) : Host.pConfig->N(s.sKey, s.iDefault);
}
static int Minimum(const Setting &s)
{
    return s.sLabel == "Burst Time" && s.iMax > 50 ? 50 : s.iMin;
}
int CItems::Value(const Setting &s)
{
    if (s.sUnit == ".0°" && Host.pConfig->Numbers.contains(s.sKey)) Base(s);
    int v = s.sKey.starts_with("$") ? Host.UiValue(s.sKey, s.iDefault) : Host.Effective(s.sKey, s.iDefault);
    return s.Type == Swatch ? v : clamp(v, s.Type == Slider ? Minimum(s) : 0, s.iMax);
}
string CItems::Display(const Setting &s, int v)
{
    if (s.sKey.ends_with("/Watermark/Items")) return "Select";
    if (s.Type == Switch) return v ? "On" : "Off";
    if (s.Type == Slider && s.sKey.ends_with("/Hotkey/key"))
        return v >= ImGuiKey_NamedKey_BEGIN && v < ImGuiKey_NamedKey_END ? Ui::GetKeyName(ImGuiKey(v)) : "-";
    if (s.Type == Slider && v == 0 && s.sKey.ends_with("/TRIGGERBOT/Min Damage")) return "auto";
    if (s.sUnit == ".0°" && s.iMax == 1800) return format("{:.1f}°", .1 * v);
    if (s.sUnit == ".0x") return format("{:.1f}x", .1 * v);
    if (s.Type == Slider) return to_string(v) + s.sUnit;
    if (s.Type == Single) return s.Choices.at(clamp(v, 0, s.iMax));
    if (s.Type == Swatch) return format("#{:02X}{:02X}{:02X}", v & 255, (v >> 8) & 255, (v >> 16) & 255);
    bool chinese = Host.UiValue("$Language") != 0;
    bool initials = !chinese && v > 0 && ((s.sLabel == "Dimming" && (v & (v - 1))) || s.sKey == "5//FEATURES/Automatic Purchase/Items");
    string out;
    for (int i = 0; i < (int)s.Choices.size(); i++)
        if (v & (1 << i))
        {
            if (!out.empty()) out += chinese ? "、" : ", ";
            if (initials)
                out += s.Choices[i].substr(0, 1);
            else
                out += chinese ? Localized(s.Choices[i]) : s.Choices[i];
        }
    return out.empty() ? "Select" : out;
}
void CItems::SwitchAt(Box r, const string &key, bool on)
{
    float t = Animate("check" + key, on ? 1.f : 0.f, 23, on ? 1.f : 0.f);
    float hover = Animate("check-hover/" + key, float(Hover(r)), 20);
    if (hover > .01f) Shadow(r, r.h * .5f, Alpha(Accent, hover * (.23f + .18f * t)), 8);
    Fill(r, Mix(Themed(Rgb(0x05090f), Rgb(0xc8ccd9)), Accent, t), r.h * .5f);
    Dot(r.x + 12 + 16 * t, r.Cy(), 10, Mix(Themed(Rgb(0x7b8792), Rgb(0xf0f3ff)), Rgb(0xffffff), t));
}
void CItems::FinishNumber(bool cancel)
{
    if (NumberEdit.sKey.empty()) return;
    auto &s = NumberEdit;
    if (!cancel && sNumberKey == s.sKey)
    {
        std::replace(sNumber.begin(), sNumber.end(), ',', '.');
        auto text = string_view(sNumber);
        while (!text.empty() && text.front() == ' ')
            text.remove_prefix(1);
        while (!text.empty() && text.back() == ' ')
            text.remove_suffix(1);
        bool tenths = s.sUnit == ".0°" && s.iMax == 1800;
        auto unit = tenths ? string_view("°") : string_view(s.sUnit);
        if (!unit.empty() && text.ends_with(unit)) text.remove_suffix(unit.size());
        if (text.starts_with('+') && !text.starts_with("+-")) text.remove_prefix(1);
        if (!text.empty())
        {
            double number = 0;
            auto end = text.data() + text.size();
            auto parsed = std::from_chars(text.data(), end, number, std::chars_format::fixed);
            if (parsed.ec == std::errc{} && parsed.ptr == end && std::isfinite(number))
                Base(s) = int(std::round(clamp(number * (tenths ? 10 : 1), double(Minimum(s)), double(s.iMax))));
        }
    }
    NumberEdit = {};
    NumberBox = {};
    bNumberFocus = false;
    sNumberKey.clear();
    sNumber.clear();
}
void CItems::Bar(Box r, const Setting &s, bool compact)
{
    int minimum = Minimum(s);
    int v = Value(s);
    auto label = Display(s, v);
    if (!compact)
    {
        bool editing = Host.bInput && NumberEdit.sKey == s.sKey && !s.sKey.empty();
        float w = editing ? NumberBox.w : std::max(23.f, std::round(Width(label, 18) + 15));
        Box entry{r.Right() - w, r.Cy() - 15, w, 30};
        if (!editing && Click(entry))
        {
            NumberEdit = s;
            sNumberKey = s.sKey;
            sNumber = s.sUnit == ".0°" && s.iMax == 1800 ? format("{:.1f}", v * .1) : to_string(v);
            editing = bNumberFocus = true;
            Host.sDrag.clear();
        }
        float active = Animate("number-hover/" + s.sKey, editing ? 1.f : Hover(entry) ? .5f : 0.f, 18);
        Panel(entry, 7, Mix(Field, Themed(Rgb(0x2d2d3a), Rgb(0xdadfea)), .55f * active));
        if (editing)
        {
            NumberBox = entry;
            bool focus = std::exchange(bNumberFocus, false);
            Ui::PushStyleColor(ImGuiCol_TextSelectedBg, Rgb(0x4568b5, 210));
            Input(entry, "number" + s.sKey, sNumber, "", focus, ImGuiInputTextFlags_AutoSelectAll);
            Ui::PopStyleColor();
            bool cancel = Ui::IsKeyPressed(ImGuiKey_Escape);
            if (!focus && (Ui::IsItemDeactivated() || Ui::IsKeyPressed(ImGuiKey_Enter) || Ui::IsKeyPressed(ImGuiKey_KeypadEnter) || cancel))
            {
                FinishNumber(cancel);
                v = Value(s);
            }
        }
        else
            Text(entry.Mid(), r.Cy(), label, Ink, 18, .5f);
        r.w -= w + 8;
    }
    float inset = compact ? 0.f : 6.2f;
    float width = std::max(r.w - 2 * inset, 1.f);
    int span = std::max(s.iMax - minimum, 1);
    bool dragging = Drag(r, s.sKey);
    if (dragging) v = Base(s) = minimum + clamp(int(std::round((Host.fX - r.x - inset) / width * span)), 0, span);
    float fraction = float(v - minimum) / span;
    if (dragging) Host.Motion["bar" + s.sKey] = fraction;
    float t = Animate("bar" + s.sKey, fraction, 20.f, fraction);
    float h = compact ? 7.f : 5.f;
    Box track{r.x, r.Cy() - h / 2, r.w, h};
    float radius = compact ? 2.f : 1.5f;
    Fill(track, Themed(Rgb(0xffffff, 12), Rgb(0x142555, 27)), radius);
    float filled = inset + t * width;
    if (filled > 0)
    {
        Clip({r.x, r.y, filled, r.h});
        Fill(track, Accent, radius);
        EndClip();
    }
    if (!compact) Dot(r.x + inset + width * t, r.Cy(), inset, Rgb(0xffffff));
    if (compact && (Hover({r.x, r.Cy() - 7, r.w, 14}) || dragging))
    {
        Host.sHint = s.sLabel == "Future Ticks" ? to_string(v) + "t" : Display(s, v);
        Host.HintBox = {track.x + filled, track.Cy(), 0, 0};
        bBarHint = true;
    }
}
