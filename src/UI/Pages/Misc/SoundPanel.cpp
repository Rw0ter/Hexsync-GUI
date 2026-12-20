#include "UI/Menu/Menu.h"
#include "UI/Pages/Submenus/OptionFields.h"

void CMenu::SoundPanel(SPopup &oPopup)
{
    const auto pItems = CItems::Mark(*this);
    constexpr int iMarkCount = int(std::size(CSoundSettings::arrMarks));
    const auto rcBounds = oPopup.rcBounds;
    const auto sId = "sounds/" + oPopup.sKey;

    pItems->Rule(rcBounds.fX + 2, rcBounds.fY + 50, rcBounds.fWidth - 4);

    auto fnMode = [&](int iIndex)
    {
        oPopup.iIndex = oPopup.iIndex == iIndex ? 0 : iIndex;
        mScroll[sId] = mMotion["scroll" + sId] = 0;
    };

    if (pItems->Tool(
            rcBounds.fX + 242,
            rcBounds.fY + 25,
            0xf001,
            oPopup.iIndex == 1 ? "Show all sounds" : "Show selected sounds",
            oPopup.iIndex == 1 ? CTheme::clrAccent : CTheme::clrInk))
        fnMode(1);

    if (pItems->Tool(rcBounds.fX + 282, rcBounds.fY + 25, 0xf021, "Refresh list"))
    {
        fnMode(0);
        Toast("List refreshed");
    }

    if (pItems->Tool(
            rcBounds.fX + 322,
            rcBounds.fY + 25,
            0xf07b,
            "Built-in Sounds",
            oPopup.iIndex == 2 ? CTheme::clrAccent : CTheme::clrInk))
        fnMode(2);

    vector<int> vVisibleSounds;

    for (int iSoundIndex = 0; iSoundIndex < int(std::size(CSoundSettings::arrSounds)); ++iSoundIndex)
    {
        bool bAssigned = false;

        for (int iMarkIndex = 0; iMarkIndex < iMarkCount; ++iMarkIndex)
        {
            auto &oField = oPopup.vRows[iSoundIndex * iMarkCount + iMarkIndex];

            mFields[oField.sKey] = oField;
            bAssigned |= pItems->Value(oField) != 0;
        }

        if (oPopup.iIndex != 1 || bAssigned)
            vVisibleSounds.push_back(iSoundIndex);
    }

    SBox rcView{rcBounds.fX + 12, rcBounds.fY + 57.5f, rcBounds.fWidth - 20, std::max(1.f, rcBounds.fHeight - 72.5f)};

    if (vVisibleSounds.empty())
        pItems->Text(rcView.Mid(), rcView.Cy(), "No sounds selected", CTheme::clrMuted, 21, .5f);

    float fTop = rcView.fY - pItems->Scroller(sId, rcView, vVisibleSounds.size() * 54.5f - 6.5f);
    const CItems::CClipScope oClip(*pItems, rcView);

    for (int iSoundIndex : vVisibleSounds)
    {
        SBox rcRow{rcBounds.fX + 15, fTop, 320, 48};

        fTop += 54.5f;

        if (rcRow.Bottom() <= rcView.fY || rcRow.fY >= rcView.Bottom())
            continue;

        bool bSelected = false;

        for (int iMarkIndex = 0; iMarkIndex < iMarkCount; ++iMarkIndex)
            bSelected |= pItems->Value(oPopup.vRows[iSoundIndex * iMarkCount + iMarkIndex]) != 0;

        float fSelection =
            pItems->Animate("sound/" + oPopup.vRows[iSoundIndex * iMarkCount].sKey, float(bSelected), 27, float(bSelected));

        pItems->Fill(rcRow, CColor::Mix(CTheme::clrField, CColor::Alpha(CTheme::clrAccent, .12f), fSelection), 11);
        pItems->Border(rcRow, 11, CColor::Mix(CTheme::clrLine, CTheme::clrAccent, fSelection));

        if (oPopup.iIndex == 2)
        {
            pItems->Text(rcRow.fX + 12, rcRow.fY + 15, CSoundSettings::arrSounds[iSoundIndex], CTheme::clrInk, 20, 0, nullptr, 148);
            pItems->Text(rcRow.fX + 12, rcRow.fY + 34, "Local sample", CTheme::clrMuted, 16);
        }
        else
            pItems->Text(rcRow.fX + 12, rcRow.Cy(), CSoundSettings::arrSounds[iSoundIndex], CTheme::clrInk, 21.5f, 0, nullptr, 148);

        for (int iMarkIndex = 0; iMarkIndex < iMarkCount; ++iMarkIndex)
        {
            auto &oField = oPopup.vRows[iSoundIndex * iMarkCount + iMarkIndex];
            SBox rcTarget{rcBounds.fX + 180 + 30 * iMarkIndex, rcRow.Cy() - 18, 30, 36};
            bool bAssignedHere = pItems->Value(oField) != 0;
            float fIconActive = pItems->Animate("sound-icon/" + oField.sKey, float(bAssignedHere), 26, float(bAssignedHere));

            if (pItems->Hover(rcTarget))
            {
                pItems->Fill(rcTarget.In(2), CColor::Themed(CColor::Rgb(0xffffff, 17), CColor::Rgb(0x142555, 17)), 7);
                rcHintBox = rcTarget;
                sHint = CSoundSettings::arrMarks[iMarkIndex].pszLabel;
            }

            pItems->Icon(
                rcTarget.Mid(),
                rcTarget.Cy(),
                CSoundSettings::arrMarks[iMarkIndex].iIcon,
                CColor::Mix(pItems->Hover(rcTarget) ? CTheme::clrWhite : CTheme::clrMuted, CTheme::clrAccent, fIconActive),
                16);
            RightClick(rcTarget, oField);

            if (!pItems->Click(rcTarget))
                continue;

            for (int iCandidate = 0; iCandidate < int(std::size(CSoundSettings::arrSounds)); ++iCandidate)
                pItems->Base(oPopup.vRows[iCandidate * iMarkCount + iMarkIndex]) = iCandidate == iSoundIndex && !bAssignedHere;
        }
    }
}
