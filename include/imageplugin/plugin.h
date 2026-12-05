#ifndef IMAGEPLUGIN_PLUGIN_H
#define IMAGEPLUGIN_PLUGIN_H

// ImagePluginSDK - canonical external plugin C ABI (version 1).
//
// A plugin is a shared library (DLL/.so) loaded by the sandbox process. It
// exports exactly one symbol:
//
//     extern "C" IVP_PLUGIN_EXPORT const IvpPluginApi* ivPluginGetApiV1(uint32_t);
//
// The sandbox calls create() once, then forwards every INVOKE frame from the
// host to invoke(). The plugin never sees the wire protocol and never talks to
// the host process directly.
//
// ABI rules:
//   * All types are POD; never throw across the boundary or retain host memory
//     past the end of invoke().
//   * Buffers point into memory owned by the sandbox for the duration of the
//     call only.
//   * `struct_size` is set by the caller; implementations may append fields.
//   * Any breaking change bumps IVP_PLUGIN_ABI_VERSION.
//
// This is the only plugin ABI the SDK defines. There is no second table and no
// fallback: a library that exports a different symbol is rejected by the
// sandbox, which keeps the handshake honest for third-party plugins.

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Opaque configuration blob. `kind` selects the layout (IVP_CONFIG_*). The
// transport treats the bytes as opaque; both sides pin the same SDK version.
typedef struct IvpConfigBlob
{
    uint32_t kind;
    uint32_t size;
    const void* data;
} IvpConfigBlob;

IVP_STATIC_ASSERT(sizeof(IvpConfigBlob) == 16, "IvpConfigBlob must be 16 bytes");

// A buffer plus its in-process data pointer. `data` is valid only for the
// duration of invoke().
typedef struct IvpBuffer
{
    IvpBufferDesc desc;
    void* data;
} IvpBuffer;

IVP_STATIC_ASSERT(sizeof(IvpBuffer) == 56, "IvpBuffer must be 56 bytes");

typedef struct IvpInvokeRequest
{
    uint32_t struct_size;
    uint32_t opcode;        // IVP_OP_*
    IvpConfigBlob config;
    uint32_t buffer_count;
    uint32_t reserved;
    const IvpBuffer* buffers;
    uint32_t request_id;
    uint32_t timeout_ms;    // 0 = no deadline
} IvpInvokeRequest;

IVP_STATIC_ASSERT(sizeof(IvpInvokeRequest) == 48, "IvpInvokeRequest must be 48 bytes");

// The plugin writes the final status, may update output buffer sizes/strides in
// `buffers`, and fills `error_text` on failure.
typedef struct IvpInvokeResponse
{
    uint32_t struct_size;
    uint32_t status;        // IvpStatus
    uint32_t buffer_count;
    uint32_t reserved;
    IvpBuffer* buffers;
    char error_text[IVP_MAX_ERROR_TEXT];
} IvpInvokeResponse;

IVP_STATIC_ASSERT(sizeof(IvpInvokeResponse) == 280, "IvpInvokeResponse must be 280 bytes");

typedef struct IvpPluginInfo
{
    uint32_t struct_size;
    uint32_t abi_version;   // IVP_PLUGIN_ABI_VERSION
    uint32_t capabilities;  // IVP_CAP_*
    uint32_t reserved;
    char name[64];          // e.g. "imageviewer.gpu"
    char version[32];       // informational, e.g. "1.2.0"
} IvpPluginInfo;

IVP_STATIC_ASSERT(sizeof(IvpPluginInfo) == 112, "IvpPluginInfo must be 112 bytes");

typedef struct IvpPluginApi
{
    uint32_t struct_size;
    uint32_t abi_version;

    // Static descriptor; must remain valid for the lifetime of the library.
    const IvpPluginInfo* (*info)(void);

    // Create/destroy one plugin instance. Return IVP_STATUS_OK on success.
    IvpStatus (*create)(void** out_instance);
    void (*destroy)(void* instance);

    // Handle one operation. Must be reentrant across *different* instances but
    // may serialize calls on the same instance.
    IvpStatus (*invoke)(void* instance, const IvpInvokeRequest* request,
                        IvpInvokeResponse* response);

    // Best-effort cancellation of an in-flight request (matches request_id).
    // The sandbox may run invoke() on a worker thread while it services this.
    void (*cancel)(void* instance, uint32_t request_id);

    // Optional last-error string for the given instance; may be NULL.
    const char* (*last_error)(void* instance);
} IvpPluginApi;

IVP_STATIC_ASSERT(sizeof(IvpPluginApi) == 56, "IvpPluginApi must be 56 bytes");

// Single exported symbol. The sandbox passes IVP_PLUGIN_ABI_VERSION and rejects
// a NULL return or a mismatched `abi_version` in the returned table.
IVP_PLUGIN_EXPORT const IvpPluginApi* ivPluginGetApiV1(uint32_t host_abi_version);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_PLUGIN_H
