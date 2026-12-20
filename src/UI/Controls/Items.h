#pragma once

#include "UI/Core/Types.h"
#include "UI/Core/Scope.h"
#include "UI/Motion/Tween.h"
#include <cmath>
#include <map>
#include <span>

class CMenu;

struct SControlText
{
    static float ChoiceSize(const SSetting &oField);
    static constexpr float fLabel = 18.f * 1.25f;
    static constexpr float fPreview = 17.706f * 1.25f;
    static constexpr float fNumber = 14.982f * 1.25f;
};

struct SCardRows
{
    static constexpr float fPitch = 48.4f;
    static constexpr float fHeight = 47.f;

    static float Snap(float fValue)
    {
        return roundf(fValue / 1.25f) * 1.25f;
    }

    static float Center(float fTop)
    {
        return Snap(fTop + 11.65f) + 11.56f;
    }
};

class CItems
{
    CMenu &oHost;
    string sNumberKey, sNumber;
    bool bNumberFocus = false, bBarHint = false, bLiteral = false;
    SSetting oNumberEdit;
    SBox rcNumberBox;
    ImVec2 vMeasuredHint{};
    friend class CMenu;

    explicit CItems(CMenu &oOwner) : oHost(oOwner)
    {
    }

    struct SPreviewMotion
    {
        string sText;
        int iFrame = -1;
        float fSeconds = 0;
        int iDraws = 0;
        float fOffset = 0, fRetreat = 0, fReturned = 0;
    };

    std::map<string, SPreviewMotion> mPreviews;
    std::map<string, CTween> mTweens;
    int iLastSweep = 0;
    void ChoicePreview(
        SBox rcArea,
        const string &sKey,
        const string &sText,
        Color clrTint,
        float fSize,
        bool bHovered,
        float fAlign = 0,
        float fStretch = 1);
    void ScrollText(SBox rcArea, const string &sText, Color clrTint, float fSize, float fWidth, float fOffset, float fStretch = 1);
    void Describe(SBox rcAnchor, const SSetting &oSetting, bool bCompact);
    static int Minimum(const SSetting &oSetting);
    void DrawMark(ImVec2 vCenter, float fScale, bool bWatermark);
    void DrawSettingIcon(
        ImDrawList *pDraw, const SSetting &oField, float fLeft, float fCenterY, float fScale, float fAlpha, Color clrInk);
    void FieldBox(SBox rcArea, float fHover = 0);
    void OpenChoices(SBox rcAnchor, const SSetting &oSetting, bool bCompact);
    void OpenPalette(SBox rcArea, SSetting oSetting);

  public:
    // A borrowed pointer is valid for the owning menu's lifetime.
    [[nodiscard]] static CItems *Mark(CMenu &oMenu) noexcept;
    // Legacy access owns the default menu. It never redirects to another open menu.
    static shared_ptr<CItems> Mark();
    CItems(const CItems &) = delete;
    CItems &operator=(const CItems &) = delete;
    void FinishNumber(bool bCancel);
    float Animate(const string &sId, float fTarget, float fSpeed = 16, float fInitial = 0);
    float Ease(const string &sId, float fTarget, float fInitial = 0, float fDuration = .2f, float *pPrevious = nullptr);
    ImVec2 Pos(float fX, float fY) const;
    SBox HintBounds(SBox rcAnchor, float fWidth, float fHeight, float fGap = 19) const;
    void DrawHints();
    void Clip(SBox rcArea);
    void EndClip();

    class CClipScope
    {
        CItems &oItems;

      public:
        CClipScope(CItems &oOwner, SBox rcRegion) : oItems(oOwner)
        {
            oItems.Clip(rcRegion);
        }

        CClipScope(const CClipScope &) = delete;
        CClipScope &operator=(const CClipScope &) = delete;

        ~CClipScope()
        {
            oItems.EndClip();
        }
    };

    void Fill(SBox rcArea, Color clrFill, float fRadius = 0);
    void PaintChip(SBox rcArea, Color clrStart, float fRadius, Color clrEnd);

    void PaintChip(SBox rcArea, Color clrFill, float fRadius)
    {
        PaintChip(rcArea, clrFill, fRadius, clrFill);
    }

    void Border(SBox rcArea, float fRadius = 7, Color clrStroke = CTheme::clrLine);
    void Panel(SBox rcArea, float fRadius = 18, Color clrBackground = CTheme::clrCard);
    void Shadow(SBox rcArea, float fRadius, Color clrShadow = CColor::Rgb(0, 135), int iWidth = 14);

    enum class EWindow
    {
        Main,
        Popup,
        Tooltip,
        Search,
        Hotkeys,
        Presets,
        Elements,
        Extensions,
        Ambience,
        Inventory,
        Inspector,
        Modal
    };

    void Window(SBox rcArea, EWindow eStyle, float fOpacity = 1.f);
    void WindowCard(SBox rcArea, Color clrTint = CTheme::clrCard, float fRadius = 15);

    void Dot(float fX, float fY, float fRadius, Color clrFill);
    void HotkeysGlyph(float fLeft, float fCenterY, float fHudScale, Color clrMarker);
    void Rule(float fX, float fY, float fWidth);
    void Gradient(SBox rcArea, Color clrStart, Color clrEnd, float fRadius = 0, bool bVertical = false);

    void Text(
        float fX,
        float fCenterY,
        const string &sText,
        Color clrText = CTheme::clrInk,
        float fSize = 22,
        float fAlign = 0,
        ImFont *pFont = nullptr,
        float fMax = 0);

    void Literal(
        float fX,
        float fCenterY,
        const string &sText,
        Color clrText = CTheme::clrInk,
        float fSize = 22,
        float fAlign = 0,
        ImFont *pFont = nullptr,
        float fMax = 0)
    {
        const CScopedValue oLiteral(bLiteral, true);

        Text(fX, fCenterY, sText, clrText, fSize, fAlign, pFont, fMax);
    }

    float Width(const string &sText, float fSize = 22, ImFont *pFont = nullptr);
    void Monogram(float fX, float fY);
    void Monogram(float fX, float fY, float fWatermarkScale);
    void Icon(float fX, float fCenterY, int iGlyph, Color clrTint = CTheme::clrInk, float fSize = 16);
    void Picture(const string &sKey, SBox rcArea, Color clrTint = 0xffffffff);
    bool Hover(SBox rcArea) const;
    bool Click(SBox rcArea, int iButton = 0);
    bool Drag(SBox rcArea, const string &sId);
    bool Button(
        SBox rcArea,
        const string &sId,
        const string &sText = "",
        int iGlyph = 0,
        Color clrTint = CTheme::clrInk,
        bool bSelected = false);
    bool Tool(float fX, float fY, int iGlyph, string sHint, Color clrTint = CTheme::clrInk);
    bool Input(SBox rcArea, const string &sId, string &sText, const string &sHint = "", bool bFocus = false, int iFlags = 0);
    float Scroller(const string &sId, SBox rcView, float fContentHeight);
    void ChoicesPane(SPopup &oPopup);
    void FavoritesPane(SPopup &oPopup);

    bool Tap(SBox rcArea);

    float DrawColumn(SBox rcFrame, std::span<const SGroup> vGroups, const string &sPrefix = {});
    float GroupBox(SBox rcFrame, const SGroup &oGroup, const string &sPrefix = {});
    void Row(SBox rcArea, SSetting oSetting, bool bCompact = false);
    void SwitchAt(SBox rcArea, const string &sKey, bool bOn);
    void Bar(SBox rcArea, const SSetting &oSetting, bool bCompact, float fTextOffset = 0);
    void SwatchAt(SBox rcArea, SSetting oSetting, bool bGradient = false);
    float Drop(SBox rcArea, const SSetting &oSetting, bool bMain = false);

    void FitPalette(SPopup &oPopup);
    void Palette(SPopup &oPopup);
    void Skybox(SPopup &oPopup);
    void Marquee(SBox rcArea, const string &sText, Color clrTint, float fSize, float fSeconds);

    int Value(const SSetting &oSetting);
    int &Base(const SSetting &oSetting);
    string Display(const SSetting &oSetting, int iValue);
};
