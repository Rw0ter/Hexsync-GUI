#include "State.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <windows.h>

shared_ptr<CConfig> CConfig::Mark()
{
    static auto pConfig = std::make_shared<CConfig>();

    return pConfig;
}

bool CConfig::ParseValues(std::istream &oIn, CValues &oValues)
{
    size_t nNumberCount, nTextCount;

    if (!(oIn >> nNumberCount >> nTextCount) || nNumberCount > uMaxEntries || nTextCount > uMaxEntries)
        return false;

    string sKey, sText;
    int iValue;

    for (size_t nIndex = 0; nIndex < nNumberCount; ++nIndex)
        if (!(oIn >> std::quoted(sKey) >> iValue) || !oValues.mNumbers.emplace(sKey, iValue).second)
            return false;

    for (size_t nIndex = 0; nIndex < nTextCount; ++nIndex)
        if (!(oIn >> std::quoted(sKey) >> std::quoted(sText)) || !oValues.mText.emplace(sKey, sText).second)
            return false;

    return true;
}

bool CConfig::ReadValues(std::istream &oIn, CValues &oValues)
{
    if (!ParseValues(oIn, oValues))
        return false;

    UpgradeBindings(oValues);
    UpgradeWatermark(oValues);

    return true;
}

void CConfig::WriteValues(std::ostream &oOut, const CValues &oValues)
{
    if (oValues.mNumbers.size() > uMaxEntries || oValues.mText.size() > uMaxEntries)
        oOut.setstate(std::ios::failbit);

    oOut << oValues.mNumbers.size() << ' ' << oValues.mText.size() << '\n';

    for (auto &[sKey, iValue] : oValues.mNumbers)
        oOut << std::quoted(sKey) << ' ' << iValue << '\n';

    for (auto &[sKey, sText] : oValues.mText)
        oOut << std::quoted(sKey) << ' ' << std::quoted(sText) << '\n';
}

bool CConfig::Decode(const string &sData, CValues &oResult)
{
    std::istringstream oStream(sData);
    CValues oValues;

    if (!ReadValues(oStream, oValues))
        return false;

    oStream >> std::ws;

    if (oStream.bad() || !oStream.eof())
        return false;

    oResult = std::move(oValues);

    return true;
}

string CConfig::Encode(const CValues &oValues)
{
    std::ostringstream oStream;

    WriteValues(oStream, oValues);

    return oStream ? std::move(oStream).str() : string{};
}

string CConfig::Serialize() const
{
    if (!mPresets.contains(sPreset) || mPresets.size() > uMaxPresets)
        return {};

    std::ostringstream oOut;

    oOut << "Hexsync2 " << std::quoted(sPreset) << ' ' << mPresets.size() << '\n';
    WriteValues(oOut, oUi);
    WriteValues(oOut, *this);

    for (const auto &[sKey, oValues] : mPresets)
    {
        oOut << std::quoted(sKey) << '\n';
        WriteValues(oOut, oValues);
    }

    return oOut ? std::move(oOut).str() : string{};
}

void CConfig::Load(std::filesystem::path pathInputFile)
{
    const auto uNextRevision = uRevision + 1;

    *this = CConfig{};
    uRevision = uNextRevision;
    pathFile = std::move(pathInputFile);
    mPresets["default"] = {};
    mPresets["HVH"] = {};

    std::error_code oError;

    if (!std::filesystem::exists(pathFile, oError) && !oError)
    {
        oUi.EditNumber("presets/autosave", 1);
        oUi.EditNumber("profile/scale-lists", 1);
        oUi.EditNumber("profile/controls", 1);

        auto &oHvh = mPresets.at("HVH");

        oHvh.EditText("weaponNames") = "Global|SSG-08|Desert Eagle|AWP|R8 Revolver|Pistols";
        oHvh.mNumbers = {
            {"preview/min-damage", 1},
            {"3//MISCELLANEOUS/Windows/Hit Chance Override", 1},
            {"3//MISCELLANEOUS/Windows/Min Damage Override", 1},
            {"3//MISCELLANEOUS/Windows/Double Tap", 1},
            {"3//MISCELLANEOUS/Windows/Duck Peek Assist", 1},
            {"3//MISCELLANEOUS/Windows/Slowdown", 1},
            {"3//MISCELLANEOUS/Windows/Jump Bug", 1},
            {"0/Global/MAIN/Enabled", 1},
            {"0/Global/MAIN/Silent Aim", 1},
            {"0/Global/MAIN/Automatic Fire", 1},
            {"0/Global/MAIN/Limiters", 0},
            {"0/Global/MAIN/Refine Shot", 1},
            {"0/Global/SELECTION/Hitboxes", 63},
            {"0/Global/SELECTION/Extrapolation", 72},
            {"0/Global/SELECTION/Hit Chance", 50},
            {"0/Global/SELECTION/Min Damage", 1},
            {"0/Global/SELECTION/Quick Stop", 1},
            {"0/Global/SELECTION/Quick Scope", 1},
            {"0/Global/OTHER/Duck Peek Assist", 0},
            {"0/Global/OTHER/Quick Peek Assist", 0},
            {"0/Global/OTHER/Double Tap", 0},
            {"0/Global/ANTI AIM/Enabled", 1},
            {"0/Global/ANTI AIM/Enabled/Disable on Use", 1},
            {"0/Global/ANTI AIM/Enabled/Fast Weapon Switch", 1},
            {"0/Global/ANTI AIM/Suppress Breathing Animations", 1},
            {"0/Global/ANTI AIM/Leg Movement", 1},
            {"0/Global/ANTI AIM/Yaw/Avoid Backstab", 1},
            {"0/Global/ANTI AIM/Yaw/Auto Adjust", 1},
            {"0/Global/ANTI AIM/Mouse Override/Sensitivity", 100},
            {"0/Global/ANTI AIM/Mouse Override/Deadzone", 50},
            {"3//HUD/Scope Overlay", 1},
            {"3//HUD/Radar", 15},
            {"3//VIEW/View Options/Override FOV", 1},
            {"3//VIEW/View Options/Value", 107},
            {"3//VIEW/View Options/Override Aspect Ratio", 1},
            {"3//VIEW/View Options/Value 2", 23},
            {"3//VIEW/Scope Options/Override FOV", 1},
            {"3//VIEW/Scope Options/Show Viewmodel", 1},
            {"3//VIEW/Scope Options/Force Viewmodel FOV", 1},
            {"3//VIEW/Viewmodel Options/Override FOV", 1},
            {"3//VIEW/Viewmodel Options/Value", 120},
            {"3//VIEW/Viewmodel Options/Override Position", 1},
            {"3//VIEW/Viewmodel Options/X", 15},
            {"3//VIEW/Viewmodel Options/Y", -12},
            {"3//VIEW/Viewmodel Options/Z", -34},
            {"3//VIEW/Unlock Spectating", 3},
            {"3//VIEW/Visual Recoil", 15}
        };
        oUi.EditNumber("page", 3);
        Select("HVH");

        return;
    }

    // Never let autosave overwrite an unreadable or truncated settings file.
    bReadOnly = bFailed = true;

    std::ifstream oIn(pathFile, std::ios::binary);
    string sHeader;

    if (!(oIn >> sHeader) || sHeader != "Hexsync2")
        return;

    std::map<string, CValues> mLoaded;
    string sName;
    CValues oCurrentUi, oLive;
    int iCount;

    if (!(oIn >> std::quoted(sName) >> iCount) || iCount < 1 || iCount > int(uMaxPresets) || !ReadValues(oIn, oCurrentUi) ||
        !ReadValues(oIn, oLive))
        return;

    for (int iIndex = 0; iIndex < iCount; ++iIndex)
    {
        string sKey;

        if (!(oIn >> std::quoted(sKey)) || sKey.empty() || mLoaded.contains(sKey) || !ReadValues(oIn, mLoaded[sKey]))
            return;
    }

    oIn >> std::ws;

    if (oIn.bad() || !oIn.eof() || !mLoaded.contains(sName))
        return;

    const bool bLegacy = !oCurrentUi.Number("profile/controls") || !oCurrentUi.Number("profile/scale-lists");

    if (!oCurrentUi.EditNumber("profile/scale-lists"))
    {
        for (const string sKey : {"$ESP Scale", "$Windows Scale"})
            if (auto itEntry = oCurrentUi.mNumbers.find(sKey); itEntry != oCurrentUi.mNumbers.end())
                itEntry->second = ScaleIndex(sKey == "$Windows Scale", itEntry->second);

        if (mLoaded.contains("HVH"))
            mLoaded.at("HVH").EditNumber("preview/min-damage", 1);

        if (sName == "HVH")
            oLive.EditNumber("preview/min-damage", 1);

        oCurrentUi.EditNumber("profile/scale-lists") = 1;
    }

    if (!UpgradePreferences(oCurrentUi, oLive, mLoaded))
        return;

    mPresets = std::move(mLoaded);
    oUi = std::move(oCurrentUi);
    static_cast<CValues &>(*this) = std::move(oLive);
    sPreset = std::move(sName);
    bReadOnly = bFailed = false;

    if (!bLegacy)
        sLastSaved = Serialize();
}

void CConfig::Flush()
{
    if (bReadOnly)
        return;

    Checkpoint();

    if (pathFile.empty())
    {
        bFailed = false;

        return;
    }

    auto sSerialized = Serialize();

    if (sSerialized.empty())
    {
        bFailed = true;

        return;
    }

    if (sSerialized == sLastSaved)
    {
        bFailed = false;

        return;
    }

    auto pathTemp = pathFile;

    pathTemp += "." + std::to_string(GetCurrentProcessId()) + "." + std::to_string(GetTickCount64()) + ".tmp";

    std::ofstream oOut(pathTemp, std::ios::binary | std::ios::out | std::ios::noreplace);

    if (!oOut.is_open())
    {
        bFailed = true;

        return;
    }

    oOut << sSerialized;
    oOut.close();
    bFailed = !oOut || !MoveFileExW(pathTemp.c_str(), pathFile.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);

    if (!bFailed)
        sLastSaved = std::move(sSerialized);
    else
    {
        std::error_code oError;

        std::filesystem::remove(pathTemp, oError);
    }
}
