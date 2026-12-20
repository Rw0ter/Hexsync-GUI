#pragma once

#include "State/State.h"
#include "UI/Controls/Controls.h"

// Read operations never modify a preset. Only an explicit Toggle event stores its latch.
class CBindingStore
{
    CConfig &oConfig;
    [[nodiscard]] string Text(const string &sKey) const;

  public:
    explicit CBindingStore(CConfig &oSource) noexcept : oConfig(oSource)
    {
    }

    [[nodiscard]] vector<string> Keys(const string &sTarget = {}, int iItem = 0) const;
    [[nodiscard]] bool IsToggled(const string &sId) const;
    void ClearToggle(const string &sId);
    void Toggle(const string &sId, const string &sTarget, int iItem);
    [[nodiscard]] SSetting Describe(const string &sId) const;
};
