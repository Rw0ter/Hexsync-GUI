#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"

void CItems::Window(SBox rcArea, EWindow eStyle, float fOpacity)
{
    const float fScale = oHost.fScale * CMenuMetrics::fCanvasScale;
    const float fAlpha = fOpacity * oHost.fAlpha;

    if (fAlpha <= 0 || rcArea.fWidth <= 0 || rcArea.fHeight <= 0)
        return;

    SPanelPaint oPaint;

    oPaint.clrFill = CMenuStyle::Sheet();
    oPaint.clrShadow = CMenuStyle::Shadow();
    oPaint.clrEdge = CMenuStyle::CardBorder();
    oPaint.fRadius = 15 * fScale;
    oPaint.fReach = 9 * fScale;
    oPaint.fBorder = 1;
    oPaint.fOpacity = fAlpha;

    switch (eStyle)
    {
    case EWindow::Main:
    case EWindow::Hotkeys:
        oPaint.clrFill = CMenuStyle::Frame();
        oPaint.fRadius = 16 * fScale;
        oPaint.fBorder = fScale;
        break;
    case EWindow::Tooltip:
    case EWindow::Search:
        oPaint.fRadius = 10 * fScale;
        break;
    case EWindow::Presets:
        oPaint.clrFill = CColor::Rgb(0x0e1119, 142);
        break;
    case EWindow::Elements:
        oPaint.clrShadow = 0;
        oPaint.fReach = 0;
        break;
    case EWindow::Extensions:
        oPaint.clrFill = CColor::Rgb(0x0e1119, 148);
        oPaint.fRadius = 16 * fScale;
        oPaint.fBorder = 0;
        break;
    case EWindow::Ambience:
    case EWindow::Modal:
    case EWindow::Inventory:
        // On the ambience and modal sheets the tint fades separately from
        // the whole sheet. Inventory uses just the shared layer transition.
        oPaint.clrFill = CColor::Alpha(CMenuStyle::Overlay(), .85f * (eStyle == EWindow::Inventory ? 1.f : fAlpha));
        oPaint.fRadius = 16 * fScale;
        oPaint.clrShadow = 0;
        oPaint.fReach = 0;
        oPaint.fBorder = fScale;
        break;
    case EWindow::Inspector:
        oPaint.clrFill = (CMenuStyle::Sheet() & ~IM_COL32_A_MASK) | (242u << IM_COL32_A_SHIFT);
        break;
    case EWindow::Popup:
        break;
    }

    const auto vStart = Pos(rcArea.fX, rcArea.fY), vEnd = Pos(rcArea.Right(), rcArea.Bottom());
    auto &oGraphics = *oHost.pGraphics;
    const float fSpread = eStyle == EWindow::Presets ? 2 * fScale : fScale;
    const auto hBackdrop = oGraphics.Backdrop().Window(*oHost.pDraw, vStart, vEnd, fSpread);

    oGraphics.Panel().Draw(*oHost.pDraw, vStart, vEnd, hBackdrop, oPaint);
}

void CItems::WindowCard(SBox rcArea, Color clrTint, float fRadius)
{
    const float fScale = oHost.fScale * CMenuMetrics::fCanvasScale;
    SPanelPaint oPaint;

    oPaint.clrFill = clrTint;
    oPaint.clrEdge = CMenuStyle::CardBorder();
    oPaint.fRadius = fRadius * fScale;
    oPaint.fBorder = fScale;
    oPaint.fOpacity = oHost.fAlpha;

    oHost.pGraphics->Panel().Draw(*oHost.pDraw, Pos(rcArea.fX, rcArea.fY), Pos(rcArea.Right(), rcArea.Bottom()), 0, oPaint);
}
