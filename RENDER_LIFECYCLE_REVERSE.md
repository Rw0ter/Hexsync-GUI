# Render and UI lifecycle reverse-engineering report

Date: 2026-12-18
Binary: `C:\Users\Administrator\Downloads\neverlose.dll`
IDA image base: `0x180000000`

## Scope and evidence

The IDA MCP instance reported the input as a 64-bit PE with image size `0x19b0000`, 13,383 analyzed functions, and a dedicated executable/read-write UI segment named `.nlui` (`0x181369000`–`0x1819b0000`). The report records only observations that were confirmed by IDA strings, cross-references, decompiler output, or the local source tree. Several large UI functions were too large for a complete Hex-Rays decompilation in the current session, so their roles are described as bounded evidence rather than asserted internals.

## Reference-side observations

### 1. UI and configuration are data-driven

The reference binary contains stable option-path strings in `.rdata`, including `watermark.anchor`, `watermark.items`, `watermark.position`, `watermark.elements`, `watermark.avatar`, and `watermark.enabled` at `0x1806f2e88` onward. A second namespace contains the user-facing window option identifiers beginning at `0x18076af70`, including `window_watermark`, `window_watermark_position`, `window_watermark_density`, `window_watermark_items`, `window_watermark_items_framerate`, `window_watermark_items_username`, `window_watermark_items_cpucores`, `window_watermark_items_cpuload`, `window_watermark_predictionunits`, and the related enumerated values.

This is consistent with a two-layer model. A stable internal setting path is used for runtime lookup, while a separate user-facing option identifier and option-value table drives the menu/configuration layer. The paths are plain strings and are referenced by compact data tables rather than by one monolithic switch statement.

### 2. Binding records have a fixed field schema

IDA decompilation of `sub_1800FF4A0` (`0x1800ff4a0`, size `0x63fe`) and the structurally similar `sub_180107040` (`0x180107040`, size `0x6922`) shows initialization of a `menu_key` root followed by repeated `binds.<index>` paths. The confirmed fields are:

- `.field`
- `.key`
- `.value`
- `.number`
- `.format`
- `.integer`
- `.label`
- `.value_label`

The code iterates a binding collection returned by `sub_180094930`, builds paths using `sub_18004E4F0` and `sub_180066AB0`, and writes numeric/string values with helpers such as `sub_18014A710`, `sub_1800F4C90`, and `sub_1801527C0`. This indicates a schema-driven binding store. The reference is not creating a new C++ object graph for every frame. It materializes a stable record and updates fields by path.

`sub_180114280` (`0x180114280`, size `0x68dd`) is a third variant with a second argument and the same `menu_key`/`binds.<index>` schema. Its caller set is separate from the first two variants, suggesting profile/context-specific binding stores rather than one global singleton.

### 3. Font/resource setup is explicit and retained

`sub_180362CB0` (`0x180362cb0`, size `0x3d1`) creates four retained font handles through `sub_180403BA0`, using the strings:

- `noto sans regular 12`
- `noto sans semibold 13`
- `noto sans medium 12 (watermark)`
- `noto sans regular 10 (watermark)`

It obtains the Windows directory through `GetWindowsDirectoryA`, formats a font path containing `calibrib.ttf`, and invokes `sub_180362A10` when font creation fails. The caller `sub_1803631E0` is the single observed setup owner. This is a clear resource-lifetime boundary. Fonts are initialized once in a setup stage, stored in globals, and reused by render paths.

### 4. The reference has a dedicated UI module boundary

The `.nlui` segment is executable and writable and contains the Lua/UI bridge text at `0x181370000`. The script exposes `ui._nl_register`, `ui._nl_get`, `ui._nl_set`, and `ui._nl_remove`, plus an unload callback that removes registered options. The same bridge exposes `events.on('unload', ...)` and a `ragebot.target()` accessor. This confirms that option registration and removal are lifecycle-aware. External option providers register into a central store and receive an unload cleanup path.

The existence of a separate `.nlui` segment, the registration bridge, and the explicit unload callback support a retained UI registry model with module teardown. It is materially different from creating transient rows each frame.

## Render and input lifecycle observed in the current project

The local implementation has a clean, verifiable frame pipeline in `src/App/Main.cpp`:

1. `Run` creates `CMenu`, `CConfig`, and `CGraphics` owners.
2. Configuration loads before the window is shown.
3. Win32 message dispatch passes input to `ImGui_ImplWin32_WndProcHandler` first, then handles resize, close, DPI changes, and system commands.
4. `CGraphics::Init` creates a hardware D3D11 device with WARP fallback, a flip-discard `IDXGISwapChain1`, and the scene resources.
5. Every frame calls `ImGui_ImplDX11_NewFrame`, `ImGui_ImplWin32_NewFrame`, `CGraphics::Resize`, `ImGui::NewFrame`, `DrawBackdrop`, `CMenu::Render`, `ImGui::Render`, `CGraphics::Draw`, and `CGraphics::Present`.
6. Autosave flushes at a 1.5 second cadence and final cleanup calls `ExitPreview`, `Flush`, backend shutdown, `DestroyContext`, and `DestroyWindow`.

`CGraphics::Draw` clears the render target and submits ImGui draw data. `Blur` inserts an ImDraw callback that copies the current frame into a mipmapped texture, generates mips, and draws a rounded image. This is an explicit render-pass boundary and is suitable for extraction into a `FrameRenderer`/`PostProcessPass` abstraction.

`CMenu::Render` is the UI frame coordinator. It owns delta-time clamping, entrance progression, focus/input state, popup fitting, search/edit/capture routing, window hide/show, theme state, HUD indicators, pointer drawing, and the final full-screen ImGui window. `DrawMenu` then performs the scene silhouette, menu body, sidebar/content, overlays, popup stack, closing transition, item card, hints, and save notices.

The popup lifecycle is explicit. `Stack` holds `Popup` records. `RenderPane` fits animated popups, computes alpha, adds shadow/blur/gradient/border, dispatches by `Pane` enum, clips the pane, and restores alpha. `Close`/`FinishClose` keep the last closing bounds for the short fade. This is already close to a retained layer stack and should be preserved while separating policy from drawing.

## Recommended modernization, aligned to the reference evidence

### A. Split retained state from frame rendering

Introduce these owners without changing visual behavior:

```cpp
class ConfigStore;          // serialized values, migration, atomic flush
class SettingRegistry;      // registered option schemas and module ownership
class BindingStore;         // binds.<id> records and conflict resolution
class UiNavigation;         // popup stack, search, focus, modal capture
class UiFrameState;         // per-frame input, time, theme, scale
class UiRenderer;           // draw commands only
class HudRenderer;          // watermark, hotkeys, spectators, indicators
class PostProcessRenderer;  // blur/glow/scene passes
```

`CConfig` currently combines persistence, preset lifecycle, and live-value lookup. Keep the current public behavior, but move serialization/migration into `ConfigStore` and leave `CMenu` with a read-only `ConfigView` plus mutation commands. Use `std::shared_ptr` only for process-wide shared owners. Prefer value members or `std::unique_ptr` for single ownership.

### B. Make option registration explicit

The reference's `ui._nl_register`/`_nl_remove` bridge implies an API such as:

```cpp
using SettingId = uint32_t;
class SettingRegistry {
public:
    SettingId register_setting(SettingSchema schema, ModuleToken owner);
    void unregister(ModuleToken owner);
    const SettingSchema* find(SettingId) const noexcept;
};
```

A `ModuleToken`/scope guard should unregister all fields on plugin/module teardown. This is the safest way to add future widgets without scattering cleanup through `CMenu`.

### C. Preserve the fixed binding schema

Model each `binds.<id>` as a typed record with a stable serialization key. The verified reference fields map naturally to:

```cpp
struct BindingRecord {
    SettingId field;
    KeyCode key;
    Variant value;
    NumberValue number;
    FormatSpec format;
    bool integer;
    LocalizedText label;
    LocalizedText value_label;
};
```

Keep a compatibility reader for the current `@id/` keys and serialize the canonical record fields in one place. Do not duplicate binding field names across `Hotkeys.cpp`, popup drawing, and persistence.

### D. Separate event routing from drawing

`CMenu::Render` currently mixes input routing and drawing. Introduce a per-frame sequence:

```cpp
UiFrameState frame = input.begin_frame(io, focus);
UiCommands commands = navigation.update(frame, registry, config);
UiDrawList draw = renderer.build(commands, frame);
renderer.submit(draw, graphics);
```

The existing popup `Stack` can become `UiNavigation::layers`. Capture state (`sCapture`), number editing, search focus, and outside-click dismissal belong in navigation. `RenderPane`, `DrawMenu`, `Indicators`, and `DrawPointer` should consume immutable state and emit draw calls.

### E. Render resource lifetime

Keep the current `CGraphics` RAII `ComPtr` ownership. Extract named pass objects for swap chain, scene, blur, glow, and model preview. `Resize` should return a transaction/result and rebuild only size-dependent resources. Keep font handles in a `FontAtlas` owner with explicit `load()` and `shutdown()` stages, mirroring the reference's one-time font setup and retained handles.

### F. Naming/layout cleanup proposal

The current folders are functional but mixed. A low-risk rename plan is:

- `src/App/Main.cpp` -> `src/App/Application.cpp`
- `src/Render/Graphics.*` -> `src/Render/DeviceRenderer.*`
- `src/UI/Menu.*` -> `src/UI/Menu/MenuController.*`
- `src/UI/Types.h` -> `src/UI/Model/UiTypes.h`
- `src/UI/Controls/*` -> `src/UI/Widgets/*`
- `src/UI/Pages/*` -> `src/UI/Panels/*`
- `src/State/State.*` -> `src/Config/ConfigStore.*`

Do this only after introducing compatibility include shims. The first implementation step should be namespace/class ownership changes without a broad file move, because file renames create unnecessary merge risk while the visual regression suite is active.

## Limits and next verification

- IDA MCP became busy after several large decompiler/callgraph requests. The UI setup and binding schema observations above were obtained before the timeout.
- No claim is made that the reference uses ImGui internally. The evidence only proves a custom retained registration/config layer and explicit font/resource setup.
- The reference's exact D3D present hook and per-widget render functions still require a narrower IDA pass after the server is responsive. The next pass should query only `.nlui` functions in bounded address ranges and use `disasm`/`decompile` per candidate, avoiding whole-binary searches.

## Additional IDA pass: reference graphics bootstrap

A bounded IDA pass resolved the reference's graphics bootstrap at `0x1801CF0B0` (`sub_1801CF0B0`, 1563 bytes). This function is called from the long-lived worker `0x1803C93F0`.

Confirmed behavior in `sub_1801CF0B0`:

- Registers a Win32 class named `neverlose_dummy` using `RegisterClassExA` and `DefWindowProcA`.
- Creates a hidden/utility 100x100 window with `CreateWindowExA`.
- Initializes a `DXGI_SWAP_CHAIN_DESC` with one buffer, `DXGI_FORMAT_R8G8B8A8_UNORM`, render-target usage, windowed mode, and one sample.
- Calls `D3D11CreateDeviceAndSwapChain` with feature-level 11.0 then 10.0.
- Resolves and installs rendering method hooks for `create_vertex_shader`, `vs_set_shader`, `draw_indexed`, `draw`, `draw_indexed_instanced`, `draw_instanced`, and `om_set_render_targets`.
- On setup failure it logs `[error] wireframe hook failed | %s | %s` or `[error] wireframe hooks not installed`, destroys the window, unregisters the class, and returns failure.

The function is not a menu renderer. It is a graphics interception/bootstrap owner. This matters for our architecture comparison. The reference separates the device/hook setup stage from the UI registration stage and from per-frame feature drawing. Our application currently has the same useful separation at a higher level: `CGraphics::Init`, `CMenu::Init`, and the frame loop in `Run`.

The caller `0x1803C93F0` is a non-returning worker entry. The decompiler confirms a staged startup sequence. It waits up to 60 seconds for `client.dll`, `engine2.dll`, and `schemasystem.dll`, logs module readiness, initializes unwind/runtime infrastructure, creates synchronization state, and then calls the graphics bootstrap and other subsystem initializers. This is a stronger lifecycle boundary than a single `DllMain`-style setup routine.

### Reference-side engineering implications

- Keep graphics bootstrap idempotent and isolated. `CGraphics::Init` in the offline application should remain the only creator of the device/swap chain, and a future embedded build should expose a separate `GraphicsBackend::attach()` for hook/device ownership.
- Keep a worker or staged startup coordinator separate from UI registration. The current offline `Run` is single-threaded and deterministic, which is appropriate for the simulator. If a game-integrated build is added, model startup as explicit states such as `WaitingForModules`, `GraphicsReady`, `UiRegistryReady`, `Running`, and `ShuttingDown`.
- Retain teardown symmetry. Reference bootstrap failure destroys the dummy window and unregisters the class. The local path already calls backend shutdown, `DestroyWindow`, and COM teardown. The proposed refactor should put these in scope-bound owners so partial initialization also unwinds safely.
- Do not conflate render interception with widget creation. The reference's `neverlose_dummy` D3D setup and the `ui._nl_register` Lua bridge are separate evidence-backed subsystems.

### Input and hook-resolution bootstrap

`sub_1801CF6D0` (`0x1801cf6d0`, 3894 bytes), also called by the startup worker `0x1803C93F0`, resolves optional input and game callbacks. Confirmed names include `GetRawInputData`, `GetRawInputBuffer`, `is_glowing`, `get_glow_color`, `create_move`, `input_view_sync`, and `generate_primitives`. Each callback is installed through a common resolver `sub_1801D0610`, which receives a descriptive name, candidate address, replacement function, and storage slot. On failure the corresponding slot is cleared instead of leaving a stale pointer.

This is a useful pattern for the local project. If game-integrated input is ever added, use a typed `HookSlot<T>` with an explicit `resolve/install/clear` result and keep the fallback path valid. The offline build should continue to route all input through Win32/ImGui event queues, as it does today.

## Addendum from the fresh bounded IDA pass

The hook boundary is now partially resolved. `sub_1803C93F0` installs `Present` slot 8 and `ResizeBuffers` slot 13 callbacks through `sub_180428DF0` and `sub_1804293B0`. `sub_1801CEBD0` initializes the renderer and WndProc path before forwarding to `qword_180CD1AF0`. `sub_1801CF050` releases scene resources and the ImGui backend, calls `qword_180CD1B98`, and restores the in-flight counter. OMSetRenderTargets wrappers at `0x1803BE490`, `0x1803BE540`, `0x1803BE5D0`, and `0x1803BE680` form the render-target interception path. A direct `ImGui::Render` call is still not established, so the report does not claim a complete native frame endpoint.

## Configuration serializer and autosave revalidation

A bounded configuration pass confirmed the file path, schema gate, field registry, and atomic replacement sequence.

- `sub_1800F25E0` at VA `0x1800F25E0` builds `C:\\neverlose\\configs\\` plus the profile name and `.one` suffix.
- `sub_1800FCFF0` at VA `0x1800FCFF0` opens that path, requires the `ONE1` header, checks schema/version/size, and rejects incompatible files with the version-mismatch diagnostic.
- `sub_1800FF4A0` at VA `0x1800FF4A0` registers the config field table. The table includes menu/theme/scales/binds and the `presets_auto_save` field at `0x1800FF8D1`–`0x1800FF8E5`.
- `sub_180070B90` at VA `0x180070B90` enters the save path and delegates serialization to `sub_1800A04A0`. The serializer uses `sub_18009F1E0` and `sub_1800A0D80`, then finalizes through `sub_18009F850`.
- `sub_18009F850` writes a temporary file, handles the `.owner` sidecar, and atomically promotes the temporary file with `MoveFileExA` flags `9` (`MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH`) at `0x1800A00A2`. Failure removes the temporary file through `DeleteFileA` at `0x1800A00CA`.

This supports a portable configuration boundary with a host-provided root, migration/version policy, and atomic file service. The `presets_auto_save` field is confirmed in the registry, while a direct branch proving its trigger semantics remains unverified. Byte-for-byte equivalence with the local serializer is also unverified.
