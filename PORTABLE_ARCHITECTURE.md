# Portable UI architecture

Date: 2026-12-18

## Boundary

The UI remains a host-neutral layer. `CMenu`, control models, search, popup navigation, bindings, and configuration do not own preview or inventory source files. The existing `assets/` directory stays outside `src` and is packaged separately by the offline RC file.

The new `src/Render/AssetProvider.h` contract is the resource seam:

- `IAssetProvider::ById(UINT)` returns a borrowed byte span.
- `EmbeddedAssetProvider` preserves the current standalone Win32 resource behavior.
- `SetAssetProvider` lets a host provide bytes from exported functions, a dynamic API, a VPK reader, or a separate pack.
- `RenderSupport::Resource` delegates through the active provider, so catalog, shader, texture, model, and inventory code keep their existing keys and parsing behavior.

The provider owns the lifetime contract. Returned bytes must remain valid until all catalog and GPU texture users release them or the provider is replaced during a quiescent point.

## IDA alignment

The second IDA pass established a retained resource/font boundary at `sub_180362CB0` (VA `0x180362CB0`, RVA `0x362CB0`) and a renderer/context setup boundary through `sub_180363B60` (VA `0x180363B60`, RVA `0x363B60`) and `sub_1803DAAC0` (VA `0x1803DAAC0`, RVA `0x3DAAC0`). It also marked exact widget draw ownership and final `NewFrame`/`Render`/`Present` functions as unverified.

The portable seam therefore stops before host hooks and before widget drawing. It mirrors the verified separation between resource setup, rendering context, and UI state without importing game-module waiting or callback installation into the offline project.

## Deliberate non-goals

- No preview/model/inventory files are moved into `src`.
- No dynamic host calls are guessed from stripped functions.
- No broad rename of UI files is performed while visual fixtures are active.
- The current resource IDs remain compatible with the offline pack.

## Follow-up seam

The next migration slice can add a host-owned `ITextureProvider` above `CGraphics::Image` for already-created GPU views. That should happen only when the target host can supply a stable D3D device/context and its ownership rules are documented. Until then, `IAssetProvider` is the safe byte-level seam and the existing renderer remains deterministic.\n