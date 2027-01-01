# Out-of-process plugin contract

Status: SDK 1.6.0 — protocol v1 / plugin ABI v1 (tag `sdk-v1.6.0`); the loader
vendor contract is at version 4, released by the same tag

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

- Shared-memory zero-copy as a *protocol version*. It ships as a negotiated
  extension instead (`wire_ext.h`): the frame layout is untouched, and a peer
  that does not advertise the bit keeps copying through the control pipe.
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
                                     ivPluginGetApiV1(1)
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

### Query-class opcodes

`IVP_OP_QUERY_PERF` (10) is an ordinary `INVOKE`, not a new frame: the caller
sends `IvpQueryPerfConfig` as the config blob plus one `IVP_ROLE_OUTPUT` buffer
of format `IVP_FORMAT_BYTES` whose `size` is the capacity. The plugin serializes
`IvpPerfHeader` + `IvpPerfRecord[]` + `IvpPerfSample[]` (see
`imageplugin/perf.h`) into it and shrinks `desc.size` to the bytes written. With
streamed outputs the capacity never crosses the wire: the sandbox allocates it
locally and only the actual bytes come back.

Rules that follow from reusing `INVOKE`:

- The plugin must not count the query itself in its own statistics.
- Plugins that do not advertise `IVP_CAP_QUERY_PERF` may return
  `IVP_STATUS_UNSUPPORTED`; hosts should check the capability bit first and not
  spend a round trip.
- The query shares the per-host call serialization, so a host that polls must
  do so off the UI thread.
- Snapshots carry no absolute timestamps from the host's clock; the plugin
  reports its own steady-clock deltas and the host lays out its timeline.

`IVP_OP_QUERY_MODELS` (18) follows the same shape with `IvpQueryModelsConfig`
and the `ai.h` manifest: the plugin owns the model list, so the host asks
instead of guessing from the install directory. Two details differ from the
perf snapshot:

- Records carry fixed-size strings (id, name, version, license, sha256) and a
  `reason` for models that are installed but not callable. The host must hide a
  model without `IVP_AI_MODEL_FLAG_AVAILABLE` and show the reason, rather than
  sending a call that can only fail.
- A manifest that does not fit the output buffer is truncated on a record
  boundary and `desc.size` is shrunk to what was written; a half record is
  never emitted.

### AI operations (SDK 1.5.0)

`IVP_OP_AI_SUPERRES`/`_RESTORE`/`_DENOISE` (11..13) are ordinary `INVOKE`
calls carrying `IvpAiConfig` and two `RGBA8` buffers: one input tile, one output
tile. `_MATTING`/`_INPAINT`/`_SEGMENT`/`_CAPTION` (14..17) are reserved and
answer `IVP_STATUS_UNSUPPORTED` until a plugin implements them.

Why a separate family instead of a new backend enum on the classic opcodes:

- Plugin selection is per opcode (manifest `priority`), so an AI implementation
  sharing `IVP_OP_SCALE` would silently lose to — or steal from — the GL
  implementation and the user could not choose either one explicitly.
- The buffer contract differs. A classic op is expected to be fast and
  streamable; an AI op may take seconds per tile, wants an output-size query
  first, and needs the session warm.

Tiling ownership is deliberately the host's:

- One tile per `INVOKE`. The host iterates, so progress and cancellation need no
  protocol change: it simply stops sending tiles. `IvpAiConfig::tile_size` and
  `overlap` describe the padding of the tile in hand, not how many tiles exist.
- The plugin must validate the padding against its model and reject a tile that
  is too small with `IVP_STATUS_INVALID_ARGUMENT` instead of padding silently.
- Session reuse is the plugin's job. Rebuilding an inference session per tile is
  a two-orders-of-magnitude mistake, so a plugin caches sessions by `model_id`
  and honours `max_vram_mb` by evicting.
- `IVP_BUFFER_FLAG_QUERY_SIZE` on the output descriptor asks for the required
  target size without transferring pixels, which is how the host sizes a
  super-resolution tile before allocating.
- Ops that genuinely need whole-image context (segmentation, captioning) keep
  the tiling inside the plugin and are invoked once; they are the exception, and
  they still report their result through the same buffer descriptors.

### RESULT

```
IvpResultPayload
IvpBufferDesc[buffer_count]   (output descriptors only)
output bytes                  (at each desc.offset, desc.size)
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
- A new negotiated transport bit goes to `wire_ext.h` and bumps neither: the
  peer that does not advertise it keeps the previous behaviour.
- Each bump gets a new git tag; host and plugin must pin the same tag.

## Security notes

- The sandbox is the only process that maps image buffers.
- The launcher must not inherit unrelated handles; wrap the child in a job
  object on Windows and a resource-limited process group on POSIX.
- Validate `plugin_path` before spawning; never search PATH for plugins.
- Treat plugin output as hostile: clamp sizes, validate strides and formats,
  and never trust `error_text` beyond its NUL terminator.

## Open items for later versions

- Named-pipe/socket transport behind a `HELLO_ACK` capability flag (the
  shared-memory arena and streamed outputs already ship in `wire_ext.h`).
- Streaming/intermediate-progress frames.
- Sidecar hashing/signature manifest for plugin integrity.
