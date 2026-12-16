#pragma once
#include "UI/Controls/Items.h"
class CMenu : public std::enable_shared_from_this<CMenu>
{
    friend class CItems;
    CItems Items{*this};
    shared_ptr<CConfig> pConfig = CConfig::Mark();
    shared_ptr<CCatalog> pCatalog = CCatalog::Mark();
    shared_ptr<CGraphics> pGraphics;
    ImDrawList *pDraw = nullptr;
    ImFont *pFont = nullptr, *pBold = nullptr, *pIcons = nullptr;
    float fX = 0, fY = 0, fScale = 1, fMargin = 20, fAlpha = 1, fTime = 0, fDelta = 0;
    bool bInput = false, bUsed = false, bSearch = false, bFocus = false, bClosing = false, bExpanded = false;
    bool bActive = false, bMoving = false;
    float fNav = 0, fPage = 0, fLayer = 0, fNotice = 0, fSearch = 0;
    string sDrag, sSearch, sNotice, sHint, sCapture, sEdit;
    Box HintBox, HintRegion, GuideBox, GuideRegion;
    int iHovered = -1, iHoverSkin = 0, iHolding = -1, iHeldTeam = -1;
    int iCard = -1, iCardSkin = 0;
    float fCardDelay = 0, fCardAlpha = 0;
    void ItemCard();
    static const string &ItemName(int index);
    struct ItemList
    {
        int iModel = -1, iTeam = -1, iSort = -1;
        bool bAgents = false;
        string sFilter;
        vector<int> Order;
    } Listing;
    const vector<int> &ItemOrder(int model, bool agents);
    int ReadValue(const string &key) const;
    int iPage = 0, iSub = 2, iDepth = 0, iSlot = 0, iSticker = 0, iSort = 0;
    Layer Overlay = None, Previous = None;
    vector<Popup> Stack;
    Box ClosingBounds;
    float fClosed = -1;
    void FinishClose();
    std::map<string, float> Motion, Scroll;
    std::map<string, Setting> Fields;
    std::map<string, int> Active;
    std::map<string, string> Winners;
    CValues MapCopy;
    string sMapSource;
    void Discard(const string &id);
    void CancelBlank();
    void ReleaseKeys();
    void ResetTarget(const string &key);
    int Effective(const string &key, int initial = 0);
    std::set<string> Toggled;
    string sFilter;
    string sHintBody, sGuideTitle;

    float fAgentStart = 0;
    float fGloveStart = 0;
    int iGloveTeam = -1;
    string sGlovePreset;
    float fYaw = 0, fPitch = 0, fSwing = 0, fRest = 0, fIdle = 0;
    int iLastModel = -1;

    void Avatar(float x, float y, float radius);
    void Artwork(const string &key, Box area);

    void Toast(string message);
    void Sidebar();
    void Theme();
    void ProfilePane(Popup &popup);
    void Silhouette(Box r);
    float fCanvasWidth = 1000, fCanvasHeight = 766;
    bool bLargeWindow = false, bInspectCloser = false;

    void Header();
    void Go(int page);
    void Show(Layer layer);
    void Back();
    void Open(Popup popup);
    void Close();
    void RenderPane(Popup &popup);

    void Content();
    void PageGrid();
    void PlayerView(bool large);
    void EspPane(Popup &p);

    void WorldView();
    void Loadout();
    void ItemView(bool large);
    void ItemPane(Popup &popup);
    void ItemOptions(Popup &popup);
    Color ItemColor(int id, int skin, int channel);
    void DrawModel(Box r, int model, int skin, const string &prefix, bool interactive = true);
    void Stamps(float x, float y, const string &prefix);
    vector<int> ModelOptions(int slot);
    string SlotKey();
    string ItemKey(int model);
    int Team();
    int Model(int slot);
    int &Skin(int model);

    void Submenu(Setting value, Box r);

    void PaneRows(Popup &popup);
    void SoundPanel(Popup &popup);

    void PresetPane(Popup &popup);
    void HotkeyPane(Popup &popup);
    void RightClick(Box r, const Setting &field);
    void Hotkeys();
    void Indicators();
    void WindowsPreview(float z);

    string Prefix();
    void BindEditor(Setting field, string key);
    void ForgetKeys();
    void Updates();

  public:
    static shared_ptr<CMenu> Mark();
    std::unique_ptr<ImDrawList> ItemDraw;
    ImVec2 CardSize{};
    RECT CardPosition(POINT origin, RECT monitor) const;
    ImVec2 PopupLimit{1000, 766};
    vector<RECT> PopupRegion() const;
    void Init(shared_ptr<CGraphics> graphics);
    void SetInspectorOpen(bool open) { bLargeWindow = open; }
    void ExitPreview()
    {
        CancelBlank();
        Stack.clear();
        sCapture.clear();
        sDrag.clear();
        Overlay = Previous;
        fLayer = 0;
    }
    int UiValue(const string &key, int initial = 0) const
    {
        auto it = Active.find(key);
        return it == Active.end() ? pConfig->Ui.N(key, initial) : it->second;
    }
    float Scale(float dpi) const;
    void Render(float scale, bool focused, float progress = -1);
    bool bHidden = false, bQuit = false, bMinimize = false;
    bool CanMove(int x, int y) const;
    Layer CurrentLayer() const { return Overlay; }
};
