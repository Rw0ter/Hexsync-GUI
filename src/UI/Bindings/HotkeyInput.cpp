#include "UI/Menu/Menu.h"
#include <charconv>

// Key names are display-only. Settings keep the original ImGui key codes.
string CMenu::HotkeyName(int iCode)
{
    switch (iCode)
    {
    case ImGuiKey_CapsLock:
        return "Caps";
    case ImGuiKey_NumLock:
        return "Num";
    case ImGuiKey_ScrollLock:
        return "Scroll";
    case ImGuiKey_LeftShift:
        return "LShift";
    case ImGuiKey_RightShift:
        return "RShift";
    case ImGuiKey_LeftCtrl:
        return "LCtrl";
    case ImGuiKey_RightCtrl:
        return "RCtrl";
    case ImGuiKey_LeftAlt:
        return "LAlt";
    case ImGuiKey_RightAlt:
        return "RAlt";
    case ImGuiKey_MouseLeft:
        return "Mouse 1";
    case ImGuiKey_MouseRight:
        return "Mouse 2";
    case ImGuiKey_MouseMiddle:
        return "Mouse 3";
    case ImGuiKey_MouseX1:
        return "Mouse 4";
    case ImGuiKey_MouseX2:
        return "Mouse 5";
    default:
        return iCode >= ImGuiKey_NamedKey_BEGIN && iCode < ImGuiKey_NamedKey_END ? ImGui::GetKeyName(ImGuiKey(iCode)) : "-";
    }
}

int CMenu::Effective(const string &sKey, int iInitial) const
{
    const auto &oValues = pConfig->ValuesFor(sKey);

    // Hosts ask for the next frame's scale before Render can retire the previous profile.
    if (uActiveRevision != pConfig->Revision())
        return oValues.Number(sKey, iInitial);

    const auto itActive = mActive.find(sKey);

    return ApplyItems(sKey, itActive == mActive.end() ? oValues.Number(sKey, iInitial) : itActive->second);
}

void CMenu::ReleaseKeys()
{
    mActive.clear();
    mWinners.clear();
    mItemWinners.clear();
}

void CMenu::ForgetKeys()
{
    ReleaseKeys();
    sCapture.clear();
}

void CMenu::ResetTarget(const string &sKey, int iItem)
{
    for (auto &sOther : HotkeyBindings().Keys(sKey, iItem))
        HotkeyBindings().ClearToggle(sOther);

    if (iItem)
    {
        auto itEntry = mItemWinners.find(sKey);

        if (itEntry != mItemWinners.end() && itEntry->second.erase(iItem) && itEntry->second.empty())
            mItemWinners.erase(itEntry);

        return;
    }

    mActive.erase(sKey);
    mWinners.erase(sKey);
}

void CMenu::Discard(const string &sId)
{
    auto &oConfig = *pConfig;

    if (sId.empty() || sId[0] != '@')
        return;

    if (sCapture == sId)
        sCapture.clear();

    auto sKey = oConfig.EditText(sId);

    if (auto itEntry = mItemWinners.find(sKey); itEntry != mItemWinners.end())
    {
        std::erase_if(
            itEntry->second,
            [&](const auto &oEntry)
            {
                return oEntry.second == sId;
            });

        if (itEntry->second.empty())
            mItemWinners.erase(itEntry);
    }

    if (mWinners.contains(sKey) && mWinners.at(sKey) == sId)
    {
        mActive.erase(sKey);
        mWinners.erase(sKey);
    }

    std::erase_if(
        oConfig.mNumbers,
        [&](auto &oInputEntry)
        {
            return oInputEntry.first.starts_with(sId);
        });
    std::erase_if(
        oConfig.mText,
        [&](auto &oInputEntry)
        {
            return oInputEntry.first.starts_with(sId);
        });
}

void CMenu::UpdateHotkeys(bool bReadInput)
{
    auto &oConfig = *pConfig;

    ReleaseKeys();

    // Right-click on the Key row clears just this key, even during capture.
    // Elsewhere in the editor the same button is a valid Mouse 2 binding.
    bool bUnbound = false;

    if (bReadInput && !vPopups.empty() && vPopups.back().eType == Bind && ImGui::IsMouseClicked(1))
    {
        const auto &oEditor = vPopups.back();
        const auto &rcBounds = oEditor.rcBounds;

        if (SBox{rcBounds.fX + 8, rcBounds.fY + 8.5f, rcBounds.fWidth - 16, 39}.Has(fX, fY))
        {
            oConfig.EditNumber(oEditor.sKey + "key") = 0;
            HotkeyBindings().ClearToggle(oEditor.sKey);
            sCapture.clear();
            bUsed = bUnbound = true;
        }
    }

    const bool bBlockShortcuts = !bReadInput || bUnbound || !sCapture.empty();

    if (bReadInput && !sCapture.empty())
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            sCapture.clear();
            bUsed = true;
        }
        else
            for (int iCurrentKey = ImGuiKey_NamedKey_BEGIN; iCurrentKey < ImGuiKey_NamedKey_END; iCurrentKey++)
            {
                if (iCurrentKey == ImGuiKey_Insert || iCurrentKey == ImGuiKey_Delete)
                    continue;

                const bool bMouse = iCurrentKey == ImGuiKey_MouseLeft || iCurrentKey == ImGuiKey_MouseRight;

                if (bMouse && !sCapture.starts_with('@'))
                    continue;

                if (ImGui::IsKeyPressed((ImGuiKey)iCurrentKey, false))
                {
                    oConfig.EditNumber(sCapture + "key") = iCurrentKey;
                    HotkeyBindings().ClearToggle(sCapture);
                    sCapture.clear();

                    // An outside mouse binding also dismisses the editor. Consume the click
                    // inside the editor so capturing a button never changes the hovered control.
                    bUsed = !bMouse || vPopups.empty() || vPopups.back().rcBounds.Has(fX, fY);
                    break;
                }
            }
    }

    auto oBindings = HotkeyBindings();
    const auto vKeys = oBindings.Keys();

    std::erase_if(
        setWaitForRelease,
        [](int iKey)
        {
            return !ImGui::IsKeyDown(ImGuiKey(iKey));
        });

    auto fnRelevant = [&](const string &sTarget)
    {
        if (sTarget.starts_with("0/") || sTarget.starts_with("1/"))
            return sTarget.substr(2).starts_with(oConfig.EditText("weapon", "Global") + "/");

        if (sTarget.starts_with("2/"))
            return sTarget.starts_with("2/" + to_string(oConfig.oUi.EditNumber("side")) + "/");

        if (sTarget.starts_with("loadout/"))
            return sTarget.starts_with(SlotKey());

        if (sTarget.starts_with("map"))
            return sTarget.starts_with("map" + to_string(oConfig.EditNumber("map")) + "/");

        return true;
    };

    for (int iPass = 0; iPass < 2; iPass++)
        for (auto &sId : vKeys)
        {
            int iCode = oConfig.Number(sId + "key");

            if (iCode < ImGuiKey_NamedKey_BEGIN || iCode >= ImGuiKey_NamedKey_END)
                continue;

            const auto &sTarget = oConfig.mText.at(sId);

            if (!fnRelevant(sTarget))
                continue;

            auto eKey = ImGuiKey(iCode);
            bool bHold = oConfig.Number(sId + "mode") != 0;

            if (iPass != int(bHold))
                continue;

            const int iItem = oConfig.Number(sId + "item");

            if (iItem < 0 || (iItem && (iItem & (iItem - 1))))
                continue;

            // Text input and key capture must not trigger shortcuts. A latched
            // Toggle still applies while typing, even if its key is held down.
            if (bBlockShortcuts && ImGui::IsKeyDown(eKey))
                setWaitForRelease.insert(iCode);

            const bool bAcceptKey = !bBlockShortcuts && !setWaitForRelease.contains(iCode);

            if (bAcceptKey && !bHold && ImGui::IsKeyPressed(eKey, false))
                oBindings.Toggle(sId, sTarget, iItem);

            if (bHold ? (bAcceptKey && ImGui::IsKeyDown(eKey)) : oBindings.IsToggled(sId))
            {
                if (iItem)
                {
                    mItemWinners[sTarget][iItem] = sId;
                    continue;
                }

                mActive[sTarget] = oConfig.Number(sId + "value");
                mWinners[sTarget] = sId;
            }
        }
}
