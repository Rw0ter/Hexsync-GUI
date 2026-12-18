# Portable architecture IDA review

Date 2026-12-18

Reference binary: `C:\Users\Administrator\Downloads\neverlose.dll`

Image base: `0x180000000`. RVA is VA minus `0x180000000`.

This report separates host-injected runtime dependencies from UI-core responsibilities that can remain portable. Every conclusion is marked `confirmed`, `inferred`, or `unverified`.

## Segment and module boundary

| Boundary | Evidence | Status |
| --- | --- | --- |
| The binary contains `.text`, `.idata`, `.rdata`, `.data`, `.pdata`, `.fptable`, `.nlart`, `.pview`, `.model`, and `.nlui` | `survey_binary` reports `.model` VA `0x1811BE000–0x181369000`, `.nlart` VA `0x18115F000–0x1811BD000`, and `.nlui` VA `0x181369000–0x1819B0000`. | confirmed |
| DLL entrypoint performs host-specific process setup | `DllEntryPoint` at VA `0x1804ED880`, RVA `0x4ED880`, forwards to `sub_18197E000`. | confirmed |
| The entrypoint depends on `animationsystem.dll`, `tier0.dll`, `KERNELBASE.dll`, and a vectored exception handler | `sub_18197E000` at VA `0x18197E000`, RVA `0x197E000`, resolves `AddVectoredExceptionHandler`, obtains module bases, stores offsets at `qword_18197E338` through `qword_18197E360`, then calls the next entrypoint stage. | confirmed |
| The complete startup owner and all unload ordering are known | The thunk and module probes are direct evidence, but the downstream target computed at `loc_18197E0FA - 21563509` was not resolved into a complete lifecycle. | unverified |

**Portability decision**

The entrypoint, VEH setup, module-base arithmetic, and game-module polling belong in a host adapter. UI core should receive lifecycle callbacks and capability objects instead. This separation is `inferred` from the confirmed module probes and call boundaries.

## Game resource and model lifecycle

| Function or region | Direct evidence | Status |
| --- | --- | --- |
| `sub_1811BE000` at VA `0x1811BE000`, RVA `0x11BE000` | Caller `sub_180219B30`. Resolves `resourcesystem.dll`, `CreateInterface`, and `ResourceSystem013`. Calls the returned interface through vtable offset `+408`, tracks `preload begin`, `preload request sent`, and `preload ready`, then calls `sub_180209890`. | confirmed |
| `sub_1811BE200` at VA `0x1811BE200`, RVA `0x11BE200` | Caller `sub_1802B9110`. Calls `sub_1802B3FE0`, normalizes a returned string to uppercase, and is referenced by two call sites in the `.model` region. | confirmed |
| `.model` is a host resource bridge rather than a portable UI asset store | The segment contains the resource-system preload function and many small generated helpers. The exact model object ABI was not reconstructed. | inferred |
| `sub_1801CBF90` at VA `0x1801CBF90`, RVA `0x1CBF90` | Calls `FindResourceA`, `SizeofResource`, `LoadResource`, and `LockResource`. It resolves embedded particle resources and fallback tables. Direct strings include `particles/entity/spectator_utility_trail`, `particles/neverlose/impact_sparks`, and `particles/dev/materials_test_alpha_thresholding`. | confirmed |
| `.nlart` contains a complete portable asset API | The segment exists, but the bounded query found no function entries in `.nlart`. Ownership and format remain unresolved. | unverified |

**Portability decision**

Resource-system access, preload requests, model handles, and particle lookup should be host-injected services. UI core can retain opaque preview or icon handles and render through an adapter. This is `inferred` from the confirmed `resourcesystem.dll` and embedded-resource call paths.

## Font and retained resource lifetime

| Function | Direct evidence | Status |
| --- | --- | --- |
| `sub_180362CB0` at VA `0x180362CB0`, RVA `0x362CB0` | Caller `sub_1803631E0`. Creates retained font globals `qword_181107A20`, `qword_181107A38`, and `qword_181107A48` through `sub_180403BA0`. Uses `GetWindowsDirectoryA`, `GetFileAttributesA`, `snprintf`, and strings `noto sans regular 12`, `noto sans semibold 13`, `noto sans regular 10 (watermark)`, `noto sans medium 12 (watermark)`, and `%s\\Fonts\\calibrib.ttf`. | confirmed |
| `sub_1803631E0` at VA `0x1803631E0`, RVA `0x3631E0` | Caller `sub_180363B60`. Probes Windows font files `verdana.ttf`, `tahoma.ttf`, `segoeui.ttf`, and `arial.ttf` through `sub_180403770`. On failure it calls `sub_180403490`. It then creates embedded or retained fonts such as `smallest pixel 7`, `stratum2 mono bold 13`, `noto sans regular (menu)`, and `noto sans medium (menu)` through `sub_180403130`. | confirmed |
| `sub_18007AC30` at VA `0x18007AC30`, RVA `0x7AC30` | Caller `sub_18007AEB0`. Parses a font name and searches `C:\neverlose\scripts\fonts\` and `C:\Windows\Fonts\` before returning an empty result when both fail. | confirmed |
| The exact destruction order for every font and icon handle is known | Creation and fallback paths are visible. Full release ownership was not recovered. | unverified |

**Portability decision**

UI core should request a `FontProvider` with named families, embedded bytes, and a fallback result. Windows font probing, path policy, and native handle destruction belong in the host adapter. This is `inferred`.

## Renderer and frame-entry boundary

| Function | Direct evidence | Status |
| --- | --- | --- |
| `sub_180363B60` at VA `0x180363B60`, RVA `0x363B60` | Caller `sub_1801CEBD0`. Uses vtable slots `+56` and `+96` on the injected interface `a1`, queries `&unk_180784368` into `qword_1811079E0`, calls slot `+320` on that object, extracts `hWnd`, calls `sub_180362920`, obtains a state through `sub_180517AE0(11080)`, creates context/state through `sub_1803DAAC0`, and finishes with `sub_1803DBCC0`. String `imgui_impl_dx11` is referenced. | confirmed |
| `sub_1801CF0B0` at VA `0x1801CF0B0`, RVA `0x1CF0B0` | Creates `neverlose_dummy`, calls `D3D11CreateDeviceAndSwapChain`, and prepares graphics interception hooks. | confirmed |
| `sub_180362920` is the complete backend initialization | It is called from the renderer boundary and performs interface or size extraction. The exact `ImGui_ImplDX11_Init` boundary was not proven. | unverified |
| The exact native `NewFrame`, `Render`, `RenderDrawData`, and Present slot are known | The `ImGui::NewFrame` string has no direct xref in the bounded query. The warning string xrefs `sub_1803E0AF0`, but the complete frame endpoint remains unresolved. | unverified |

**Portability decision**

The UI core can retain frame construction, draw-list generation, and backend-neutral render commands. The host must inject a renderer context, native window or surface handle, resize notifications, and final submission callback. This is `inferred` from the confirmed vtable and HWND extraction.

## Input and window boundary

| Function | Direct evidence | Status |
| --- | --- | --- |
| `sub_1801CEBD0` at VA `0x1801CEBD0`, RVA `0x1CEBD0` | Stores the host interface in `qword_1811079B8`, selects `sub_180363B60` or `sub_180362920`, installs the custom WndProc with `SetWindowLongPtrA`, calls `sub_1801CDC20`, reads keyboard state through `sub_1811BD091`, and calls cursor and menu state helpers. | confirmed |
| `sub_1801CD870` at VA `0x1801CD870`, RVA `0x1CD870` | Window-procedure path. Calls `GetRawInputData`, `CallWindowProcA`, `GetTickCount64`, `sub_1800725E0`, and `sub_1801C5510`. | confirmed |
| `sub_1801CF6D0` at VA `0x1801CF6D0`, RVA `0x1CF6D0` | Resolves `GetRawInputData`, `GetRawInputBuffer`, `create_move`, `input_view_sync`, and `generate_primitives` through `sub_1801D0610`. | confirmed |
| The UI core owns the native WndProc and raw-input hook | Direct evidence shows Win32 installation and original callback state in the host-facing layer. | unverified as a portable ownership choice |

**Portability decision**

UI core should consume normalized pointer, keyboard, text, focus, and capture events. WndProc replacement, raw-input registration, cursor clipping, and original callback chaining belong to the host adapter. This is `inferred`.

## Configuration and storage boundary

| Function or symbol | Direct evidence | Status |
| --- | --- | --- |
| `sub_1813028D0` at VA `0x1813028D0`, RVA `0x13028D0` | Caller `sub_1804EAB10`. Recognizes `C:\\neverlose\\configs\\`, converts UTF-8 through `MultiByteToWideChar`, and calls `sub_1805180C8` or `sub_180518194`. | confirmed |
| `presets_auto_save` at VA `0x1806F39C0` | Data references from `sub_1800FF4A0`, `sub_180107040`, `sub_18010D970`, `sub_180114280`, `sub_18011AB60`, `sub_1801214C0`, `sub_180135070`, and `sub_18013B9D0`. | confirmed |
| `sub_18032B170` at VA `0x18032B170`, RVA `0x32B170` | Caller `sub_18032E640`. Draws Automatic Save UI, toggles `byte_18091A1DC`, and calls `sub_1803287F0` and `sub_180347170`. | confirmed |
| `sub_1803D6B10` at VA `0x1803D6B10`, RVA `0x3D6B10` | Called by `sub_1803DAAC0`. References `imgui.ini` and `imgui_log.txt`. | confirmed |
| The exact file serializer, atomic replacement policy, and profile merge contract match the local implementation | The reference evidence exposes paths, schema fields, and auto-save state. It does not prove byte-equivalence. | unverified |

**Portability decision**

UI core should expose a storage interface for config paths, read, write, rename, trash, and autosave scheduling. The host should supply directories and policy. Serialization can remain in the UI core only after an explicit compatibility decision. This is `inferred`.

## Optional network and platform services

| Function | Direct evidence | Status |
| --- | --- | --- |
| `sub_180095270` at VA `0x180095270`, RVA `0x95270` | Caller `StartAddress`. Uses WinHTTP session, URL parsing, connect, request, response, headers, read, timeout, and close functions. Strings include `cannot connect`, `request failed`, and `bad url (http:// or https:// only)`. | confirmed |
| Network transport is required by the UI core | The function is a worker-style path and its feature ownership was not established. | unverified |

**Portability decision**

Expose network, shell, clipboard, registry, and notification facilities as optional host services. Do not make them required dependencies of the retained UI core. This is `inferred` from the import and worker boundaries.

## Portable-core boundary summary

| Keep in UI core | Inject from host | Status |
| --- | --- | --- |
| Setting registry, binding schema adapter, retained navigation, popup state, search, control state, draw-list construction, backend-neutral render commands | Window handle, WndProc chain, raw input, cursor clipping, renderer interface, D3D device/context, Present or submission callback | inferred |
| Named font requests and fallback policy | Font file lookup, Windows directory access, native font handles, texture upload and release | inferred |
| Config schema and mutation model | Config root, file operations, autosave scheduling, migration policy, cloud transport | inferred |
| Opaque resource IDs for previews | `resourcesystem.dll`, `ResourceSystem013`, preload and model handles, particle lookup | inferred |
| Optional notifications and command intents | WinHTTP, ShellExecute, registry, clipboard, tray, console integration | inferred |

## Counterexamples and unresolved boundaries

1. A segment name alone does not prove ownership. `.model` and `.nlart` are therefore separated from the confirmed function-level resource paths.
2. `imgui_impl_dx11` string usage confirms backend presence, but it does not prove the exact backend function or Present slot.
3. Windows font paths confirm fallback behavior, but they do not prove that every retained font uses the same destruction owner.
4. The resource-system preload path confirms host integration, but it does not prove the complete model ABI or which UI controls consume the handles.
5. The config path and autosave field confirm storage-related state, but they do not prove byte-equivalence with the offline serializer.

## Final assessment

- Host-injected responsibilities are `confirmed` at the module, renderer, input, resource-system, font-path, and WinHTTP call boundaries.
- The recommended portable UI-core boundary is `inferred` from those boundaries and from the retained `.nlui` schema evidence.
- Complete model ownership, ImGui frame endpoints, release ordering, serializer equivalence, and `.nlart` ownership remain `unverified`.

No main source files were modified during this review.

## Additional bounded frame evidence

| Function | Direct evidence | Status |
| --- | --- | --- |
| `sub_1803E0AF0` at VA `0x1803E0AF0`, RVA `0x3E0AF0`, size `0x518` | Caller `sub_1803E1010` at call VA `0x1803E1027`. Checks context fields at `+0x4` and `+0x8`, detects missing `EndChild`, `EndTable`, and `End` state, reads the IME callback state near context `+3128`, calls `sub_1803F34B0`, and contains the `Forgot to call ImGui::NewFrame?` guard string at VA `0x1803E0B27`. | confirmed for the helper and guard behavior. Exact upstream ImGui symbol identity is inferred |
| `sub_1803E1010` at VA `0x1803E1010`, RVA `0x3E1010`, size `0x5B1` | Caller `sub_180364290`. Calls `sub_1803E0AF0`, initializes viewport background and foreground draw-list state, and initializes hook records. | confirmed |
| `sub_180364290` at VA `0x180364290`, RVA `0x364290`, size `0xC8` | Caller `sub_1801CDE70`. Calls `sub_1803E1010`, `sub_180364D10`, `sub_1803695C0`, uses a backend vtable around VA `0x180364314`, and calls `sub_180425460` around VA `0x180364337`. | confirmed |
| `sub_180425460` at VA `0x180425460`, RVA `0x425460`, size `0xA08` | Caller `sub_180364290`. Checks dimensions at `a1+0x40` and `a1+0x44`, binds resources, computes scissor rectangles, performs a vtable draw call around VA `0x180425AD8`, and releases temporary COM-like objects through `+0x10`. | confirmed |
| `sub_1804270E0` at VA `0x1804270E0`, RVA `0x4270E0`, size `0x2B8` | Callers `sub_1801CDE70` and `sub_1801CDC20`. Uses `GetClientRect`, QPC timing, foreground-window and cursor state, `GetKeyState`, and writes frame delta state near context `+0x40`. | confirmed |
| `sub_1803E0AF0` is exactly `ImGui::ErrorCheckEndFrameSanityChecks` or exactly `ImGui::Render` | The guard and context fields match ImGui-style frame validation, but the stripped binary did not provide an unambiguous upstream symbol boundary. | inferred |
| `sub_180425460` is exactly `ImGui_ImplDX11_RenderDrawData` | Resource binding, scissor setup, vtable draw submission, and COM-like release are consistent with a backend submission helper. The exact upstream function identity was not proven. | inferred |

These additional edges refine the frame boundary. They do not establish the final Present slot or a byte-accurate backend transplant.

## Refined host versus portable split

The following split is the most defensible architecture boundary from the bounded evidence.

| Portable UI core can retain | Host adapter must provide | Status |
| --- | --- | --- |
| Setting registry, binding records, Combo and Hotkey state, popup and navigation state, frame state, viewport draw-list production, backend-neutral draw data | Module waits, `resourcesystem.dll` and game interfaces, dummy HWND, D3D11 setup, WndProc and raw input, `create_move`, `generate_primitives`, `input_view_sync`, renderer vtables, Present or submission callback | inferred from confirmed call boundaries |
| Named font catalog and font requests | Windows font discovery, `C:\Windows\Fonts`, `C:\neverlose\\scripts\\fonts\\`, native font handles, font atlas texture upload and destruction | inferred |
| Config schema and mutation model | `C:\neverlose\\configs\\`, file operations, autosave timing, migration, cloud transport | inferred |
| Opaque model or preview references | ResourceSystem preload, model and mesh handles, particle and material lookup | inferred, with model or mesh lifetime still unverified |

The local implementation may keep its existing D3D11 and file providers behind these interfaces. This is an architectural recommendation, not a claim about the current reference ABI.

## Fresh Present and resource-lifecycle revalidation

A second bounded IDA MCP pass on the same IDB (`neverlose.dll`, image base `0x180000000`) refined the render boundary.

- `sub_1803C93F0` at VA `0x1803C93F0` reads swap-chain vtable entries at `qword_180CD1E40 + 0x40` and `+ 0x68`. These are the 8-byte entries for `IDXGISwapChain::Present` slot 8 and `ResizeBuffers` slot 13. It installs callbacks `sub_1801CEBD0` (`0x1801CEBD0`) and `sub_1801CF050` (`0x1801CF050`) through `sub_180428DF0` and enables them through `sub_1804293B0`.
- The Present callback increments `dword_180CD1AA0`, initializes the renderer through `sub_180363B60` or the preview path `sub_180362920`, installs the WndProc callback `sub_1801CD870` with `SetWindowLongPtrA`, updates menu/cursor state, and calls the original Present target `qword_180CD1AF0` at call sites `0x1801CEC05` and `0x1801CEFF8`.
- The ResizeBuffers callback at `0x1801CF050` releases scene and D3D resources through `sub_180386030`, destroys the ImGui backend through `sub_180363E70`, calls the original `qword_180CD1B98` at `0x1801CF096`, then decrements the in-flight counter. `sub_180386030` releases the retained COM-like objects through vtable slot `+16` and clears associated state under a mutex.
- OMSetRenderTargets wrappers at `0x1803BE490`, `0x1803BE540`, `0x1803BE5D0`, and `0x1803BE680` share the same in-flight counter and optionally process up to eight render targets through `sub_1803BA710` before forwarding to the original target.

This confirms the host-owned Present, ResizeBuffers, WndProc, and render-target interception boundary. It still does not establish a direct `ImGui::Render` call in the hook path or prove the complete unload order for every retained resource. The portable split therefore remains a host adapter for hooks, device/context, resize, and submission, with the UI core consuming normalized frame and input services.

### Confirmed unload ordering

`sub_1801D07D0` at VA `0x1801D07D0` provides a concrete host teardown sequence. It stops worker activity, restores the old WndProc with `SetWindowLongPtrA` at `0x1801D0EE9`, disables MinHook callbacks through `sub_1804293B0(0, 0)` at `0x1801D0F61`, and waits for `dword_180CD1AA0` to reach zero for approximately 3000 ms. It then disables and removes the OMSetRenderTargets hook, calls `sub_180386030` at `0x1801D16FD` to release D3D scene resources, releases the remaining COM-like references, clears cursor clipping, and calls `sub_180363F00` at `0x1801D18AC` for global ImGui/resource teardown. The final block frees the tracked allocations under the `dword_1811118C8` lock.

The ordering confirms that host hooks and in-flight calls must be quiesced before renderer resources and global UI resources are released. The local `RuntimeCleanup` now provides exception-safe offline cleanup, while a future host adapter should preserve this quiescence rule around injected callbacks.
