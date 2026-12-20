#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string_view>
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

using std::shared_ptr;
using std::string;
using std::vector;

class CValues
{
  public:
    std::map<string, int> mNumbers;
    std::map<string, string> mText;

    bool operator==(const CValues &) const = default;

    int Number(const string &sKey, int iFallback = 0) const
    {
        auto itEntry = mNumbers.find(sKey);

        return itEntry == mNumbers.end() ? iFallback : itEntry->second;
    }

    int &EditNumber(const string &sKey, int iValue = 0)
    {
        return mNumbers.try_emplace(sKey, iValue).first->second;
    }

    string &EditText(const string &sKey, const string &sValue = "")
    {
        return mText.try_emplace(sKey, sValue).first->second;
    }
};

class CConfig : public CValues
{
    std::filesystem::path pathFile;
    string sLastSaved;
    bool bReadOnly = false;
    std::uint64_t uRevision = 0;

    static constexpr unsigned uMaxPresets = 256;
    static constexpr unsigned uMaxEntries = 50000;

    inline static const string sDeletedDraftPrefix = "presets/removed-draft/";
    inline static const string sDeletedPrefix = "presets/removed/";
    inline static const string sDraftPrefix = "presets/draft/";
    inline static const string sCreatedPrefix = "presets/created/";
    inline static const string sModifiedPrefix = "presets/modified/";

    static bool ValidName(const string &sName);
    static bool ParseValues(std::istream &oIn, CValues &oValues);
    static bool ReadValues(std::istream &oIn, CValues &oValues);
    static void WriteValues(std::ostream &oOut, const CValues &oValues);

    static constexpr char szOldWatermarkOrder[] = "0l385641279abcdefghijkm";

    static int ScaleIndex(bool bWindows, int iOld);
    static bool UpgradeWatermark(CValues &oValues);
    static void UpgradeBindings(CValues &oValues);

    static bool IsSharedPreference(std::string_view sKey) noexcept
    {
        return sKey == "$Safe Mode" || sKey == "$Palette Format";
    }

    static bool UpgradePreferences(CValues &oInputUi, CValues &oLive, std::map<string, CValues> &mProfiles);
    static bool Decode(const string &sData, CValues &oResult);
    static string Encode(const CValues &oValues);
    bool WorkingCopy(const string &sName, CValues &oResult) const;

    bool RememberDraft();
    void Checkpoint();
    void Touch(const string &sName, bool bCreated = false);
    string Serialize() const;

  public:
    static constexpr std::size_t nMaxPresetBytes = 64;

    bool bFailed = false;
    string sPreset = "default";
    CValues oUi;
    std::map<string, CValues> mPresets;

    static shared_ptr<CConfig> Mark();

    [[nodiscard]] std::uint64_t Revision() const noexcept
    {
        return uRevision;
    }

    // Placement and window navigation stay in Ui. All normal controls, including
    // profile appearance, resolve against the active preset.
    [[nodiscard]] CValues &ValuesFor(std::string_view sKey) noexcept
    {
        return IsSharedPreference(sKey) ? oUi : static_cast<CValues &>(*this);
    }

    [[nodiscard]] const CValues &ValuesFor(std::string_view sKey) const noexcept
    {
        return IsSharedPreference(sKey) ? oUi : static_cast<const CValues &>(*this);
    }

    bool ReadOnly() const
    {
        return bReadOnly;
    }

    void Load(std::filesystem::path pathInputFile);
    void Flush();

    bool AutoSave() const;
    void AutoSave(bool bOn);

    bool Create(const string &sName, const string &sSource = {});
    bool AddPreset(const string &sSource = {});
    int PresetOrder(const string &sName, bool bModified) const;
    string Export(const string &sName) const;

    bool Rename(string sName, const string &sReplacement);
    bool Remove(const string &sName);
    vector<string> Removed() const;
    bool Restore(const string &sName);

    void Save(const string &sName);
    bool Select(const string &sName);
};
