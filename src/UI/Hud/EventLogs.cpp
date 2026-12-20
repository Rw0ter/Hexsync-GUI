#include "UI/Menu/Menu.h"

void CMenu::DrawEventLogs(float fHudScale, SBox rcWatermark)
{
    const string sWin = "3//MISCELLANEOUS/Windows/";

    // The offline preview is idle until the user opens either log settings panel.
    if (bHidden || !Effective(sWin + "Event Logs", 1))
    {
        mMotion.erase("hud/logs/ready");

        return;
    }

    const string sLog = sWin + "Event Logs/", sEvents = "5//FEATURES/Log Events";
    const int iEnabled = Effective(sEvents, 63);
    constexpr int iHit = 1, iMiss = 1 << 2, iPurchase = 1 << 3, iVote = 1 << 4;

    constexpr float fFontSize = 11.75f;

    if (!pLogFont)
    {
        auto pAtlas = ImGui::GetIO().Fonts;
        wchar_t wszWindowsDirectory[MAX_PATH]{};

        if (!pAtlas->Locked && GetWindowsDirectoryW(wszWindowsDirectory, MAX_PATH))
        {
            ImFontConfig oConfig;

            oConfig.OversampleH = oConfig.OversampleV = 2;
            oConfig.Flags = ImFontFlags_NoLoadError;

            auto oPath = std::filesystem::path(wszWindowsDirectory) / "Fonts" / "consolab.ttf";

            pLogFont = pAtlas->AddFontFromFileTTF(oPath.string().c_str(), fFontSize, &oConfig);
        }

        if (!pLogFont)
            pLogFont = pBold;
    }

    const Color clrDamage = Effective(sEvents + ".rgb", CColor::Rgb(0xb4c8ff)),
                clrMissed = Effective(sEvents + ".rgb2", CColor::Rgb(0xff9191));
    const Color clrBought = Effective(sEvents + ".rgb3", CColor::Rgb(0xb4ffd2)),
                clrVoted = Effective(sEvents + ".rgb4", CColor::Rgb(0xf0b4ff));
    const Color clrText = CColor::Rgb(0xe0e0e5);

    struct SRun
    {
        string sLabel;
        Color clrTint;
    };

    const SRun arrDamageText[] = {
        {"Hit ", clrText},
        {"Hexsync", clrDamage},
        {" in the ", clrText},
        {"head", clrDamage},
        {" for 127 damage (0 health left)", clrText}
    };

    const SRun arrPurchaseText[] = {{"Hexsync bought ", clrText}};
    const SRun arrMissText[] = {{"Missed shot due to ", clrText}, {"spread", clrMissed}, {" (hit chance: 86%)", clrText}};
    const SRun arrCallText[] = {{"You called a vote to ", clrText}, {"start timeout", clrVoted}};
    const SRun arrYesText[] = {{"You voted yes", clrText}}, arrPassText[] = {{"Vote passed", clrText}};
    SRun arrRepeatText[] = {{"Hit ", clrText}, {"CS2_61", clrDamage}, {" in the ", clrText}, {"head", clrDamage}, {"", clrText}};
    const SRun arrSecondBuy[] = {{"弗兰克", clrText}, {" bought ", clrText}};

    struct SEquipment
    {
        const char *pszKey;
        float fWidth;
    };

    constexpr SEquipment arrGear[] = {{"esp/ak47", 42}, {"esp/armor", 12}, {"esp/helmet", 10}};
    constexpr SEquipment arrSmg[] = {{"esp/p90", 32}, {"esp/hegrenade", 11}};

    struct SEntry
    {
        int iFlag;
        Color clrTint;
        std::span<const SRun> vRuns;
        std::span<const SEquipment> vItems{};
        float fAlpha = 0, fWidth = 0, fOffset = 0;
    };

    SEntry arrRows[] = {
        {iHit, clrDamage, arrDamageText},
        {iPurchase, clrBought, arrPurchaseText, arrGear},
        {iMiss, clrMissed, arrMissText},
        {iVote, clrVoted, arrCallText},
        {iVote, clrVoted, arrYesText},
        {iVote, clrVoted, arrPassText},
        {iHit, clrDamage, arrRepeatText},
        {iPurchase, clrBought, arrSecondBuy, arrSmg}
    };

    const auto itPopup = std::ranges::find_if(
        vPopups,
        [&](const SPopup &oPopup)
        {
            return oPopup.sKey == sWin + "Event Logs" || oPopup.sKey == sEvents || oPopup.sKey == sEvents + ".rgb";
        });

    const bool bReduced = Effective(sLog + "Reduce Motion") != 0;
    const bool bFirst = mMotion.try_emplace("hud/logs/ready", 1.f).second;

    // Keep the resting preview to two distinct categories. While editing, play
    // the observed events in order, then retire them from the top of the stack.
    int iAvailable = 0;

    for (auto &oRow : arrRows)
        if (iEnabled & oRow.iFlag)
            ++iAvailable;

    const float fElapsed = itPopup == vPopups.end() ? 0.f : std::max(0.f, fTime - itPopup->fStart);
    constexpr float fAddInterval = .55f, fRemoveInterval = .30f;
    const float fRetire = 1.8f + iAvailable * fAddInterval;
    const float fClock = fmodf(fElapsed, fRetire + iAvailable * fRemoveInterval + 1);
    const int iCapacity = clamp(int((vMenuOrigin.y / fHudScale - 4) / 33), 2, int(std::size(arrRows)));
    const int iEnd = bReduced ? iAvailable : std::min(iAvailable, 2 + int(fClock / fAddInterval));
    const int iExpired = bReduced ? 0 : std::max(0, int((fClock - fRetire) / fRemoveInterval));
    int iSeen = 0, iOrdinal = 0, iResting = 0;
    float fSlots = 0, fHeight = 0;

    for (size_t nIndex = 0; nIndex < std::size(arrRows); ++nIndex)
    {
        auto &oRow = arrRows[nIndex];
        bool bPresent = false;

        if (iEnabled & oRow.iFlag)
        {
            if (itPopup == vPopups.end())
            {
                bPresent = !(iSeen & oRow.iFlag) && iResting < 2;

                if (bPresent)
                    ++iResting;

                iSeen |= oRow.iFlag;
            }
            else
                bPresent = iOrdinal >= std::max(iExpired, iEnd - iCapacity) && iOrdinal < iEnd;

            ++iOrdinal;
        }

        float &fPhase = mMotion["hud/logs/row/" + to_string(nIndex)];

        if (bFirst || bReduced)
            fPhase = float(bPresent);
        else
            fPhase = clamp(fPhase + fDelta / (bPresent ? .18f : -.15f), 0.f, 1.f);

        oRow.fAlpha = fPhase * fPhase * (3 - 2 * fPhase);

        if (oRow.fAlpha <= 0)
            continue;

        if (oRow.vRuns.data() == arrRepeatText)
        {
            // One capsule accumulates successive hits. Interpolate the offline
            // total to the observed 9,346 over 30 hits and retain it during exit.
            float &fLast = mMotion["hud/logs/streak"];
            const float fAge = fClock - std::max(0, iOrdinal - 2) * fAddInterval;

            if (bPresent)
                fLast = bReduced ? 30.f : clamp(1.f + floorf(fAge / .08f), 1.f, 30.f);

            const int iCount = int(fLast), iTotal = (9346 * iCount + 15) / 30;
            auto &sSuffix = std::span(arrRepeatText).back().sLabel;

            sSuffix = format(" for {} damage (0 health left)", iTotal);

            if (iCount > 1)
                sSuffix += format(" [x{}]", iCount);
        }

        // A retiring first row moves up with its successor so their baselines
        // stay one full pitch apart. Keep the trailing rows spaced on close.
        oRow.fOffset = fSlots * 33;

        if (itPopup != vPopups.end() && !bPresent && fSlots == 0)
            oRow.fOffset -= (1 - oRow.fAlpha) * 33;

        fHeight = std::max(fHeight, oRow.fOffset + 28);
        fSlots += itPopup == vPopups.end() && iResting == 2 ? 1.f : oRow.fAlpha;
    }

    if (fHeight == 0)
        return;

    const float fIcon = Effective(sLog + "Hide Icons") ? 0.f : 1.f;

    if (bReduced)
        mMotion["hud/logs/icon"] = fIcon;

    const float fShow = oItems.Animate("hud/logs/icon", fIcon, 24, fIcon);
    const float fInset = 13 + fShow * 22;
    const float fBackground = clamp(Effective(sLog + "Background Opacity", 100), 0, 100) * .006f;
    const float fLine = clamp(Effective(sLog + "Line Opacity", 100), 0, 100) * .01f;
    float fCurrentScale = fHudScale, fWidth = 0;

    auto fnMeasure = [&]
    {
        fWidth = 0;

        for (auto &oRow : arrRows)
        {
            if (oRow.fAlpha <= 0)
                continue;

            oRow.fWidth = (fInset + 11) * fCurrentScale;

            for (auto &oRun : oRow.vRuns)
                oRow.fWidth += oItems.Width(oRun.sLabel, fFontSize * fCurrentScale, pLogFont);

            for (auto &oItem : oRow.vItems)
                oRow.fWidth += (oItem.fWidth + 4) * fCurrentScale;

            fWidth = std::max(fWidth, oRow.fWidth);
        }
    };

    fnMeasure();

    float fCurrentX = 7 * fHudScale, fCurrentY = 7 * fHudScale, fRoom = vPopupLimit.x - 14 * fHudScale;

    if (!pConfig->oUi.mNumbers.contains("hud/logs/x") && rcWatermark.fWidth && rcWatermark.fY < (fHeight + 7) * fHudScale)
    {
        if (rcWatermark.fX >= .65f * fWidth + 14 * fHudScale)
            fRoom = rcWatermark.fX - 14 * fHudScale;
        else if (rcWatermark.Right() + fWidth + 14 * fHudScale <= vPopupLimit.x)
            fCurrentX = vPopupLimit.x - fWidth - 7 * fHudScale;
        else if (rcWatermark.Bottom() + (5 + fHeight) * fHudScale <= vMenuOrigin.y)
            fCurrentY = rcWatermark.Bottom() + 5 * fHudScale;
        else
        {
            // A wide watermark can fill the top margin on a short client.
            float fBelow = vPopupLimit.y - vMenuOrigin.y - 766 - 7 * fHudScale;

            fCurrentScale = std::min(fHudScale, std::max(.6f * fHudScale, fBelow / fHeight));
            fCurrentY = vPopupLimit.y - 7 * fHudScale - fHeight * fCurrentScale;
        }
    }

    fCurrentScale = std::min(fCurrentScale, fHudScale * std::max(.1f, fRoom / fWidth));

    if (fCurrentScale != fHudScale)
        fnMeasure();

    // Compact the vertical padding first on short clients. Keep the type at its
    // normal scale and the same drag bounds on both sides of the initial press.
    float fUnit = fCurrentScale;
    const float fMargin = 2 / fScale;

    if (fCurrentX + fWidth + fMargin > vMenuOrigin.x && fCurrentY < vMenuOrigin.y && vMenuOrigin.y > 2 * fMargin)
    {
        const float fTop = floorf(vMenuOrigin.y * fScale) / fScale;

        fCurrentY =
            clamp(floorf((fTop - fHeight * fCurrentScale) * fScale) / fScale - fMargin, std::min(fCurrentY, fMargin), fCurrentY);
        fUnit = std::min(fCurrentScale, (fTop - fMargin - roundf(fCurrentY * fScale) / fScale) / fHeight);
    }

    auto rcBox = HudPosition("logs", {fCurrentX, fCurrentY, fWidth, fHeight * fUnit});

    for (auto &oRow : arrRows)
    {
        if (oRow.fAlpha <= 0)
            continue;

        const CScopedValue oFade(fAlpha, fAlpha * oRow.fAlpha);
        SBox rcPill{rcBox.fX - 26 * (1 - oRow.fAlpha) * fCurrentScale, rcBox.fY + oRow.fOffset * fUnit, oRow.fWidth, 28 * fUnit};

        HudPanel(rcPill, 14 * fUnit, CColor::Rgb(0x0e0e12), fBackground);

        for (int iIndex = 3; iIndex >= 0; --iIndex)
        {
            float fCurrentWidth = (2 + 4 * iIndex) * fUnit;
            float fLeft = rcPill.fX + 4 * fUnit - fCurrentWidth * .5f;
            Color clrGlow = CColor::Alpha(oRow.clrTint, (iIndex ? .19f / iIndex : 1.f) * fLine);

            oItems.Gradient(
                {fLeft, rcPill.Cy() - 10 * fUnit, fCurrentWidth, 10 * fUnit},
                CColor::Alpha(clrGlow, 0),
                clrGlow,
                0,
                true);
            oItems.Gradient({fLeft, rcPill.Cy(), fCurrentWidth, 10 * fUnit}, clrGlow, CColor::Alpha(clrGlow, 0), 0, true);
        }

        if (fShow > 0)
        {
            const float fCenterX = rcPill.fX + 20 * fCurrentScale, fCenterY = rcPill.Cy();
            const Color clrTint = CColor::Alpha(oRow.clrTint, fShow), clrDark = CColor::Rgb(0x111117, int(255 * fShow));
            const float fPixelScale = fCurrentScale * fScale;
            auto fnAt = [&](float fX1, float fY1)
            {
                return oItems.Pos(fCenterX + fX1 * fCurrentScale, fCenterY + fY1 * fCurrentScale);
            };

            auto fnStroke = [&](float fX1, float fY1, float fX2, float fY2, Color clrColor)
            {
                pDraw->AddLine(fnAt(fX1, fY1), fnAt(fX2, fY2), CColor::Alpha(clrColor, fAlpha), 1.25f * fPixelScale);
            };

            if (oRow.iFlag == iHit)
            {
                pDraw->AddCircle(fnAt(0, 0), 6 * fPixelScale, CColor::Alpha(clrTint, fAlpha), 32, 1.25f * fPixelScale);

                for (float fDirection : {-1.f, 1.f})
                {
                    fnStroke(3 * fDirection, 0, 6 * fDirection, 0, clrTint);
                    fnStroke(0, 3 * fDirection, 0, 6 * fDirection, clrTint);
                }
            }
            else if (oRow.iFlag == iMiss)
            {
                oItems.Dot(fCenterX, fCenterY, 6.5f * fCurrentScale, clrTint);
                fnStroke(-2, -2, 2, 2, clrDark);
                fnStroke(-2, 2, 2, -2, clrDark);
            }
            else if (oRow.iFlag == iVote)
            {
                fnStroke(-4, -3, -2, -1, clrTint);
                fnStroke(-2, -1, 3, -6, clrTint);
                fnStroke(-5, 0, -2, 4, clrTint);
                fnStroke(-2, 4, 5, -3, clrTint);
            }
            else
            {
                oItems.Icon(fCenterX, fCenterY, 0xf07a, clrTint, 14 * fCurrentScale);
                oItems.Dot(fCenterX + 5 * fCurrentScale, fCenterY + 3 * fCurrentScale, 4 * fCurrentScale, clrDark);
                oItems.Dot(fCenterX + 5 * fCurrentScale, fCenterY + 3 * fCurrentScale, 3.3f * fCurrentScale, clrTint);
                fnStroke(3, 3, 4, 4, clrDark);
                fnStroke(4, 4, 6, 2, clrDark);
            }
        }

        fCurrentX = rcPill.fX + fInset * fCurrentScale;

        for (auto &oRun : oRow.vRuns)
        {
            oItems.Literal(fCurrentX, rcPill.Cy(), oRun.sLabel, oRun.clrTint, fFontSize * fCurrentScale, 0, pLogFont);
            fCurrentX += oItems.Width(oRun.sLabel, fFontSize * fCurrentScale, pLogFont);
        }

        for (auto &oItem : oRow.vItems)
        {
            if (auto hTexture = pGraphics->Image(oItem.pszKey, 15 * fCurrentScale * fScale))
                pDraw->AddImage(
                    hTexture,
                    oItems.Pos(fCurrentX, rcPill.Cy() - 7.5f * fCurrentScale),
                    oItems.Pos(fCurrentX + oItem.fWidth * fCurrentScale, rcPill.Cy() + 7.5f * fCurrentScale),
                    {0, 0},
                    {1, 1},
                    CColor::Alpha(oRow.clrTint, fAlpha));

            fCurrentX += (oItem.fWidth + 4) * fCurrentScale;
        }
    }
}
