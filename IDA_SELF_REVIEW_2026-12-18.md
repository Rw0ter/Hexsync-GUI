# IDA self-review

Date 2026-12-18

Reference binary: C:\Users\Administrator\Downloads\neverlose.dll

IDA image base: 0x180000000

This is a bounded second-pass review. It separates direct IDA evidence from engineering inference and unresolved items. It does not modify the offline project source and it does not claim a complete per-function or per-byte reconstruction where the available MCP session did not verify one.

## Status vocabulary

- confirmed means the claim is supported by a bounded IDA query, a decompiler result, a string or cross-reference result, or a directly inspected local source path.
- inferred means the claim follows from several confirmed observations but the exact implementation boundary is not proven.
- unverified means the session did not obtain enough evidence to make the claim.

## Address and image-base review

The image base is 0x180000000. The .nlui segment occupies virtual addresses 0x181369000 through 0x1819B0000. Its RVA range is 0x1369000 through 0x19B0000.

All addresses below are shown as both VA and RVA. They must not be copied as if they were interchangeable.

| Role | VA | RVA | Status |
| --- | ---: | ---: | --- |
| D3D11, DXGI, dummy window, render-hook bootstrap | 0x1801CF0B0 | 0x1CF0B0 | confirmed |
| Raw-input and callback resolution | 0x1801CF6D0 | 0x1CF6D0 | confirmed |
| Common hook resolver | 0x1801D0610 | 0x1D0610 | confirmed |
| Staged startup worker | 0x1803C93F0 | 0x3C93F0 | confirmed |
| Retained font initialization | 0x180362CB0 | 0x362CB0 | confirmed |
| Font setup caller | 0x1803631E0 | 0x3631E0 | confirmed |
| Binding schema initializer | 0x1800FF4A0 | 0x0FF4A0 | confirmed |
| Binding schema variant | 0x180107040 | 0x107040 | confirmed |
| Profile or context binding variant | 0x180114280 | 0x114280 | confirmed |

## Graphics bootstrap and lifetime

### Dummy window and D3D11 setup

Function sub_1801CF0B0 at VA 0x1801CF0B0, RVA 0x1CF0B0, registers a Win32 class named neverlose_dummy, creates a hidden 100 by 100 window, fills a DXGI_SWAP_CHAIN_DESC, and calls D3D11CreateDeviceAndSwapChain.

The observed descriptor uses one buffer, DXGI_FORMAT_R8G8B8A8_UNORM, render-target usage, windowed mode, and one sample. The function resolves or prepares hooks for create_vertex_shader, vs_set_shader, draw_indexed, draw, draw_indexed_instanced, draw_instanced, and render-target methods.

On setup failure, it logs an error, destroys the dummy window, unregisters the class, and returns failure.

Status is confirmed for setup and cleanup. The function is a graphics interception bootstrap, not a proven menu renderer.

Instruction-level details confirm cbSize 0x50 for WNDCLASSEXA at VA 0x1801CF0FA, class name assignment at 0x1801CF110–0x1801CF117, style value 0xCF0000 at 0x1801CF139, and width and height values 0x64 at 0x1801CF155 and 0x1801CF15D. A failed CreateWindowExA at 0x1801CF177 leads to UnregisterClassA at 0x1801CF18D. These details are confirmed for this binary build.

### Staged startup

Function sub_1803C93F0 at VA 0x1803C93F0, RVA 0x3C93F0, is a long-lived worker entry. The decompiler evidence shows waits for client.dll, engine2.dll, and schemasystem.dll, repeated polling with a timeout, module readiness logging, runtime or unwind setup, synchronization setup, then calls into graphics and input initialization.

The worker calls sub_1801CF0B0 around VA 0x1803C96BE and sub_1801CF6D0 around VA 0x1803CA020. It also contains present-hook failure strings and the unload path.

Status is confirmed for the staged worker, module waits, and call sites. A complete state-machine enumeration is inferred. The exact owner of every intermediate initialization stage is unverified.

### Hook resolver and failure hygiene

Function sub_1801D0610 at VA 0x1801D0610, RVA 0x1D0610, rejects unavailable or duplicate targets, calls the installer, records failure details, clears the destination slot on failure, and updates shared counters. Successful installation records the target and name in the hook list.

This is confirmed at function level. A local implementation that adds game-integrated hooks should use typed slots with explicit install and clear results. That design recommendation is inferred from the observed failure hygiene.

## Input and render pipeline

Function sub_1801CF6D0 at VA 0x1801CF6D0, RVA 0x1CF6D0, resolves GetRawInputData, GetRawInputBuffer, is_glowing, get_glow_color, create_move, input_view_sync, and generate_primitives. The common resolver is sub_1801D0610. The slots are cleared when resolution or installation fails.

Status is confirmed for the names and resolver relationship. This proves the input and callback installation stage. It does not prove that individual widgets draw from this function.

The observed render callback chain includes a custom callback at sub_1801CEBD0, a replaced window procedure at sub_1801CD870, and an original callback pointer stored at qword_180CD1AF0. The addresses and pointer writes are confirmed. The exact original swap-chain method and final per-frame ImGui call boundary are unverified.

Strings and RTTI references support Dear ImGui usage. The database contains Forgot to call ImGui::NewFrame?, renderer backend flag strings, ImDrawList references, imgui_impl_dx11, and imgui_impl_win32. The exact function that calls ImGui::NewFrame, ImGui::Render, or ImGui_ImplDX11_RenderDrawData in the stripped reference is unverified.

## Retained UI registration and configuration

### UI bridge

Embedded UI bridge text contains ui._nl_register, ui._nl_get, ui._nl_set, and ui._nl_remove, together with an unload callback that removes registered options. It also contains an unload event registration.

The bridge text and cleanup script are confirmed. Direct IDA code xrefs for all bridge names were not recovered in the second pass. The statement that this is a central retained registry with module teardown is inferred. The exact C++ ownership graph behind the bridge is unverified.

### Binding schema

sub_1800FF4A0 at VA 0x1800FF4A0, RVA 0x0FF4A0, and structurally similar functions at 0x180107040 and 0x180114280 build stable paths rooted at menu_key and binds.<index>.

Confirmed field names are .field, .key, .value, .number, .format, .integer, .label, and .value_label.

The code calls binding collection helper 0x180094930 and path/value helpers including 0x18004E4F0, 0x180066AB0, 0x18014A710, 0x1800F4C90, and 0x1801527C0.

This is confirmed as a path-based binding record schema. A retained record store that is updated by field path instead of rebuilding widget state every frame is inferred. The exact serialization format, conflict policy, and all profile-context merge rules are unverified.

The setting-path string at VA 0x1806F2E88 has 11 data xrefs. Principal references include 0x1800F6940, 0x1800FF4A0, 0x180107040, 0x180114280, 0x18011AB60, and 0x1801214C0. This supports a shared setting-path table used by multiple initialization variants. It does not by itself prove which menu page owns each setting.

The exact data-reference sites returned by IDA are 0x1800F6F0D, 0x180102717, 0x18010A4C0, 0x180110DF0, 0x1801176B0, 0x18011DF90, 0x180124940, 0x18012B250, 0x180131B90, 0x1801384A0, and 0x18013EE00. The function-resolved sites include sub_1800F6940, sub_1800FF4A0, sub_180107040, sub_180114280, sub_18011AB60, and sub_1801214C0. The other five sites are data-table references without a function owner in this query. This distinction is confirmed.

### Binding record stride and confirmed offsets

The helper sub_180142580 at VA 0x180142580, RVA 0x142580, decompiles to a pointer calculation that returns base plus 228 times the record index. The binding record stride is therefore 0xE4 bytes. This helper is called by sub_1800FF4A0, sub_180107040, sub_18010D970, sub_180114280, sub_18011AB60, sub_1801214C0, sub_180135070, and sub_18013B9D0.

Across sub_180107040 and sub_180114280, direct field-address arithmetic confirms the following members. The offsets are relative to the record pointer returned by sub_180142580. The first initializer at sub_1800FF4A0 independently confirms the numeric accesses at 0x60, 0x68, 0x6C, 0xE0, and 0xE1.

| Schema path | Record offset | Size implied by access | Evidence status |
| --- | ---: | ---: | --- |
| binds.<index>.key | 0x60 | 8 bytes | confirmed |
| binds.<index>.value | 0x68 | 8 bytes | confirmed |
| binds.<index>.number | 0x6C | at least 4 bytes | confirmed |
| binds.<index>.integer | 0xE0 | 1 byte or integer-compatible access | confirmed |
| binds.<index>.visible | 0xE1 | 1 byte or integer-compatible access | confirmed |
| binds.<index>.field | 0x00 | serializer-specific field access | confirmed in 0x180107040 and 0x180114280 |
| binds.<index>.label | 0x70 | serializer-specific field access | confirmed in 0x180107040 and 0x180114280 |
| binds.<index>.value_label | 0xA0 | serializer-specific field access | confirmed in 0x180107040 and 0x180114280 |
| binds.<index>.format | 0xD0 | serializer-specific field access | confirmed in 0x180107040 and 0x180114280 |

The record size and all nine offsets above are confirmed by the decompiler output for the 0x180107040 and 0x180114280 variants. In those variants, the field accessors are explicit at VA 0x180107128 through 0x180107316 and VA 0x180114370 through 0x180114542. The first initializer at 0x1800FF4A0 uses a different helper set and its decompiler does not expose the string-member offsets in the first page, so the layout is confirmed through the structurally similar variants rather than claimed from that function alone.

The same 0xE4 stride and offset pattern appears in both 0x180107040 and 0x180114280. This makes ABI compatibility between those two variants confirmed at the observed binding-record fields. It remains unverified whether every other binding-producing function uses exactly the same layout.

### Function-level caller and callee evidence

The bounded analyze pass returned the following direct relationships.

| Function | Prototype and size from IDA | Confirmed callers | Confirmed relevant callees |
| --- | --- | --- | --- |
| sub_1801CF0B0 | char(), 0x61B bytes | sub_1803C93F0 at call VA 0x1803C96BE | RegisterClassExA, CreateWindowExA, D3D11CreateDeviceAndSwapChain, DestroyWindow, UnregisterClassA, sub_1802B2560, sub_18036ECD0, sub_180428DF0, sub_180429510 |
| sub_1801CF6D0 | __int64(), 0xF36 bytes | sub_1803C93F0 at call VA 0x1803CA020 | sub_1801D0610, GetProcAddress, GetModuleHandleA, VirtualAlloc, VirtualQuery, K32GetModuleInformation and internal resolver helpers |
| sub_1801D0610 | char __fastcall(__int64, const char *, const void *, const void *, _QWORD *), 0x1B9 bytes | sub_1801CF6D0, with 62 call sites inside that function | sub_1801D19C0, VirtualQuery, sub_1802B2560, sub_180428DF0, sub_180429510 |
| sub_1800FF4A0 | __int64 __fastcall(__int64), 0x63FE bytes | sub_180059D50, sub_18007A4C0, sub_1800F6940, sub_1800FBDB0, sub_1800FBE90, sub_1801C4C50, sub_1802BD260, sub_1803174D0 | sub_180094930, sub_180142580, sub_18004E4F0, sub_180066AB0, sub_180073A70, sub_18014A710, sub_1800F4C90, sub_1800F4CB0, sub_18000F4A0 and related typed-value helpers |

The call-site relationships in this table are confirmed. The names assigned to internal callees remain IDA-generated names because their semantic roles were not proven in this pass.

The two variant initializers used for the complete offset check have these additional call relationships.

| Function | Prototype and size | Confirmed callers | Binding-specific callees |
| --- | --- | --- | --- |
| sub_180107040 at VA 0x180107040, RVA 0x107040 | __int64 __fastcall(__int64), 26914 bytes, 38 basic blocks | sub_180055560, sub_180061680, sub_1800FBC20 | sub_180142580, sub_1801527C0, sub_180152890, sub_180152900, sub_1801529D0, sub_1800F4660, sub_180073A70, sub_180066AB0, sub_18004E4F0 |
| sub_180114280 at VA 0x180114280, RVA 0x114280 | __int64 __fastcall(__int64, __int64), 26845 bytes, 37 basic blocks | sub_1800FC010 | sub_180142580, sub_180162D70, sub_180162EE0, sub_180073A70, sub_180066AB0, sub_18004E4F0 |

The variant at 0x180114280 uses a second argument as its profile or context base. Its binding collection is read at a2 plus 275360, which is a byte offset of 0x433A0, and its binds_scheme value is read at a2 plus 289952, which is 0x46D60. The role of these two base-relative offsets is confirmed by the decompiler. Their owning C++ type name is unverified.

## Additional lifecycle call-chain evidence

The bounded function queries provide these direct edges.

| Function | Direct evidence | Status |
| --- | --- | --- |
| sub_180363B60 at VA 0x180363B60, RVA 0x363B60 | Called by sub_1801CEBD0. Resolves a renderer interface, obtains a window handle, calls sub_180362920, creates an ImGui context through sub_1803DAAC0 when the renderer state is available, then calls sub_1803DBCC0. It references imgui_impl_dx11. | confirmed |
| sub_1803DAAC0 at VA 0x1803DAAC0, RVA 0x3DAAC0 | Called by sub_180363B60. Calls sub_1803D6B10 and other context or IO setup helpers. | confirmed |
| sub_1803D6B10 at VA 0x1803D6B10, RVA 0x3D6B10 | Called by sub_1803DAAC0. References imgui.ini and imgui_log.txt. | confirmed |
| sub_180362CB0 at VA 0x180362CB0, RVA 0x362CB0 | Called by sub_1803631E0. Calls sub_180403BA0, sub_180403770, sub_180362A10, GetWindowsDirectoryA, GetFileAttributesA, and snprintf. | confirmed |
| sub_1803631E0 at VA 0x1803631E0, RVA 0x3631E0 | Called by sub_180363B60. Calls sub_180362CB0 and loads additional font names including verdana.ttf, tahoma.ttf, segoeui.ttf, arial.ttf, smallest pixel 7, stratum2 mono bold 13, noto sans regular (menu), and noto sans medium (menu). | confirmed |
| sub_1801CEBD0 at VA 0x1801CEBD0, RVA 0x1CEBD0 | Referenced from data at VA 0x1803C96EE. Calls sub_1801CDE70, sub_180363B60, sub_180362920, ClipCursor, GetCursorInfo, GetTickCount64, and related state helpers. Its strings include opened, closed, and menu logging. | confirmed |
| sub_1801CD870 at VA 0x1801CD870, RVA 0x1CD870 | Referenced from data at VA 0x1801CEE4A. Calls GetRawInputData, CallWindowProcA, GetTickCount64, sub_1800725E0, and sub_1801C5510. | confirmed |

The presence of these edges confirms the initialization and callback boundaries. It does not establish that every widget is created from sub_1801CEBD0 or that every callback reaches ImGui draw submission. Those stronger claims remain unverified.

The startup worker disassembly gives two useful call-site anchors. At VA 0x1803C96BE it calls sub_1801CF0B0, checks AL, and branches to the dummy-swapchain failure path when the result is zero. At VA 0x1803C96E7 it loads qword_180CD1AF0 as the original callback storage, places sub_1801CEBD0 in the detour argument at 0x1803C96EE, passes the target address from the graphics object, and calls sub_180428DF0. At VA 0x1803CA020 it calls sub_1801CF6D0, checks AL, and logs failed game-hook initialization before unloading. These instruction-level relationships are confirmed. The semantic identity of the target vtable slot loaded from the graphics object remains unverified.

### User-facing watermark and window paths

The .rdata strings include watermark.anchor, watermark.items, watermark.position, watermark.elements, watermark.avatar, and watermark.enabled. A second option namespace includes window_watermark, window_watermark_position, window_watermark_density, window_watermark_items, window_watermark_items_framerate, window_watermark_items_username, window_watermark_items_cpucores, window_watermark_items_cpuload, and window_watermark_predictionunits.

String presence and the addresses recorded by the prior pass are confirmed. The conclusion that one namespace is an internal runtime path and the second is a menu-facing option table is inferred from naming and references. A complete widget-to-setting map is unverified.

The bounded string enumeration gives the following exact user-facing namespace anchors.

| Address | String |
| --- | --- |
| 0x18076AF58 | window_watermark |
| 0x18076B030 | window_watermark_position |
| 0x18076B050 | window_watermark_density_default |
| 0x18076B078 | window_watermark_density_spacious |
| 0x18076B0A0 | window_watermark_density_compact |
| 0x18076B0D0 | window_watermark_density |
| 0x18076B108 | window_watermark_position_bottomright |
| 0x18076B140 | window_watermark_position_topright |
| 0x18076B178 | window_watermark_position_topcenter |
| 0x18076B1B0 | window_watermark_position_topleft |
| 0x18076B1E8 | window_watermark_fpsstatistics |
| 0x18076B218 | window_watermark_displayavatar |
| 0x18076B248 | window_watermark_position_bottomleft |
| 0x18076B280 | window_watermark_position_bottomcenter |
| 0x18076B2B0 | window_watermark_showfpsinstability |
| 0x18076B398 | window_watermark_ramdetails_both |
| 0x18076B3D0 | window_watermark_ramdetails_fraction |
| 0x18076B408 | window_watermark_ramdetails_percentage |
| 0x18076B4A8 | window_watermark_items |
| 0x18076B540 | window_watermark_items_cpufrequency |
| 0x18076B578 | window_watermark_items_framerate |
| 0x18076B5B0 | window_watermark_items_preset |
| 0x18076B5D8 | window_watermark_items_logo |
| 0x18076B5F8 | window_watermark_items_username |
| 0x18076B618 | window_watermark_items_gpuload |
| 0x18076B648 | window_watermark_items_cpucores_colors |
| 0x18076B680 | window_watermark_items_cpucores |
| 0x18076B6B0 | window_watermark_items_cpuload |
| 0x18076B758 | window_watermark_items_time |
| 0x18076B780 | window_watermark_items_memoryload |
| 0x18077D520 | window_watermark_predictionunits_both |
| 0x18077D560 | window_watermark_predictionunits_ticks |
| 0x18077D590 | window_watermark_predictionunits_ms |
| 0x18077D5C8 | window_watermark_predictionunits |

The remaining network and performance option strings are present in the same enumeration at addresses 0x18077D278 through 0x18077D4E8. This confirms that the user-facing option table is broader than the short list in the earlier report.

## Font and resource lifetime

Function sub_180362CB0 at VA 0x180362CB0, RVA 0x362CB0, creates retained font handles for noto sans regular 12, noto sans semibold 13, noto sans medium 12 (watermark), and noto sans regular 10 (watermark).

It obtains the Windows directory, formats a path containing calibrib.ttf, and invokes a fallback path when font creation fails. The caller sub_1803631E0 owns the observed setup stage.

The one-time setup and retained handles are confirmed. The exact release order and whether every icon resource uses the same owner are unverified.

The decompiler names the retained globals as qword_181107A20 for noto sans regular 12, qword_181107A38 for noto sans semibold 13, qword_181107A48 for noto sans regular 10 (watermark), qword_1811079D0 for noto sans medium 12 (watermark), and qword_1811079E8 for the optional calibri bold 12 handle. Each handle is created through sub_180403BA0 or sub_180403770 and checked for failure before the fallback helper sub_180362A10 is called. These global assignments and failure branches are confirmed. The release code for these handles was not recovered.

## Local project mapping

This mapping is based on direct source inspection of the offline project.

| Responsibility | Current owner | Status |
| --- | --- | --- |
| Win32 process, window, and main loop | src/App/Main.cpp | confirmed |
| D3D11 device, swap chain, resize, draw, present | src/Render/Graphics.* | confirmed |
| Configuration, presets, draft and autosave | src/State/State.* | confirmed |
| Retained menu state, popup stack, search and capture | src/UI/Menu.* | confirmed |
| Controls and setting models | src/UI/Controls/*, src/UI/Types.h | confirmed |
| Hotkey and combo item behavior | src/UI/Hotkeys.cpp, src/UI/Controls/Choices.cpp | confirmed |

The local frame order is PeekMessage, backend new-frame calls, resize handling, ImGui::NewFrame, backdrop drawing, menu rendering, ImGui::Render, D3D11 draw submission, present, and periodic config flush. This is confirmed from src/App/Main.cpp and src/Render/Graphics.cpp.

The local menu combines input routing, retained state mutation, and drawing in CMenu::Render, DrawMenu, RenderPane, and control helpers. This is confirmed. The recommendation to introduce ConfigStore, BindingStore, SettingRegistry, UiNavigation, UiRenderer, HudRenderer, and named render passes is inferred engineering guidance. It is not a claim that those classes already exist.

## Alignment actions

1. Add a non-owning BindingStore adapter over existing @id/ keys. Preserve the current file format while exposing canonical binding fields.
2. Add owner-based setting registration and removal behind a SettingRegistry adapter. Keep the current Setting type during the first slice.
3. Wrap popup stack, capture, search, and outside-click dismissal behind a UiNavigation facade. Keep existing Popup and Pane value types.
4. Add an explicit startup phase enum to the offline runtime. Unwind initialization in reverse order on failure.
5. Add named render-pass helpers around backdrop, UI, blur, draw, and present calls before moving files.
6. Delay broad file renames until visual regression checks are stable. Suggested names are ConfigStore, PresetStore, BindingStore, SettingRegistry, UiNavigation, UiRenderer, HudRenderer, PostProcessRenderer, and ApplicationRuntime.

These actions are design recommendations, so their status is inferred.

## Evidence limitations and operational notes

- The IDA MCP server became busy after large survey, call-graph, and decompiler requests. The narrow function and xref queries above completed before timeout.
- Exact widget drawing functions, complete per-widget decompilation, and full config merge semantics were not established.
- No claim is made that every reference UI path uses the same local CConfig structure.
- The exact present target behind qword_180CD1AF0, the complete ImGui frame call graph, and any byte-accurate widget layout remain unverified.
- Address data is tied to this neverlose.dll build and must be revalidated for another build.
- The reference backend reports Dear ImGui 1.93.0 WIP (19297) in strings. The local README reports 1.92.5. Internal ABI or layout equivalence must not be assumed.
- Computer-use testing was repeatedly interrupted by a physical Escape key. No additional desktop input should be sent without an active user-approved takeover.
- The Codex upstream endpoint returned 503 Service Unavailable at https://1337.top/v1/responses. This is an orchestration/API limitation and is separate from the IDA localhost service.
- The IDA process remained active as PID 43452, with MCP on 127.0.0.1:13337, when last checked.
- Parallel large requests should be avoided. The safe retry pattern is one bounded function or xref query at a time with a small result limit.

## Review conclusion

The second pass confirms a clear separation in the reference between staged startup, graphics bootstrap, input or callback resolution, retained registration/configuration, and font/resource setup. The offline project already has matching functional boundaries for graphics, configuration, menu state, and frame submission. The largest engineering gap is ownership separation inside configuration, bindings, navigation, and frame rendering.

The review does not establish a one-to-one reconstruction of every menu widget or every instruction. Remaining claims must be treated as unverified until a bounded IDA query or direct computer-use observation supplies evidence.

## Binding schema compatibility audit

The reference binding initializer is more specific than the local adapter. A bounded decompile of `sub_180107040` and `sub_180114280` shows both variants deriving each record from `sub_180142580(collection, index)`, whose confirmed stride is `0xE4` bytes. The reference writes the following persisted fields at fixed record offsets.

| Reference field | Record offset | Local `BindingRecordView` mapping | Assessment |
| --- | ---: | --- | --- |
| `.field` | `0x00` | `field` | aligned in meaning |
| `.key` | `0x60` | `key` | aligned in meaning |
| `.value` | `0x68` | `value` | aligned in meaning |
| `.number` | `0x6C` | no direct field; local code uses `mode` as a separate `@id/mode` key | semantic gap |
| `.label` | `0x70` | `label` from `@id/name` | naming and storage gap |
| `.value_label` | `0xA0` | no direct field | missing reference field |
| `.format` | `0xD0` | no direct field; local `unit` and `choices` are separate keys | semantic gap |
| `.integer` | `0xE0` | no direct field | missing reference field |
| `.visible` | `0xE1` | `visible` | aligned in meaning |

The local adapter also exposes `itemMask` from `@id/item` and `mode` from `@id/mode`. These are useful offline extensions, but they are not fields observed in the two reference initializers. Treat any direct equivalence between local `mode`, `itemMask`, or `name` and the reference record as unverified.

The reference initializer emits the same field sequence in both variants. The first variant uses a global collection at `&byte_18095D530`, while the profile/context variant reads a collection at `a2 + 0x433A0` and reads `binds_scheme` at `a2 + 0x46D60`. The profile variant therefore confirms per-context storage, but does not identify the owning C++ type.

The local `ChoicesPane` behavior is functionally compatible with the observed item model in these limited ways. Multi-select values are toggled by bit, each right-clicked item carries a single-bit `iItemMask`, and the popup preserves the parent while opening a child binding editor. The reference's `.number`, `.format`, `.integer`, and `.value_label` fields have not been mapped to equivalent local persistence or runtime conversion. This is the main remaining binding-system compatibility gap.

## Popup and teardown audit

The local menu has explicit cleanup paths. `CMenu::FinishEdits` calls `Items.FinishNumber(false)`, calls `FinishRename` for every popup, and clears `Stack`. `ExitPreview` additionally clears `sCapture` and `sDrag`, restores `Overlay`, and resets `fLayer`. `Render` calls `FinishEdits` when hiding and calls `ForgetKeys` when the window loses focus. `Indicators` resets `pHotkeyHud` when the hotkey window is disabled, and recreates it on preset changes.

The popup close path is two-stage. `Close` marks `bClosing` and clears capture/drag, while `FinishClose` finalizes rename state, stores the closing bounds for a short fade, pops one popup, and clears `bClosing`. Outside-click dismissal can repeatedly call both functions in one frame. This is confirmed by source inspection.

One lifecycle risk remains. `Run` creates the Win32 class, window, ImGui backends, graphics device, and menu in sequence, then relies on the normal loop epilogue for shutdown. If an exception occurs after `CreateWindowExW`, `ImGui_ImplWin32_Init`, or `graphics->Init`, there is no local scope guard that conditionally unwinds each initialized resource before the exception reaches `wWinMain`. The success path is complete, while post-window exception cleanup is unverified and should be hardened before broad file renames.

The local font ownership also differs from the reference evidence. The reference retains named global font handles during setup. The local implementation loads fonts in `CMenu::Init` and uses embedded resources with atlas ownership disabled. The local release order was not observed in this pass.

The profile/context initializer also stores adjacent menu settings in the same context object. Confirmed references in `sub_180114280` are `binds_scheme` at `a2 + 0x46D60` (`289952`), `menu_accent` at `a2 + 0x08`, `menu_theme` at `a2 + 0x14`, `menu_scale` at `a2 + 0x18`, and `widgets_scale` at `a2 + 0x1C`. These offsets are useful for a future context-store model, but the surrounding object type and ownership remain unverified.

## Configuration load and flush audit

A bounded source audit of `src/State/State.cpp` found that `CConfig::Load` starts with `*this = CConfig{}` and, after a valid file, moves `Presets`, `Ui`, live values, and `sPreset` into the active object. It clears `bReadOnly` and `bFailed`, but does not initialize `Last`. `Last` is assigned only after a successful `MoveFileEx` in `Flush`, and `Flush` compares the serialized output against `Last` before that assignment. Consequently, the first periodic flush after loading an existing valid file rewrites the file even when no setting changed. For a new file, the same empty `Last` state intentionally permits initial creation.

`Flush` begins with `Checkpoint`. With autosave enabled, periodic and final flushes can therefore promote live edits into presets before serialization. `AutoSave(bool)` also checkpoints before changing the flag and then calls `Flush`. This ordering is confirmed by source and should be preserved or documented when extracting a future ConfigStore.

The exception path is broader than the normal shutdown path. After `Ui::CreateContext`, `RegisterClassW`, window creation, Win32/DX11 backend setup, graphics initialization, or menu initialization, an exception bypasses the straight-line cleanup at the end of `Run`. The registered class is also not unregistered on a later failure. `wWinMain` catches `std::exception` only to show a message box, does not flush pending configuration, and does not catch unknown exceptions. These are confirmed lifecycle risks independent of the visual UI work.

Source anchors for this audit are `src/State/State.cpp:297` (`Load`), `:394` (`Flush`), `:418` (comparison against `Last`), `:428-429` (`MoveFileExW` and `Last` assignment), and `:143-147` (`AutoSave(bool)`). The initialization and cleanup sequence is at `src/App/Main.cpp:45` and `:53-67`, with straight-line shutdown at `:105-110`.

## Post-refactor reconciliation

The lifecycle warnings in the earlier sections are baseline findings from before the portable-architecture slice. The current source state after commits `2da382e` and `222d2e1` must be read as follows.

- `src/App/Main.cpp` now creates `RuntimeCleanup` before initialization and records each successful phase. Its destructor conditionally flushes configuration, exits the menu preview, shuts down the ImGui backends, destroys the context and window, and unregisters the window class.
- `src/State/State.cpp` now seeds `Last` with `Serialize()` after a valid load, so an unchanged first periodic flush does not rewrite the file.
- The IDA observations remain evidence about the reference binary. They do not prove byte-equivalence between the reference and the offline simulator. Exact native `NewFrame`/`Render`/`Present` ownership, complete release ordering, serializer equivalence, model ownership, non-empty spectator states, per-SVG pixel signatures, and exact animation durations remain unverified.
