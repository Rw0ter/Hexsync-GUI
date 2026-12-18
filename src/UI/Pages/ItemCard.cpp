#include "ItemData.h"
#include "UI/Menu.h"
#include "imgui_internal.h"

namespace Ui = ImGui;
using ItemData::Rarity;
using ItemData::Subtitle;

void CMenu::ItemCard()
{
    auto controls = CItems::Mark();
    const auto previousOrigin = Origin;
    const float previousAlpha = fAlpha;
    auto beginCard = [&](float width, float height, float opacity) {
        HintRegion = controls->HintBounds(HintBox, width, height);
        Origin.x += HintRegion.x;
        Origin.y += HintRegion.y;
        fAlpha *= opacity;
        Box box{0, 0, width, height};
        controls->Shadow(box, 12, Rgb(0, 158), 16);
        pGraphics->Blur(pDraw, controls->Pos(0, 0), controls->Pos(width, height), 12 * fScale, fAlpha);
        controls->Panel(box, 12, Themed(Rgb(0x15141d, 245), Rgb(0xf5f5f7, 247)));
    };
    auto endCard = [&]() {
        Origin = previousOrigin;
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
    const bool collectible = iCard == 86 || iCard == 87;
    const bool swatch = Overlay == Skins;
    if (collectible)
    {
        // The collectible caption mixes semibold Latin and the regular CJK fallback.
        const auto &name = finish.sName;
        auto caption = [&](bool paint, float scale) {
            float width = 0;
            const char *start = name.data(), *end = start + name.size();
            while (start < end)
            {
                bool latin = static_cast<unsigned char>(*start) < 128;
                auto next = start + 1;
                while (next < end && (static_cast<unsigned char>(*next) < 128) == latin)
                    ++next;
                auto font = latin ? pBold : pFont;
                float size = (latin ? 22.25f : 23.25f) * scale;
                if (paint)
                {
                    auto pos = controls->Pos(12 + width, 23 - size * .5f);
                    pDraw->AddText(font, size * fScale, pos, Alpha(Rarity(finish.iRank), fAlpha), start, next);
                }
                width += font->CalcTextSizeA(size * fScale, FLT_MAX, 0, start, next).x / fScale;
                start = next;
            }
            return width;
        };
        float width = caption(false, 1.f);
        float available = std::max(1.f, PopupLimit.x + Origin.x - 38);
        float scale = std::min(1.f, available / std::max(1.f, width));
        beginCard(roundf(width * scale) + 24, 46, fCardAlpha);
        caption(true, scale);
        endCard();
        return;
    }
    auto key = ItemKey(iCard);
    auto title = swatch ? finish.sName : ItemName(iCard);
    if (!swatch)
    {
        if (iCardSkin && finish.sName != "No Skin") title += " | " + finish.sName;
        if (iCard == 22 || (iCard >= 56 && iCard <= 76)) title = "★ " + title;
    }
    auto desc = Subtitle(finish);
    auto resource = [&](const string &name) -> string {
        auto it = pCatalog->Files.find(name);
        if (it == pCatalog->Files.end()) return {};
        return string((char *)it->second.data(), it->second.size());
    };
    auto paragraphs = Split(resource("about/" + finish.sKey), '\t');
    bool emblem = !finish.sEmblem.empty() && finish.sEmblem != "-";
    bool agent = CCatalog::Agent(iCard) && iCard != 24 && iCard != 34;
    bool ranked = painted || agent;
    int rank = agent ? 5 : clamp(finish.iRank, 0, 6);
    Color tone = ranked ? Rarity(rank) : White;
    if (ranked) tone = Mix(tone, Rgb(0x141626), .34f * ThemeLevel);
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
