#include "UI/Localization/Language.h"
#include "UI/Menu/Menu.h"
#include "UI/Theme/MenuStyle.h"
#include "imgui_stdlib.h"
#include <array>

struct SInputAppearance
{
    SInputAppearance(ImFont *pFont, float fSize, float fPadding, float fHeight, float fScale)
    {
        ImGui::PushFont(pFont, fSize * fScale);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {fPadding * fScale, (fHeight - fSize) * fScale / 2});
        ImGui::PushStyleColor(ImGuiCol_Text, CTheme::clrInk);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, CTheme::clrDim);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, 0u);
    }

    ~SInputAppearance()
    {
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();
        ImGui::PopFont();
    }

    SInputAppearance(const SInputAppearance &) = delete;
    SInputAppearance &operator=(const SInputAppearance &) = delete;
};

void CItems::FieldBox(SBox rcArea, float fHover)
{
    Fill(rcArea, CColor::Mix(CTheme::clrField, CMenuStyle::FieldHovered(), fHover), 7);
    Border(rcArea, 7, CMenuStyle::CardBorder());
}

bool CItems::Hover(SBox rcArea) const
{
    return oHost.bInput && !oHost.bUsed && rcArea.Has(oHost.fX, oHost.fY) &&
           ImGui::IsMouseHoveringRect(Pos(rcArea.fX, rcArea.fY), Pos(rcArea.Right(), rcArea.Bottom()));
}

float CItems::Ease(const string &sId, float fTarget, float fInitial, float fDuration, float *pPrevious)
{
    const int iFrame = ImGui::GetFrameCount();

    if (iFrame - iLastSweep >= 120)
    {
        const auto fnExpired = [iFrame](const auto &oEntry)
        {
            return oEntry.second.Frame() < iFrame - 1;
        };

        std::erase_if(mTweens, fnExpired);
        iLastSweep = iFrame;
    }

    auto &oTrack = mTweens.try_emplace(sId, fInitial).first->second;

    if (oTrack.Frame() < iFrame - 1 || oTrack.Frame() > iFrame)
        oTrack = CTween(fInitial);

    if (pPrevious)
        *pPrevious = oTrack.Value();

    return oTrack.Update(fTarget, iFrame, oHost.fDelta, fDuration);
}

bool CItems::Click(SBox rcArea, int iButton)
{
    if (!Hover(rcArea))
        return false;

    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    if (!ImGui::IsMouseClicked(iButton))
        return false;

    oHost.bUsed = true;

    return true;
}

bool CItems::Tap(SBox rcArea)
{
    if (!Hover(rcArea))
        return false;

    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    auto &oIO = ImGui::GetIO();
    auto vPressPosition = oIO.MouseClickedPos[0];

    if (!ImGui::IsMouseReleased(0) ||
        !rcArea.Has(vPressPosition.x / oHost.fScale - oHost.vOrigin.x, vPressPosition.y / oHost.fScale - oHost.vOrigin.y) ||
        oIO.MouseDragMaxDistanceSqr[0] >= oIO.MouseDragThreshold * oIO.MouseDragThreshold)
        return false;

    oHost.bUsed = true;

    return true;
}

bool CItems::Drag(SBox rcArea, const string &sId)
{
    if (Click(rcArea))
        oHost.sDrag = sId;

    return oHost.bInput && oHost.sDrag == sId && ImGui::IsMouseDown(0);
}

bool CItems::Button(SBox rcArea, const string &sId, const string &sText, int iGlyph, Color clrTint, bool bSelected)
{
    float fHover = Animate("hover" + sId, Hover(rcArea) ? 1.f : 0.f, 22);

    Fill(rcArea, CColor::Alpha(CMenuStyle::Hover(), bSelected ? 1.f : fHover), 9);

    if (iGlyph)
    {
        const bool bToolbar = sText.empty() && (iGlyph == 0xf0c7 || iGlyph == 0xf002);

        Icon(rcArea.fX + (sText.empty() ? rcArea.fWidth / 2 : 19), rcArea.Cy(), iGlyph, bSelected ? CTheme::clrAccent : clrTint, bToolbar ? 17.f : 16.f);
    }

    if (!sText.empty())
        Text(rcArea.fX + (iGlyph ? 39 : 14), rcArea.Cy(), sText, bSelected ? CTheme::clrAccent : clrTint, 21.5f, 0, nullptr, rcArea.fWidth - (iGlyph ? 44 : 18));

    return Click(rcArea);
}

bool CItems::Tool(float fX, float fY, int iGlyph, string sHint, Color clrTint)
{
    SBox rcArea{fX - 18, fY - 18, 36, 36};

    if (Hover(rcArea))
    {
        oHost.sHint = sHint;
        oHost.rcHintBox = rcArea;
    }

    return Button(rcArea, format("{}{}{}", sHint, (int)fX, (int)fY), "", iGlyph, clrTint);
}

bool CItems::PresetName(SBox rcRow, SPopup &oPopup, string &sName, Color clrText)
{
    constexpr float fSize = SControlText::fLabel;
    const float fLeft = rcRow.fX + 15;
    const float fCenter = rcRow.Cy() - .5f;
    const float fLimit = std::max(1.f, rcRow.Right() - 74.25f - fLeft);
    const bool bEditing = oPopup.sKey == sName;
    auto &sDraft = oPopup.oValue.sLabel;
    const CScopedValue oLiteral(bLiteral, true);
    const float fWidth = std::min(fLimit, Width(bEditing ? sDraft : sName, fSize));
    SBox rcName{fLeft, fCenter - fSize * .5f, fWidth, fSize};
    const bool bOnName = Hover(rcName);
    const bool bStart = !bEditing && bOnName && ImGui::IsMouseClicked(0);

    if (bOnName)
        ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);

    if (bStart)
    {
        oHost.FinishRename(oPopup, false);
        oHost.bUsed = true;
        sDraft = oPopup.sKey = sName;
    }

    if (!oHost.bInput || (!bEditing && !bStart))
    {
        Literal(fLeft, fCenter, sName, clrText, fSize, 0, nullptr, fLimit);

        return bOnName;
    }

    // Reserve caret space in the editor only. The hit area ends with the name.
    const float fScale = oHost.fScale;
    const SInputAppearance oAppearance(oHost.pFont, fSize, 0, fSize, fScale);
    std::array<char, CConfig::nMaxPresetBytes + 1> arrName{};

    std::copy_n(sDraft.data(), std::min(sDraft.size(), CConfig::nMaxPresetBytes), arrName.data());
    ImGui::SetCursorScreenPos(Pos(rcName.fX, rcName.fY));
    ImGui::SetNextItemWidth(std::min(fLimit * fScale, floorf(fWidth * fScale) + 2.5f * fScale));

    if (bStart)
        ImGui::SetKeyboardFocusHere();

    const bool bSubmit = ImGui::InputText(("##rename/" + sName).c_str(), arrName.data(), arrName.size(), ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue);
    sDraft.assign(arrName.data());

    if (ImGui::IsItemActive())
        oHost.bActive = true;

    const bool bCancel = ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    const bool bOutside = !bOnName && ImGui::IsMouseClicked(0);

    if (!bStart && (bCancel || bSubmit || bOutside || ImGui::IsItemDeactivated()))
    {
        oHost.FinishRename(oPopup, bCancel);

        if (!oHost.pConfig->mPresets.contains(sName))
            sName = sDraft;
    }

    return bOnName;
}

bool CItems::Input(SBox rcArea, const string &sId, string &sText, const string &sHint, bool bFocus, int iFlags)
{
    const bool bHex = sId.starts_with("hex");
    const float fSize = sId == "search" ? 25.f : bHex ? 20.f : 21.f;
    const float fPadding = sId == "search" ? 9.f : bHex ? 4.f : 7.f;

    if (!oHost.bInput)
    {
        if (sText.empty())
            Text(rcArea.fX + fPadding, rcArea.Cy(), sHint, CTheme::clrDim, fSize, 0, nullptr, rcArea.fWidth - 2 * fPadding);
        else
            Literal(rcArea.fX + fPadding, rcArea.Cy(), sText, CTheme::clrInk, fSize, 0, nullptr, rcArea.fWidth - 2 * fPadding);

        return false;
    }

    ImGui::SetCursorScreenPos(Pos(rcArea.fX, rcArea.fY));
    ImGui::SetNextItemWidth(rcArea.fWidth * oHost.fScale);

    const SInputAppearance oAppearance(oHost.pFont, fSize, fPadding, rcArea.fHeight, oHost.fScale);

    if (bFocus)
        ImGui::SetKeyboardFocusHere();

    bool bChanged = ImGui::InputTextWithHint(("##" + sId).c_str(), (oHost.Effective("$Language") ? CLanguage::Text(sHint) : sHint).c_str(), &sText, iFlags);

    if (ImGui::IsItemActive())
    {
        oHost.bActive = true;

        if (sId != "search")
            Border(rcArea, 7, CColor::Rgb(0x99a7ff, 92));
    }

    return bChanged;
}

float CItems::Scroller(const string &sId, SBox rcView, float fContentHeight)
{
    const bool bSky = sId.starts_with("sky/");
    float fMaxScroll = std::max(0.f, fContentHeight - rcView.fHeight);
    auto &fScrollTarget = oHost.mScroll[sId];

    if (Hover(rcView))
        fScrollTarget -= ImGui::GetIO().MouseWheel * (bSky ? 47.5f : 82.f);

    if (fMaxScroll > 0)
    {
        const float fInset = bSky ? 12.5f : 0.f;
        SBox rcTrack{rcView.Right() - 7, rcView.fY + fInset, 7, rcView.fHeight - 2 * fInset};
        const float fThumbHeight =
            std::min(rcTrack.fHeight, std::max(bSky ? 20.f : 36.f, rcTrack.fHeight * rcView.fHeight / fContentHeight));

        if (rcTrack.fHeight > fThumbHeight && Drag(rcTrack.In(-2), "scroll" + sId))
            fScrollTarget = (oHost.fY - rcTrack.fY - fThumbHeight * .5f) / (rcTrack.fHeight - fThumbHeight) * fMaxScroll;

        fScrollTarget = clamp(fScrollTarget, 0.f, fMaxScroll);

        float fScrollY = clamp(bSky ? Ease("scroll" + sId, fScrollTarget, fScrollTarget) : Animate("scroll" + sId, fScrollTarget, 21, fScrollTarget), 0.f, fMaxScroll);

        const float fThumbY = rcTrack.fY + (rcTrack.fHeight - fThumbHeight) * fScrollY / fMaxScroll;

        // The overview uses a thin thumb but keeps the full drag target.
        if (sId == "allkeys")
            Fill({rcTrack.fX + 3, fThumbY, 1.5f, fThumbHeight}, CColor::Themed(CColor::Rgb(0xffffff, 24), CColor::Rgb(0, 40)), .75f);
        else
            Fill({rcTrack.fX, fThumbY, 6, fThumbHeight}, CColor::Rgb(0x363642), 3);

        return roundf(fScrollY);
    }

    fScrollTarget = oHost.mMotion["scroll" + sId] = 0;

    return 0;
}
