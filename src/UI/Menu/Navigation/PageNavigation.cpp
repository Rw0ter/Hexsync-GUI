#include "UI/Menu/Menu.h"
#include "imgui_internal.h"

void CMenu::Go(int iInputPage, bool bAnimate)
{
    // A page owns its editors and popup stack. Direct navigation and search
    // jumps must retire them even if there was no outside click.
    FinishEdits();
    bClosing = bFocus = bActive = false;
    fClosed = -1;
    sCapture.clear();

    vPendingPath.clear();
    sPendingReveal.clear();

    bool bResume = iInputPage == Inventory && iPage != Inventory && iGloveTeam >= 0 && iGloveTeam == Team() &&
                   sGlovePreset == pConfig->sPreset && CCatalog::Hands(Model(19));

    if (iPage == Inventory && iInputPage != Inventory && eOverlay == Skins && iSlot == 19)
    {
        iGloveTeam = Team();
        sGlovePreset = pConfig->sPreset;
    }

    if (iInputPage == Inventory)
    {
        iGloveTeam = -1;
        sGlovePreset.clear();
    }

    if (iPage != iInputPage)
    {
        if (iPage == Extensions)
        {
            sExtensionsFilter.clear();
            iExtensionsState = iExtensionsVisibility = 0;
            bFocus = false;
        }

        iLastModel = -1;
        fYaw = fPitch = 0;
    }

    // Search and restored detail views need the destination geometry now.
    // Only ordinary navigation fades the outgoing page before replacing it.
    if (!bAnimate || bResume)
        oPages.Set(iInputPage);
    else if (iPage == Extensions || iInputPage == Extensions)
        oPages.Set(iInputPage, 0);

    fPage = oPages.oOpacity.Value();
    oItems.sNumberKey.clear();
    iHolding = -1;
    iHovered = iCard = -1;
    iHoverSkin = iCardSkin = 0;
    fCardAlpha = fCardDelay = 0;
    iPage = iInputPage;

    pConfig->oUi.EditNumber("page") = iInputPage;
    bExpanded = iInputPage == Players || iInputPage == World;

    if (bExpanded)
        iSub = pConfig->oUi.EditNumber("visual") = iInputPage;

    eOverlay = None;
    bSearch = false;
    sSearch.clear();
    sDrag.clear();

    bUsed = true;

    if (bResume)
    {
        iSlot = 19;
        Show(Skins);
    }
}

void CMenu::Show(ELayer eLayer)
{
    oItems.FinishNumber(false);
    iHolding = -1;
    bInspectCloser = false;

    if (eLayer == Inspector)
        ePrevious = eOverlay;
    else if (eLayer != None)
    {
        sFilter.clear();
        fYaw = fPitch = 0;
        fSwing = fIdle = 0;
        fRest = fTime;

        if (eLayer == Skins)
            fGloveStart = fTime;

        iSort = 0;
        mScroll["skins"] = mMotion["scrollskins"] = 0;
    }

    eOverlay = eLayer;
    fLayer = 0;
    bUsed = true;
}

void CMenu::Back()
{
    vPendingPath.clear();
    sPendingReveal.clear();

    if (!sCapture.empty())
    {
        sCapture.clear();
        bUsed = true;

        return;
    }

    if (!vPopups.empty())
        Close();
    else if (eOverlay != None)
    {
        eOverlay = eOverlay == Inspector ? ePrevious : None;
        fLayer = 0;
        sDrag.clear();
    }
    else if (bSearch)
    {
        bSearch = false;
        sSearch.clear();
    }
    else if (iPage == Extensions)
        Go(Rage, true);

    bUsed = true;
}
