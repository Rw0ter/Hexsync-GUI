
# External IDA review

Date: 2026-12-18

Reference binary: C:\Users\Administrator\Downloads\neverlose.dll
IDB: C:\Users\Administrator\Downloads\neverlose.dll.i64
Image base: 0x180000000

## Scope

This is an independent bounded review of the existing reverse-engineering reports and the local offline UI mapping. Fresh read-only IDA MCP queries covered the graphics bootstrap, input and hook resolver, staged startup worker, font setup, binding schema, setting-path references, and the .nlui bridge text.

Evidence labels:

- confirmed means a targeted decompile, disassembly, xref, or string query directly supports the statement.
- inferred means the engineering interpretation follows from several confirmed observations, but the exact implementation boundary is not proven.
- unverified means this pass did not establish the claim.

The IDA health probe returned status=ok, hexrays_ready=true, image base 0x180000000, and the expected IDB path. auto_analysis_ready was false at the time of the probe, so broad surveys were avoided. Bounded queries completed successfully.

## Executive verdict

The existing reports are directionally correct and conservative. The strongest evidence establishes separate boundaries for staged startup, D3D11 bootstrap, callback and input resolution, retained binding/configuration schema, and retained font setup. The local offline project already has matching functional boundaries for graphics, configuration, menu state, and frame submission.

The largest remaining gap is evidence coverage inside the actual widget drawing layer. Current IDA data proves Dear ImGui and ImDrawList are present, but it does not identify every widget factory, every draw function, or the exact final NewFrame, Render, and RenderDrawData call chain. One-to-one claims about those boundaries remain unverified.

No principal contradiction was found between the parallel pass, self-review, alignment review, or the fresh IDA queries.

## Freshly verified evidence

### Graphics bootstrap

Function sub_1801CF0B0

- VA 0x1801CF0B0
- RVA 0x1CF0B0
- Size 0x61B bytes
- Caller sub_1803C93F0
- Call site 0x1803C96BE

The decompile shows RegisterClassExA for neverlose_dummy, CreateWindowExA with a 100 by 100 window, DXGI_SWAP_CHAIN_DESC setup with one buffer, DXGI_FORMAT_R8G8B8A8_UNORM, render-target usage, windowed mode, and one sample, followed by D3D11CreateDeviceAndSwapChain with feature levels 11.0 and 10.0. It prepares hooks for create_vertex_shader, vs_set_shader, draw_indexed, draw, draw_indexed_instanced, draw_instanced, om_set_render_targets, and the related unordered-access render-target method. Failure cleanup calls DestroyWindow and UnregisterClassA.

Status: confirmed.

This function is graphics interception/bootstrap. It is not proof of the menu renderer or a widget factory.

### Input and callback resolution

Function sub_1801CF6D0

- VA 0x1801CF6D0
- RVA 0x1CF6D0
- Size 0xF36 bytes
- Caller sub_1803C93F0
- Call site 0x1803CA020

The decompile directly resolves GetRawInputData, GetRawInputBuffer, is_glowing, get_glow_color, create_move, input_view_sync, and generate_primitives. Every target is passed to sub_1801D0610. Failed resolution or installation clears the corresponding global slot.

Status: confirmed.

This is callback and input installation. It does not establish that widgets draw from this function.

### Common hook resolver

Function sub_1801D0610

- VA 0x1801D0610
- RVA 0x1D0610
- Size 0x1B9 bytes
- Caller sub_1801CF6D0

The decompile confirms null target handling with skipping unavailable hook, duplicate target detection with same target, installer failure diagnostics using VirtualQuery, destination-slot clearing through *a5 = 0, failure-count increments, and successful installation through sub_1801D19C0 with an installed-count increment.

Status: confirmed.

This is evidence for explicit failure hygiene and stale-pointer prevention. It is a pattern to copy into any future game-integrated hook layer, while the offline simulator should continue using its normal Win32/ImGui input path.

### Staged startup worker

Function sub_1803C93F0

- VA 0x1803C93F0
- RVA 0x3C93F0
- Size 0xDE8 bytes
- Prototype __noreturn

The decompile confirms waits for client.dll, engine2.dll, and schemasystem.dll, sleeps 250 ms per retry, aborts after 60,000 ms through sub_1803C8170 and FreeLibraryAndExitThread, enumerates scenesystem.dll, materialsystem2.dll, rendersystemdx11.dll, resourcesystem.dll, and tier0.dll, calls sub_1801CF0B0 near 0x1803C96BE, and calls sub_1801CF6D0 near 0x1803CA020. Present-hook failure and unload paths are also present.

Status: confirmed for the staged worker and call sites. The exact owner of every later stage is unverified because the decompile is large and truncated. A complete state machine is inferred only.

### Binding schema and field offsets

Function sub_1800FF4A0

- VA 0x1800FF4A0
- RVA 0x0FF4A0
- Size 0x63FE bytes
- Eight direct callers in the fresh analysis result

Fresh disassembly verifies:

| Evidence | Address | Meaning |
| --- | --- | --- |
| lea rdx, menu_key | 0x1800FF4C6 | root path name |
| root initialization call | 0x1800FF4D1 | menu_key initialization |
| call sub_180094930 | 0x1800FF4FD | binding collection/count |
| call sub_18004E4F0 | 0x1800FF517 | index/path component |
| call sub_180066AB0 | 0x1800FF52B | binds.<index> path |
| .field | 0x1800FF549 / 0x1800FF558 | field path construction |
| .key and rax + 0x60 | 0x1800FF579 / 0x1800FF575 / 0x1800FF588 | key at +0x60 |
| .value and rax + 0x68 | 0x1800FF5B9 / 0x1800FF5B5 / 0x1800FF5C8 | value at +0x68 |
| .number and rax + 0x6C | 0x1800FF5F9 / 0x1800FF5F5 / 0x1800FF608 | number at +0x6C |
| .label | 0x1800FF635 / 0x1800FF644 | label field |
| .value_label | 0x1800FF661 / 0x1800FF670 | value-label field |
| .format | 0x1800FF68D / 0x1800FF69C | format field |
| .integer and rax + 0xE0 | 0x1800FF6C0 / 0x1800FF6B9 / 0x1800FF6CF | integer at +0xE0 |
| .visible and rax + 0xE1 | 0x1800FF703 / 0x1800FF6FC / 0x1800FF712 | visible at +0xE1 |

The loop writes values through sub_18014A710, sub_1800F4C90, and sub_1800F4CB0, then initializes binds_scheme and other menu settings.

Status: confirmed for schema materialization and listed offsets.

The function is a large schema/config initializer. It is not enough evidence to call it the complete persistence or profile-merge implementation.

### Shared setting-path references

String address 0x1806F2E88 has 11 data xrefs. Principal owners are:

- sub_1800F6940 at reference 0x1800F6F0D
- sub_1800FF4A0 at reference 0x180102717
- sub_180107040 at reference 0x18010A4C0
- sub_180114280 at reference 0x1801176B0
- sub_18011AB60 at reference 0x18011DF90
- sub_1801214C0 at reference 0x180124940

Additional table references are at 0x180110DF0, 0x18012B250, 0x180131B90, 0x1801384A0, and 0x18013EE00.

String search confirms internal paths beginning at 0x1806F2E88, including watermark.anchor, watermark.items, watermark.position, watermark.elements, watermark.avatar, and watermark.enabled. It also confirms user-facing paths beginning at 0x18076AF58, including window_watermark, window_watermark_position, window_watermark_density, window_watermark_items, and item-specific values.

Status: confirmed for strings and xrefs. The interpretation that these are separate runtime and menu-facing layers is inferred from naming and table usage. A complete widget-to-setting ownership map is unverified.

### Font and resource setup

Function sub_180362CB0

- VA 0x180362CB0
- RVA 0x362CB0
- Size 0x3D1 bytes
- Caller sub_1803631E0

The decompile confirms four retained font creation calls using noto sans regular 12, noto sans semibold 13, noto sans regular 10 (watermark), and noto sans medium 12 (watermark). It obtains the Windows directory and formats a path containing %s\Fonts\calibrib.ttf. Failure routes through sub_180362A10.

Status: confirmed for creation and fallback. Exact destruction ordering and ownership of every icon/resource handle are unverified.

### .nlui bridge evidence

A bounded search over .nlui, 0x181369000 through 0x1819B0000, found ui._nl_register at 0x181370000. An xref query found one data xref to this blob at 0x18136F8EF, with no resolved function owner. The same embedded text contains ui._nl_get, ui._nl_set, and ui._nl_remove according to the prior pass.

Status: confirmed as bridge text and data xref. A central retained registry, module ownership, and unload cleanup are inferred from the bridge text and unload script. Direct C++ registration calls and exact ownership are unverified.

## Local project comparison

The local project has these verified ownership boundaries:

- src/App/Main.cpp owns the Win32 process and window loop.
- src/Render/Graphics.* owns D3D11 device, swap chain, resize, draw, and present.
- src/State/State.* owns configuration, presets, drafts, and autosave.
- src/UI/Menu.* owns retained menu state, popup stack, search, and capture.
- src/UI/Controls/* and src/UI/Types.h own control models.
- src/UI/Hotkeys.cpp and src/UI/Controls/Choices.cpp own hotkey and Combo behavior.

The local frame order is PeekMessage, backend new-frame calls, resize handling, ImGui::NewFrame, backdrop, menu, ImGui::Render, D3D11 draw submission, present, and periodic config flush. This is functionally aligned with the reference boundaries without implying identical internals.

## Independent findings

1. BindingStore is the clearest reference-aligned seam. Keep it as a non-owning adapter over existing @id/ values until migration tests cover the current file format.
2. Graphics and callback setup should remain separate from widgets. Do not move widget construction into the hook/bootstrap functions.
3. Add owner-aware setting registration behind an adapter while preserving current Setting types. This is an engineering recommendation based on bridge evidence, not a proven one-to-one reconstruction.
4. Extract lightweight render-pass helpers around backdrop, UI, blur, draw, and present before broad file renames.
5. Delay namespace and file moves until visual hashes and Combo/Hotkey regression tests remain green.

## Conflicts and corrections applied

No direct contradiction was found. The following claims are intentionally tightened:

- sub_1800FF4A0 is a binding schema initializer, not a complete config-save implementation.
- sub_1801CF0B0 is graphics bootstrap/hook setup, not a menu renderer.
- ui._nl_register, ui._nl_get, ui._nl_set, and ui._nl_remove are embedded bridge text, not proven C++ registration functions.
- The startup worker call sites are confirmed, while its complete state machine is inferred.
- Byte-accurate reconstruction, complete CFG, and complete widget draw-function mapping are unverified.
- Addresses are tied to this exact neverlose.dll build and image base.

## Verification limitations

- IDA health reported auto_analysis_ready=false even though Hex-Rays and bounded queries were available.
- Large decompilations are truncated, especially sub_1803C93F0 and sub_1800FF4A0.
- Exact widget creation and per-widget draw functions were not located.
- The exact target represented by qword_180CD1AF0 remains unnamed.
- sub_180362920 and the internal ImGui frame/render calls are not proven to correspond to one specific backend helper.
- .nlui bridge strings have only a data xref in this pass.
- Reference strings show Dear ImGui 1.93.0 WIP (19297), while local README reports 1.92.5. ABI equivalence should not be assumed.
- No main source or IDB edits were made during this review.

## Final assessment

The reverse-engineering package is suitable for a cautious engineering refactor. It is not a complete byte-for-byte reconstruction of the reference UI. Preserve current visual behavior, strengthen ownership seams around bindings, registration, navigation, startup phases, and render passes, and continue IDA work with one bounded query at a time.
