#include "UI/Menu/Menu.h"
#include "UI/Hud/HudAppearance.h"
#include "UI/Motion/HudTransitions.h"

#include "UI/Hud/Watermark/WatermarkIcons.h"
#include "UI/Hud/Watermark/WatermarkPreview.h"
#include "UI/Hud/Watermark/WatermarkStats.h"

// Mask bits follow the picker. Display order follows the on-screen strip.
SBox CMenu::DrawWatermark(float fHudScale)
{
    constexpr char szBase[] = "3//MISCELLANEOUS/Windows/Watermark";

    if (!Effective(szBase, 1))
        return {};

    const string sMark = string(szBase) + "/";
    int iMask = Effective(sMark + "Items", CMenuDefaults::iWatermarkDefault);
    const auto &oIo = ImGui::GetIO();
    const bool bFrozen = pWatermarkSampler && pWatermarkSampler->Frozen();
    const auto oNet = CWatermarkPreview::Read(bFrozen ? 0 : fTime);

    iMask = oNet.Visible(iMask & 0x7fffff);

    if (!iMask)
        return {};

    constexpr int iHardwareMask = 0x1f0;
    const bool bHardware = (iMask & iHardwareMask) != 0;
    const bool bSample = bHardware || (iMask & (1 << 3));

    if (bSample && !pWatermarkSampler)
        pWatermarkSampler = std::make_shared<CWatermarkSampler>();

    const SWatermarkStats oEmpty;
    const auto &oStats = bSample ? pWatermarkSampler->Sample(oIo.DeltaTime, bHardware) : oEmpty;

    if (oStats.vCorePercent.empty())
        iMask &= ~(1 << 7);

    if (!iMask)
        return {};

    // The default tier fits the menu on small clients. Keep its watermark at least as large as the previous tier.
    if (Effective("$Windows Scale", 2) == 2)
        fHudScale = std::max(fHudScale, .8f / fScale);

    const int iFpsMode = Effective(sMark + "FPS Statistics");
    const int iRamMode = Effective(sMark + "RAM Details");
    const int iPrediction = Effective(sMark + "Prediction Units");
    const bool bAvatar = Effective(sMark + "Display Avatar", 1) != 0;
    const bool bHighLoad = Effective(sMark + "Show Max CPU Load") != 0;
    const bool bHighFreq = Effective(sMark + "Show Max CPU Frequency") != 0;
    const bool bLiveFps = (iMask & (1 << 3)) && !bFrozen;

    if (bLiveFps)
        oFrameReadout.Step(ImGui::GetFrameCount(), oIo.DeltaTime, oIo.Framerate, oStats.fLow1Fps, oStats.bUnstable);

    const bool bSpike = bLiveFps ? oFrameReadout.bUnstable : oStats.bUnstable;
    const bool bUnstable =
        Effective(sMark + "Show FPS Instability", 1) && (bSpike || CWatermarkPreview::eDemo == CWatermarkPreview::All);
    const float fFps = bLiveFps ? roundf(oFrameReadout.fFps) : oIo.Framerate;
    const float fLowFps = bLiveFps ? oFrameReadout.fLow : oStats.fLow1Fps;
    const string sLow = fLowFps > 0 ? format("{:.0f}", fLowFps) : "--";
    string sRate = format("{:.0f} FPS", fFps);

    if (iFpsMode == 1)
        sRate = sLow + " FPS (1%L)";

    if (iFpsMode == 2)
        sRate += " " + sLow + " (1%L)";

    auto fnPercent = [](int iCount)
    {
        return iCount < 0 ? string("--%") : to_string(iCount) + "%";
    };

    auto fnGhz = [](int iCount)
    {
        return iCount < 0 ? string("--") : format("{:.2f}", iCount * .001);
    };

    string sMemory = fnPercent(oStats.iRamPercent) + " MEM";

    if (iRamMode)
    {
        const auto sUsed =
            oStats.dRamTotalGiB ? format("{:.1f} / {:.1f} GB", oStats.dRamUsedGiB, oStats.dRamTotalGiB) : "-- / -- GB";

        sMemory = iRamMode == 1 ? sUsed : sUsed + " (" + fnPercent(oStats.iRamPercent) + ")";
    }

    string sLead = format("PRED {:+} MS", oNet.iLead);
    const float fTicks = oNet.iLead / 15.625f;

    if (iPrediction == 1)
        sLead = format("PRED {:+.1f} T", fTicks);

    if (iPrediction == 2)
        sLead += format(" ({:+.1f}T)", fTicks);

    SYSTEMTIME oNow{};

    GetLocalTime(&oNow);

    const int iCores = int(oStats.vCorePercent.size());
    const float fStrip = std::max(0.f, 3.f * std::min(iCores, 64) - 1);
    const int iCaution = 1, iDanger = 2;
    auto fnLoadColor = [](int iLoad, int iLowLimit, int iHighLimit)
    {
        return int(iLoad >= iLowLimit) + int(iLoad >= iHighLimit);
    };

    struct SCell
    {
        string sLabel;
        float fSymbol = 15;
        int iSeverity = 0;
        bool bShowArrow = false;
        string sPeak;
        float fArrowOffset = 0;
        float fWidth = 0;
    };

    // System counters come from Windows. Match, transport and server values are local examples.
    SCell arrCells[] = {
        {"", 29},
        {"0 KD"},
        {format("{} SPEED", oNet.iSpeed)},
        {sRate,
            13,
            bUnstable || (fFps > 0 && fFps < 30) ? iDanger
            : fFps < 60                          ? iCaution
                                                 : 0},
        {fnPercent(oStats.iGpuPercent) + " GPU", 17, fnLoadColor(oStats.iGpuPercent, 90, 98)},
        {fnPercent(oStats.iCpuPercent) + (bHighLoad ? " / " : " CPU"),
            15,
            fnLoadColor(oStats.iCpuPercent, 70, 90),
            false,
            bHighLoad ? " " + fnPercent(oStats.iMaxCpuPercent) + " CPU" : ""},
        {fnGhz(oStats.iCpuMHz) + (bHighFreq ? " / " : " GHz"),
            15,
            0,
            false,
            bHighFreq ? " " + fnGhz(oStats.iMaxCpuMHz) + " GHz" : ""},
        {"", fStrip},
        {sMemory, 17, fnLoadColor(oStats.iRamPercent, 61, 86)},
        {format("{} MS", oNet.iDelay), 17, fnLoadColor(oNet.iDelay, 80, 150)},
        {"0.0% DLV ", 17, iCaution, true},
        {format("VAR ±{} MS", oNet.iDeviation), 15, iCaution},
        {"DISCONNECTED", 17, iDanger},
        {"1.0% LOSS ", 17, iDanger, true},
        {"0.0% LATE ", 15, iCaution, true},
        {"JITTER 5 MS", 19, iCaution},
        {format("RCV {:+} MS", oNet.iReceived), 17, oNet.iReceived < 0 ? iCaution : 0},
        {sLead},
        {format("↓{}K / ↑{}K", oNet.iIncoming, oNet.iOutgoing)},
        {oNet.bRemote ? "192.0.2.1:27015" : "Local Server"},
        {pConfig->sPreset, 18},
        {CMenuDefaults::szProfileName, 13},
        {format("{}:{:02}", oNow.wHour, oNow.wMinute)}
    };

    constexpr string_view sOrder = "0lk3m85674129abcdefghij";
    static_assert(
        std::size(arrCells) == sOrder.size() && std::ranges::is_permutation(sOrder, string_view(CMenuDefaults::szWatermarkOrder)));

    // The three reference strips keep the gaps between readouts nearly constant.
    // The glyphs, monogram and portrait change size along with the type.
    const int iDensity = clamp(Effective(sMark + "Density", 1), 0, 2);

    // Name and monogram have separate optical baselines from the numeric runs.
    struct SMetrics
    {
        float fGlyph, fPortrait, fText, fName, fNameY, fUserIconY, fMarkScale, fMarkX, fMarkY;
    };

    constexpr SMetrics arrStyles[] = {
        {.86f, 20, 17, 16.5f, .56f, 1, .93f, -1, .65f},
        {1, 24, 20.3125f, 20.0625f, .20f, 0, 1.06f, -.75f, -.25f},
        {1.1f, 30, 22, 22, 0, 0, 1.1f, 0, 0}
    };

    constexpr size_t nUsername = 21;
    const auto &oStyle = arrStyles[iDensity];
    const float fGlyphScale = oStyle.fGlyph, fPortrait = oStyle.fPortrait;
    const float fSize = oStyle.fText * fHudScale, fNameSize = oStyle.fName * fHudScale;
    const float fGap = 14 * fHudScale, fPad = 14 * fHudScale;

    // The regular font lacks U+2195. Keep the preceding space in the text run.
    const string sArrow = "↕";
    const float fArrowSize = fSize * .65f;

    // Only the up arrow needs the regular font. Keep both numeric runs in the same weight as other readings.
    const string sUp = "↑";
    const float fUpWidth = bHighLoad || bHighFreq ? oItems.Width(sUp, fSize, pFont) : 0.f;
    float fExtent = 0;
    size_t nLast = 0;

    for (char chCode : sOrder)
    {
        const auto nIndex = string_view(CMenuDefaults::szWatermarkOrder).find(chCode);

        if (!(iMask & (1 << nIndex)))
            continue;

        nLast = nIndex;

        auto &oField = arrCells[nIndex];

        if (nIndex != 7)
            oField.fSymbol = roundf(oField.fSymbol * fGlyphScale);

        oField.fWidth = oField.fSymbol * fHudScale;

        if (!oField.sLabel.empty())
        {
            const bool bExtended = oField.bShowArrow || std::ranges::any_of(
                                                            oField.sLabel,
                                                            [](unsigned char chValue)
                                                            {
                                                                return chValue >= 128;
                                                            });

            const float fEm = nIndex == nUsername ? fNameSize : fSize;
            float fWidth = (bExtended ? pFont : pBold)->CalcTextSizeA(fEm * fScale, FLT_MAX, 0, oField.sLabel.c_str()).x / fScale;

            if (oField.bShowArrow)
            {
                oField.fArrowOffset = fWidth;
                fWidth += oItems.Width(sArrow, fArrowSize, pIcons);
            }
            else if (!oField.sPeak.empty())
            {
                oField.fArrowOffset = fWidth;
                fWidth += fUpWidth + pBold->CalcTextSizeA(fSize * fScale, FLT_MAX, 0, oField.sPeak.c_str()).x / fScale;
            }

            oField.fWidth += 6 * fHudScale + roundf(fWidth / fHudScale) * fHudScale;
        }

        fExtent += (fExtent ? fGap : 0) + oField.fWidth;
    }

    const float fTail = bAvatar ? fGap + (fPortrait + 6) * fHudScale : fPad;
    const float fCurrentWidth = std::min(std::max(1.f, vPopupLimit.x - 14 * fHudScale), fPad + fExtent + fTail);
    const float fHeight = (fPortrait + 12) * fHudScale;
    const int iPosition = clamp(Effective(sMark + "Position", 2), 0, 5);
    const float fAlign = iPosition < 3 ? iPosition / 2.f : (5 - iPosition) / 2.f;
    float fCurrentX = 7 * fHudScale + (vPopupLimit.x - 14 * fHudScale - fCurrentWidth) * fAlign;
    const float fCurrentY = iPosition < 3 ? 6 * fHudScale : vPopupLimit.y - fHeight - 6 * fHudScale;
    const SBox rcBox = HudPosition("watermark/" + to_string(iPosition), {fCurrentX, fCurrentY, fCurrentWidth, fHeight});
    const auto sColors = sMark + "Additional Colors", sBars = sMark + "CPU Core Colors";
    const Color clrNormal = CHudTitle::Text();
    const Color clrWarn = Effective(sColors, CColor::Rgb(0xe1a587)), clrAlert = Effective(sColors + "1", CColor::Rgb(0xff3250));

    const Color clrBackground = Effective(sColors + "2", CHudTitle::Background());
    const float fOpacity = (clrBackground >> 24) / 255.f;
    const float fUnit = 1.25f * fHudScale;

    CHudPainter{oItems, *pDraw, *pGraphics, fScale, fAlpha * fOpacity}
        .Plate(rcBox, 16 * fUnit, 9 * fUnit, (clrBackground & 0xffffff) | (128u << 24), CHudTitle::Shadow());

    if (bAvatar)
        Avatar(rcBox.Right() - (6 + fPortrait * .5f) * fHudScale, rcBox.Cy(), fPortrait * .5f * fHudScale);

    SBox rcView{rcBox.fX + fPad, rcBox.fY, std::max(1.f, rcBox.fWidth - fPad - fTail), rcBox.fHeight};
    const float fInk = std::min(fPad * .5f, 3 * fHudScale + 1 / fScale);
    const CItems::CClipScope oClip(oItems, {rcView.fX - fInk, rcView.fY, rcView.fWidth + 2 * fInk, rcView.fHeight});
    const float fOver = std::max(0.f, fExtent - rcView.fWidth);

    fCurrentX = rcView.fX - fOver * clamp(.5f - .62f * cosf(fTime * 62.f / std::max(100.f, fOver / fHudScale)), 0.f, 1.f);

    const float fCenterY = rcBox.Cy() - 2 * fHudScale;

    for (char chCode : sOrder)
    {
        const size_t nIndex = string_view(CMenuDefaults::szWatermarkOrder).find(chCode);
        auto &oField = arrCells[nIndex];

        if (!oField.fWidth)
            continue;

        const float fCenterX = fCurrentX + oField.fSymbol * .5f * fHudScale;

        if (nIndex == 0)
            oItems.Monogram(
                fCenterX + oStyle.fMarkX * fHudScale,
                fCenterY + oStyle.fMarkY * fHudScale,
                fHudScale * oStyle.fMarkScale);
        else if (nIndex == 7)
        {
            const Color clrIdle = Effective(sBars, CColor::Rgb(0xb4b9d2)), clrMid = Effective(sBars + "1", CColor::Rgb(0xffd2be));
            const Color clrBusy = Effective(sBars + "2", CColor::Rgb(0xff6e82));
            const float fCurrentPitch = (fStrip + 1) / iCores;

            for (int iKey = 0; iKey < iCores; ++iKey)
            {
                float fLoad = .01f * oStats.vCorePercent[iKey];

                fLoad = oItems.Animate("wm/bar/" + to_string(iKey), fLoad, 18, fLoad);

                const float fCurrentHeight = std::max(2.f, 15 * fLoad);
                const Color clrColor =
                    fLoad <= .5f ? CColor::Mix(clrIdle, clrMid, fLoad * 2) : CColor::Mix(clrMid, clrBusy, fLoad * 2 - 1);

                oItems.Fill(
                    {fCurrentX + fCurrentPitch * iKey * fHudScale,
                        fCenterY + (7 - fCurrentHeight) * fHudScale,
                        fCurrentPitch * .66667f * fHudScale,
                        fCurrentHeight * fHudScale},
                    clrColor,
                    .45f * fHudScale);
            }
        }
        else
        {
            const string sKey = "wm/" + to_string(nIndex);
            const float fWarm = float(oField.iSeverity > 0), fRed = float(oField.iSeverity == iDanger);
            const float fWarning = oItems.Animate(sKey + "/warn", fWarm, 17, fWarm);
            const Color clrTint = CColor::Mix(clrWarn, clrAlert, oItems.Animate(sKey + "/critical", fRed, 17, fRed));

            // Tighten the final gap only when the portrait follows the name.
            const float fOffset = nIndex == nUsername && nIndex == nLast && bAvatar && iDensity != 2 ? fHudScale : 0.f;
            const float fIconY = fCenterY + (nIndex == nUsername ? oStyle.fUserIconY * fHudScale : 0.f);

            CWatermarkIcons::Draw(
                pDraw,
                oItems.Pos(fCenterX + fOffset, fIconY),
                fScale * fHudScale * fGlyphScale,
                CColor::Alpha(CColor::Mix(CTheme::clrAccent, clrTint, fWarning), fAlpha),
                int(nIndex),
                pIcons,
                CWatermarkIcons::ESurface::Strip);

            const float fLeft = fCurrentX + (oField.fSymbol + 6) * fHudScale + fOffset;
            const Color clrText = CColor::Mix(clrNormal, clrTint, fWarning);

            if (nIndex == nUsername && oStyle.fNameY)
            {
                const CScopedValue oFlags(pDraw->Flags, pDraw->Flags | ImDrawListFlags_TextNoPixelSnap);

                oItems.Literal(
                    fLeft - .125f * fHudScale,
                    fCenterY + oStyle.fNameY * fHudScale,
                    oField.sLabel,
                    clrText,
                    fNameSize,
                    0,
                    pBold);
            }
            else
                oItems.Literal(fLeft, fCenterY, oField.sLabel, clrText, fSize, 0, oField.bShowArrow ? pFont : pBold);

            if (oField.bShowArrow)
                oItems.Literal(fLeft + oField.fArrowOffset, fCenterY, sArrow, clrText, fArrowSize, 0, pIcons);
            else if (!oField.sPeak.empty())
            {
                oItems.Literal(fLeft + oField.fArrowOffset, fCenterY, sUp, clrText, fSize, 0, pFont);
                oItems.Literal(fLeft + oField.fArrowOffset + fUpWidth, fCenterY, oField.sPeak, clrText, fSize, 0, pBold);
            }
        }

        fCurrentX += oField.fWidth + fGap;
    }

    return rcBox;
}
