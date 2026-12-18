# IDA alignment review

Date 2026-12-18

This review maps the verified evidence in `RENDER_LIFECYCLE_REVERSE.md` onto the current offline UI. It is an implementation plan for low-risk engineering slices. It does not claim that the reference uses ImGui internally, and it does not infer behavior from unnamed functions without supporting evidence.

## Verified reference boundaries

The reference exposes four distinct boundaries.

- Graphics bootstrap at `sub_1801CF0B0` (`0x1801CF0B0`) creates the dummy Win32 window, initializes the DXGI and D3D11 objects, installs rendering hooks, and performs symmetric cleanup on failure.
- The long-lived startup worker at `sub_1803C93F0` waits for required modules, performs staged initialization, and owns shutdown ordering.
- Input and callback resolution at `sub_1801CF6D0` (`0x1801CF6D0`) uses `sub_1801D0610` as a common resolver. Failed slots are cleared so stale callbacks are not retained.
- The UI bridge and binding schema live in a separate retained UI area. `ui._nl_register`, `ui._nl_get`, `ui._nl_set`, and `ui._nl_remove` expose registration and teardown. Binding records use stable `binds.<index>` paths with `.field`, `.key`, `.value`, `.number`, `.format`, `.integer`, `.label`, and `.value_label` fields.

Font setup is also retained. `sub_180362CB0` creates reusable font handles and its caller `sub_1803631E0` owns that setup stage.

## Current project map

The offline application already has useful ownership boundaries.

| Responsibility | Current owner | Evidence in the project | Alignment status |
| --- | --- | --- | --- |
| Process and Win32 lifetime | `Run` in `src/App/Main.cpp` | Register class, create window, message loop, shutdown | Good functional boundary |
| Device and swap chain | `CGraphics` | `CGraphics::Init`, `Resize`, `Draw`, `Present` | Good, though setup failure is exception-based rather than result-based |
| Configuration and presets | `CConfig` in `src/State/State.*` | Load, Flush, Save, Select, migration and draft handling | Behavior is complete, ownership is too broad |
| UI retained state | `CMenu` in `src/UI/Menu.*` | Popup `Stack`, `Active`, `Winners`, `ItemWinners`, capture and search state | Present, but state and drawing are mixed |
| Widget schema | `Setting` and `CItems` | `src/UI/Types.h`, `src/UI/Controls/*` | Explicit enough for current controls, no owner token or registry |
| Rendering | ImGui draw calls through `CMenu` and `CGraphics` | `Render`, `DrawMenu`, `RenderPane`, `Blur` | Present, with pass extraction still possible |
| Fonts and artwork | `CMenu` and `CGraphics` members | `pFont`, `pBold`, `pIcons`, artwork cache | Retained, but initialization ownership is implicit |

## Main engineering gaps

### Configuration has three responsibilities in one type

`CConfig` owns serialized values, preset snapshots, draft recovery, migration, and the live profile. This makes the class difficult to test independently and makes a future binding schema migration risky. The reference evidence supports a stable record store with explicit field paths and separate registration and teardown.

### Binding records are split across UI code

`Hotkeys.cpp` creates and interprets `@id/` fields, while `State.cpp` serializes them as generic maps. This preserves compatibility but means schema rules are duplicated. The current Combo item mask is an example. `item` is interpreted in hotkey selection, effective-value application, reset, display grouping, and deletion.

### Navigation and rendering share mutation paths

`CMenu::Render`, `Hotkeys`, `RenderPane`, and controls both inspect input and draw. This is serviceable for the simulator, but it makes lifecycle behavior harder to reason about. The retained `Stack` is a good foundation for a navigation owner. It should be moved behind an interface before any file rename.

### Graphics initialization has no explicit phase model

The reference worker has staged startup and symmetric partial-failure cleanup. `Run` is deterministic and correct for the offline window, but `graphics->Init`, backend initialization, and menu initialization are called as a linear sequence with exceptions. A future embedded build would benefit from explicit phase state without changing the current behavior.

## Minimal implementation slices

These slices can land independently and keep the existing visual tests valid.

### Slice one adds typed binding access without changing file format

Create a small `BindingRecordView` and `BindingStore` adapter under `src/UI/Bindings/`. The adapter reads and writes the existing `@id/` keys and exposes the canonical fields

```cpp
struct BindingRecordView {
    string id;
    string field;
    int key = 0;
    int value = 0;
    int mode = 0;
    int visible = 0;
    int item_mask = 0;
    string label;
};
```

The adapter should be a non-owning view over `CConfig`. `Hotkeys.cpp` becomes the only place that resolves conflicts and activation. `State.cpp` remains the compatibility serializer. This gives the reference-like stable schema without a risky migration.

Acceptance criteria

- `build/combo-hotkey/test.cmd` remains 30/30.
- Existing `@id/` files load byte-for-byte into the same in-memory values.
- New code has no direct map iteration outside the adapter and migration code.

### Slice two isolates option registration

Add `SettingRegistry` under `src/UI/Registry/` with registration and owner-based removal. Initially register the existing `Fields` entries from `CMenu::Content` and `CItems::Row`. Keep `Setting` unchanged and use a stable string key as the first identifier. Add a scope token only after the registry is covered by tests.

Acceptance criteria

- The registry can remove all settings for one owner without affecting another owner.
- Search and tooltip lookup use the registry snapshot.
- Existing widget smoke and visual checks have identical output.

### Slice three introduces a navigation facade

Wrap `Stack`, `Opening`, `Close`, `FitPopup`, `sCapture`, number editing, and outside-click dismissal in `UiNavigation`. Keep `Popup` and `Pane` as value types. The first version delegates directly to current `CMenu` methods, so drawing code remains unchanged.

Acceptance criteria

- Popup depth and side-list placement remain unchanged.
- Unbound and Combo transition tests continue to pass.
- A closed popup cannot retain capture or stale item winners.

### Slice four makes startup phases explicit

Add a private phase enum to `Run` or a small `ApplicationRuntime` owner

```cpp
enum class StartupPhase {
    Created,
    ConfigLoaded,
    WindowReady,
    GraphicsReady,
    UiReady,
    Running,
    ShuttingDown,
    Stopped
};
```

Advance the phase only after each operation succeeds. On failure, unwind in reverse order. Keep the same Win32 window and D3D11 backend. This follows the verified reference lifecycle without introducing a worker thread into the offline simulator.

Acceptance criteria

- WARP fallback still works.
- Window class and COM teardown occur on every failure path.
- Entrance, background, and HUD visual checks are unchanged.

### Slice five names render passes without moving files

Introduce lightweight private helpers or classes around the existing calls

- `ScenePass` for backdrop and scene resources
- `UiPass` for ImGui frame and `CMenu::Render`
- `PostProcessPass` for blur and glow callbacks
- `PresentPass` for draw and swap-chain present

Do not rename `Graphics.*` or move `Menu.*` until the helpers are covered. The reference evidence supports pass separation, while broad file moves would create merge risk.

Acceptance criteria

- The draw order remains backdrop, UI, post-process, present.
- GPU resource ownership remains in `CGraphics` until each pass has a clear owner.
- Visual frame hashes remain stable for unchanged inputs.

## Suggested order of work

1. BindingStore adapter and tests
2. Startup phase enum and symmetric cleanup
3. Navigation facade
4. SettingRegistry owner removal
5. Render pass helpers
6. File and namespace renames only after all prior checks are green

## Naming guidance

Prefer names that describe ownership and lifetime.

- `ConfigStore` for serialized values and migrations
- `PresetStore` for named snapshots and drafts
- `BindingStore` for hotkey records and conflict resolution
- `SettingRegistry` for registered schemas
- `UiNavigation` for popup and capture state
- `UiRenderer` for draw-only operations
- `HudRenderer` for Watermark, Hotkeys, Spectators, and Event Logs
- `PostProcessRenderer` for blur and glow
- `ApplicationRuntime` for Win32 and startup phases

These names can be introduced as adapters before any source file moves. Avoid a broad rename while the visual regression fixtures are still being updated.

## Verification limits

- The reference's exact widget draw functions and complete per-widget decompilation were not established by the available IDA pass.
- The report confirms a retained registration/configuration boundary and graphics/input bootstrap. It does not prove an internal ImGui dependency.
- The current offline project remains a simulator. Game module waiting, callback hooks, and input resolver behavior should stay out of the offline build.
- The next safe IDA pass should use one bounded request at a time within `.nlui`, with small xref limits. Whole-binary survey and parallel decompiler calls caused the observed timeout and upstream retry pressure.

## Implemented alignment slices

The main session applied the first binding slice and the two lifecycle fixes without moving the existing visual ownership boundaries.

- `src/UI/Bindings/BindingStore.h` is the non-owning adapter for the existing `@id/` records. `Hotkeys.cpp` now reads through the adapter while preserving the serialized format.
- `src/App/Main.cpp` now uses `RuntimeCleanup` to unwind the Win32 class, window, ImGui context, Win32 backend, D3D11 backend, menu preview, and configuration flush when initialization or the frame loop exits through an exception.
- `src/State/State.h` and `src/State/State.cpp` now centralize CFG serialization in `CConfig::Serialize`. A valid loaded file seeds `Last` with the normalized snapshot, so an unchanged first periodic flush does not rewrite the file.

Fresh validation after these changes passed `build.cmd`, Combo 30/30, Hotkey 90/90, integration 1717 checks across 5472 frames, config review 257 checks across 1800 frames, unbound persistence checks, and 99 visual PNG frames. The remaining limits above are unchanged.
