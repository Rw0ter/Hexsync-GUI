#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include "imgui_internal.h"

void CMenu::Open(SPopup oPopup)
{
    if (vPopups.size() >= 14)
        return;

    if (vPendingPath.empty() && (oPopup.eType == Colors || oPopup.eType == Options))
        oPopup.sReveal = std::exchange(sPendingReveal, {});

    if (oPopup.eType == Options)
        UpdateOptionsPane(oPopup);

    auto &rcArea = oPopup.rcBounds;

    rcArea.fWidth = std::min(990.f, rcArea.fWidth);

    if (oPopup.eType == Bindings)
        mScroll["allkeys"] = mMotion["scrollallkeys"] = 0;

    if (oPopup.eType == Colors)
    {
        if (oPopup.sTitle == "Log Events")
            oPopup.iIndex = clamp(pConfig->oUi.EditNumber("LogTab"), 0, 4);

        oPopup.fContent = rcArea.fHeight;
        mScroll["palette/" + oPopup.sKey] = mMotion["scrollpalette/" + oPopup.sKey] = 0;
    }

    FitPopup(oPopup, true);
    oPopup.fStart = fTime;
    vPopups.push_back(std::move(oPopup));
    sCapture.clear();

    sDrag.clear();
    bUsed = true;
}

void CMenu::FitPopup(SPopup &oPopup, bool bOpening)
{
    auto &rcArea = oPopup.rcBounds;
    const float fMargin = oPopup.eType == Profile ? 4.f : 7.f;
    float fLeft = fMargin - vOrigin.x, fTop = fMargin - vOrigin.y;
    float fRight = vPopupLimit.x - (oPopup.eType == List ? 13.f : fMargin), fBottom = vPopupLimit.y - fMargin;

    if (oPopup.eType == Bindings)
    {
        // The hotkey overview is centered in the client, independently of the main menu.
        rcArea.fWidth = std::min(1024.f, fRight - fLeft);
        rcArea.fHeight = fBottom - fTop - 50;
        rcArea.fX = roundf((fLeft + fRight - rcArea.fWidth) * .5f);
        rcArea.fY = roundf((fTop + fBottom - rcArea.fHeight) * .5f);

        return;
    }

    // Recompute the profile anchor, so a temporary edge clamp at a larger
    // scale does not permanently detach it from the account row.
    if (oPopup.eType == Profile)
        rcArea = rcProfileBox;

    rcArea.fHeight = std::min(rcArea.fHeight, fBottom - fTop);

    // A binding editor belongs to the clicked row even if the client is resized.
    if (oPopup.eType == Bind && oPopup.fContent > 0)
    {
        for (auto &oParent : vPopups)
        {
            if (&oParent == &oPopup)
                break;

            if (oParent.eType != Context || oParent.sKey != oPopup.oValue.sKey)
                continue;

            const auto &rcBounds = oParent.rcBounds;
            const float fEdge = oPopup.iIndex > 0 ? rcBounds.fX + oPopup.iIndex : rcBounds.Right();

            rcArea.fX = fEdge + rcArea.fWidth <= fRight ? fEdge : rcBounds.fX - rcArea.fWidth;
            rcArea.fY = rcBounds.fY + oPopup.fContent - 58;
        }
    }
    // Lists and color editors keep their right-hand attachment near an edge.
    // Clamp them inside the client so all color controls remain reachable.
    else if (bOpening && !vPopups.empty() && rcArea.Right() > fRight && oPopup.eType != List && oPopup.eType != Colors)
    {
        auto rcParent = vPopups.back().rcBounds;

        if (rcParent.fX - rcArea.fWidth > fLeft && rcArea.fX > rcParent.Mid())
            rcArea.fX = rcParent.fX + 8 - rcArea.fWidth;
    }

    rcArea.fX = clamp(rcArea.fX, fLeft, std::max(fLeft, fRight - rcArea.fWidth));
    rcArea.fY = clamp(rcArea.fY, fTop, std::max(fTop, fBottom - rcArea.fHeight));
}

void CMenu::FinishClose()
{
    if (!bClosing)
        return;

    if (!vPopups.empty())
    {
        auto &oLast = vPopups.back();

        FinishRename(oLast, ImGui::IsKeyPressed(ImGuiKey_Escape, false));
        rcClosingBounds = oLast.rcBounds;
        fClosed = fTime;
        vPopups.pop_back();
    }

    bClosing = false;
}

void CMenu::FinishEdits()
{
    // A hidden or closed editor gets no further ImGui deactivation event.
    oItems.FinishNumber(false);

    for (auto &oPopup : vPopups)
        FinishRename(oPopup, false);

    vPopups.clear();
}

void CMenu::Close()
{
    bClosing = true;
    bUsed = true;
    sCapture.clear();
    sDrag.clear();
}

void CMenu::RenderPane(SPopup &oPopup)
{
    if (oPopup.eType == Context)
    {
        SizeHotkeyContext(oPopup);
        FitPopup(oPopup);
    }

    if (oPopup.eType == Bind && oPopup.fContent > 0)
        FitPopup(oPopup);

    if (oPopup.eType == Options)
    {
        UpdateOptionsPane(oPopup);
        FitPopup(oPopup);
    }

    if (oPopup.eType == Colors)
        oItems.FitPalette(oPopup);

    auto rcBounds = oPopup.rcBounds;

    if (oPopup.eType == Presets)
    {
        oPopup.rcBounds.fHeight = ConfigHeight(oPopup);
        FitPopup(oPopup);
        rcBounds = oPopup.rcBounds;
    }

    float fFactor = clamp((fTime - oPopup.fStart) * 8, 0.f, 1.f);

    fFactor = 1 - (1 - fFactor) * (1 - fFactor);

    const CScopedValue oOpacity(fAlpha, fFactor);
    float fRadius =
        oPopup.eType == List || oPopup.eType == PickModel || oPopup.eType == Colors || oPopup.eType == EspItems ? 17.f : 18.f;

    if (oPopup.eType == List || oPopup.eType == PickModel)
    {
        float fInset = std::max(0.f, rcBounds.fHeight - 32) * .5f * (1 - fFactor);

        rcBounds.fY += fInset;
        rcBounds.fHeight -= fInset * 2;
    }

    oItems.Shadow(rcBounds, fRadius, CColor::Rgb(0, 155), 14);
    pGraphics->Blur(
        pDraw,
        oItems.Pos(rcBounds.fX, rcBounds.fY),
        oItems.Pos(rcBounds.Right(), rcBounds.Bottom()),
        fRadius * fScale,
        fFactor);

    Color clrTop = CColor::Themed(CColor::Rgb(0x0e1017, 221), CColor::Rgb(0xf1f1f1, 230));
    Color clrBottom = CColor::Themed(CColor::Rgb(0x15151d, 225), CColor::Rgb(0xf5f5f6, 222));

    if (oPopup.eType == Context || oPopup.eType == Bind)
        clrTop = clrBottom = CColor::Themed(CColor::Rgb(0x12121a, 225), CColor::Rgb(0xf4f4f6, 227));

    if (oPopup.eType == Bindings)
        clrTop = clrBottom = CColor::Themed(CColor::Rgb(0x050810, 235), CColor::Rgb(0xf4f4f6, 235));

    oItems.Gradient(rcBounds, clrTop, clrBottom, fRadius, true);
    oItems.Border(rcBounds, fRadius);

    const CItems::CClipScope oClip(oItems, rcBounds);
    const CScopedId oId(iDepth);

    switch (oPopup.eType)
    {
    case Weapons:
        WeaponPane(oPopup);
        break;
    case List:
        oItems.ChoicesPane(oPopup);
        break;
    case Options:
        if (oPopup.sTitle == "Options")
            ItemOptions(oPopup);
        else
            PaneRows(oPopup);

        break;
    case Favorites:
        oItems.FavoritesPane(oPopup);
        break;
    case EspItems:
        EspPane(oPopup);
        break;
    case Colors:
        if (oPopup.fContent > rcBounds.fHeight)
        {
            SBox rcScrolled = rcBounds;

            rcScrolled.fY -= oItems.Scroller("palette/" + oPopup.sKey, rcBounds, oPopup.fContent);
            rcScrolled.fHeight = oPopup.fContent;

            const CScopedValue oViewport(oPopup.rcBounds, rcScrolled);

            oItems.Palette(oPopup);
        }
        else
            oItems.Palette(oPopup);

        break;
    case Context:
    case Bind:
    case Bindings:
        HotkeyPane(oPopup);
        break;
    case Sticker:
    case PickModel:
        ItemPane(oPopup);
        break;
    default:
        PresetPane(oPopup);
        break;
    }
}
