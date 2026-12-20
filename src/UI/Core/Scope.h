#pragma once

#include "imgui.h"
#include <tuple>
#include <utility>

// Save a set of related values for a pass that updates them together.
template <typename... T> class [[nodiscard]] CStateRestore
{
    std::tuple<T &...> oSlots;
    std::tuple<T...> oSaved;

  public:
    explicit CStateRestore(T &...oValues) : oSlots(oValues...), oSaved(oValues...)
    {
    }

    ~CStateRestore()
    {
        oSlots = std::move(oSaved);
    }

    CStateRestore(const CStateRestore &) = delete;
    CStateRestore &operator=(const CStateRestore &) = delete;
};

// Temporary rendering state is nested for menu, HUD, popup and search passes.
// Keep restoration local to the pass even if a widget returns early.
template <typename T> class [[nodiscard]] CScopedValue
{
    T &oSlot;
    T oSaved;

  public:
    CScopedValue(T &oState, T oNext) : oSlot(oState), oSaved(std::exchange(oState, std::move(oNext)))
    {
    }

    ~CScopedValue()
    {
        oSlot = std::move(oSaved);
    }

    CScopedValue(const CScopedValue &) = delete;
    CScopedValue &operator=(const CScopedValue &) = delete;
};

class [[nodiscard]] CScopedId
{
  public:
    explicit CScopedId(int iValue)
    {
        ImGui::PushID(iValue);
    }

    ~CScopedId()
    {
        ImGui::PopID();
    }

    CScopedId(const CScopedId &) = delete;
    CScopedId &operator=(const CScopedId &) = delete;
};

// Affect only vertices submitted in this pass. This includes untextured
// shapes, custom glyphs and images from renderers that do not use style alpha.
class [[nodiscard]] CDrawPass
{
    ImDrawList &oDraw;
    int iFirst;
    float fOpacity, fOffset;

  public:
    CDrawPass(ImDrawList &oList, float fAlpha, float fOffsetY = 0)
        : oDraw(oList), iFirst(oList.VtxBuffer.Size), fOpacity(fAlpha), fOffset(fOffsetY)
    {
    }

    ~CDrawPass()
    {
        if (fOpacity == 1 && fOffset == 0)
            return;

        for (int iIndex = iFirst; iIndex < oDraw.VtxBuffer.Size; ++iIndex)
        {
            auto &oVertex = oDraw.VtxBuffer[iIndex];
            const auto clrStart = ImU32((oVertex.col >> IM_COL32_A_SHIFT) * fOpacity + .5f);

            oVertex.col = (oVertex.col & ~IM_COL32_A_MASK) | (clrStart << IM_COL32_A_SHIFT);
            oVertex.pos.y += fOffset;
        }
    }

    CDrawPass(const CDrawPass &) = delete;
    CDrawPass &operator=(const CDrawPass &) = delete;
};

class [[nodiscard]] CMenuCanvas
{
    bool bVisible;

  public:
    CMenuCanvas(const char *pszId, ImVec2 vSize)
    {
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(vSize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});

        constexpr auto iFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                                ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings |
                                ImGuiWindowFlags_NoBringToFrontOnFocus;

        bVisible = ImGui::Begin(pszId, nullptr, iFlags);
    }

    explicit operator bool() const
    {
        return bVisible;
    }

    ~CMenuCanvas()
    {
        ImGui::End();
        ImGui::PopStyleVar();
    }

    CMenuCanvas(const CMenuCanvas &) = delete;
    CMenuCanvas &operator=(const CMenuCanvas &) = delete;
};
