#include "State.h"
#include <climits>
#include <iomanip>
#include <sstream>

bool CConfig::ValidName(const string &sName)
{
    if (sName.empty() || sName.size() > nMaxPresetBytes || sName.front() == ' ' || sName.back() == ' ')
        return false;

    for (unsigned char chValue : sName)
        if (chValue < 32 || chValue == '|' || chValue == '/')
            return false;

    return true;
}

// While auto-save is off, keep edits separate from the explicitly saved snapshot.
bool CConfig::RememberDraft()
{
    if (AutoSave() || !mPresets.contains(sPreset) || mPresets.at(sPreset) == *this)
        return true;

    const auto sDraft = sDraftPrefix + sPreset;

    if (oUi.mText.size() >= uMaxEntries && !oUi.mText.contains(sDraft))
        return false;

    auto sData = Encode(*this);

    if (sData.empty())
        return false;

    oUi.EditText(sDraft) = std::move(sData);

    return true;
}

// The editor, Duplicate and Share all see the same values, even when the
// manual snapshot differs from the newer draft of an inactive preset.
bool CConfig::WorkingCopy(const string &sName, CValues &oResult) const
{
    const auto itSaved = mPresets.find(sName);

    if (itSaved == mPresets.end())
        return false;

    if (sName == sPreset)
    {
        oResult = *this;

        return true;
    }

    const auto itDraft = oUi.mText.find(sDraftPrefix + sName);

    if (itDraft != oUi.mText.end())
        return Decode(itDraft->second, oResult);

    oResult = itSaved->second;

    return true;
}

bool CConfig::AutoSave() const
{
    auto itFlag = oUi.mNumbers.find("presets/autosave");

    return itFlag != oUi.mNumbers.end() && itFlag->second != 0;
}

void CConfig::AutoSave(bool bOn)
{
    Checkpoint();
    oUi.EditNumber("presets/autosave") = bOn;
    Flush();
}

void CConfig::Checkpoint()
{
    if (!AutoSave() || !mPresets.contains(sPreset) || mPresets.at(sPreset) == *this)
        return;

    Touch(sPreset);
    mPresets.at(sPreset) = *this;
}

void CConfig::Touch(const string &sName, bool bCreated)
{
    auto &iSequence = oUi.EditNumber("presets/sequence");

    if (iSequence < INT_MAX)
        ++iSequence;

    if (bCreated)
        oUi.EditNumber(sCreatedPrefix + sName) = iSequence;

    oUi.EditNumber(sModifiedPrefix + sName) = iSequence;
}

int CConfig::PresetOrder(const string &sName, bool bModified) const
{
    auto itEntry = oUi.mNumbers.find((bModified ? sModifiedPrefix : sCreatedPrefix) + sName);

    return itEntry == oUi.mNumbers.end() ? 0 : itEntry->second;
}

bool CConfig::Create(const string &sName, const string &sSource)
{
    if (!ValidName(sName) || mPresets.size() >= uMaxPresets || mPresets.contains(sName))
        return false;

    CValues oInitial;

    if (!sSource.empty() && !WorkingCopy(sSource, oInitial))
        return false;

    mPresets.emplace(sName, std::move(oInitial));
    Touch(sName, true);

    return true;
}

bool CConfig::AddPreset(const string &sSource)
{
    string sBase = sSource.empty() ? "Unnamed" : sSource + " copy";

    if (sBase.size() > nMaxPresetBytes - 4)
        sBase = "Unnamed";

    string sName = sBase;

    for (int iCount = 2; mPresets.contains(sName); ++iCount)
        sName = sBase + " " + std::to_string(iCount);

    return Create(sName, sSource);
}

string CConfig::Export(const string &sName) const
{
    CValues oValues;

    if (!WorkingCopy(sName, oValues))
        return {};

    CValues oMetadata;

    oMetadata.EditNumber("profile/scale-lists") = 1;
    oMetadata.EditNumber("profile/controls") = 1;

    std::ostringstream oOut;

    oOut << "Hexsync2 " << std::quoted(sName) << " 1\n";
    WriteValues(oOut, oMetadata);
    WriteValues(oOut, oValues);
    oOut << std::quoted(sName) << '\n';
    WriteValues(oOut, oValues);

    return oOut ? std::move(oOut).str() : string{};
}

bool CConfig::Rename(string sName, const string &sReplacement)
{
    if (!mPresets.contains(sName))
        return false;

    if (sName == sReplacement)
        return true;

    if (!ValidName(sReplacement) || mPresets.contains(sReplacement))
        return false;

    auto oNode = mPresets.extract(sName);

    oNode.key() = sReplacement;
    mPresets.insert(std::move(oNode));

    if (auto oDraft = oUi.mText.extract(sDraftPrefix + sName); !oDraft.empty())
    {
        oDraft.key() = sDraftPrefix + sReplacement;
        oUi.mText.insert(std::move(oDraft));
    }

    oUi.EditNumber(sCreatedPrefix + sReplacement) = PresetOrder(sName, false);
    oUi.mNumbers.erase(sCreatedPrefix + sName);
    oUi.mNumbers.erase(sModifiedPrefix + sName);
    Touch(sReplacement);

    if (sPreset == sName)
        sPreset = sReplacement;

    return true;
}

bool CConfig::Remove(const string &sName)
{
    if (mPresets.size() <= 1 || !mPresets.contains(sName))
        return false;

    const bool bCurrent = sName == sPreset;
    string sNext;
    CValues oNext;

    if (bCurrent)
    {
        auto itNext = mPresets.find("default");

        if (itNext == mPresets.end() || itNext->first == sName)
        {
            itNext = mPresets.begin();

            if (itNext->first == sName)
                ++itNext;
        }

        sNext = itNext->first;

        if (!WorkingCopy(sNext, oNext))
            return false;
    }

    string sArchive = sName;

    for (int iSuffix = 2; oUi.mText.contains(sDeletedPrefix + sArchive); ++iSuffix)
        sArchive = sName + " (" + std::to_string(iSuffix) + ")";

    const auto &oSaved = mPresets.at(sName);
    const bool bCheckpoint = bCurrent && AutoSave();
    string sSaved = Encode(bCheckpoint ? static_cast<const CValues &>(*this) : oSaved);

    if (sSaved.empty())
        return false;

    const string sDraftKey = sDraftPrefix + sName;
    string sDraft;

    if (bCurrent && !bCheckpoint && oSaved != *this)
    {
        sDraft = Encode(*this);

        if (sDraft.empty())
            return false;
    }
    else if (auto itDraft = oUi.mText.find(sDraftKey); !bCurrent && itDraft != oUi.mText.end())
        sDraft = itDraft->second;

    const size_t nAdded = 1 + size_t(!sDraft.empty());

    if (oUi.mText.size() + nAdded - oUi.mText.count(sDraftKey) > uMaxEntries)
        return false;

    oUi.mText.erase(sDraftKey);
    oUi.EditText(sDeletedPrefix + sArchive) = std::move(sSaved);

    if (!sDraft.empty())
        oUi.EditText(sDeletedDraftPrefix + sArchive) = std::move(sDraft);

    oUi.mNumbers.erase(sCreatedPrefix + sName);
    oUi.mNumbers.erase(sModifiedPrefix + sName);
    mPresets.erase(sName);

    if (bCurrent)
    {
        sPreset = std::move(sNext);
        static_cast<CValues &>(*this) = std::move(oNext);
        oUi.mText.erase(sDraftPrefix + sPreset);
        ++uRevision;
    }

    return true;
}

vector<string> CConfig::Removed() const
{
    vector<string> vResult;

    for (auto &[sKey, sData] : oUi.mText)
        if (sKey.starts_with(sDeletedPrefix))
            vResult.emplace_back(sKey.substr(sDeletedPrefix.size()));

    return vResult;
}

bool CConfig::Restore(const string &sName)
{
    auto itEntry = oUi.mText.find(sDeletedPrefix + sName);

    if (itEntry == oUi.mText.end() || sName.empty() || mPresets.contains(sName) || mPresets.size() >= uMaxPresets)
        return false;

    CValues oSaved;

    if (!Decode(itEntry->second, oSaved))
        return false;

    const auto itDraft = oUi.mText.find(sDeletedDraftPrefix + sName);

    if (itDraft != oUi.mText.end())
    {
        CValues oDraft;

        if (!Decode(itDraft->second, oDraft))
            return false;

        oUi.EditText(sDraftPrefix + sName) = std::move(itDraft->second);
        oUi.mText.erase(itDraft);
    }

    mPresets.emplace(sName, std::move(oSaved));
    Touch(sName, true);
    oUi.mText.erase(itEntry);

    return true;
}

void CConfig::Save(const string &sName)
{
    if (!mPresets.contains(sName) && (!ValidName(sName) || mPresets.size() >= uMaxPresets))
        return;

    if (sName != sPreset)
    {
        if (!RememberDraft())
        {
            bFailed = true;

            return;
        }

        Checkpoint();
    }

    Touch(sName, !mPresets.contains(sName));
    oUi.mText.erase(sDraftPrefix + sName);
    mPresets[sName] = *this;
    sPreset = sName;
}

bool CConfig::Select(const string &sName)
{
    if (sName == sPreset)
        return mPresets.contains(sName);

    CValues oNext;

    if (!WorkingCopy(sName, oNext))
        return false;

    if (!RememberDraft())
    {
        bFailed = true;

        return false;
    }

    Checkpoint();
    sPreset = sName;
    static_cast<CValues &>(*this) = std::move(oNext);
    oUi.mText.erase(sDraftPrefix + sPreset);

    ++uRevision;

    return true;
}
