# IDA parallel verification pass

Date 2026-12-18

This pass used the active IDA MCP instance with independent bounded queries in
parallel. The server reported `status=ok`, `auto_analysis_ready=true`, and
`hexrays_ready=true` for `neverlose.dll.i64`.

## Verified functions

- `0x1801CF0B0` (`sub_1801CF0B0`, 1563 bytes) creates the `neverlose_dummy`
  Win32 class and a 100x100 window, configures a D3D11 swap chain, resolves
  graphics methods, and cleans up the window and class on setup failure. Its
  caller is `0x1803C93F0`.
- `0x1801CF6D0` (`sub_1801CF6D0`, 3894 bytes) resolves raw input and game
  callbacks including `GetRawInputData`, `GetRawInputBuffer`, `is_glowing`,
  `get_glow_color`, `create_move`, `input_view_sync`, and
  `generate_primitives`. Each slot is routed through `0x1801D0610` and is
  cleared when resolution or installation fails.
- `0x1801D0610` (`sub_1801D0610`, 441 bytes) rejects unavailable targets,
  rejects duplicate target addresses, invokes the hook installer, logs target
  and detour memory state on failure, clears the destination slot, and updates
  the shared failure count. Successful installs append the target/name pair to
  the hook list and update the installed count.
- `0x1800FF4A0` (`sub_1800FF4A0`, 25598 bytes) contains the retained binding
  schema strings `menu_key`, `binds.`, `.field`, `.key`, `.value`, `.number`,
  `.format`, `.integer`, `.label`, and `.value_label`. It calls the binding
  collection helper `0x180094930` and path/value helpers including
  `0x18004E4F0`, `0x180066AB0`, `0x18014A710`, and `0x1800F4C90`.

## Setting path evidence

The string at `0x1806F2E88` has 11 data xrefs. The principal references are in
`0x1800F6940`, `0x1800FF4A0`, `0x180107040`, `0x180114280`,
`0x18011AB60`, and `0x1801214C0`, with additional table references at
`0x180110DF0`, `0x18012B250`, `0x180131B90`, `0x1801384A0`, and
`0x18013EE00`. This supports a shared setting-path table used by several
profile or context-specific initialization routines.

## Limits

The named xref query for `ui._nl_register` and `ui._nl_remove` did not resolve
those strings as IDA symbols. Their registration and unload behavior remains
supported by the embedded UI bridge text and prior bounded evidence, but this
pass does not claim direct code xrefs for those names.
