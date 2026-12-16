#include "UI/Menu.h"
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
bool CMenu::CanMove(int x, int y) const
{
    float a = x / fScale - fMargin, b = y / fScale - fMargin;
    return !bHidden && !bLargeWindow && Stack.empty() && !bSearch && Overlay == None && b >= 0 && b < 68 && (a < 211 || (a > 530 && a < 901));
}
void CMenu::Toast(string text)
{
    sNotice = text;
    fNotice = fTime + 1.8f;
}
void CMenu::Go(int page)
{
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
    CardSize = {};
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
vector<RECT> CMenu::PopupRegion() const
{
    vector<RECT> result;
    auto include = [&](Box border) {
        auto b = border.In(-15);
        if (b.Right() < 1020 && b.Bottom() < 786) return;
        auto min = Items.Pos(b.x, b.y), max = Items.Pos(b.Right(), b.Bottom());
        result.push_back({LONG(min.x), LONG(min.y), LONG(ceilf(max.x)), LONG(ceilf(max.y))});
    };
    for (auto &p : Stack)
        include(p.Bounds);
    if (HintRegion.w) include(HintRegion);
    if (GuideRegion.w) include(GuideRegion);
    return result;
}
void CMenu::Open(Popup p)
{
    if (Stack.size() >= 14) return;
    auto &r = p.Bounds;
    r.w = std::min(990.f, r.w);
    float right = bLargeWindow ? fCanvasWidth : PopupLimit.x, bottom = bLargeWindow ? fCanvasHeight : PopupLimit.y;
    bool editor = p.Type == Colors && p.Value.sKey.contains("/ESP Items/");
    bool windows = p.sKey.starts_with("3//MISCELLANEOUS/Windows") || p.sKey.contains("/EFFECTS/");
    if (editor && bottom > 766 && !bLargeWindow) bottom += 9;
    if (p.Type == Colors)
    {
        if (p.sTitle == "Log Events") p.iIndex = clamp(pConfig->Ui.N("LogTab"), 0, 4);
        p.fContent = r.h;
        r.h = std::min(r.h, bottom - 14);
        Scroll["palette/" + p.sKey] = Motion["scrollpalette/" + p.sKey] = 0;
    }
    else if (p.Type == List && p.sKey.ends_with("/Watermark/Items"))
        r.h = std::min(r.h, bottom - 19);
    else
        r.h = std::min(750.f, r.h);
    if (!editor && !windows && !Stack.empty() && r.x + r.w > right && Stack.back().Bounds.x > r.w + 6 && r.x > Stack.back().Bounds.Mid())
        r.x = Stack.back().Bounds.x + 8 - r.w;
    r.x = clamp(r.x, 6.f, std::max(6.f, right - (windows ? 12 : 6) - r.w));
    r.y = clamp(r.y, 7.f, std::max(7.f, bottom - (windows ? 12 : 7) - r.h));
    p.fStart = fTime;
    Stack.push_back(std::move(p));
    sCapture.clear();
    sDrag.clear();
    bUsed = true;
}
void CMenu::FinishClose()
{
    if (!bClosing) return;
    if (!Stack.empty())
    {
        auto &last = Stack.back();
        if (last.Type == Bind) CancelBlank();
        ClosingBounds = last.Bounds;
        fClosed = fTime;
        Stack.pop_back();
    }
    bClosing = false;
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
    float t = controls->Animate("theme", Light ? 1.f : 0.f, 22, Light ? 1.f : 0.f);
    auto shade = [&](Color dark, Color light) { return Mix(dark, light, t); };
    Accent = UiValue("$Accent", Rgb(0x96a4ff));
    Ink = shade(Rgb(0xd4d4d9), Rgb(0x28282a));
    White = shade(Rgb(0xf4f5f9), Rgb(0x111113));
    Muted = shade(Rgb(0x898b94), Rgb(0x616165));
    Dim = shade(Rgb(0x60626e), Rgb(0x747479));
    Line = shade(Rgb(0xffffff, 12), Rgb(0, 24));
    Card = shade(Rgb(0x17181f, 181), Rgb(0xf1f1f1, 142));
    Field = shade(Rgb(0x20212c, 177), Rgb(0xcfcfd1, 175));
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
    auto opacity = [](float d) { return int(255 * (Light ? .25f : .45f) * std::erfc((d - 6.25f) / 8.838835f)); };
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
    auto b = p.Bounds;
    if (p.Type == Presets || p.Type == Weapons)
    {
        float count = p.Type == Presets ? float(pConfig->Presets.size()) : float(Split(pConfig->S("weaponNames", "Global")).size());
        b.h = p.Bounds.h = std::min(550.f, p.Type == Presets ? 100 + 52 * count : 56 + 45 * count);
        b.y = p.Bounds.y = std::min(b.y, 759 - b.h);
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
    Color top = Mix(Rgb(0x12121a, 216), Rgb(0xf1f1f1, 230), Motion["theme"]);
    Color bottom = Mix(Rgb(0x212026, 228), Rgb(0xf5f5f6, 222), Motion["theme"]);
    controls->Gradient(b, top, bottom, radius, true);
    controls->Border(b, radius);
    controls->Clip(b);
    Ui::PushID(iDepth);
    switch (p.Type)
    {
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
void CMenu::Render(float scale, bool focused, float progress)
{
    CItems::Scope scope(*this);
    auto controls = CItems::Mark();
    auto &io = Ui::GetIO();
    fDelta = std::min(.1f, io.DeltaTime);
    fTime += fDelta;
    fScale = scale;
    fX = io.MousePos.x / scale - fMargin;
    fY = io.MousePos.y / scale - fMargin;
    bUsed = false;
    sHint.clear();
    sHintBody.clear();
    sGuideTitle.clear();
    Items.bBarHint = false;
    HintRegion = {};
    GuideRegion = {};
    iHovered = -1;
    if (iPage != Inventory || Overlay != None || bHidden || bSearch || !focused || Team() != iHeldTeam) iHolding = -1;
    CardSize = {};
    bInput = focused;
    fAlpha = 1;
    Theme();
    float theme = Motion["theme"];
    fCanvasWidth = bLargeWindow ? io.DisplaySize.x / scale - 2 * fMargin : 1000;
    fCanvasHeight = bLargeWindow ? io.DisplaySize.y / scale - 2 * fMargin : 766;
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
    if (!Ui::IsMouseDown(0)) sDrag.clear();
    if (!focused)
    {
        ForgetKeys();
        Items.sNumberKey.clear();
        sDrag.clear();
        for (int i = 0; i < (int)Stack.size(); ++i)
            if (Stack[i].Type == Bind && !pConfig->N(Stack[i].sKey + "key"))
            {
                Stack.resize(i);
                break;
            }
        CancelBlank();
    }
    else if (!editing && progress < 0)
    {
        if (sCapture.empty() && (Ui::IsKeyPressed(ImGuiKey_Insert, false) || Ui::IsKeyPressed(ImGuiKey_Delete, false)))
        {
            if (bLargeWindow) ExitPreview();
            bHidden = !bHidden;
            bUsed = true;
            ForgetKeys();
            CancelBlank();
            Stack.clear();
            Overlay = None;
            bSearch = false;
        }
        if (!bHidden)
        {
            bool find = io.KeyCtrl && Ui::IsKeyPressed(ImGuiKey_F, false) && Stack.empty() && Overlay == None;
            if (find)
            {
                bSearch = bFocus = true;
                ReleaseKeys();
            }
            else
                Hotkeys();
            if (!bUsed && Ui::IsKeyPressed(ImGuiKey_Escape, false)) Back();
        }
    }
    else
    {
        ReleaseKeys();
        if (editing && !number && Ui::IsKeyPressed(ImGuiKey_Escape, false) && bSearch && Stack.empty()) Back();
    }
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
    if (progress >= 0 || bHidden)
    {
        Box toast{0, 0, 388, 83};
        controls->Shadow(toast, 31, Rgb(0x96a7ff, 110 + int(68 * sinf(fTime * 5))), 20);
        controls->Gradient(toast, Light ? Rgb(0xfafafa, 245) : Rgb(0x242734, 245), Light ? Rgb(0xeaeafa, 229) : Rgb(0x33343b, 229), 31);
        controls->Border(toast, 31, Rgb(0x99aaff, 92));
        controls->Fill({27, 15, 53, 53}, Rgb(0x111825), 16);
        controls->Monogram(53.5f, 41.5f);
        controls->Text(107, 29, "Hexsync", Ink, 23, 0, pBold);
        controls->Text(107, 55, bHidden ? "Click to show menu" : "Initialization in progress", Muted, 21.5f);
        controls->Text(359, 29, bHidden ? "Ins" : to_string((int)progress) + " of 10", Muted, 21, 1, pBold);
        if (bHidden && controls->Click(toast)) bHidden = false;
    }
    else
    {
        fPage = std::min(1.f, fPage + fDelta * 7);
        fLayer = std::min(1.f, fLayer + fDelta * 7);
        Box main{0, 0, fCanvasWidth, fCanvasHeight};
        Silhouette(main);
        if (bLargeWindow)
        {
            controls->Fill(main, Mix(Rgb(0x16161e, 253), Rgb(0xe7e7e9, 253), theme), 20);
            bInput = focused && Stack.empty();
            if (Overlay == Inspector) ItemView(true);
        }
        else
        {
            Color leftTop = Mix(Rgb(0x0b1019, 224), Rgb(0xf7f7f9, 188), theme);
            Color leftBottom = Mix(Rgb(0x17161b, 220), Rgb(0xfdfbff, 184), theme);
            Color bodyTop = Mix(Rgb(0x080910, 194), Rgb(0xe8e8e9, 205), theme);
            Color bodyBottom = Mix(Rgb(0x14141b, 170), Rgb(0xe6e6e7, 198), theme);
            Box body{213, 0, 787, 766};
            controls->Gradient(main, leftTop, leftBottom, 20, true);
            controls->Gradient(body, bodyTop, bodyBottom, 19);
            controls->Border(body, 19);
            bInput = focused && Stack.empty() && Overlay == None;
            bool gloveNav = focused && Stack.empty() && iPage == Inventory && Overlay == Skins && iSlot == 19 && fX < 212 && fY < 477;
            if (gloveNav) bInput = true;
            Sidebar();
            if (gloveNav) bInput = false;
            Content();
            Indicators();
            if (Overlay != None)
            {
                bool full = Overlay == Inspector || Overlay == PlayerLarge;
                Box r = full ? main : Box(213, 0, 787, 766);
                bInput = focused && Stack.empty() && !bUsed;
                float k = 1 - (1 - fLayer) * (1 - fLayer);
                pGraphics->Blur(pDraw, controls->Pos(r.x, r.y), controls->Pos(r.Right(), r.Bottom()), 19 * scale, k);
                controls->Fill(r, Rgb(Light ? 0xe3e3e6 : 0x101018, int(k * (full ? 231 : 180))), 19);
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
        int count = (int)Stack.size();
        for (iDepth = 0; iDepth < count; ++iDepth)
        {
            bInput = focused && iDepth == count - 1;
            RenderPane(Stack[iDepth]);
        }
        FinishClose();
        if (fTime - fClosed < .105f)
        {
            float fade = 1 - (fTime - fClosed) / .105f;
            fAlpha = .57f * fade * fade;
            auto b = ClosingBounds.In((1 - fade) * 4);
            controls->Shadow(b, 18, Rgb(0, 155), 14);
            controls->Fill(b, Light ? Rgb(0xf1f1f1) : Rgb(0x181820), 18);
            fAlpha = 1;
        }
        if (Items.bBarHint)
        {
            float w = std::max(30.f, controls->Width(sHint, 18) + 11);
            auto limit = !bLargeWindow ? PopupLimit : ImVec2(fCanvasWidth, fCanvasHeight);
            float x = clamp(HintBox.x - w * .5f, 5.f, limit.x - 5 - w);
            Box r{x, HintBox.y - 46.5f, w, 29};
            if (r.y < 5) r.y = HintBox.y + 17.5f;
            HintRegion = r;
            controls->Shadow(r, 8, Rgb(0, 112), 7);
            controls->Panel(r, 8, Rgb(Light ? 0xf4f4fa : 0x0b0c11, 249));
            controls->Text(r.Mid(), r.Cy(), sHint, White, 18, .5f);
        }
        bool guide = !sGuideTitle.empty();
        bool filter = sHint == "Filter Chat Messages";
        if (!sHintBody.empty() && !bUsed && (filter || Ui::GetCurrentContext()->MouseStationaryTimer > (guide ? .4f : .82f)))
        {
            auto anchor = guide ? GuideBox : HintBox;
            float w = guide || filter ? 330.f : sHint == "Hit Chance" ? 334.f : 254.f;
            float h = filter ? 119.f : 96.f;
            auto limit = !bLargeWindow ? PopupLimit : ImVec2(fCanvasWidth, fCanvasHeight);
            float gap = guide ? 6.f : 19.f;
            float x = anchor.Right() + gap;
            if (x + w > limit.x - 8) x = std::max(8.f, anchor.x - gap - w);
            Box r{x, clamp(anchor.Cy() - h * .5f, 5.f, limit.y - h - 5), w, h};
            (guide ? GuideRegion : HintRegion) = r;
            controls->Shadow(r, 12);
            controls->Panel(r, 12, Rgb(Light ? 0xf0f0f3 : 0x15151d, 250));
            controls->Text(r.x + 12, r.y + 22, guide ? sGuideTitle : sHint, White, 21, 0, pBold);
            float y = r.y + 50;
            for (const auto &line : Split(sHintBody, '\n'))
            {
                controls->Text(r.x + 12, y, line, Ink, 21, 0, nullptr, w - 24);
                y += 22;
            }
        }
        else if (!Items.bBarHint && !sHint.empty() && sHintBody.empty() && !sHint.starts_with("ESP/") && !bUsed &&
                 Ui::GetCurrentContext()->MouseStationaryTimer > .35f)
        {
            auto limit = !bLargeWindow ? PopupLimit : ImVec2(fCanvasWidth, fCanvasHeight);
            float w = std::min(limit.x - 16, controls->Width(sHint, 21) + 24);
            if (sHint == "Toggle Big Preview" && !UiValue("$Language")) w = 170;
            float x = HintBox.Right() + 20;
            if (x + w > limit.x - 8) x = std::max(8.f, HintBox.x - 20 - w);
            Box r{x, clamp(HintBox.Cy() - 23, 5.f, limit.y - 51), w, 46};
            HintRegion = r;
            controls->Shadow(r, 12);
            controls->Panel(r, 12, Rgb(Light ? 0xf0f0f3 : 0x15151d, 250));
            float size = 21 * clamp((w - 22) / std::max(1.f, controls->Width(sHint, 21)), .85f, 1.f);
            controls->Text(r.Mid(), r.Cy(), sHint, Ink, size, .5f, nullptr, w - 20);
        }
        if (fNotice > fTime || pConfig->bFailed)
        {
            auto text = pConfig->bFailed ? "Could not save settings" : sNotice;
            if (pConfig->ReadOnly()) text = "Settings unreadable. Original file preserved.";
            float w = controls->Width(text, 20) + 42;
            Box r{500 - w / 2, 706, w, 42};
            controls->Shadow(r, 16);
            controls->Panel(r, 16, Rgb(Light ? 0xf4f4f4 : 0x20212d));
            controls->Text(500, 727, text, White, 20, .5f);
        }
    }
    Ui::End();
    Ui::PopStyleVar();
    ItemCard();
}
