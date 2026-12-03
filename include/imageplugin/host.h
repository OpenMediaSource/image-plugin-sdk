#ifndef IMAGEPLUGIN_HOST_H
#define IMAGEPLUGIN_HOST_H

// ImagePluginSDK - host-side C ABI for driving an out-of-process plugin.
//
// The host application links an implementation of these functions (the sandbox
// launcher/client library). One IvpHost owns exactly one sandbox process and
// one plugin instance, which gives the strongest isolation: a crash or hang in
// a plugin can only take down its own process.
//
// Typical use:
//
//   IvpHostOptions opt = { sizeof(opt) };
//   opt.helper_executable = "ivplugin-host";
//   opt.plugin_path       = "imagegl-plugin.dll";
//   IvpHost* host = NULL;
//   if (ivp_host_create(&opt, &host) == IVP_STATUS_OK) {
//       // handshake already done; query ivp_host_info() if needed
//       ivp_host_invoke(host, &call, &result);
//       ivp_host_destroy(host);
//   }
//
// The public API is pure C so the host can be implemented in C or C++.

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IvpHost IvpHost;

typedef struct IvpHostOptions
{
    uint32_t struct_size;
    const char* helper_executable; // sandbox launcher path; NULL = look on PATH
    const char* plugin_path;       // plugin DLL/.so path passed to the sandbox
    const char* working_directory; // optional sandbox CWD; NULL = inherit
    uint32_t connect_timeout_ms;   // spawn + HELLO handshake budget (0 = 5000)
    uint32_t invoke_timeout_ms;    // default per-call budget (0 = 30000)
    uint32_t max_payload_bytes;    // 0 = IVP_DEFAULT_MAX_PAYLOAD
    uint32_t flags;                // reserved, must be 0
} IvpHostOptions;

IVP_STATIC_ASSERT(sizeof(IvpHostOptions) == 48, "IvpHostOptions must be 48 bytes");

typedef struct IvpHostInfo
{
    uint32_t struct_size;
    uint32_t protocol_version;
    uint32_t plugin_abi_version;
    uint32_t capabilities;      // IVP_CAP_*
    uint32_t child_pid;
    uint32_t reserved;
    char plugin_name[64];
    char plugin_version[32];
} IvpHostInfo;

IVP_STATIC_ASSERT(sizeof(IvpHostInfo) == 120, "IvpHostInfo must be 120 bytes");

// One buffer supplied by the caller. Input buffers read from `input`; output
// buffers are written to `output`. On return the host updates desc.size (and
// desc.stride when the plugin changed it) to the actual result.
typedef struct IvpHostBuffer
{
    uint32_t struct_size;
    uint32_t reserved;
    IvpBufferDesc desc;
    const void* input;
    void* output;
} IvpHostBuffer;

IVP_STATIC_ASSERT(sizeof(IvpHostBuffer) == 72, "IvpHostBuffer must be 72 bytes");

typedef struct IvpInvokeCall
{
    uint32_t struct_size;
    uint32_t opcode;        // IVP_OP_*
    uint32_t config_kind;   // IVP_CONFIG_*
    uint32_t config_size;
    const void* config;     // may be NULL when config_size is 0
    uint32_t buffer_count;  // <= IVP_MAX_BUFFERS
    uint32_t timeout_ms;    // 0 = IvpHostOptions.invoke_timeout_ms
    uint32_t reserved;
    uint32_t reserved2;
    IvpHostBuffer* buffers;
} IvpInvokeCall;

IVP_STATIC_ASSERT(sizeof(IvpInvokeCall) == 48, "IvpInvokeCall must be 48 bytes");

typedef struct IvpInvokeResult
{
    uint32_t struct_size;
    uint32_t transport_status; // IvpStatus for process/framing failures
    uint32_t plugin_status;    // IvpStatus reported by the plugin
    uint32_t request_id;
    char error_text[IVP_MAX_ERROR_TEXT];
} IvpInvokeResult;

IVP_STATIC_ASSERT(sizeof(IvpInvokeResult) == 272, "IvpInvokeResult must be 272 bytes");

// Spawn the sandbox, load the plugin and complete the HELLO handshake. On
// failure *out_host is set to NULL and no process is left running.
IvpStatus ivp_host_create(const IvpHostOptions* options, IvpHost** out_host);

// Query the negotiated plugin info (valid until destroy).
IvpStatus ivp_host_info(IvpHost* host, IvpHostInfo* out_info);

// Invoke one operation. `call->buffers` is updated in place for outputs.
IvpStatus ivp_host_invoke(IvpHost* host, const IvpInvokeCall* call,
                          IvpInvokeResult* out_result);

// Best-effort cancel of an in-flight request id (from IvpInvokeResult).
IvpStatus ivp_host_cancel(IvpHost* host, uint32_t request_id);

// Best-effort cancel of the request currently in flight on `host`. Safe to call
// from another thread while ivp_host_invoke is blocked; a no-op when idle.
IvpStatus ivp_host_cancel_current(IvpHost* host);

// Graceful shutdown: sends SHUTDOWN and waits for the sandbox to exit. Safe to
// call more than once.
IvpStatus ivp_host_shutdown(IvpHost* host);

// Releases the host and terminates the sandbox if it is still running.
void ivp_host_destroy(IvpHost* host);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_HOST_H
