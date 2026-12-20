#pragma once

#include "imgui.h"
#include <filesystem>
#include <windows.h>

// The two faces are borrowed from this context's atlas. No OS font file is
// redistributed. Hosts without these faces fall back to the bundled family.
struct SBrandFonts
{
    ImFont *pTitle = nullptr;
    ImFont *pSubtitle = nullptr;

    static SBrandFonts Load(ImFontAtlas &oAtlas)
    {
        wchar_t wszWindowsDirectory[MAX_PATH]{};
        const auto uLength = GetWindowsDirectoryW(wszWindowsDirectory, MAX_PATH);

        if (!uLength || uLength >= MAX_PATH)
            return {};

        const auto oFontDirectory = std::filesystem::path(wszWindowsDirectory) / "Fonts";

        const auto fnLoadFace = [&](const char *pszFileName, float fSize)
        {
            auto sFontPath = (oFontDirectory / pszFileName).u8string();
            ImFontConfig oConfig;

            oConfig.Flags = ImFontFlags_NoLoadError;
            oConfig.OversampleH = oConfig.OversampleV = 2;

            return oAtlas.AddFontFromFileTTF(reinterpret_cast<const char *>(sFontPath.c_str()), fSize, &oConfig);
        };

        return {fnLoadFace("arialbd.ttf", 20.8f), fnLoadFace("arial.ttf", 11.45f)};
    }
};
