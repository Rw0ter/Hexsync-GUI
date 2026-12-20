#pragma once

#include <cmath>
#include "UI/Controls/Items.h"
#include "UI/Theme/Metrics.h"
#include "UI/Motion/Entrance.h"
#include "Render/Resources/BrandFonts.h"

class CWatermarkSampler;

class CMenu
{
    friend class CItems;

    CItems oItems{*this};
    shared_ptr<CConfig> pConfig;
    shared_ptr<CWatermarkSampler> pWatermarkSampler;

    [[nodiscard]] CBindingStore HotkeyBindings() const noexcept
    {
        return CBindingStore(*pConfig);
    }

    static constexpr float fPresetPitch = 52.5f;

    // Renderer resources live for the lifetime of the session.
    shared_ptr<CCatalog> pCatalog;
    shared_ptr<CGraphics> pGraphics;
    ImDrawList *pDraw = nullptr;
    ImFont *pFont = nullptr, *pMedium = nullptr, *pBold = nullptr, *pIcons = nullptr;
    ImFont *pLogFont = nullptr;
    SBrandFonts oBrand;

    float fX = 0, fY = 0, fScale = 1, fAlpha = 1, fTime = 0, fDelta = 0;
    ImVec2 vOrigin{}, vMenuOrigin{}, vDragOffset{};
    int iPreviousMenuScale = -1;
    float fHeaderEnd = 684, fSavedUntil = -1;
    ImVec2 vPopupLimit{1000, 766};

    float fVisibility = 1, fIntro = 0;
    CTween oVisibility{1};

    struct SPageTransition
    {
        int iCurrent = 0;
        CTween oOpacity{1};

        void Set(int iPage, float fInitial = 1)
        {
            iCurrent = iPage;
            oOpacity = CTween(fInitial);
        }

        float Advance(int iRequested, int iFrame, float fDelta)
        {
            // Keep the old page until it is transparent. Retargeting in
            // mid-fade never draws two pages or discards the visible alpha.
            const float fShown = oOpacity.Update(float(iCurrent == iRequested), iFrame, fDelta, .15f);

            if (fShown == 0)
                iCurrent = iRequested;

            return fShown;
        }
    } oPages;

    void DrawToastPlate(SBox rcArea, const CEntrance::SFrame &oFrame);
    void DrawEntrance();
    void PlaceMenu(ImVec2 vRoom, bool bFocused);
    void DrawMenu(bool bFocused);

    // Search results and the path to the control selected by the user.
    struct SResultGroup
    {
        EPage ePage;
        string sSection;
        vector<string> vPath;
        vector<SSetting> vFields;

        bool WorldItems() const
        {
            return ePage == World && sSection == "WORLD ESP" && !vPath.empty() &&
                   (vPath[0] == "Bomb" || vPath[0] == "Weapons" || vPath[0] == "Hostages" || vPath[0] == "Grenades");
        }

        bool GrenadeSections() const
        {
            return WorldItems() && vPath.size() == 1 && vPath.front() == "Grenades" && vFields.size() == 8;
        }

        float Height() const
        {
            if (vPath.empty())
                return 48.3f * vFields.size() - 2;

            return 39.5f * vFields.size() + (GrenadeSections() ? 41.5f : WorldItems() ? 16.5f : 0.f);
        }
    };

    struct SSearchCache
    {
        string sQuery, sWeapon;
        int iMap = -1, iTeam = -1, iWatermarkItems = -1;
        vector<SResultGroup> vGroups;
        float fHeight = 0;
    } oResults;

    void CollectResults();
    void SearchResults(SBox rcPane);
    void LocateResult(const SResultGroup &oGroup);
    void LocatePlayerItem(const string &sKey);

    vector<string> vPendingPath;
    string sPendingReveal;

    bool FollowResult(const SSetting &oField, SBox rcButton);

    // Input, navigation and transient text for the current frame.
    bool bInput = false, bUsed = false, bSearch = false, bFocus = false, bClosing = false, bExpanded = false;
    bool bActive = false, bMoving = false;
    float fNav = 0, fPage = 0, fLayer = 0, fNotice = 0, fSearch = 0;
    string sDrag, sSearch, sNotice, sHint, sCapture, sEdit;
    SBox rcHintBox, rcHintRegion, rcGuideBox, rcGuideRegion;

    // Inventory hover and drag state.
    int iHovered = -1, iHoverSkin = 0, iHolding = -1, iHeldTeam = -1;
    int iCard = -1, iCardSkin = 0;
    float fCardDelay = 0, fCardAlpha = 0;

    void ItemCard();
    const string &ItemName(int iIndex);

    struct SItemList
    {
        int iModel = -1, iTeam = -1, iSort = -1;
        bool bAgents = false;
        string sFilter;
        vector<int> vOrder;
    } oListing;

    const vector<int> &ItemOrder(int iModel, bool bAgents);

    // Page, overlay and popup stack.
    int iPage = 0, iSub = 2, iDepth = 0, iSlot = 0, iSticker = 0, iSort = 0;
    ELayer eOverlay = None, ePrevious = None;
    vector<SPopup> vPopups;
    SBox rcClosingBounds;
    CItems::EWindow eClosingStyle = CItems::EWindow::Popup;
    float fClosed = -1;

    void FinishClose();
    void FinishEdits();

    // Transient values are discarded on a profile change.
    std::map<string, float> mMotion, mScroll;
    std::map<string, SSetting> mFields;

    std::map<string, int> mActive;
    std::map<string, string> mWinners;
    // Each multi-select can have both a whole selection and independent item overrides.
    std::map<string, std::map<int, string>> mItemWinners;

    int ApplyItems(const string &sKey, int iSelection) const
    {
        if (auto itItems = mItemWinners.find(sKey); itItems != mItemWinners.end())
            for (const auto &[iBit, sId] : itItems->second)
                iSelection = pConfig->Number(sId + "value") ? iSelection | iBit : iSelection & ~iBit;

        return iSelection;
    }

    struct SHotkeyHud;
    shared_ptr<SHotkeyHud> pHotkeyHud;

    struct SIndicatorHud;
    shared_ptr<SIndicatorHud> pIndicatorHud;
    struct SSpectatorHud;
    shared_ptr<SSpectatorHud> pSpectatorHud;

    struct SFrameReadout
    {
        float fFps = 0, fLow = 0;
        bool bUnstable = false;
        int iLastFrame = -1, iCount = 0;
        double dElapsed = 0;

        void Step(int iFrame, float fSeconds, float fInitialFps, float fLow1Fps, bool bSpike)
        {
            if (iFrame == iLastFrame)
                return;

            if (iLastFrame < 0 || iFrame - 1 != iLastFrame || (std::isfinite(fSeconds) && fSeconds >= 1))
            {
                iCount = 0;
                dElapsed = 0;
                fFps = std::isfinite(fInitialFps) && fInitialFps > 0 ? fInitialFps : 0;
                fLow = fLow1Fps;
            }

            iLastFrame = iFrame;
            bUnstable = bSpike; // Preserve the sampler's immediate warning and its decay.

            if (!std::isfinite(fSeconds) || fSeconds <= 0 || fSeconds >= 1)
                return;

            ++iCount;
            dElapsed += fSeconds;

            // Publish both numbers together. Count frames over real time, including slow frames.
            if (dElapsed < 1.0 - 1e-7)
                return;

            fFps = float(iCount / dElapsed);
            fLow = fLow1Fps;
            iCount = 0;
            dElapsed = 0;
        }
    } oFrameReadout;

    CValues oMapCopy;
    string sMapSource;

    void Discard(const string &sId);

    bool PreviewHotkey() const
    {
        auto itDemo = pConfig->mNumbers.find("preview/min-damage");

        if (!mActive.empty() || itDemo == pConfig->mNumbers.end() || !itDemo->second)
            return false;

        for (const auto &[sId, sTarget] : pConfig->mText)
        {
            if (!sId.starts_with('@') || !sId.ends_with('/') || sTarget.empty())
                continue;

            auto itEntry = pConfig->mNumbers.find(sId + "key");

            if (itEntry != pConfig->mNumbers.end() && itEntry->second >= ImGuiKey_NamedKey_BEGIN &&
                itEntry->second < ImGuiKey_NamedKey_END)
                return false;
        }

        return true;
    }

    void ReleaseKeys();
    void ResetTarget(const string &sKey, int iItem = 0);

    std::uint64_t uActiveRevision = 0;
    std::set<int> setWaitForRelease;

    void ResetProfileState();

    string sFilter;
    string sHintBody, sGuideTitle;

    // Model preview and animation state.
    float fAgentStart = 0;
    float fGloveStart = 0;
    int iGloveTeam = -1;
    string sGlovePreset;
    float fYaw = 0, fPitch = 0, fSwing = 0, fRest = 0, fIdle = 0;
    int iLastModel = -1;

    void Avatar(float fPositionX, float fPositionY, float fRadius);
    void Artwork(const string &sKey, SBox rcArea);

    void Toast(string sMessage);
    void Sidebar();

    string sExtensionsFilter;
    int iExtensionsState = 0, iExtensionsVisibility = 0;

    void ExtensionsView();
    void Theme();

    static constexpr SBox rcProfileBox{207, 454.75f, 287, 553};
    void ProfilePane(SPopup &oPopup);

    float fCanvasWidth = 1000, fCanvasHeight = 766;
    bool bLargeWindow = false, bInspectCloser = false;

    void Header();
    void WeaponHeader(float fPositionX);
    void WeaponPane(SPopup &oPopup);
    void FinishWeaponRename(SPopup &oPopup, bool bCancel);

    void FinishRename(SPopup &oPopup, bool bCancel);
    float ConfigHeight(const SPopup &oPopup) const;

    void Go(int iInputPage, bool bAnimate = false);
    void Show(ELayer eLayer);
    void Back();

    void Open(SPopup oPopup);
    void FitPopup(SPopup &oPopup, bool bOpening = false);
    void Close();
    static CItems::EWindow PaneStyle(const SPopup &oPopup);
    void PaneBackground(SBox rcBounds, CItems::EWindow eStyle);
    void RenderPane(SPopup &oPopup);

    void Content();
    void PageGrid();
    void PlayerView(bool bLarge);
    void EspPane(SPopup &oPopup);

    void WorldView();

    void Loadout();
    void ItemView(bool bLarge);
    void ItemPane(SPopup &oPopup);
    void ItemOptions(SPopup &oPopup);
    Color ItemColor(int iId, int iSkin, int iChannel);

    void DrawModel(SBox rcArea, int iModel, int iSkin, const string &sPrefix, bool bInteractive = true);
    void Stamps(float fPositionX, float fPositionY, const string &sPrefix);

    vector<int> ModelOptions(int iInputSlot);
    string SlotKey();
    string ItemKey(int iModel);
    int Team();
    int Model(int iInputSlot);
    int &Skin(int iModel);

    void Submenu(SSetting oValue, SBox rcArea);
    int WatermarkLayoutMask();
    static bool WatermarkRowVisible(const SSetting &oRow, int iItems);
    void UpdateOptionsPane(SPopup &oPopup);

    void PaneRows(SPopup &oPopup);
    void SoundPanel(SPopup &oPopup);

    void PresetPane(SPopup &oPopup);

    void HotkeyPane(SPopup &oPopup);
    void SizeHotkeyContext(SPopup &oPopup);
    void RightClick(SBox rcArea, const SSetting &oField);
    static string HotkeyName(int iCode);
    void UpdateHotkeys(bool bReadInput = true);

    void DrawHud();
    void DrawHotkeys(float fHudScale);
    void DrawEventLogs(float fHudScale, SBox rcWatermark);
    SBox DrawWatermark(float fHudScale);
    void DrawIndicators(float fHudScale);
    void DrawSpectators(float fHudScale);

    SBox HudPosition(const string &sId, SBox rcBounds);

    enum class EHudHeading
    {
        Hotkeys,
        RightHotkeys,
        Spectators
    };

    void HudTitle(
        SBox rcBox, EHudHeading eHeading, float fUnit, Color clrMarker, float fRadius, Color clrTint, float fOpacity = 1.f);

    string Prefix();
    void BindEditor(SSetting oField, string sKey);
    void ForgetKeys();
    void Updates();

  public:
    // Only the legacy default menu has a catalog before Init. A session
    // borrows the renderer's catalog and never touches the default objects.
    explicit CMenu(shared_ptr<CConfig> pSettings = {})
        : pConfig(pSettings ? pSettings : CConfig::Mark()), pCatalog(pSettings ? nullptr : CCatalog::Mark())
    {
    }

    CMenu(const CMenu &) = delete;
    CMenu &operator=(const CMenu &) = delete;
    CMenu(CMenu &&) = delete;
    CMenu &operator=(CMenu &&) = delete;

    // Compatibility only. This returns the historical default, never a session's menu.
    [[nodiscard]] static shared_ptr<CMenu> Mark();

    [[nodiscard]] CItems &Controls() noexcept
    {
        return oItems;
    }

    void Init(shared_ptr<CGraphics> pInputGraphics);

    void ExitPreview()
    {
        FinishEdits();
        sCapture.clear();
        sDrag.clear();
        eOverlay = ePrevious;
        fLayer = 0;
    }

    [[nodiscard]] int Effective(const string &sKey, int iInitial = 0) const;
    float Scale(float fDpi) const;
    void Render(float fInputScale, bool bFocused);

    void SetWatermarkSampler(shared_ptr<CWatermarkSampler> pSource) noexcept
    {
        pWatermarkSampler = std::move(pSource);
    }

    struct SSpectator
    {
        string sName, sAvatar;
        Color clrLine = CColor::Rgb(0xe6e6e6, 220);
    };

    // Optional display data belongs to this UI session, never to a saved preset.
    void SetSpectators(vector<SSpectator> vEntries);

    bool bHidden = false;
};
