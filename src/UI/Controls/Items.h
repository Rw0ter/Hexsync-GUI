#pragma once
#include "UI/Types.h"
class CMenu;
class CItems
{
    CMenu &Host;
    string sNumberKey, sNumber;
    bool bNumberFocus = false, bBarHint = false, bLiteral = false;
    Setting NumberEdit;
    Box NumberBox;
    friend class CMenu;
    explicit CItems(CMenu &owner) : Host(owner) {}
    static string ShortSelection(const Setting &s, int mask);
    static bool PairedColor(const string &key);
    static Color GradientEnd(const string &key);
    inline static thread_local CMenu *Current = nullptr;
    class Scope
    {
        CMenu *Previous;

      public:
        explicit Scope(CMenu &menu) : Previous(std::exchange(Current, &menu)) {}
        ~Scope() { Current = Previous; }
        Scope(const Scope &) = delete;
        Scope &operator=(const Scope &) = delete;
    };

  public:
    static shared_ptr<CItems> Mark();
    CItems(const CItems &) = delete;
    CItems &operator=(const CItems &) = delete;
    void FinishNumber(bool cancel);
    float Animate(const string &id, float target, float speed = 16, float initial = 0);
    ImVec2 Pos(float x, float y) const;
    void Clip(Box r);
    void EndClip();
    void Fill(Box r, Color c, float radius = 0);
    void PaintChip(Box r, Color color, float radius, Color end);
    void PaintChip(Box r, Color color, float radius) { PaintChip(r, color, radius, color); }
    void Border(Box r, float radius = 7, Color c = Line);
    void Panel(Box r, float radius = 18, Color c = Card);
    void Shadow(Box r, float radius, Color c = Rgb(0, 135), int width = 14);
    void Dot(float x, float y, float r, Color color);
    void Rule(float x, float y, float w);
    void Gradient(Box r, Color left, Color right, float radius = 0, bool vertical = false);
    void Text(float x, float cy, const string &text, Color color = Ink, float size = 22, float align = 0, ImFont *font = nullptr, float max = 0);
    void Literal(float x, float cy, const string &s, Color c = Ink, float size = 22, float align = 0, ImFont *f = nullptr, float max = 0)
    {
        bLiteral = true;
        Text(x, cy, s, c, size, align, f, max);
        bLiteral = false;
    }
    float Width(const string &text, float size = 22, ImFont *font = nullptr);
    void Monogram(float x, float y);
    void Icon(float x, float cy, int glyph, Color color = Ink, float size = 16);
    void Picture(const string &key, Box r, Color tint = 0xffffffff);
    bool Hover(Box r) const;
    bool Click(Box r, int button = 0);
    bool Drag(Box r, const string &id);
    bool Button(Box r, const string &id, const string &text = "", int glyph = 0, Color color = Ink, bool selected = false);
    bool Tool(float x, float y, int glyph, string hint, Color color = Ink);
    bool Input(Box r, const string &id, string &text, const string &hint = "", bool focus = false, int flags = 0);
    float Scroller(const string &id, Box view, float total);
    void ChoicesPane(Popup &popup);
    void FavoritesPane(Popup &p);
    bool Tap(Box r);
    float GroupBox(Box frame, const Group &group, const string &prefix = {});
    void Row(Box r, Setting value, bool compact = false);
    void SwitchAt(Box r, const string &key, bool value);
    void Bar(Box r, const Setting &field, bool compact);
    void SwatchAt(Box r, Setting field, bool gradient = false);
    void Drop(Box r, Setting value);
    void Palette(Popup &popup);
    void Skybox(Popup &p);
    void Marquee(Box area, const string &text, Color tint, float size, float seconds);
    int Value(const Setting &field);
    int &Base(const Setting &field);
    string Display(const Setting &field, int value);
};
