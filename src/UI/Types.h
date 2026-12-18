#pragma once
#include "Render/Graphics.h"
#include "State/State.h"
#include "UI/Bindings/BindingStore.h"
#include <format>
#include <ranges>
#include <set>
#include <string_view>
#include <utility>
using std::format;
using std::string_view;
using std::to_string;
using Color = ImU32;
constexpr Color Rgb(int v, int a = 255)
{
    return IM_COL32((v >> 16) & 255, (v >> 8) & 255, v & 255, a);
}
inline Color Accent = Rgb(0x96a4ff), Ink = Rgb(0xd4d4d9), White = Rgb(0xf4f5f9), Muted = Rgb(0x898b94), Dim = Rgb(0x60626e),
             Line = Rgb(0xffffff, 12), Card = Rgb(0x17181f, 181), Field = Rgb(0x20212c, 177), Red = Rgb(0xf45b61);
inline bool Light = false;
inline float ThemeLevel = 0.f;
inline constexpr char ModelStyles[] = "Disabled|Shaded|Solid|Glow|Glow Outline|Iridescent|Water Flow|Glossy";
inline constexpr char ProfileName[] = "Rw0terX";
inline constexpr int WatermarkDefault = 0x1f7f | (1 << 21); // Logo through Connection Status except CPU Cores, plus Username.
inline constexpr char WatermarkOrder[] = "0123456789abcdefghijklm";
struct Box
{
    float x, y, w, h;
    constexpr Box(float X = 0, float Y = 0, float W = 0, float H = 0) : x(X), y(Y), w(W), h(H) {}
    float Right() const { return x + w; }
    float Bottom() const { return y + h; }
    float Mid() const { return x + w * .5f; }
    float Cy() const { return y + h * .5f; }
    Box In(float d) const { return {x + d, y + d, w - 2 * d, h - 2 * d}; }
    bool Has(float a, float b) const { return a >= x && b >= y && a < Right() && b < Bottom(); }
};
enum Page
{
    Rage,
    Legit,
    Players,
    World,
    Inventory,
    Misc,
    Extensions
};
enum Kind
{
    Switch,
    Slider,
    Single,
    Multi,
    Arrow,
    Swatch
};
struct Setting
{
    string sKey, sLabel;
    Kind Type = Switch;
    int iDefault = 0, iMax = 1;
    string sUnit;
    vector<string> Choices;
    bool bMore = false;
    int iColor = 0, iIcon = 0, iMin = 0;
    int iItemMask = 0; // A switch bound to a single bit of its parent multi-select.
};
enum Layer
{
    None,
    Ambience,
    Agents,
    Skins,
    Inspector,
    PlayerLarge
};
enum Pane
{
    Options,
    List,
    Colors,
    Context,
    Bindings,
    Bind,
    Presets,
    Profile,
    Weapons,
    Maps,
    Action,
    Sticker,
    PickModel,
    NewPreset,
    Confirm,
    Info,
    EspItems,
    Favorites
};
struct HotkeyList;
struct Popup
{
    Pane Type;
    Box Bounds;
    Setting Value{};
    string sTitle, sKey, sFilter;
    vector<Setting> Rows;
    int iIndex = 0;
    float fStart = 0, fContent = 0;
    shared_ptr<HotkeyList> hotkeyList;
};
struct Group
{
    string sName;
    vector<Setting> Rows;
};
using Column = vector<Group>;
Setting Toggle(string label, int value = 0, bool more = false, int color = 0);
Setting Range(string label, int value, int max, string unit = "", bool more = false);
Setting Choice(string label, string_view opts, int value = 0, bool multi = false, bool more = false, int color = 0);
Setting Next(string label);
vector<string> Split(string_view s, char sep = '|');
bool Matches(const string &s, const string &needle);
Color Alpha(Color c, float a);
Color Mix(Color a, Color b, float k);
inline Color Themed(Color dark, Color light)
{
    if (ThemeLevel <= 0.f) return dark;
    if (ThemeLevel >= 1.f) return light;
    return Mix(dark, light, ThemeLevel);
}
