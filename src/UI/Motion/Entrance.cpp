#include "UI/Motion/Entrance.h"
#include "UI/Menu/Menu.h"
#include "UI/Hud/HudAppearance.h"

void CMenu::DrawToastPlate(SBox rcArea, const CEntrance::SFrame &oFrame)
{
    const auto vBase = ImGui::ColorConvertU32ToFloat4(CHudTitle::Background());
    const auto vAccent = ImGui::ColorConvertU32ToFloat4(CTheme::clrAccent);
    const float fLight = .299f * vBase.x + .587f * vBase.y + .114f * vBase.z;
    float fHue, fSaturation, fValue;

    ImGui::ColorConvertRGBtoHSV(vAccent.x, vAccent.y, vAccent.z, fHue, fSaturation, fValue);

    auto fnTint = [&](float fChroma, float fBrightness, float fOpacity)
    {
        ImVec4 vColor{0, 0, 0, fOpacity};

        ImGui::ColorConvertHSVtoRGB(fHue, fChroma, fBrightness, vColor.x, vColor.y, vColor.z);

        return ImGui::ColorConvertFloat4ToU32(vColor);
    };

    const float fUnit = CMenuMetrics::fCanvasScale * fScale;
    const float fPulse = std::clamp(oFrame.fOpacity, 0.f, 1.f);
    const float fStrength = .8f + .2f * fPulse;
    const float fOffset = 4 * fUnit * fPulse;
    SPanelPaint oPaint;

    oPaint.eLayer = SPanelPaint::ELayer::Entrance;
    oPaint.clrFill = fLight < .5f ? fnTint(.376f + .2f * fSaturation, .094f + .288f * fLight, .60f)
                                  : fnTint(.05f + .1f * fSaturation, .92f + .12f * (fLight - .5f), .60f);
    oPaint.clrEdge = fnTint(.9f * fSaturation, fValue, 1);
    oPaint.clrShadow = CColor::Alpha(CTheme::clrAccent, fStrength);
    oPaint.vOffset = {fOffset * cosf(oFrame.fGlowAngle), fOffset * sinf(oFrame.fGlowAngle)};
    oPaint.fRadius = 24 * fUnit;
    oPaint.fReach = 15 * fUnit * fStrength;
    oPaint.fBorder = 8 * fUnit;
    oPaint.fOpacity = fAlpha;

    pGraphics->Panel().Draw(
        *pDraw,
        oItems.Pos(rcArea.fX, rcArea.fY),
        oItems.Pos(rcArea.Right(), rcArea.Bottom()),
        pGraphics->Backdrop().Hud(),
        oPaint);
}

void CMenu::DrawEntrance()
{
    const auto oFrame = CEntrance::Sample(fIntro);

    if (oFrame.fOpacity <= 0 || fAlpha <= 0 || fScale <= 0)
        return;

    const CStateRestore oRestore(vOrigin, fScale, fAlpha);
    const float fRoom = ImGui::GetIO().DisplaySize.x / fScale;

    fScale *= oFrame.fScale;
    fAlpha *= oFrame.fOpacity;
    vOrigin = {oFrame.Left(fRoom) / oFrame.fScale, oFrame.Top() / oFrame.fScale};

    // The compact shell was rounded independently of the 80% content grid.
    const SBox rcArea{0, 0, oFrame.Width() / oFrame.fScale, oFrame.Height() / oFrame.fScale};

    DrawToastPlate(rcArea, oFrame);
    oItems.Fill({28, 15, 52, 51}, CColor::Rgb(0x0e1522, 236), 14);
    {
        // The compact HX has two opaque layers. Correct their combined
        // coverage so the mark fades with the text instead of lingering.
        const CScopedValue oMarkAlpha(fAlpha, fAlpha / (1.f + .75f * fAlpha * (1.f - fAlpha)));

        oItems.Monogram(53.5f, 39.5f, .87f);
    }

    const bool bCompact = oFrame.Compact();

    oItems.Text(107.4f, 27, "hexsync", CColor::Rgb(0xc9cbcf), 23, 0, pBold);
    oItems.Text(
        107.4f,
        bCompact ? 52.f : 53.f,
        oFrame.iStep == 10 ? "Initialization complete" : "Initialization in progress",
        CColor::Rgb(0x888991),
        22.1f);
    oItems.Text(
        bCompact ? 357.f : 358.f,
        bCompact ? 26.f : 27.f,
        to_string(oFrame.iStep) + " of 10",
        CColor::Rgb(0x8d8e94),
        22,
        1,
        pBold);
}
