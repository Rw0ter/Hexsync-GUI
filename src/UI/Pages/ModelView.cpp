#include "UI/Menu.h"

namespace Ui = ImGui;

namespace
{
int HoldingPose(int id, int team)
{
    switch (id)
    {
    case 0:
    case 9:
    case 12:
    case 15:
    case 19:
    case 23:
    case 46:
    case 47:
    case 51:
        return team ? 2 : 7;
    case 1:
    case 17:
        return team ? 1 : 13;
    case 2:
        return 17;
    case 3:
        return 30 + team;
    case 4:
        return 12;
    case 6:
        return 10 + team;
    case 7:
    case 13:
        return 18;
    case 8:
        return team ? 6 : 3;
    case 10:
    case 21:
    case 49:
        return 20 + team;
    case 14:
        return team ? 6 : 0;
    case 16:
        return 6;
    case 20:
        return 14;
    case 44:
        return 16;
    case 45:
        return 19;
    case 48:
        return 24 + team;
    case 50:
        return 26 + team;
    case 52:
        return 22 + team;
    case 53:
        return 4;
    case 55:
        return team ? 5 : 8;
    case 71:
        return 32 + team;
    default:
        if (id == 22 || id >= 56) return 28 + team;
        return team ? 9 : 15;
    }
}

float ModelHeight(Box area, int id, bool large)
{
    if (CCatalog::Agent(id)) return area.h * 1.023f;
    if (CCatalog::Hands(id)) return std::min(area.w / 1.5f, large ? area.h * 1.54f : 480.f);

    constexpr int compact[] = {0, 3, 6, 9, 12, 15, 19, 23, 46, 47, 51};
    const float nominal = large ? std::min(709.f, area.h) : 254.f;
    const float height = std::min(nominal, area.w / 1.5f);
    if (std::ranges::find(compact, id) != std::end(compact)) return height * .747f;
    if (id < 77) return std::min(area.w / 1.5f, height * (large ? 1.49f : 1.42f));
    return height;
}
} // namespace

void CMenu::DrawModel(Box r, int model, int skin, const string &prefix, bool interactive)
{
    auto controls = CItems::Mark();
    auto &c = *pConfig;
    const bool agent = CCatalog::Agent(model);
    const bool gloves = CCatalog::Hands(model);
    interactive = interactive && !agent && !gloves && CCatalog::Mesh(model);
    if (interactive && controls->Hover(r) && Ui::IsMouseDoubleClicked(0)) fPitch = fYaw = 0;
    const auto delta = Ui::GetIO().MouseDelta;
    if (interactive && c.N(prefix + "move"))
    {
        const auto key = prefix + "sticker" + to_string(iSticker);
        if (c.N(key) && controls->Drag(r, "decal"))
        {
            int &x = c.N(key + "x");
            int &y = c.N(key + "y");
            x = clamp(x + int(delta.x * 2), -650, 650);
            y = clamp(y + int(delta.y * 4), -120, 800);
        }
    }
    bool dragging = interactive && controls->Drag(r, "model");
    if (dragging)
    {
        fYaw -= delta.x * .014f / fScale;
        fPitch = clamp(fPitch + delta.y * .012f / fScale, -1.55f, 1.55f);
    }

    Surface info{model, skin};
    info.bLarge = bLargeWindow;
    auto colors = [&](int id, int finish, const string &base, auto &channels, unsigned &tint) {
        bool fabric = pCatalog->Files.contains("weave/" + pCatalog->Items[id][finish].sKey);
        for (int i = 0; i < (fabric ? 8 : 4); ++i)
        {
            Color col = ReadValue(base + "Colors" + (i ? to_string(i) : ""));
            if (col && col != ItemColor(id, finish, i)) channels[i] = col;
        }
        tint = fabric ? 0 : channels[0];
    };
    info.fYaw = gloves ? 0 : fYaw;
    info.fPitch = gloves ? 0 : fPitch;
    if (agent)
    {
        if (iLastModel != model)
        {
            iLastModel = model;
            fAgentStart = fTime;
        }
        info.fTime = std::max(0.f, fTime - fAgentStart);
        info.fPitch = 0;
        info.fYaw = .17f;
        if (prefix == "player")
            info.iPose = 3;
        else if (int glove = Model(19); glove >= 77 && glove < 85)
        {
            auto key = ItemKey(glove);
            info.iGlove = glove;
            info.iGloveSkin = Skin(glove);
            info.fGloveSeed = float(ReadValue(key + "Seed"));
            info.fGloveWear = ReadValue(key + "Wear") * .01f;
            colors(glove, info.iGloveSkin, key, info.GloveColors, info.uGloveColor);
        }
    }
    else
    {
        iLastModel = -1;
        if (gloves)
            info.fTime = std::max(0.f, fTime - fGloveStart);
        else
        {
            if (dragging)
            {
                fYaw += fSwing;
                fSwing = 0;
                fRest = fTime + 1.25f;
                fIdle = 0;
            }
            else if (fTime > fRest)
            {
                fIdle += fDelta;
                float ease = std::min(1.f, fIdle / 1.1f);
                fSwing = .329f * sinf(fIdle * .72f) * ease * ease * (3 - 2 * ease);
            }
            info.fYaw = fYaw + fSwing;
        }
    }

    info.fSeed = float(Effective(prefix + "Seed"));
    info.fWear = Effective(prefix + "Wear") * .01f;
    if (!agent) colors(model, skin, prefix, info.Colors, info.uColor);
    info.iModelStyle = Effective(prefix + "Model0");
    info.iOverlayStyle = Effective(prefix + "Overlay1");
    info.uOverlay = Effective(prefix + "Overlay1.rgb", Rgb(0x303652));
    if (info.iModelStyle) info.uColor = Effective(prefix + "Model0.rgb", Rgb(0x303652));
    const bool player = prefix == "player";
    bool hidden = false;
    string glow = prefix + "Glow";
    if (player)
    {
        string group = Prefix() + (c.Ui.N("side") ? "/TEAMMATE MODEL/" : "/ENEMY MODEL/");
        hidden = Effective(group + "Disable Model Rendering") != 0;
        string name = group + "Player";
        glow = group + "Glow";
        info.iModelStyle = Effective(name);
        if (info.iModelStyle) info.uColor = Effective(name + ".rgb", Rgb(c.Ui.N("side") ? 0xd7dcff : 0x95acff));
    }

    auto decals = [&](const string &base, auto read) {
        for (int n = 0; n < 5; ++n)
        {
            auto key = base + "sticker" + to_string(n);
            info.Stickers[n] = read(key);
            info.Decals[n] = {read(key + "x") * .001f, read(key + "y") * .001f};
        }
    };
    decals(prefix, [&](const string &key) { return c.N(key); });
    if (prefix == "portrait" && iHolding >= 0)
    {
        const int id = iHolding;
        const int side = Team();
        const auto key = ItemKey(id);
        info.iHeld = id;
        info.iFinish = Skin(id);
        info.iPose = HoldingPose(id, side);
        if (id == 14) info.fYaw = side ? .59f : .23f;
        info.fTime += 12;
        info.fSeed = float(ReadValue(key + "Seed"));
        info.fWear = ReadValue(key + "Wear") * .01f;
        colors(id, info.iFinish, key, info.Colors, info.uColor);
        decals(key, [&](const string &name) { return ReadValue(name); });
    }

    float h = ModelHeight(r, model, bLargeWindow);
    if (model == 18 && bLargeWindow) h = std::min(r.w / 1.5f, h * 1.082f);
    if (bLargeWindow && bInspectCloser && interactive) h = std::min(r.w / 1.5f, h * 1.13f);
    if (!CCatalog::Mesh(model))
    {
        controls->Picture(pCatalog->Items[model][skin].sIcon, {r.Mid() - h / 2, r.Cy() - h / 2, h, h});
        return;
    }
    info.fLimitY = agent ? 1.f : std::min(1.f, r.h / h);
    info.fLimitX = agent ? 1.f : std::min(1.f, r.w / (1.5f * h));
    auto tex = pGraphics->Preview(info);
    if (hidden) return;
    Box view{r.Mid() - .75f * h, r.Cy() - .5f * h, 1.5f * h, h};
    if (agent && !bLargeWindow && prefix != "player")
    {
        if (info.iHeld < 0 && !Team()) view.x += prefix == "portrait" ? 5.f : 16.f;
        if (info.iHeld == 8 && Team()) view.x -= 8.f;
    }
    controls->Clip(prefix == "portrait" ? Box{214, r.y, 286, r.h} : r);
    auto stamp = [&](ImTextureID image, Color tint, float dx = 0, float dy = 0) {
        const auto start = controls->Pos(view.x + dx, view.y + dy);
        const auto end = controls->Pos(view.Right() + dx, view.Bottom() + dy);
        pDraw->AddImage(image, start, end, {0, 0}, {1, 1}, tint);
    };
    const bool teammate = player && c.Ui.N("side");
    if (Effective(glow, teammate))
    {
        const Color fallback = Rgb(player ? (teammate ? 0xceced6 : 0xc9c2e7) : 0xecebf0);
        const Color color = Effective(glow + ".rgb", fallback);
        stamp(pGraphics->Glow(), Alpha(color, fAlpha * .72f));
    }
    if (agent && Effective("Preview settings/Shadow", 1))
    {
        const auto shadow = Alpha(Rgb(0, 13), fAlpha);
        for (int j = 0; j < 6; j++)
            stamp(tex, shadow, -3 - j, 4 + j);

        const auto center = controls->Pos(view.Mid(), view.Bottom() - h * .047f);
        const auto shade = Alpha(Rgb(0, 5), fAlpha);
        for (int i = 1; i <= 15; i++)
        {
            float radius = (.09f + i * .014f) * h;
            pDraw->AddEllipseFilled(center, {radius * fScale, radius * .106f * fScale}, shade, 0, 48);
        }
    }
    stamp(tex, Alpha(0xffffffff, fAlpha));
    if (Effective(prefix + "StatTrak"))
    {
        Box b{r.x + 10, r.y + 9, 113, 26};
        controls->Fill(b, Rgb(0x181621, 219), 7);
        Color tint = Rgb(0xffa04b);
        if (Effective(prefix + "Colorize StatTrak")) tint = Effective(prefix + "Colorize StatTrak.rgb", Rgb(0xffffff));
        controls->Text(b.x + 9, b.Cy(), "ST   " + c.S(prefix + "value", "0"), tint, 18, 0, nullptr, 97);
    }
    controls->EndClip();
}
