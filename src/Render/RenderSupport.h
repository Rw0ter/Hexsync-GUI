#pragma once
#include <array>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <windows.h>

namespace RenderSupport
{
inline constexpr UINT VertexStride = 40;
inline constexpr UINT JointOffset = 32;
inline constexpr UINT WeightOffset = 36;
using SkinMatrices = std::array<float, 128 * 12>;

inline void Check(HRESULT h)
{
    if (FAILED(h)) throw std::runtime_error("Graphics error " + std::to_string((unsigned)h));
}

inline std::span<BYTE> Resource(int id)
{
    auto r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!r) throw std::runtime_error("Missing resource " + std::to_string(id));
    return {(BYTE *)LockResource(LoadResource(nullptr, r)), SizeofResource(nullptr, r)};
}

struct Reader
{
    std::span<BYTE> Bytes;
    template <class T> T Next()
    {
        if (Bytes.size() < sizeof(T)) throw std::runtime_error("Invalid library");
        T t;
        memcpy(&t, Bytes.data(), sizeof(T));
        Bytes = Bytes.subspan(sizeof(T));
        return t;
    }
    std::span<BYTE> Block()
    {
        auto n = Next<unsigned>();
        if (n > Bytes.size()) throw std::runtime_error("Invalid asset size");
        auto v = Bytes.first(n);
        Bytes = Bytes.subspan(n);
        return v;
    }
    std::string Text()
    {
        auto b = Block();
        return {(char *)b.data(), b.size()};
    }
};
} // namespace RenderSupport
