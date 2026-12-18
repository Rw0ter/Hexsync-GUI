#include "UI/Menu.h"
#include "UI/Entrance.h"
#include "UI/Language.h"
#include "imgui_internal.h"
namespace Ui = ImGui;
shared_ptr<CMenu> CMenu::Mark()
{
    static auto p = std::make_shared<CMenu>();
    return p;
}
void CMenu::Init(shared_ptr<CGraphics> g)
{
    pGraphics = g;
    LoadFonts(pFont, pBold, pIcons);
    auto &ui = pConfig->Ui;
    iPage = clamp(ui.N("page"), 0, 6);
    iSub = clamp(ui.N("visual", World), 2, 3);
    bExpanded = iPage == Players || iPage == World;
    Stack.reserve(16);
    fNav = bExpanded ? 1.f : 0.f;
}
void CMenu::Toast(string text)
{
    sNotice = text;
    fNotice = fTime + 1.8f;
}
void CMenu::Go(int page)
{
    pendingPath.clear();
    Items.FinishNumber(false);
    bool resume = page == Inventory && iPage != Inventory && iGloveTeam >= 0 && iGloveTeam == Team() && sGlovePreset == pConfig->sPreset &&
                  CCatalog::Hands(Model(19));
    if (iPage == Inventory && page != Inventory && Overlay == Skins && iSlot == 19)
    {
        iGloveTeam = Team();
        sGlovePreset = pConfig->sPreset;
    }
    if (page == Inventory)
    {
        iGloveTeam = -1;
        sGlovePreset.clear();
    }
    if (iPage != page)
    {
        iLastModel = -1;
        fPage = 0;
        fYaw = fPitch = 0;
    }
    Items.sNumberKey.clear();
    iHolding = -1;
    iHovered = iCard = -1;
    iHoverSkin = iCardSkin = 0;
    fCardAlpha = fCardDelay = 0;
    iPage = page;
    pConfig->Ui.N("page") = page;
    bExpanded = page == Players || page == World;
    if (bExpanded) iSub = pConfig->Ui.N("visual") = page;
    Overlay = None;
    bSearch = false;
    sSearch.clear();
    sDrag.clear();
    bUsed = true;
    if (resume)
    {
        iSlot = 19;
        Show(Skins);
    }
}
void CMenu::Show(Layer layer)
{
    Items.FinishNumber(false);
    iHolding = -1;
    bInspectCloser = false;
    if (layer == Inspector)
        Previous = Overlay;
    else if (layer != None)
    {
        sFilter.clear();
        fYaw = fPitch = 0;
        fSwing = fIdle = 0;
        fRest = fTime;
        if (layer == Skins) fGloveStart = fTime;
        iSort = 0;
        Scroll["skins"] = Motion["scrollskins"] = 0;
    }
    Overlay = layer;
    fLayer = 0;
    bUsed = true;
}
void CMenu::Back()
{
    pendingPath.clear();
    if (!sCapture.empty())
    {
        sCapture.clear();
        bUsed = true;
        return;
    }
    if (!Stack.empty())
        Close();
    else if (Overlay != None)
    {
        Overlay = Overlay == Inspector ? Previous : None;
        fLayer = 0;
        sDrag.clear();
    }
    else if (bSearch)
    {
        bSearch = false;
        sSearch.clear();
    }
    bUsed = true;
}
void CMenu::Open(Popup p)
{
    if (Stack.size() >= 14) return;
    auto &r = p.Bounds;
    r.w = std::min(990.f, r.w);
    if (p.Type == Bindings) Scroll["allkeys"] = Motion["scrollallkeys"] = 0;
    if (p.Type == Colors)
    {
        if (p.sTitle == "Log Events") p.iIndex = clamp(pConfig->Ui.N("LogTab"), 0, 4);
        p.fContent = r.h;
        Scroll["palette/" + p.sKey] = Motion["scrollpalette/" + p.sKey] = 0;
    }
    FitPopup(p, true);
    p.fStart = fTime;
    Stack.push_back(std::move(p));
    sCapture.clear();
    sDrag.clear();
    bUsed = true;
}
void CMenu::FitPopup(Popup &p, bool opening)
{
    auto &r = p.Bounds;
    const float margin = p.Type == Profile ? 4.f : 7.f;
    float left = margin - Origin.x, top = margin - Origin.y;
    float right = PopupLimit.x - margin, bottom = PopupLimit.y - margin;
    if (p.Type == Bindings)
    {
        // The hotkey overview is centered in the client, independently of the main menu.
        r.w = std::min(1024.f, right - left);
        r.h = std::min(std::max(154.f, p.fContent), bottom - top - 52);
        r.x = roundf((left + right - r.w) * .5f);
        r.y = roundf((top + bottom - r.h) * .5f);
        return;
    }
    r.h = std::min(r.h, bottom - top);
    // A binding editor belongs to the clicked row even if the client is resized.
    if (p.Type == Bind && p.fContent > 0)
    {
        for (auto &parent : Stack)
        {
            if (&parent == &p) break;
            if (parent.Type != Context || parent.sKey != p.Value.sKey) continue;
            const auto &b = parent.Bounds;
            const float edge = p.iIndex > 0 ? b.x + p.iIndex : b.Right();
            r.x = edge + r.w <= right ? edge : b.x - r.w;
            r.y = b.y + p.fContent - 58;
        }
    }
    else if (opening && !Stack.empty() && r.Right() > right)
    {
        auto parent = Stack.back().Bounds;
        if (parent.x - r.w > left && r.x > parent.Mid()) r.x = parent.x + 8 - r.w;
    }
    r.x = clamp(r.x, left, std::max(left, right - r.w));
    r.y = clamp(r.y, top, std::max(top, bottom - r.h));
}
void CMenu::FinishClose()
{
    if (!bClosing) return;
    if (!Stack.empty())
    {
        auto &last = Stack.back();
        FinishRename(last, Ui::IsKeyPressed(ImGuiKey_Escape, false));
        ClosingBounds = last.Bounds;
        fClosed = fTime;
        Stack.pop_back();
    }
    bClosing = false;
}
void CMenu::FinishEdits()
{
    // A hidden or closed editor gets no further ImGui deactivation event.
    Items.FinishNumber(false);
    for (auto &p : Stack)
        FinishRename(p, false);
    Stack.clear();
}
void CMenu::Close()
{
    bClosing = true;
    bUsed = true;
    sCapture.clear();
    sDrag.clear();
}
float CMenu::Scale(float dpi) const
{
    int scale = clamp(UiValue("$Menu Scale", 3), 0, 6);
    return scale ? (scale + 2) * .2f : dpi / 96.f;
}
void CMenu::Theme()
{
    auto controls = CItems::Mark();
    Light = UiValue("$Light") != 0;
    ThemeLevel = controls->Animate("theme", float(Light), 22, float(Light));
    const auto next = ImGui::ColorConvertU32ToFloat4(UiValue("$Accent", Rgb(0x96a4ff)));
    // Interpolate from the currently visible channels so switching presets mid-fade stays continuous.
    auto channel = [&](const char *name, float value) { return controls->Animate(name, value, 21, value); };
    Accent = ImGui::ColorConvertFloat4ToU32({channel("accent/r", next.x), channel("accent/g", next.y),
                                            channel("accent/b", next.z), channel("accent/a", next.w)});
    Ink = Themed(Rgb(0xd4d4d9), Rgb(0x28282a));
    White = Themed(Rgb(0xf4f5f9), Rgb(0x111113));
    Muted = Themed(Rgb(0x898b94), Rgb(0x616165));
    Dim = Themed(Rgb(0x60626e), Rgb(0x747479));
    Line = Themed(Rgb(0xffffff, 12), Rgb(0, 24));
    Card = Themed(Rgb(0x16171e, 181), Rgb(0xf1f1f1, 142));
    Field = Themed(Rgb(0x20212c, 177), Rgb(0xcfcfd1, 175));
}
void CMenu::Silhouette(Box r)
{
    auto controls = CItems::Mark();
    constexpr int count = 52;
    auto point = [&](int i, float expansion) {
        int corner = i / 13;
        float angle = 3.14159265f + (corner + (i % 13) / 12.f) * 1.57079633f;
        float cx = corner == 0 || corner == 3 ? r.x + 20 : r.Right() - 20;
        float cy = corner < 2 ? r.y + 20 : r.Bottom() - 20;
        return controls->Pos(cx + (20 + expansion) * cosf(angle), cy + (20 + expansion) * sinf(angle));
    };
    const float strength = std::lerp(.29f, .16f, ThemeLevel);
    auto opacity = [strength](float d) { return int(255 * strength * std::erfc((d - 3.5f) / 7.5f)); };
    auto uv = Ui::GetFontTexUvWhitePixel();
    for (int j = 0; j < 20; ++j)
    {
        pDraw->PrimReserve(6 * count, 2 * count);
        auto base = pDraw->_VtxCurrentIdx;
        for (int i = 0; i < count; i++)
        {
            auto a = base + i * 2, b = base + ((i + 1) % count) * 2;
            for (auto k : {a, a + 1, b + 1, a, b + 1, b})
                pDraw->PrimWriteIdx(ImDrawIdx(k));
            pDraw->PrimWriteVtx(point(i, j), uv, Rgb(0, opacity(float(j))));
            pDraw->PrimWriteVtx(point(i, j + 1), uv, Rgb(0, opacity(float(j + 1))));
        }
    }
}
void CMenu::RenderPane(Popup &p)
{
    auto controls = CItems::Mark();
    if (p.Type == Context)
    {
        SizeHotkeyContext(p);
        FitPopup(p);
    }
    if (p.Type == Bind && p.fContent > 0) FitPopup(p);
    if (p.Type == Options && p.sTitle == "Watermark")
    {
        UpdateWatermarkPane(p);
        FitPopup(p);
    }
    auto b = p.Bounds;
    if (p.Type == Presets)
    {
        p.Bounds.h = ConfigHeight(p);
        FitPopup(p);
        b = p.Bounds;
    }
    float k = clamp((fTime - p.fStart) * 8, 0.f, 1.f);
    k = 1 - (1 - k) * (1 - k);
    fAlpha = k;
    float radius = p.Type == List || p.Type == PickModel || p.Type == Colors || p.Type == EspItems ? 17.f : 18.f;
    if (p.Type == List || p.Type == PickModel)
    {
        float inset = std::max(0.f, b.h - 32) * .5f * (1 - k);
        b.y += inset;
        b.h -= inset * 2;
    }
    controls->Shadow(b, radius, Rgb(0, 155), 14);
    pGraphics->Blur(pDraw, controls->Pos(b.x, b.y), controls->Pos(b.Right(), b.Bottom()), radius * fScale, k);
    Color top = Themed(Rgb(0x0e1017, 221), Rgb(0xf1f1f1, 230));
    Color bottom = Themed(Rgb(0x15151d, 225), Rgb(0xf5f5f6, 222));
    if (p.Type == Context || p.Type == Bind)
        top = bottom = Themed(Rgb(0x12121a, 225), Rgb(0xf4f4f6, 227));
    if (p.Type == Bindings)
        top = bottom = Themed(Rgb(0x050810, 235), Rgb(0xf4f4f6, 235));
    controls->Gradient(b, top, bottom, radius, true);
    controls->Border(b, radius);
    controls->Clip(b);
    Ui::PushID(iDepth);
    switch (p.Type)
    {
    case Weapons:
        WeaponPane(p);
        break;
    case List:
        controls->ChoicesPane(p);
        break;
    case Options:
        if (p.sTitle == "Options")
            ItemOptions(p);
        else
            PaneRows(p);
        break;
    case Favorites:
        controls->FavoritesPane(p);
        break;
    case EspItems:
        EspPane(p);
        break;
    case Colors:
        if (p.fContent > b.h)
        {
            p.Bounds.y -= controls->Scroller("palette/" + p.sKey, b, p.fContent);
            p.Bounds.h = p.fContent;
            controls->Palette(p);
            p.Bounds = b;
        }
        else
            controls->Palette(p);
        break;
    case Context:
    case Bind:
    case Bindings:
        HotkeyPane(p);
        break;
    case Sticker:
    case PickModel:
        ItemPane(p);
        break;
    default:
        PresetPane(p);
        break;
    }
    Ui::PopID();
    controls->EndClip();
    fAlpha = 1;
}
void CMenu::PlaceMenu(ImVec2 room, bool focused)
{
    auto &u = pConfig->Ui;
    float dx = room.x - 1000, dy = room.y - 766;
    int &x = u.N("menu/x", 5000), &y = u.N("menu/y", 5000);
    MenuOrigin = {dx * clamp(x, 0, 10000) / 10000.f, dy * clamp(y, 0, 10000) / 10000.f};
    if (!focused || !Ui::IsMouseDown(0) || bHidden || Overlay != None) bMoving = false;
    const auto &io = Ui::GetIO();
    ImVec2 mouse{io.MousePos.x / fScale, io.MousePos.y / fScale};
    if (focused && !bHidden && !bUsed && Overlay == None && !bSearch && Stack.empty() && Ui::IsMouseClicked(0) && sDrag.empty())
    {
        float a = mouse.x - MenuOrigin.x, b = mouse.y - MenuOrigin.y;
        if (a >= 0 && a < 1000 && b >= 0 && b < 69 && (a < 214 || b < 14 || b > 56 || (a > headerEnd && a < 939)))
        {
            bMoving = true;
            DragOffset = {a, b};
        }
    }
    if (bMoving)
    {
        MenuOrigin = {clamp(mouse.x - DragOffset.x, 0.f, dx), clamp(mouse.y - DragOffset.y, 0.f, dy)};
        x = int(roundf(MenuOrigin.x * 10000 / dx));
        y = int(roundf(MenuOrigin.y * 10000 / dy));
        bUsed = true;
    }
    MenuOrigin.x = roundf(MenuOrigin.x * fScale) / fScale;
    MenuOrigin.y = roundf(MenuOrigin.y * fScale) / fScale;
}
void CMenu::Render(float scale, bool focused)
{
    CItems::Scope scope(*this);
    auto controls = CItems::Mark();
    auto &io = Ui::GetIO();
    fDelta = std::min(.1f, io.DeltaTime);
    fTime += fDelta;
    fScale = scale;
    ImVec2 room{io.DisplaySize.x / scale, io.DisplaySize.y / scale};
    bUsed = false;
    if (!Ui::IsMouseDown(0)) sDrag.clear();
    bLargeWindow = Overlay == Inspector;
    const bool starting = fIntro < Entrance::End;
    bool skip = starting && focused &&
                (Ui::IsKeyPressed(ImGuiKey_Insert, false) || Ui::IsKeyPressed(ImGuiKey_Delete, false) ||
                 Ui::IsKeyPressed(ImGuiKey_Escape, false) || Ui::IsMouseClicked(0));
    if (starting) fIntro = skip ? Entrance::End : fIntro + io.DeltaTime;
    if (starting) bUsed = true;
    PlaceMenu(room, focused && !starting);
    auto setOrigin = [&](ImVec2 point) {
        Origin = point;
        fX = io.MousePos.x / scale - point.x;
        fY = io.MousePos.y / scale - point.y;
        PopupLimit = {room.x - point.x, room.y - point.y};
    };
    ImVec2 anchor = bLargeWindow ? ImVec2(16, 16) : MenuOrigin;
    setOrigin(anchor);
    for (auto &p : Stack)
        FitPopup(p);
    sHint.clear();
    sHintBody.clear();
    sGuideTitle.clear();
    Items.bBarHint = false;
    Items.measuredHint = {};
    HintRegion = {};
    GuideRegion = {};
    iHovered = -1;
    if (iPage != Inventory || Overlay != None || bHidden || bSearch || !focused || Team() != iHeldTeam) iHolding = -1;
    bInput = focused;
    fAlpha = 1;
    fCanvasWidth = bLargeWindow ? room.x - 32 : 1000;
    fCanvasHeight = bLargeWindow ? room.y - 32 : 766;
    bool number = !Items.NumberEdit.sKey.empty();
    bool editing = number || bActive || io.WantTextInput;
    bActive = false;
    if (number && (!focused || Ui::IsKeyPressed(ImGuiKey_Escape, false) ||
                   ((Ui::IsMouseClicked(0) || Ui::IsMouseClicked(1)) && !Items.NumberBox.Has(fX, fY))))
    {
        bool cancel = !focused || Ui::IsKeyPressed(ImGuiKey_Escape, false);
        controls->FinishNumber(cancel);
        Ui::ClearActiveID();
        if (cancel) bUsed = true;
    }
    if (!focused)
    {
        pendingPath.clear();
        ForgetKeys();
        Items.sNumberKey.clear();
        sDrag.clear();
    }
    else if (starting)
        ReleaseKeys();
    else if (sCapture.empty() && (Ui::IsKeyPressed(ImGuiKey_Insert, false) || (!editing && Ui::IsKeyPressed(ImGuiKey_Delete, false))))
    {
        bHidden = !bHidden;
        FinishEdits();
        if (bHidden && pConfig->AutoSave())
        {
            pConfig->Flush();
            if (!pConfig->bFailed) savedUntil = fTime + 1.2f;
        }
        pendingPath.clear();
        bUsed = true;
        Ui::ClearActiveID();
        sDrag.clear();
        bSearch = bFocus = false;
        sSearch.clear();
        Overlay = None;
        Hotkeys();
    }
    else if (!editing)
    {
        bool find = !bHidden && io.KeyCtrl && Ui::IsKeyPressed(ImGuiKey_F, false) && Stack.empty() && Overlay == None;
        if (find)
        {
            bSearch = bFocus = true;
            fSearch = 0;
            ReleaseKeys();
        }
        else
            Hotkeys();
        if (!bHidden && !bUsed && Ui::IsKeyPressed(ImGuiKey_Escape, false)) Back();
    }
    else
    {
        ReleaseKeys();
        if (!number && Ui::IsKeyPressed(ImGuiKey_Escape, false) && bSearch && Stack.empty()) Back();
    }
    Theme();
    if (!Stack.empty() && !bUsed && (Ui::IsMouseClicked(0) || Ui::IsMouseClicked(1)) && !Stack.back().Bounds.Has(fX, fY))
    {
        int visible = (int)Stack.size();
        while (visible > 0 && !Stack[visible - 1].Bounds.Has(fX, fY))
            --visible;
        while ((int)Stack.size() > visible)
        {
            Close();
            FinishClose();
        }
        bUsed = true;
    }
    FinishClose();
    Ui::SetNextWindowPos({0, 0});
    Ui::SetNextWindowSize(io.DisplaySize);
    Ui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    constexpr int windowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                                ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    Ui::Begin("Hexsync", nullptr, windowFlags);
    pDraw = Ui::GetWindowDrawList();
    if (fIntro < Entrance::End)
    {
        DrawEntrance();
        Ui::End();
        Ui::PopStyleVar();
        return;
    }
    bool overMenu = !bHidden && (bLargeWindow || Box{0, 0, 1000, 766}.Has(fX, fY));
    setOrigin({});
    bInput = focused && !bHidden && !bSearch && Stack.empty() && !bMoving && (!overMenu || sDrag.starts_with("hud/"));
    // The overlay panels stay dark even while the menu switches to a light background.
    const float menuTheme = std::exchange(ThemeLevel, 0.f);
    Indicators();
    ThemeLevel = menuTheme;
    setOrigin(anchor);
    fVisibility = Entrance::Visibility(fVisibility, bHidden, fDelta, .165f);
    if (fVisibility > 0)
    {
        const auto start = pDraw->VtxBuffer.Size;
        DrawMenu(focused && !bHidden && !bMoving && !sDrag.starts_with("hud/"));
        if (fVisibility < 1)
        {
            float k = 1 - (1 - fVisibility) * (1 - fVisibility);
            for (int i = start; i < pDraw->VtxBuffer.Size; ++i)
            {
                auto &v = pDraw->VtxBuffer[i];
                v.col = Alpha(v.col, k);
            }
        }
    }
    if (focused && !bHidden) DrawPointer();
    Ui::End();
    Ui::PopStyleVar();
}
void CMenu::DrawMenu(bool focused)
{
    const bool locating = !pendingPath.empty();
    auto controls = CItems::Mark();
    fPage = std::min(1.f, fPage + fDelta * 7);
    fLayer = std::min(1.f, fLayer + fDelta * 7);
    Box main{0, 0, fCanvasWidth, fCanvasHeight};
    Silhouette(main);
    pGraphics->Blur(pDraw, controls->Pos(0, 0), controls->Pos(main.w, main.h), 20 * fScale, 1);
    if (bLargeWindow)
    {
        controls->Fill(main, Themed(Rgb(0x16161e, 253), Rgb(0xe7e7e9, 253)), 20);
        bInput = focused && Stack.empty();
        if (Overlay == Inspector) ItemView(true);
    }
    else
    {
        Color leftTop = Themed(Rgb(0x070b15, 237), Rgb(0xf7f7f9, 188));
        Color leftBottom = Themed(Rgb(0x141419, 230), Rgb(0xfdfbff, 184));
        Color bodyTop = Themed(Rgb(0x080910, 201), Rgb(0xe8e8e9, 205));
        Color bodyBottom = Themed(Rgb(0x111118, 178), Rgb(0xe6e6e7, 198));
        Box body{213, 0, 787, 766};
        controls->Gradient(main, leftTop, leftBottom, 20, true);
        controls->Gradient(body, bodyTop, bodyBottom, 19);
        controls->Border(body, 19);
        bInput = focused && Stack.empty() && Overlay == None;
        bool gloveNav = focused && Stack.empty() && iPage == Inventory && Overlay == Skins && iSlot == 19 && fX < 212 && fY < 477;
        bool pageInput = bInput;
        bInput = (pageInput || gloveNav) && !bSearch;
        Sidebar();
        bInput = pageInput;
        Content();
        if (Overlay != None)
        {
            bool full = Overlay == Inspector || Overlay == PlayerLarge;
            Box r = full ? main : Box(213, 0, 787, 766);
            bInput = focused && Stack.empty() && !bUsed;
            float k = 1 - (1 - fLayer) * (1 - fLayer);
            pGraphics->Blur(pDraw, controls->Pos(r.x, r.y), controls->Pos(r.Right(), r.Bottom()), 19 * fScale, k);
            controls->Fill(r, Alpha(Themed(Rgb(0x101018, full ? 231 : 180), Rgb(0xe3e3e6, full ? 231 : 180)), k), 19);
            fAlpha = k;
            controls->Clip(r);
            if (Overlay == Ambience)
                WorldView();
            else if (Overlay == PlayerLarge)
                PlayerView(true);
            else
                ItemView(full);
            controls->EndClip();
            fAlpha = 1;
            if (!full && controls->Click({0, 0, 212, 766})) Back();
        }
    }
    controls->Border(main, 20, Rgb(0x9197ad, 27));
    const int count = (int)Stack.size();
    for (iDepth = 0; iDepth < (locating ? (int)Stack.size() : count); ++iDepth)
    {
        bInput = focused && !locating && iDepth == count - 1;
        RenderPane(Stack[iDepth]);
    }
    if (locating) pendingPath.clear();
    FinishClose();
    if (fTime - fClosed < .105f)
    {
        float fade = 1 - (fTime - fClosed) / .105f;
        fAlpha = .57f * fade * fade;
        auto b = ClosingBounds.In((1 - fade) * 4);
        controls->Shadow(b, 18, Rgb(0, 155), 14);
        controls->Fill(b, Themed(Rgb(0x181820), Rgb(0xf1f1f1)), 18);
        fAlpha = 1;
    }
    ItemCard();
    controls->DrawHints();
    if (fNotice > fTime || pConfig->bFailed)
    {
        auto text = pConfig->bFailed ? "Could not save settings" : sNotice;
        if (pConfig->ReadOnly()) text = "Settings unreadable. Original file preserved.";
        float w = controls->Width(text, 20) + 42;
        Box r{500 - w / 2, 706, w, 42};
        controls->Shadow(r, 16);
        controls->Panel(r, 16, Themed(Rgb(0x20212d), Rgb(0xf4f4f4)));
        controls->Text(500, 727, text, White, 20, .5f);
    }
}
