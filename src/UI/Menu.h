#pragma once
#include <cmath>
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
    ImFont *pLogFont = nullptr;
    float fX = 0, fY = 0, fScale = 1, fAlpha = 1, fTime = 0, fDelta = 0;
    ImVec2 Origin{}, MenuOrigin{}, DragOffset{};
    float headerEnd = 684, savedUntil = -1;
    ImVec2 PopupLimit{1000, 766};
    float fVisibility = 0, fIntro = 0;
    void DrawEntrance();
    void PlaceMenu(ImVec2 room, bool focused);
    void DrawMenu(bool focused);
    struct ResultGroup
    {
        Page page;
        string section;
        vector<string> path;
        vector<Setting> fields;
        bool WorldItems() const
        {
            return page == World && section == "WORLD ESP" && !path.empty() &&
                   (path[0] == "Bomb" || path[0] == "Weapons" || path[0] == "Hostages" || path[0] == "Grenades");
        }
        bool GrenadeSections() const { return WorldItems() && path.size() == 1 && path.front() == "Grenades" && fields.size() == 7; }
        float Height() const
        {
            if (path.empty()) return 48.3f * fields.size() - 2;
            return 39.5f * fields.size() + (GrenadeSections() ? 41.5f : WorldItems() ? 16.5f : 0.f);
        }
    };
    struct SearchCache
    {
        string query, weapon;
        int map = -1, team = -1, watermarkItems = -1;
        vector<ResultGroup> groups;
        float height = 0;
    } Results;
    void CollectResults();
    void SearchResults();
    void LocateResult(const ResultGroup &group);
    void LocatePlayerItem(const string &key);
    vector<string> pendingPath;
    bool FollowResult(const Setting &field, Box button);
    void DrawPointer();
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
    void FinishEdits();
    std::map<string, float> Motion, Scroll;
    std::map<string, Setting> Fields;
    std::map<string, int> Active;
    std::map<string, string> Winners;
    // Each multi-select can have both a whole selection and independent item overrides.
    std::map<string, std::map<int, string>> ItemWinners;
    int ApplyItems(const string &key, int selection) const
    {
        if (auto items = ItemWinners.find(key); items != ItemWinners.end())
            for (const auto &[bit, id] : items->second)
                selection = pConfig->Number(id + "value") ? selection | bit : selection & ~bit;
        return selection;
    }
    struct HotkeyHud;
    shared_ptr<HotkeyHud> pHotkeyHud;
    struct FrameReadout
    {
        float fps = 0, low = 0;
        bool unstable = false;
        int lastFrame = -1, count = 0;
        double elapsed = 0;

        void Step(int frame, float seconds, float initialFps, float low1Fps, bool spike)
        {
            if (frame == lastFrame) return;
            if (lastFrame < 0 || frame - 1 != lastFrame || (std::isfinite(seconds) && seconds >= 1))
            {
                count = 0;
                elapsed = 0;
                fps = std::isfinite(initialFps) && initialFps > 0 ? initialFps : 0;
                low = low1Fps;
            }
            lastFrame = frame;
            unstable = spike; // Preserve the sampler's immediate warning and its decay.
            if (!std::isfinite(seconds) || seconds <= 0 || seconds >= 1) return;
            ++count;
            elapsed += seconds;
            // Publish both numbers together. Count frames over real time, including slow frames.
            if (elapsed < 1.0 - 1e-7) return;
            fps = float(count / elapsed);
            low = low1Fps;
            count = 0;
            elapsed = 0;
        }
    } frameReadout;
    CValues MapCopy;
    string sMapSource;
    void Discard(const string &id);
    bool PreviewHotkey() const
    {
        auto demo = pConfig->Numbers.find("preview/min-damage");
        if (!Active.empty() || demo == pConfig->Numbers.end() || !demo->second) return false;
        for (const auto &[id, target] : pConfig->Text)
        {
            if (!id.starts_with('@') || !id.ends_with('/') || target.empty()) continue;
            auto it = pConfig->Numbers.find(id + "key");
            if (it != pConfig->Numbers.end() && it->second >= ImGuiKey_NamedKey_BEGIN && it->second < ImGuiKey_NamedKey_END)
                return false;
        }
        return true;
    }
    void ReleaseKeys();
    void ResetTarget(const string &key, int item = 0);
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
    void WeaponHeader(float x);
    void WeaponPane(Popup &p);
    void FinishWeaponRename(Popup &p, bool cancel);
    void FinishRename(Popup &p, bool cancel);
    float ConfigHeight(const Popup &p) const;
    void Go(int page);
    void Show(Layer layer);
    void Back();
    void Open(Popup popup);
    void FitPopup(Popup &popup, bool opening = false);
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
    int WatermarkLayoutMask();
    static bool WatermarkRowVisible(const Setting &row, int items);
    void UpdateWatermarkPane(Popup &popup);

    void PaneRows(Popup &popup);
    void SoundPanel(Popup &popup);

    void PresetPane(Popup &popup);
    void HotkeyPane(Popup &popup);
    void SizeHotkeyContext(Popup &popup);
    void RightClick(Box r, const Setting &field);
    void Hotkeys();
    void Indicators();
    void WindowsPreview(float z);
    Box DrawWatermark(float z);
    void DrawIndicators(float z);
    Box HudPosition(const string &id, Box bounds);
    void HudPanel(Box bounds, float radius, Color background, float opacity = 1.f);
    // Both floating list headers have the same tinted surface and a fine inner rim.
    void HudTitle(Box box, float radius, Color tint, float opacity)
    {
        HudPanel(box, radius, tint, .95f * opacity);
        const float coverage = opacity * (tint >> 24) / 255.f;
        if (coverage > 0) Items.Border(box, radius, Alpha(Rgb(0, 46), coverage));
    }

    string Prefix();
    void BindEditor(Setting field, string key);
    void ForgetKeys();
    void Updates();

  public:
    static shared_ptr<CMenu> Mark();
    void Init(shared_ptr<CGraphics> graphics);
    void ExitPreview()
    {
        FinishEdits();
        sCapture.clear();
        sDrag.clear();
        Overlay = Previous;
        fLayer = 0;
    }
    int UiValue(const string &key, int initial = 0) const
    {
        auto it = Active.find(key);
        return ApplyItems(key, it == Active.end() ? pConfig->Ui.N(key, initial) : it->second);
    }
    float Scale(float dpi) const;
    void Render(float scale, bool focused);
    bool bHidden = false;
};
