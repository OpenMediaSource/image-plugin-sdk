# Out-of-process plugin contract

Status: protocol v1 / plugin ABI v2 (tag `sdk-v2`)

This document is the design reference for the headers in `include/imageplugin/`.
It explains *why* the contract is shaped the way it is and how the host, the
sandbox and a plugin fit together.

## Goals

1. A plugin bug (crash, hang, leak, corruption) must not take down the host.
2. The plugin interface must be a stable C ABI, versioned and append-only.
3. Large image buffers must be transferable without hand-written per-op code.
4. One sandbox per plugin instance, so instances cannot interfere.
5. The host stays in control of scheduling, timeouts and cancellation.

## Non-goals (v1)

- Shared-memory zero-copy. v1 copies buffers through the control pipe; a
  shared-memory transport can be added as a new protocol version without
  changing the plugin ABI.
- Network or remote plugins.
- Loading multiple plugin libraries into one sandbox.
- Hot-reloading a plugin inside a running sandbox.

## Processes

```text
host process                         sandbox process
-----------                          ---------------
IvpHost  --(pipe: frames)--------->  ivplugin-host
         <--------(pipe: frames)----
                                     dlopen/load(plugin)
                                     ivPluginGetApiV2(2)
                                     api->create()
                                     loop { read frame; dispatch }
                                     api->destroy()
```

The host runtime owns the child's lifetime:

1. Create two anonymous pipes (host->sandbox, sandbox->host).
2. Spawn `ivplugin-host --plugin <path>` with those handles bound to
   stdin/stdout and stderr left for logs.
3. Send `HELLO`; wait for `HELLO_ACK` within `connect_timeout_ms`.
4. On mismatch or timeout, kill the child and return an error.
5. On normal shutdown, send `SHUTDOWN`, wait for exit, then close handles.

The default transport is the child's stdin/stdout because anonymous pipes are
portable and require no descriptor passing. The framing is transport-agnostic;
a future version may use a named pipe or socket.

## Framing

Every message is:

```
IvpFrameHeader (20 bytes, little-endian)
payload_size bytes of payload
```

`magic` must equal `IVP_FRAME_MAGIC`. `header_size` must equal
`sizeof(IvpFrameHeader)`. A receiver that sees an unknown `protocol_version` or
a `payload_size` above the negotiated limit must send an error (or close) and
must not read further.

`request_id` is assigned by the host, monotonically increasing, and echoed in
the response. `0` is reserved for unsolicited messages.

## Lifecycle

```
host                                   sandbox
 |  HELLO  ---------------------------->  |
 |  <---------------------------- HELLO_ACK
 |  INVOKE (id=1) --------------------->  |
 |  <----------------------- RESULT (id=1)
 |  ...                                   |
 |  CANCEL (id=2) ---------------------->  |  (best effort)
 |  INVOKE (id=2) ---------------------->  |
 |  <----------------------- RESULT (id=2)
 |  SHUTDOWN --------------------------->  |
 |  (child exits 0)                       |
```

### HELLO

`IvpHelloPayload` carries the host's protocol version, the highest plugin ABI
it accepts, its payload limit, and its capability mask (0 means "use whatever
the plugin reports"). The sandbox must validate this before creating the
plugin instance.

### HELLO_ACK

`IvpHelloAckPayload` returns the plugin name/version, the negotiated protocol
version, the plugin ABI version and the capability mask. The host caches the
capabilities; an `INVOKE` for an unsupported opcode returns
`IVP_STATUS_UNSUPPORTED` without reaching the plugin.

### INVOKE

Layout of an `INVOKE` payload:

```
IvpInvokePayload
IvpBufferDesc[buffer_count]
config bytes        (config_offset, config_size)
buffer bytes        (desc.offset, desc.size for each descriptor)
```

The sandbox re-validates every descriptor and offset, then builds an
`IvpBuffer[]` (descriptor + pointer into the payload) and calls
`IvpPluginApi::invoke`. The plugin writes outputs in place and updates the
output descriptors' `size`/`stride`.

The host may ask for an output size without transferring pixels by setting
`IVP_BUFFER_FLAG_QUERY_SIZE` on an output descriptor. The plugin then fills the
descriptor and returns without writing data.

### RESULT

```
IvpResultPayload
IvpBufferDesc[buffer_count]   (output descriptors only)
```

`status` is an `IvpStatus`. On failure `error_text` carries a UTF-8 reason.
The host copies output bytes back to the caller and updates `IvpHostBuffer`.

### CANCEL

Cancellation is best-effort. The sandbox should run `invoke` on a worker
thread and keep servicing frames so a `CANCEL` can set a flag the plugin polls
between stages. A plugin that ignores cancellation simply delays the response.

### PING / PONG and SHUTDOWN

`PING` lets the host detect a wedged sandbox. `SHUTDOWN` asks the sandbox to
destroy the instance and exit; the host should kill the child after a grace
period.

## Opcode mapping (legacy v1 adapter)

When a plugin only implements `abi.h` (v1), the sandbox maps:

| Opcode | Legacy call |
|--------|-------------|
| `IVP_OP_FORMAT_CONVERT` | `IvGpuApi::format_convert` |
| `IVP_OP_SCALE` | `scale_configure` + `scale` |
| `IVP_OP_DENOISE` | `denoise_configure` + `denoise` |
| `IVP_OP_RESTORE` | `restore_configure` + `restore` |
| `IVP_OP_DEBLUR` | `deblur_configure` + `deblur` |
| `IVP_OP_POSTPROCESS` | `postprocess_configure` + `postprocess` |
| `IVP_OP_WATERMARK` | `watermark_configure` + `watermark` |
| `IVP_OP_SDR2HDR` | `sdr2hdr_configure` + `sdr2hdr_convert` |
| `IVP_OP_HDR2SDR` | `hdr2sdr_configure` + `hdr2sdr_tone_map`/`hdr2sdr_radiance` |

The config blob is the serialized `ImageGL::Gl*Config` for the matching
`IVP_CONFIG_*`. The adapter owns the deserialization; plugins never parse the
wire format.

## Limits (v1)

| Limit | Value |
|-------|-------|
| max payload | negotiated, default 256 MiB |
| max buffers per call | `IVP_MAX_BUFFERS` (16) |
| error text | `IVP_MAX_ERROR_TEXT` (256 bytes, NUL-terminated) |
| platform | 64-bit little-endian |

## Error handling

- Transport/protocol failures are returned as `IvpStatus` by `host.h`.
- Plugin failures are reported in `IvpInvokeResult.plugin_status` with
  `error_text`; they do not tear down the sandbox.
- A sandbox that violates the protocol (bad magic, size, offset) is killed;
  the host reports `IVP_STATUS_PROTOCOL_ERROR`.
- A crash of the sandbox is surfaced as `IVP_STATUS_IO_ERROR` (EOF) and the
  host may restart it for the next call.

## Versioning

- Additive fields go at the end of a struct; `struct_size` tells the receiver
  how many bytes are valid.
- A breaking change to `process.h` bumps `IVP_PROTOCOL_VERSION`.
- A breaking change to `plugin.h` bumps `IVP_PLUGIN_ABI_VERSION`.
- Each bump gets a new git tag; host and plugin must pin the same tag.

## Security notes

- The sandbox is the only process that maps image buffers.
- The launcher must not inherit unrelated handles; wrap the child in a job
  object on Windows and a resource-limited process group on POSIX.
- Validate `plugin_path` before spawning; never search PATH for plugins.
- Treat plugin output as hostile: clamp sizes, validate strides and formats,
  and never trust `error_text` beyond its NUL terminator.

## Open items for v2

- Shared-memory transport with a capability flag in `HELLO_ACK`.
- Streaming/intermediate-progress frames.
- A stable C configuration header so pure-C plugins can author config blobs
  without the C++ `ImageGL::*` structs.
- Sidecar hashing/signature manifest for plugin integrity.
