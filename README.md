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
  configs.h                     Fixed-layout config blobs (scale/restore/denoise/...)
  process.h                     Wire protocol: framing, HELLO, INVOKE, RESULT, ...
  plugin.h                      Plugin-side C ABI v1 (generic invoke)
  host.h                        Host-side C ABI: spawn, info, invoke, cancel, shutdown
docs/plugin-contract-design.md  Design notes: lifecycle, framing, limits, security
CMakeLists.txt                  INTERFACE target ImagePluginSdk
```

`include/imagegl/` is the single declaration site for the GPU stages: the
`imagegl-plugin` implementation compiles against these headers, so a signature
change that would break a consumer fails its build instead of leaving a stale
copy behind.

## Contract layers

| Layer | Header | Boundary | Notes |
|-------|--------|----------|-------|
| Wire protocol | `process.h` | host process <-> sandbox | Little-endian, fixed structs, offsets into the payload |
| Plugin ABI | `plugin.h` | sandbox <-> plugin library | Pure C, pointer-based, valid for one call |
| Host API | `host.h` | host application <-> host runtime | Pure C, opaque `IvpHost` |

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
| SDK release | `project(ImagePluginSdk VERSION)` | 1.0.0 | `sdk-v1.0.0` | Header contract, first release |
| Plugin ABI | `IVP_PLUGIN_ABI_VERSION` | 1 | `sdk-v1.0.0` | `ivPluginGetApiV1` |
| Wire protocol | `IVP_PROTOCOL_VERSION` | 1 | `sdk-v1.0.0` | Host <-> sandbox frames |

All three contracts start at version 1 in SDK 1.0.0. The pre-1.0 in-process
typed table (`abi.h`, `ivPluginGetApi`) was removed: the sandbox never
implemented it and it is not part of this release.

Tags are created when a contract version is released. Both the host and every
plugin must pin the same tag:

```bash
git submodule add https://gitee.com/OpenMedia/image-plugin-sdk.git third_party/image-plugin-sdk
cd third_party/image-plugin-sdk
git checkout sdk-v1.0.0
```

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
