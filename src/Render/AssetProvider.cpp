#include "Render/AssetProvider.h"
#include <mutex>
#include <stdexcept>

namespace
{
std::mutex ProviderMutex;
std::shared_ptr<IAssetProvider> Current = std::make_shared<EmbeddedAssetProvider>();
}

std::span<BYTE> EmbeddedAssetProvider::ById(UINT id)
{
    auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!resource) throw std::runtime_error("Missing resource " + std::to_string(id));
    auto handle = LoadResource(nullptr, resource);
    auto bytes = LockResource(handle);
    if (!bytes) throw std::runtime_error("Empty resource " + std::to_string(id));
    return {(BYTE *)bytes, SizeofResource(nullptr, resource)};
}

std::shared_ptr<IAssetProvider> AssetProvider()
{
    std::scoped_lock lock(ProviderMutex);
    return Current;
}

void SetAssetProvider(std::shared_ptr<IAssetProvider> provider)
{
    if (!provider) throw std::invalid_argument("Asset provider cannot be null");
    std::scoped_lock lock(ProviderMutex);
    Current = std::move(provider);
}\n