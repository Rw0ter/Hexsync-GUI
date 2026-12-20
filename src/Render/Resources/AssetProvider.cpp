#include "Render/Resources/AssetProvider.h"
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <string>
#include <windows.h>

CAssetRegistry *CAssetRegistry::Mark()
{
    static CAssetRegistry oRegistry;

    return &oRegistry;
}

void CAssetRegistry::Acquire()
{
    const std::scoped_lock oLock(oMutex);

    ++nScopes;
}

void CAssetRegistry::Release() noexcept
{
    const std::scoped_lock oLock(oMutex);

    --nScopes;
}

std::shared_ptr<IAssetProvider> CAssetRegistry::Current()
{
    const std::scoped_lock oLock(oMutex);

    return pCurrent;
}

void CAssetRegistry::Set(std::shared_ptr<IAssetProvider> pProvider)
{
    if (!pProvider)
        throw std::invalid_argument("Asset provider cannot be null");

    const std::scoped_lock oLock(oMutex);

    if (nScopes)
        throw std::logic_error("Asset provider is in use");

    // A provider destructor can call Current(). The parameter releases the old
    // provider after the guard unlocks the registry, including on exceptions.
    pCurrent.swap(pProvider);
}

std::span<std::uint8_t> CEmbeddedAssetProvider::ById(std::uint32_t uId)
{
    // MAKEINTRESOURCE truncates to WORD, so an oversized ID can alias an existing asset.
    if (uId > 0xffffu)
        throw std::out_of_range("Invalid resource ID " + std::to_string(uId));

    auto hResource = FindResource(nullptr, MAKEINTRESOURCE(uId), RT_RCDATA);

    if (!hResource)
        throw std::runtime_error("Missing resource " + std::to_string(uId));

    const auto dwSize = SizeofResource(nullptr, hResource);

    if (!dwSize)
        throw std::runtime_error("Empty resource " + std::to_string(uId));

    auto hResourceData = LoadResource(nullptr, hResource);

    if (!hResourceData)
        throw std::runtime_error("Failed to load resource " + std::to_string(uId));

    auto pBytes = static_cast<std::uint8_t *>(LockResource(hResourceData));

    if (!pBytes)
        throw std::runtime_error("Failed to lock resource " + std::to_string(uId));

    return {pBytes, dwSize};
}

CAssetProviderScope::CAssetProviderScope()
{
    CAssetRegistry::Mark()->Acquire();
}

CAssetProviderScope::~CAssetProviderScope() noexcept
{
    CAssetRegistry::Mark()->Release();
}
