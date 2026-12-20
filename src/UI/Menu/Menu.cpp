#include "UI/Menu/Menu.h"
#include "UI/Core/Scope.h"
#include "UI/Theme/MenuStyle.h"
#include "UI/Motion/Entrance.h"
#include "UI/Localization/Language.h"
#include "imgui_internal.h"
#include <stdexcept>

shared_ptr<CMenu> CMenu::Mark()
{
    static auto pMenu = std::make_shared<CMenu>();

    return pMenu;
}

void CMenu::Init(shared_ptr<CGraphics> pRenderer)
{
    if (!pRenderer)
        throw std::invalid_argument("The menu needs a renderer");

    if (!ImGui::GetCurrentContext())
        throw std::logic_error("The menu needs an ImGui context");

    vPopups.reserve(16);

    auto &oUi = pConfig->oUi;
    const int iInitialPage = clamp(oUi.EditNumber("page"), 0, 6);
    const int iInitialSub = clamp(oUi.EditNumber("visual", World), 2, 3);

    // A missing font can throw. Publish the new bindings together after loading.
    ImFont *pNormal = nullptr, *pHeavy = nullptr, *pSymbols = nullptr, *pRegular = nullptr;

    CGraphics::LoadFonts(pNormal, pHeavy, pSymbols, &pRegular);

    const auto oCurrentBrand = SBrandFonts::Load(*ImGui::GetIO().Fonts);

    uActiveRevision = pConfig->Revision();
    pCatalog = pRenderer->Catalog();
    pGraphics = std::move(pRenderer);
    pDraw = nullptr;
    pLogFont = nullptr;
    pFont = pNormal;
    pBold = pHeavy;
    pIcons = pSymbols;
    pMedium = pRegular;
    oBrand = oCurrentBrand;
    iPage = iInitialPage;

    oPages.Set(iPage);
    iSub = iInitialSub;
    bExpanded = iPage == Players || iPage == World;
    fNav = bExpanded ? 1.f : 0.f;
}

void CMenu::Toast(string sText)
{
    sNotice = sText;
    fNotice = fTime + 1.8f;
}

float CMenu::Scale(float fDpi) const
{
    int iScale = clamp(Effective("$Menu Scale", 3), 0, 6);
    const float fAutomatic = fDpi > 0 && fDpi <= 960 ? std::max(.75f, fDpi / 96.f) : 1.f;

    return iScale ? (iScale + 2) * .2f : fAutomatic / CMenuMetrics::fCanvasScale;
}

void CMenu::Theme()
{
    CTheme::bLight = Effective("$Light") != 0;
    CTheme::fThemeLevel = oItems.Ease("theme", float(CTheme::bLight), float(CTheme::bLight));

    const auto vNext = ImGui::ColorConvertU32ToFloat4(Effective("$Accent", CColor::Rgb(0x96a4ff)));

    // Interpolate from the currently visible channels so switching presets mid-fade stays continuous.
    auto fnChannel = [&](const char *pszName, float fValue)
    {
        return oItems.Ease(pszName, fValue, fValue);
    };

    CTheme::clrAccent = ImGui::ColorConvertFloat4ToU32(
        {fnChannel("accent/r", vNext.x),
            fnChannel("accent/g", vNext.y),
            fnChannel("accent/b", vNext.z),
            fnChannel("accent/a", vNext.w)});
    CMenuStyle::Apply();
}

void CMenu::Silhouette(SBox rcArea)
{
    constexpr int iCount = 52;

    auto fnPoint = [&](int iIndex, float fExpansion)
    {
        int iCorner = iIndex / 13;
        float fAngle = 3.14159265f + (iCorner + (iIndex % 13) / 12.f) * 1.57079633f;
        float fCenterX = iCorner == 0 || iCorner == 3 ? rcArea.fX + 20 : rcArea.Right() - 20;
        float fCenterY = iCorner < 2 ? rcArea.fY + 20 : rcArea.Bottom() - 20;

        return oItems.Pos(fCenterX + (20 + fExpansion) * cosf(fAngle), fCenterY + (20 + fExpansion) * sinf(fAngle));
    };

    const float fStrength = std::lerp(.29f, .16f, CTheme::fThemeLevel);
    auto fnOpacity = [fStrength](float fDistance)
    {
        return int(255 * fStrength * std::erfc((fDistance - 3.5f) / 7.5f));
    };

    auto vUV = ImGui::GetFontTexUvWhitePixel();

    for (int iColumn = 0; iColumn < 20; ++iColumn)
    {
        pDraw->PrimReserve(6 * iCount, 2 * iCount);

        auto uBase = pDraw->_VtxCurrentIdx;

        for (int iIndex = 0; iIndex < iCount; iIndex++)
        {
            auto uFirst = uBase + iIndex * 2, uSecond = uBase + ((iIndex + 1) % iCount) * 2;

            for (auto uOffset : {uFirst, uFirst + 1, uSecond + 1, uFirst, uSecond + 1, uSecond})
                pDraw->PrimWriteIdx(ImDrawIdx(uOffset));

            pDraw->PrimWriteVtx(fnPoint(iIndex, iColumn), vUV, CColor::Rgb(0, fnOpacity(float(iColumn))));
            pDraw->PrimWriteVtx(fnPoint(iIndex, iColumn + 1), vUV, CColor::Rgb(0, fnOpacity(float(iColumn + 1))));
        }
    }
}

void CMenu::PlaceMenu(ImVec2 vRoom, bool bFocused)
{
    auto &oValues = pConfig->oUi;
    float fDeltaX = vRoom.x - 1000, fDeltaY = vRoom.y - 766;
    int &iX = oValues.EditNumber("menu/x", 5000), &iY = oValues.EditNumber("menu/y", 5000);

    vMenuOrigin = {fDeltaX * clamp(iX, 0, 10000) / 10000.f, fDeltaY * clamp(iY, 0, 10000) / 10000.f};

    if (!bFocused || !ImGui::IsMouseDown(0) || bHidden || eOverlay != None)
        bMoving = false;

    const auto &oIo = ImGui::GetIO();
    ImVec2 vMouse{oIo.MousePos.x / fScale, oIo.MousePos.y / fScale};

    if (bFocused && !bHidden && !bUsed && eOverlay == None && !bSearch && vPopups.empty() && ImGui::IsMouseClicked(0) &&
        sDrag.empty())
    {
        float fLocalX = vMouse.x - vMenuOrigin.x, fLocalY = vMouse.y - vMenuOrigin.y;
        const bool bDraggable = iPage == Extensions
                                    ? (fLocalX < 700 && fLocalY < 61)
                                    : (fLocalX < 214 || fLocalY < 14 || fLocalY > 56 || (fLocalX > fHeaderEnd && fLocalX < 939));

        if (fLocalX >= 0 && fLocalX < 1000 && fLocalY >= 0 && fLocalY < 69 && bDraggable)
        {
            bMoving = true;
            vDragOffset = {fLocalX, fLocalY};
        }
    }

    if (bMoving)
    {
        vMenuOrigin = {clamp(vMouse.x - vDragOffset.x, 0.f, fDeltaX), clamp(vMouse.y - vDragOffset.y, 0.f, fDeltaY)};
        iX = int(roundf(vMenuOrigin.x * 10000 / fDeltaX));
        iY = int(roundf(vMenuOrigin.y * 10000 / fDeltaY));
        bUsed = true;
    }

    vMenuOrigin.x = roundf(vMenuOrigin.x * fScale) / fScale;
    vMenuOrigin.y = roundf(vMenuOrigin.y * fScale) / fScale;
}

void CMenu::ResetProfileState()
{
    // Retire old editors only between frames. No reference into the popup stack
    // is then live, and a delayed edit cannot overwrite the newly selected profile.
    uActiveRevision = pConfig->Revision();
    iPreviousMenuScale = -1;
    fSavedUntil = -1;
    ForgetKeys();

    setWaitForRelease.clear();

    for (const auto &sId : HotkeyBindings().Keys())
    {
        const int iKey = pConfig->Number(sId + "key");

        if (iKey >= ImGuiKey_NamedKey_BEGIN && iKey < ImGuiKey_NamedKey_END && ImGui::IsKeyDown(ImGuiKey(iKey)))
            setWaitForRelease.insert(iKey);
    }

    if (bActive || !oItems.sNumberKey.empty() || !oItems.oNumberEdit.sKey.empty())
        ImGui::ClearActiveID();

    oItems.FinishNumber(true);
    oItems.sNumberKey.clear();
    oItems.sNumber.clear();
    oItems.bNumberFocus = false;

    oItems.mPreviews.clear();
    oItems.mTweens.clear();

    vPopups.clear();
    sEdit.clear();
    sDrag.clear();
    bMoving = bActive = bClosing = bFocus = bSearch = false;
    iHolding = iCard = -1;
    eOverlay = ePrevious = None;
    fClosed = -1;
    fLayer = fSearch = fCardAlpha = 0;

    mFields.clear();
    mScroll.clear();
    mMotion.clear();
    vPendingPath.clear();

    sPendingReveal.clear();
    oResults = {};
    oListing = {};
    pHotkeyHud.reset();

    pIndicatorHud.reset();
}

void CMenu::Render(float fInputScale, bool bFocused)
{
    if (uActiveRevision != pConfig->Revision())
        ResetProfileState();

    auto &oIO = ImGui::GetIO();

    fDelta = std::min(.1f, oIO.DeltaTime);
    fTime += fDelta;

    ImVec2 vRoom{oIO.DisplaySize.x / fInputScale, oIO.DisplaySize.y / fInputScale};

    // Menu Scale zooms from the existing top left corner. Keep proportional
    // placement when the host window alone changes size.
    const int iRequested = Effective("$Menu Scale", 3);

    if (iPreviousMenuScale >= 0 && iPreviousMenuScale != iRequested && fInputScale != fScale)
    {
        const auto fnAnchor = [=, this](float fOld, float fAvailable)
        {
            const float fNormalized = fOld * fScale / (fInputScale * std::max(1.f, fAvailable));

            return int(roundf(10000 * clamp(fNormalized, 0.f, 1.f)));
        };

        pConfig->oUi.EditNumber("menu/x") = fnAnchor(vMenuOrigin.x, vRoom.x - 1000);
        pConfig->oUi.EditNumber("menu/y") = fnAnchor(vMenuOrigin.y, vRoom.y - 766);
        bMoving = false;
    }

    iPreviousMenuScale = iRequested;
    fScale = fInputScale;
    bUsed = false;

    if (!ImGui::IsMouseDown(0))
        sDrag.clear();

    bLargeWindow = eOverlay == Inspector;

    const bool bStarting = fIntro < CEntrance::fEnd;
    bool bSkip = bStarting && bFocused &&
                 (ImGui::IsKeyPressed(ImGuiKey_Insert, false) || ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                     ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsMouseClicked(0));

    fIntro = CEntrance::Advance(fIntro, oIO.DeltaTime, bSkip);

    const auto oReveal = CEntrance::Reveal(fIntro);

    if (bStarting)
        bUsed = true;

    PlaceMenu(vRoom, bFocused && !bStarting);

    auto fnOrigin = [&](ImVec2 vPoint)
    {
        vOrigin = vPoint;
        fX = oIO.MousePos.x / fInputScale - vPoint.x;
        fY = oIO.MousePos.y / fInputScale - vPoint.y;
        vPopupLimit = {vRoom.x - vPoint.x, vRoom.y - vPoint.y};
    };

    ImVec2 vAnchor = bLargeWindow ? ImVec2(16, 16) : vMenuOrigin;

    vAnchor.y += oReveal.fOffsetY;
    fnOrigin(vAnchor);

    for (auto &oPopup : vPopups)
        FitPopup(oPopup);

    sHint.clear();
    sHintBody.clear();
    sGuideTitle.clear();
    oItems.bBarHint = false;
    oItems.vMeasuredHint = {};
    rcHintRegion = {};
    rcGuideRegion = {};
    iHovered = -1;

    if (iPage != Inventory || eOverlay != None || bHidden || bSearch || !bFocused || Team() != iHeldTeam)
        iHolding = -1;

    bInput = bFocused;
    fAlpha = 1;
    fCanvasWidth = bLargeWindow ? vRoom.x - 32 : 1000;
    fCanvasHeight = bLargeWindow ? vRoom.y - 32 : 766;

    bool bNumber = !oItems.oNumberEdit.sKey.empty();
    bool bEditing = bNumber || bActive || oIO.WantTextInput;

    bActive = false;

    if (bNumber && (!bFocused || ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
                       ((ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1)) && !oItems.rcNumberBox.Has(fX, fY))))
    {
        bool bCancel = !bFocused || ImGui::IsKeyPressed(ImGuiKey_Escape, false);

        oItems.FinishNumber(bCancel);
        ImGui::ClearActiveID();

        if (bCancel)
            bUsed = true;
    }

    if (!bFocused)
    {
        vPendingPath.clear();
        sPendingReveal.clear();
        sCapture.clear();
        oItems.sNumberKey.clear();

        sDrag.clear();

        UpdateHotkeys(false);
    }
    else if (bStarting)
        UpdateHotkeys(false);
    else if (sCapture.empty() &&
             (ImGui::IsKeyPressed(ImGuiKey_Insert, false) || (!bEditing && ImGui::IsKeyPressed(ImGuiKey_Delete, false))))
    {
        bHidden = !bHidden;
        FinishEdits();

        if (bHidden && pConfig->AutoSave())
        {
            pConfig->Flush();

            if (!pConfig->bFailed)
                fSavedUntil = fTime + 1.2f;
        }

        vPendingPath.clear();
        sPendingReveal.clear();
        bUsed = true;
        ImGui::ClearActiveID();

        sDrag.clear();
        bSearch = bFocus = false;
        sSearch.clear();
        eOverlay = None;
        UpdateHotkeys();
    }
    else if (!bEditing)
    {
        bool bFind = !bHidden && oIO.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F, false) && vPopups.empty() && eOverlay == None;

        if (bFind)
        {
            bFocus = true;
            bSearch = iPage != Extensions;
            fSearch = 0;
            UpdateHotkeys(false);
        }
        else
            UpdateHotkeys();

        if (!bHidden && !bUsed && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            Back();
    }
    else
    {
        UpdateHotkeys(false);

        if (!bNumber && ImGui::IsKeyPressed(ImGuiKey_Escape, false) && bSearch && vPopups.empty())
            Back();
    }

    // Color helpers are shared by compact rows, lists and the HUD. Restore
    // their caller's values on every exit, including the entrance animation.
    const CStateRestore oPalette(
        CTheme::fThemeLevel,
        CTheme::bLight,
        CTheme::clrAccent,
        CTheme::clrInk,
        CTheme::clrWhite,
        CTheme::clrMuted,
        CTheme::clrDim,
        CTheme::clrLine,
        CTheme::clrCard,
        CTheme::clrField);

    Theme();

    if (!vPopups.empty() && !bUsed && (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1)) &&
        !vPopups.back().rcBounds.Has(fX, fY))
    {
        int iVisible = (int)vPopups.size();

        while (iVisible > 0 && !vPopups[iVisible - 1].rcBounds.Has(fX, fY))
            --iVisible;

        while ((int)vPopups.size() > iVisible)
        {
            Close();
            FinishClose();
        }

        bUsed = true;
    }

    FinishClose();

    const CMenuCanvas oCanvas("Hexsync", oIO.DisplaySize);

    if (!oCanvas)
        return;

    pDraw = ImGui::GetWindowDrawList();

    if (fIntro < CEntrance::fEnd)
    {
        DrawEntrance();

        return;
    }

    bool bOverMenu = !bHidden && (bLargeWindow || SBox{0, 0, 1000, 766}.Has(fX, fY));

    fnOrigin({});
    bInput = bFocused && !bHidden && !bSearch && vPopups.empty() && !bMoving && (!bOverMenu || sDrag.starts_with("hud/"));
    DrawHud();
    fnOrigin(vAnchor);
    fVisibility = std::min(oVisibility.Update(float(!bHidden), ImGui::GetFrameCount(), fDelta), oReveal.fOpacity);

    if (fVisibility > 0)
    {
        const CDrawPass oOpacity(*pDraw, fVisibility);

        DrawMenu(bFocused && !bHidden && !bMoving && !sDrag.starts_with("hud/"));
    }
}

void CMenu::DrawMenu(bool bFocused)
{
    const bool bLocating = !vPendingPath.empty();

    fLayer = std::min(1.f, fLayer + fDelta * 7);

    SBox rcMain{0, 0, fCanvasWidth, fCanvasHeight};

    Silhouette(rcMain);
    pGraphics->Blur(pDraw, oItems.Pos(0, 0), oItems.Pos(rcMain.fWidth, rcMain.fHeight), 20 * fScale, 1);

    if (bLargeWindow)
    {
        oItems.Fill(rcMain, CColor::Themed(CColor::Rgb(0x16161e, 253), CColor::Rgb(0xe7e7e9, 253)), 20);
        bInput = bFocused && vPopups.empty();

        if (eOverlay == Inspector)
            ItemView(true);
    }
    else
    {
        constexpr SBox rcBody{CMenuMetrics::fRail, 0, 1000 - CMenuMetrics::fRail, 766};

        oItems.Fill(rcMain, CMenuStyle::Frame(), CMenuMetrics::fMainRadius);
        oItems.Fill(rcBody, CMenuStyle::Panel(), CMenuMetrics::fMainRadius);
        oItems.Border(rcBody, CMenuMetrics::fMainRadius, CMenuStyle::CardBorder());
        bInput = bFocused && vPopups.empty() && eOverlay == None && iPage != Extensions;

        bool bGloveNav =
            bFocused && vPopups.empty() && iPage == Inventory && eOverlay == Skins && iSlot == 19 && fX < 212 && fY < 477;
        bool bPageInput = bInput;

        bInput = (bPageInput || bGloveNav) && !bSearch;
        Sidebar();
        fPage = oPages.Advance(iPage, ImGui::GetFrameCount(), fDelta);
        bInput = bPageInput && iPage != Extensions;

        if (iPage == Extensions)
        {
            // The manager is a dark sheet over the themed, blurred navigation.
            pGraphics->Blur(pDraw, oItems.Pos(0, 0), oItems.Pos(rcMain.fWidth, rcMain.fHeight), 20 * fScale, 1);
            oItems.Fill(rcMain, CColor::Rgb(0x0e121c, 150), 20);

            const CStateRestore oColors(
                CTheme::fThemeLevel,
                CTheme::bLight,
                CTheme::clrInk,
                CTheme::clrWhite,
                CTheme::clrMuted,
                CTheme::clrDim,
                CTheme::clrField);

            CTheme::fThemeLevel = 0;
            CTheme::bLight = false;
            CMenuStyle::Current().ApplyTextAndFields();
            bInput = bFocused && !bUsed && vPopups.empty();

            const CDrawPass oOpacity(*pDraw, fPage);

            ExtensionsView();
        }
        else
            Content();

        if (eOverlay != None)
        {
            bool bFull = eOverlay == Inspector || eOverlay == PlayerLarge;
            SBox rcArea = bFull ? rcMain : SBox(213, 0, 787, 766);

            bInput = bFocused && vPopups.empty() && !bUsed;

            float fFactor = 1 - (1 - fLayer) * (1 - fLayer);

            pGraphics
                ->Blur(pDraw, oItems.Pos(rcArea.fX, rcArea.fY), oItems.Pos(rcArea.Right(), rcArea.Bottom()), 19 * fScale, fFactor);
            oItems.Fill(
                rcArea,
                CColor::Alpha(
                    CColor::Themed(CColor::Rgb(0x101018, bFull ? 231 : 180), CColor::Rgb(0xe3e3e6, bFull ? 231 : 180)),
                    fFactor),
                19);
            {
                const CScopedValue oOpacity(fAlpha, fFactor);
                const CItems::CClipScope oClip(oItems, rcArea);

                if (eOverlay == Ambience)
                    WorldView();
                else if (eOverlay == PlayerLarge)
                    PlayerView(true);
                else
                    ItemView(bFull);
            }

            if (!bFull && oItems.Click({0, 0, 212, 766}))
                Back();
        }
    }

    oItems.Border(rcMain, 20, iPage == Extensions ? CColor::Rgb(0x3c3c3c, 60) : CMenuStyle::CardBorder());

    const int iCount = (int)vPopups.size();

    for (iDepth = 0; iDepth < (bLocating ? (int)vPopups.size() : iCount); ++iDepth)
    {
        bInput = bFocused && !bLocating && iDepth == iCount - 1;
        RenderPane(vPopups[iDepth]);
    }

    if (bLocating)
    {
        vPendingPath.clear();
        sPendingReveal.clear();
    }

    FinishClose();

    if (fTime - fClosed < .105f)
    {
        float fFade = 1 - (fTime - fClosed) / .105f;

        fAlpha = .57f * fFade * fFade;

        auto rcBounds = rcClosingBounds.In((1 - fFade) * 4);

        oItems.Shadow(rcBounds, 18, CColor::Rgb(0, 155), 14);
        oItems.Fill(rcBounds, CColor::Themed(CColor::Rgb(0x181820), CColor::Rgb(0xf1f1f1)), 18);
        fAlpha = 1;
    }

    ItemCard();
    oItems.DrawHints();

    if (fNotice > fTime || pConfig->bFailed)
    {
        auto sText = pConfig->bFailed ? "Could not save settings" : sNotice;

        if (pConfig->ReadOnly())
            sText = "Settings unreadable. Original file preserved.";

        float fWidth = oItems.Width(sText, 20) + 42;
        SBox rcArea{500 - fWidth / 2, 706, fWidth, 42};

        oItems.Shadow(rcArea, 16);
        oItems.Panel(rcArea, 16, CColor::Themed(CColor::Rgb(0x20212d), CColor::Rgb(0xf4f4f4)));
        oItems.Text(500, 727, sText, CTheme::clrWhite, 20, .5f);
    }
}
