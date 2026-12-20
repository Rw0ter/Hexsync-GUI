#pragma once

#include <array>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <windows.h>
#include "Render/Resources/AssetProvider.h"

class CRenderSupport final
{
    CRenderSupport() = delete;

  public:
    static constexpr UINT uVertexStride = 40;
    static constexpr UINT uJointOffset = 32;
    static constexpr UINT uWeightOffset = 36;
    using SkinMatrices = std::array<float, 128 * 12>;

    static void Check(HRESULT hrResult)
    {
        if (FAILED(hrResult))
            throw std::runtime_error("Graphics error " + std::to_string(static_cast<unsigned>(hrResult)));
    }

    static std::span<BYTE> Resource(int iId)
    {
        auto vBytes = CAssetRegistry::Mark()->Current()->ById(static_cast<UINT>(iId));

        if (vBytes.empty())
            throw std::runtime_error("Empty resource " + std::to_string(iId));

        return vBytes;
    }

    struct CReader
    {
        std::span<BYTE> vBytes;

        template <class T> T Next()
        {
            if (vBytes.size() < sizeof(T))
                throw std::runtime_error("Invalid library");

            T oValue;

            memcpy(&oValue, vBytes.data(), sizeof(T));
            vBytes = vBytes.subspan(sizeof(T));

            return oValue;
        }

        std::span<BYTE> Block()
        {
            auto uByteCount = Next<unsigned>();

            if (uByteCount > vBytes.size())
                throw std::runtime_error("Invalid asset size");

            auto vBlock = vBytes.first(uByteCount);

            vBytes = vBytes.subspan(uByteCount);

            return vBlock;
        }

        std::string Text()
        {
            auto vTextBytes = Block();

            return {reinterpret_cast<const char *>(vTextBytes.data()), vTextBytes.size()};
        }
    };
};
