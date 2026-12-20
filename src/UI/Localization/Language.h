#pragma once

#include <string>

class CLanguage
{
  public:
    [[nodiscard]] static const std::string &Text(const std::string &sLabel);
};

class CText
{
  public:
    [[nodiscard]] static bool Matches(const std::string &sText, const std::string &sNeedle);
};
