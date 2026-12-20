#pragma once

#include "UI/Controls/Controls.h"

// The palette editor and search index request the same owned descriptions.
class CPaletteFields
{
    [[nodiscard]] std::vector<SSetting> Ambience(std::string_view sKey) const;

  public:
    static constexpr std::string_view sGrenadeEffects = "3//WORLD ESP/Grenades/Effects.rgb";
    static constexpr int iEffectTint = 0xff69be;

    [[nodiscard]] static const CPaletteFields *Mark() noexcept
    {
        static constexpr CPaletteFields oFields{};

        return &oFields;
    }

    [[nodiscard]] std::vector<SSetting> Rows(const SSetting &oSwatch) const;
    [[nodiscard]] SSetting Skybox(std::string_view sKey) const;
};
