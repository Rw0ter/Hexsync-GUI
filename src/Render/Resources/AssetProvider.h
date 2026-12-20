#pragma once

#include <cstdint>
#include <cstddef>
#include <memory>
#include <mutex>
#include <span>

// ById borrows stable storage for the provider's lifetime. The mutable pointer
// is required by ImGui and WIC. Treat the bytes as read-only, including on disk
// packs and embedded resources. Providers must keep earlier results valid.
class IAssetProvider
{
  public:
    virtual ~IAssetProvider() = default;
    virtual std::span<std::uint8_t> ById(std::uint32_t uId) = 0;
};

class CEmbeddedAssetProvider final : public IAssetProvider
{
  public:
    std::span<std::uint8_t> ById(std::uint32_t uId) override;
};

// Keep a scope alive from the first resource lookup through the last borrowed
// catalog view and font atlas. CAssetRegistry::Set rejects changes during a scope.
class [[nodiscard]] CAssetProviderScope
{
  public:
    CAssetProviderScope();
    ~CAssetProviderScope() noexcept;
    CAssetProviderScope(const CAssetProviderScope &) = delete;
    CAssetProviderScope &operator=(const CAssetProviderScope &) = delete;
};

class CAssetRegistry final
{
    friend class CAssetProviderScope;
    std::mutex oMutex;
    std::shared_ptr<IAssetProvider> pCurrent = std::make_shared<CEmbeddedAssetProvider>();
    std::size_t nScopes = 0;

    CAssetRegistry() = default;
    void Acquire();
    void Release() noexcept;

  public:
    [[nodiscard]] static CAssetRegistry *Mark();
    // Outside a scope retain this shared_ptr while using any borrowed bytes.
    [[nodiscard]] std::shared_ptr<IAssetProvider> Current();
    void Set(std::shared_ptr<IAssetProvider> pProvider);
};
