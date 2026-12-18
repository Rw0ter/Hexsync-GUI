#pragma once

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <windows.h>

// Resource bytes are borrowed. An implementation must keep them alive until
// the provider is replaced and all textures/catalog views have been released.
// The default implementation reads the standalone files referenced by the RC
// file. A host integration can replace it with a provider backed by exported
// functions, a VPK reader, or another pack without changing UI code.
class IAssetProvider
{
  public:
    virtual ~IAssetProvider() = default;
    virtual std::span<BYTE> ById(UINT id) = 0;
};

class EmbeddedAssetProvider final : public IAssetProvider
{
  public:
    std::span<BYTE> ById(UINT id) override;
};

std::shared_ptr<IAssetProvider> AssetProvider();
void SetAssetProvider(std::shared_ptr<IAssetProvider> provider);\n