# ImagePluginSDK

Stable C ABI and out-of-process protocol for ImageViewer image plugins.

This repository is the single source of truth for the plugin contract shared by
the ImageViewer host, the `imagegl-plugin` implementation and any third-party
plugin. It contains only headers and documentation — no implementation, no
secrets.

## Execution model

Plugins do not run inside the ImageViewer process. The host launches one
**sandbox process** per plugin instance and talks to it over a framed byte
stream:

```text
+-------------------+   frames over stdin/stdout   +----------------+   C ABI   +-------------+
| ImageViewer host  | <--------------------------> | ivplugin-host  | <-------> | plugin.dll  |
| (IvpHost client)  |                              | (sandbox)      |           | (.so/.dll)  |
+-------------------+                              +----------------+           +-------------+
```

- The plugin is a shared library exporting `ivPluginGetApiV1` (`plugin.h`).
- `ivplugin-host` is a small executable that loads the library, performs the
  `HELLO` handshake and bridges each `INVOKE` frame to `IvpPluginApi::invoke`.
- The host application uses `host.h`; it never loads the plugin or speaks ABI
  pointers itself.
- One process per plugin instance: a crash, hang or memory corruption in a
  plugin cannot corrupt the host.

## Layout

```
include/imagegl/                ImageGL API: the GPU stages' public contract
  pixelformat.h                 ImageGL::PixelFormat, the layout vocabulary (values
                                mirror IVP_FORMAT_*)
  glscale.h ...                 One header per GPU stage, declarations only
include/imageplugin/
  types.h                       Shared POD types: status, formats, opcodes, buffers
  configs.h                     Fixed-layout config blobs (scale/restore/denoise/...,
                                plus IvpAiConfig and IvpQueryModelsConfig)
  ai.h                          AI model manifest (IVP_OP_QUERY_MODELS): op/backend
                                masks, tiling hints, weight/vram bytes, sha256
  process.h                     Wire protocol: framing, HELLO, INVOKE, RESULT, ...
  wire_ext.h                    Negotiated transport extensions: streamed outputs,
                                shared arena (HELLO_ACK-gated, layout unchanged)
  plugin.h                      Plugin-side C ABI v1 (generic invoke)
  host.h                        Host-side C ABI: spawn, info, invoke, cancel, shutdown
include/imageloader/
  loader_contract.h             ImageLoader vendor contract: the eight
                                IVP_LOAD_* opcodes, tile/level/source/view
                                structures, container and codec ids
docs/plugin-contract-design.md  Design notes: lifecycle, framing, limits, security
CMakeLists.txt                  INTERFACE target ImagePluginSdk
```

`include/imagegl/` is the single declaration site for the GPU stages: the
`imagegl-plugin` implementation compiles against these headers, so a signature
change that would break a consumer fails its build instead of leaving a stale
copy behind.

`include/imageloader/` is the single declaration site for the loading contract:
`imageloader` (the plugin) and the host integration both read the opcode and
structure layout from here, so the two cannot drift apart.

## Contract layers

| Layer | Header | Boundary | Notes |
|-------|--------|----------|-------|
| Wire protocol | `process.h` | host process <-> sandbox | Little-endian, fixed structs, offsets into the payload |
| Wire extensions | `wire_ext.h` | host process <-> sandbox, negotiated | Additive bits only; active when `HELLO_ACK.flags` offers them |
| Plugin ABI | `plugin.h` | sandbox <-> plugin library | Pure C, pointer-based, valid for one call |
| Host API | `host.h` | host application <-> host runtime | Pure C, opaque `IvpHost` |
| ImageLoader vendor ops | `imageloader/loader_contract.h` | host application <-> loader plugin | Vendor opcodes `0x10001`..`0x10008`; own `IVP_LOAD_CONTRACT_VERSION`, independent of `IVP_PLUGIN_ABI_VERSION` |

A plugin exports `ivPluginGetApiV1` and nothing else. The sandbox does not fall
back to any older table, so a library built against a removed contract fails the
handshake with a named error instead of half-working.

## ABI rules

- Only plain-old-data types cross any boundary.
- Never pass STL containers, exceptions, or heap ownership across a boundary.
- Wire structs use fixed-width integers only and are defined in `types.h`;
  no pointer or enum-typed fields on the wire.
- Buffers are owned by the host. The sandbox maps them for the duration of one
  call; the plugin must not retain them.
- Structures are versioned with `struct_size`; append fields only.
- Any breaking change bumps `IVP_PROTOCOL_VERSION` / `IVP_PLUGIN_ABI_VERSION`
  and gets a new git tag.

## Versioning

| Contract | Constant | Version | Tag | Notes |
|----------|----------|---------|-----|-------|
| SDK release | `project(ImagePluginSdk VERSION)` | 1.6.0 | `sdk-v1.6.0` | Loader contract 4: `IvpLoadViewInfo`'s spare dword becomes `decode_us`, size unchanged; no change to the other two contracts |
| Plugin ABI | `IVP_PLUGIN_ABI_VERSION` | 1 | `sdk-v1.0.0` | `ivPluginGetApiV1` |
| Wire protocol | `IVP_PROTOCOL_VERSION` | 1 | `sdk-v1.0.0` | Host <-> sandbox frames |
| ImageLoader vendor ops | `IVP_LOAD_CONTRACT_VERSION` | 4 | `sdk-v1.6.0` | Eight `IVP_LOAD_*` opcodes plus their structures; 4 gives `IvpLoadViewInfo`'s spare dword a meaning (`decode_us`), size unchanged |

All three contracts start at version 1 in SDK 1.0.0. The pre-1.0 in-process
typed table (`abi.h`, `ivPluginGetApi`) was removed: the sandbox never
implemented it and it is not part of this release.

SDK 1.1.0 is additive: it publishes `wire_ext.h`, which was previously carried
by the client runtime. The wire layout and both contract versions are unchanged,
so a 1.0.0 binary still interoperates.

SDK 1.2.0 is additive in the same way: it adds `perf.h` (`IvpPerfHeader`,
`IvpPerfRecord`, `IvpPerfSample`), the `IVP_OP_QUERY_PERF` opcode with its
capability bit, `IVP_FORMAT_BYTES` and `IvpQueryPerfConfig`. A query is an
ordinary `INVOKE`, so neither contract version moves and 1.1.0 peers keep
working; a plugin that does not advertise `IVP_CAP_QUERY_PERF` simply doesn't
report timings.

SDK 1.3.0 publishes the loading contract (`include/imageloader/`) that
`imageloader` previously declared privately. It defines a new folder, the seven
`IVP_LOAD_*` vendor opcodes, their config kinds, the tile/level/source/instance/
view structures and the container, codec, filter, quality, backend and flag
constants, all carrying `IVP_LOAD_CONTRACT_VERSION` 2. Nothing in the three
contracts below moves: loading is expressed as ordinary vendor-opcode `INVOKE`
calls, a plugin that does not implement `0x10001`..`0x10007` answers
`IVP_STATUS_UNSUPPORTED`, and a 1.2.0 peer that never asks keeps working. A
loader plugin advertises only `IVP_CAP_VENDOR` in the handshake, because
`IVP_CAP_BIT(op)` is a 32-bit mask and cannot cover the vendor range; the
concrete capability set is reported by `IVP_LOAD_INFO` instead.

SDK 1.4.0 moves the loader contract to version 3 and adds host-delivered memory
budgets, because the plugin previously had no way to learn what the host could
spare: `IvpLoadInstanceDesc` reported `cpu_budget_bytes`/`gpu_budget_bytes` but
nothing could set them, so both were constants (512 MiB and 0). Three pieces land
together:

- `IvpLoadOpenRequest` as an optional `IVP_LOAD_CONFIG_OPEN` payload
  (`config.size >= sizeof(IvpLoadOpenRequest)`); an empty config keeps the old
  defaults, so this is a pure append. Budgets must arrive at OPEN because the
  tile cache is built there.
- `IVP_LOAD_SET_BUDGET` (`0x10008`) with `IvpLoadBudgetRequest` for the live
  handle, since host memory pressure changes while a file stays open and
  reopening would re-read the index and drop the cache.
- `cpu_peak_bytes`/`gpu_peak_bytes` in `IvpLoadInstanceDesc`, the peak report
  §9 of the plugin design already promised; the struct grows 120 -> 136 bytes.

A too-small budget is clamped up to the plugin's own floor and the effective
value is reported by `IVP_LOAD_INFO`, not rejected: a budget is a resource
statement, not a request parameter. Support is advertised as
`IVP_LOAD_CAP_HOST_BUDGET`, not implied by the contract version, because the
handshake compares only `IVP_PLUGIN_ABI_VERSION` -- a host pairing a new SDK with
an older plugin must be able to tell that its budgets are being ignored. Nothing
in the three contracts below moves.

SDK 1.5.0 adds the inferential image family, and it is additive in the same way:
`IVP_OP_AI_SUPERRES`..`IVP_OP_AI_CAPTION` (11..17), `IVP_OP_QUERY_MODELS` (18),
their `IVP_CAP_*` bits, `IvpAiConfig` (`IVP_CONFIG_AI`), `IvpQueryModelsConfig`
(`IVP_CONFIG_QUERY_MODELS`) and `ai.h` with the model manifest blob. Two
decisions are worth stating:

- AI work does **not** reuse `IVP_OP_SCALE`/`IVP_OP_DENOISE` with a new backend
  enum. The client runtime picks the plugin for an opcode by manifest priority,
  so a shared opcode would hand every call to whichever plugin wins it and leave
  the user unable to choose an implementation. Separate opcodes keep the GL and
  the neural implementation independently addressable from one `plugins.conf`.
- Tiling stays a host concern. The host sends one tile per INVOKE and keeps the
  loop, so progress, cancellation and per-tile failure never need a protocol
  change; `IvpAiConfig::tile_size`/`overlap` only describe the padding of the
  tile being passed in.

A plugin that implements none of the AI opcodes simply does not advertise the
bits, and a 1.4.0 peer that never asks keeps working.

SDK 1.6.0 releases loader contract 4. The change is one field meaning, not a
layout change: `IvpLoadViewInfo`'s spare dword is now `decode_us`, the wall-clock
time a `READ_VIEW` spent acquiring tiles, so `elapsed_us - decode_us` is the
sampling and assembly stage. The struct stays 56 bytes and the field's offset is
unchanged, so a host built against contract 3 reads 0 there -- the old
`reserved` value -- and keeps working; only a host that wants the split has to
know about it. Everything else in the loading contract is untouched.

Tags are created when a contract version is released. Both the host and every
plugin must pin the same tag:

```bash
git submodule add https://github.com/OpenMediaSource/image-plugin-sdk.git third_party/image-plugin-sdk
cd third_party/image-plugin-sdk
git checkout sdk-v1.6.0
```

## Wire extensions

`wire_ext.h` carries the transport refinements that are negotiated instead of
assumed. A frame's layout never changes; only *which* descriptor owns a byte
region, and what `desc.offset` means.

| Bit | Direction | Meaning |
|-----|-----------|---------|
| `IVP_BUFFER_FLAG_OMIT_DATA` | host -> sandbox | Output descriptor arrives without its capacity bytes; the sandbox allocates and streams the pixels back |
| `IVP_ACK_FLAG_STREAM_OUTPUTS` | sandbox -> host | Sandbox understands `OMIT_DATA` |
| `IVP_BUFFER_FLAG_SHARED` | host -> sandbox | Pixels live in the shared arena at `desc.offset`; nothing travels on the wire |
| `IVP_ACK_FLAG_SHARED_ARENA` | sandbox -> host | Sandbox can map the arena section |
| `IVP_MSG_ATTACH` | host -> sandbox | Map this section once, before the first `INVOKE` (answered with `PONG`) |

Rules that keep the pair compatible:

- A host never sends an extension bit the sandbox did not advertise, and a
  sandbox never assumes one the host did not use. Both sides degrade to the
  plain transport.
- Additive behaviour goes here, not in `process.h`, and never bumps
  `IVP_PROTOCOL_VERSION`.
- Both ends include this header from the SDK. The sandbox does not depend on the
  client runtime to compile, and the client runtime does not depend on the
  sandbox.

The arena *allocator* (`ivp_host_arena_alloc` / `ivp_host_arena_free`) is not
part of this header: handing out regions out of the mapped section is host
runtime behaviour, declared by the client runtime.

## Plugin entry point

A plugin exports exactly one symbol:

```c
const IvpPluginApi* ivPluginGetApiV1(uint32_t host_abi_version);
```

The returned table exposes `info`, `create`, `destroy`, `invoke`, `cancel` and
`last_error`. The sandbox calls `create` once, forwards every operation through
`invoke`, then calls `destroy` on shutdown. See `include/imageplugin/plugin.h`.

## Sandbox launcher

`ivplugin-host` reserves its stdin/stdout for the protocol and must not print
protocol bytes to stderr's stream. A minimal invocation:

```text
ivplugin-host --plugin /abs/path/plugin.dll [--log-level N]
```

The launcher validates the plugin ABI, sends `HELLO_ACK` and exits non-zero on
a handshake failure. The host runtime (`host.h` implementation) is responsible
for creating the pipes, spawning the process and enforcing timeouts.

## Security

- The plugin runs in its own process with no access to host memory.
- The launcher should run inside a job object (Windows) or resource-limited
  child (POSIX) and should not inherit unrelated handles.
- Only the plugin path supplied in `IvpHostOptions` is loaded; do not search
  PATH for plugins.
- The wire parser validates `magic`, `protocol_version`, `header_size`,
  `payload_size`, `buffer_count`, every `offset`/`size` and the negotiated
  `max_payload_bytes` before touching memory.

## License

MIT — see `LICENSE`. This covers the SDK headers only, not any plugin
implementation.
