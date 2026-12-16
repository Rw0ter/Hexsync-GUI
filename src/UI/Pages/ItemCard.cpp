#include "ItemData.h"
#include "UI/Menu.h"
#include "imgui_internal.h"

namespace Ui = ImGui;
using ItemData::Rarity;
using ItemData::Subtitle;

RECT CMenu::CardPosition(POINT origin, RECT monitor) const
{
    LONG w = LONG(CardSize.x), h = LONG(CardSize.y);
    LONG x = origin.x + lroundf((HintBox.Right() + fMargin + 2) * fScale);
    LONG y = origin.y + lroundf((HintBox.Cy() + fMargin) * fScale) - h / 2;
    if (x + w > monitor.right) x = origin.x + lroundf((HintBox.x + fMargin - 2) * fScale) - w;
    x = clamp(x, monitor.left, std::max(monitor.left, monitor.right - w));
    y = clamp(y, monitor.top, std::max(monitor.top, monitor.bottom - h));
    return {x, y, x + w, y + h};
}

void CMenu::ItemCard()
{
    auto controls = CItems::Mark();
    auto previousDraw = pDraw;
    const float previousMargin = fMargin;
    const float previousAlpha = fAlpha;
    auto beginCard = [&](float width, float height, float opacity) {
        CardSize = {ceilf((width + 32) * fScale), ceilf((height + 32) * fScale)};
        if (!ItemDraw) ItemDraw = std::make_unique<ImDrawList>(Ui::GetDrawListSharedData());
        fMargin = 16;
        fAlpha = opacity;
        pDraw = ItemDraw.get();
        pDraw->_ResetForNewFrame();
        pDraw->PushClipRect({0, 0}, CardSize, false);
        pDraw->PushTexture(Ui::GetIO().Fonts->TexRef);
        Box box{0, 0, width, height};
        controls->Shadow(box, 12, Rgb(0, 158), 16);
        controls->Panel(box, 12, Light ? Rgb(0xf5f5f7, 247) : Rgb(0x15141d, 245));
    };
    auto endCard = [&]() {
        pDraw->PopTexture();
        pDraw->PopClipRect();
        pDraw = previousDraw;
        fMargin = previousMargin;
        fAlpha = previousAlpha;
    };

    const bool blocked = bUsed || !Stack.empty() || Ui::IsMouseDown(0) || Ui::IsMouseDown(1);
    if (sHint.starts_with("ESP/") && !blocked)
    {
        iCard = -1;
        fCardAlpha = 0;
        if (Ui::GetCurrentContext()->MouseStationaryTimer < .22f) return;
        beginCard(261, 119, 1);
        controls->Text(13, 22, sHint.substr(4), White, 22, 0, pBold);
        controls->Text(13, 49, "· Hold M1 to move the item", Ink, 22);
        controls->Text(13, 72, "· Use M2 to customize the item", Ink, 22);
        controls->Text(13, 95, "· Use mouse wheel to resize", Ink, 22);
        endCard();
        return;
    }
    if (iHovered < 0 || blocked || bSearch)
    {
        iCard = -1;
        fCardAlpha = 0;
        return;
    }
    if (iCard != iHovered || iCardSkin != iHoverSkin)
    {
        fCardDelay = fTime + .12f;
        fCardAlpha = 0;
        iCard = iHovered;
        iCardSkin = iHoverSkin;
    }
    if (fTime < fCardDelay) return;
    fCardAlpha = std::min(1.f, fCardAlpha + fDelta * 10);

    const auto &finish = pCatalog->Items[iCard][iCardSkin];
    const bool painted = iCardSkin > 0 && iCard < 86;
    const bool swatch = Overlay == Skins && iCard < 86;
    auto key = ItemKey(iCard);
    auto title = swatch ? finish.sName : ItemName(iCard);
    if (!swatch)
    {
        if ((iCardSkin || iCard == 86 || iCard == 87) && finish.sName != "No Skin") title += " | " + finish.sName;
        if (iCard == 22 || (iCard >= 56 && iCard <= 76)) title = "★ " + title;
    }
    auto desc = Subtitle(finish);
    auto body = pCatalog->Files.find("about/" + finish.sKey);
    vector<string> paragraphs;
    if (body != pCatalog->Files.end()) paragraphs = Split(string((char *)body->second.data(), body->second.size()), '\t');
    bool emblem = !finish.sEmblem.empty() && finish.sEmblem != "-";
    bool ranked = painted || (CCatalog::Agent(iCard) && iCard != 24 && iCard != 34);
    int rank = ranked && !painted ? 5 : clamp(finish.iRank, 0, 6);
    Color tone = ranked ? Rarity(rank) : White;
    if (Light && ranked) tone = Mix(tone, Rgb(0x141626), .34f);
    bool compact = !ranked && iCardSkin == 0 && iCard < 86;
    if (compact)
    {
        float pixels = pFont->CalcTextSizeA(22 * fScale, FLT_MAX, 0, title.c_str()).x;
        float width = std::max(60.f, ceilf(pixels / fScale) + 32);
        beginCard(width, 46, fCardAlpha);
        controls->Literal(width * .5f, 23, title, White, 22, .5f, pFont);
        endCard();
        return;
    }
    float width = !swatch && emblem ? clamp(controls->Width(desc, 21.5f) + 240, 384.f, 399.f) : 384.f;
    float line = 25, wrap = width - 24;
    auto height = [&](const string &s, float size, float w) {
        return ceilf(pFont->CalcTextSizeA(size * fScale, FLT_MAX, w * fScale, s.c_str()).y / fScale);
    };
    float left = emblem ? 88.f : 12.f, space = width - left - 10;
    float titleHeight = height(title, 23, space), subHeight = desc.empty() ? 0 : height(desc, 22.8f, space);
    float head = std::max(emblem ? 74.f : 46.f, 22 + titleHeight + subHeight);
    float details = swatch ? 11.f : ranked ? 11 + line : 0.f;
    if (painted && !swatch) details += line * 3;
    float total = head + details;
    for (auto &p : paragraphs)
        total += height(p, 23.f, wrap) + 2.5f;
    if (total > head) total += 10;
    if (painted && paragraphs.size() > 1) total = std::max(total, swatch ? 170.f : emblem ? 270.f : 264.f);
    beginCard(width, total, fCardAlpha);
    if (emblem) Artwork(finish.sEmblem, {19, (head - 52) / 2, 52, 52});
    auto wrapped = [&](float x, float y, const string &value, float size, Color color, float limit) {
        auto at = controls->Pos(x, y);
        pDraw->AddText(pFont, size * fScale, at, Alpha(color, fAlpha), value.c_str(), nullptr, limit * fScale);
    };
    float y = (head - titleHeight - subHeight) / 2;
    wrapped(left, y - 1, title, 23, tone, space);
    if (!desc.empty()) wrapped(left, y + titleHeight + 2, desc, 22.8f, Ink, space);
    if (total > head) controls->Rule(11, head, width - 22);
    y = head + 11;
    auto row = [&](string label, string value, Color c) {
        controls->Text(12, y + 9, label, Ink, 22.5f);
        controls->Text(99, y + 9, value, c, 22.5f);
        y += line;
    };
    if (ranked && !swatch) row("稀有度:", ItemData::RarityNames[rank], tone);
    if (painted && !swatch)
    {
        int wear = clamp(ReadValue(key + "Wear"), 0, 100);
        row("外观:", ItemData::WearNames[ItemData::WearIndex(wear)], Ink);
        row("磨损率:", format("{:.9f}", wear ? wear * .01 : .001), Ink);
        row("图案模板:", to_string(ReadValue(key + "Seed")), Ink);
    }
    for (auto &p : paragraphs)
    {
        wrapped(12, y, p, 23, Ink, wrap);
        y += height(p, 23.f, wrap) + 2.5f;
    }
    endCard();
}
