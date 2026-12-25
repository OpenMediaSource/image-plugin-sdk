#ifndef IMAGEPLUGIN_TYPES_H
#define IMAGEPLUGIN_TYPES_H

// ImagePluginSDK - shared POD types for the out-of-process plugin contract.
//
// These types are used by all three layers:
//   * process.h  - wire framing between the host and the sandbox process
//   * plugin.h   - C ABI exported by the plugin shared library
//   * host.h     - C ABI used by the host application to drive a plugin process
//
// Rules:
//   * Only plain-old-data (POD) types cross any boundary.
//   * Fixed-width integers only; no bool, size_t, enums-in-structs or pointers
//     in the wire layout.
//   * Protocol v1 assumes a 64-bit little-endian platform (Windows x64,
//     Linux x64/arm64). Pointer-sized fields exist only in the in-process
//     plugin/host APIs, never on the wire.
//   * Append-only: never reorder or remove fields. Bump the relevant version
//     constant for any breaking change.

#include <stdint.h>
#include <stddef.h>

// Define IVP_PLUGIN_BUILD while compiling a plugin shared library. Consumers
// (the sandbox and the host) must not define it, so including plugin.h never
// forces an export of an undefined symbol.
#if defined(_WIN32)
#  if defined(IVP_PLUGIN_BUILD)
#    define IVP_PLUGIN_EXPORT __declspec(dllexport)
#  elif defined(IVP_PLUGIN_USE)
#    define IVP_PLUGIN_EXPORT __declspec(dllimport)
#  else
#    define IVP_PLUGIN_EXPORT
#  endif
#else
#  if defined(IVP_PLUGIN_BUILD)
#    define IVP_PLUGIN_EXPORT __attribute__((visibility("default")))
#  else
#    define IVP_PLUGIN_EXPORT
#  endif
#endif

#if defined(__cplusplus)
#  define IVP_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#else
#  define IVP_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#endif

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Versions and limits
// ---------------------------------------------------------------------------
//
// SDK 1.0.0 publishes three contracts, all at version 1: this wire protocol,
// the plugin C ABI below, and (through the CMake project version) the SDK
// itself. Bumping either constant is a breaking change for every pin of the
// SDK, because host and plugin must agree on both numbers.

// Wire protocol between the host process and the sandbox process.
#define IVP_PROTOCOL_VERSION 1u

// C ABI exported by plugin shared libraries (see plugin.h).
#define IVP_PLUGIN_ABI_VERSION 1u

// Frame magic = 'IVP1' read as a little-endian uint32_t.
#define IVP_FRAME_MAGIC 0x31505649u

// Defaults; the actual limits are negotiated in the HELLO handshake.
#define IVP_DEFAULT_MAX_PAYLOAD (256u * 1024u * 1024u) // 256 MiB
#define IVP_MAX_BUFFERS 16u
#define IVP_MAX_ERROR_TEXT 256u

#define IVP_INVALID_ID 0xFFFFFFFFu

// ---------------------------------------------------------------------------
// Status codes
// ---------------------------------------------------------------------------

// int32_t keeps the ABI independent of the compiler's enum size.
typedef int32_t IvpStatus;

enum
{
    IVP_STATUS_OK = 0,
    IVP_STATUS_INVALID_ARGUMENT = 1,
    IVP_STATUS_UNSUPPORTED = 2,
    IVP_STATUS_NOT_AVAILABLE = 3,
    IVP_STATUS_OUT_OF_MEMORY = 4,
    IVP_STATUS_TIMEOUT = 5,
    IVP_STATUS_CANCELLED = 6,
    IVP_STATUS_PLUGIN_ERROR = 7,
    IVP_STATUS_BACKEND_ERROR = 8,
    IVP_STATUS_PROTOCOL_ERROR = 9,
    IVP_STATUS_VERSION_MISMATCH = 10,
    IVP_STATUS_IO_ERROR = 11,
    IVP_STATUS_NO_INSTANCE = 12,
    IVP_STATUS_SHUTTING_DOWN = 13
};

// ---------------------------------------------------------------------------
// Buffers
// ---------------------------------------------------------------------------

// Buffer roles. Input/output buffers are allocated by the host; the sandbox
// only maps or copies them for the duration of a call.
enum
{
    IVP_ROLE_INPUT = 0,
    IVP_ROLE_OUTPUT = 1,
    IVP_ROLE_SCRATCH = 2
};

// Buffer flags.
enum
{
    // The host only wants the required byte size; the plugin must fill in
    // size/stride and must not write pixel data.
    IVP_BUFFER_FLAG_QUERY_SIZE = 0x80000000u
};

// Pixel format identifiers owned by the SDK. The sandbox maps the host's
// internal Format::ImgFormat values to and from this space; plugins only ever
// see IVP_FORMAT_* values.
enum
{
    IVP_FORMAT_UNKNOWN = 0,
    IVP_FORMAT_RGBA8 = 1,
    IVP_FORMAT_RGB8 = 2,
    IVP_FORMAT_BGRA8 = 3,
    IVP_FORMAT_BGR8 = 4,
    IVP_FORMAT_GRAY8 = 5,
    IVP_FORMAT_GRAY16 = 6,
    IVP_FORMAT_RGBA16 = 7,
    IVP_FORMAT_RGBA16F = 8,
    IVP_FORMAT_RGB32F = 9,
    IVP_FORMAT_RGB16 = 10,
    IVP_FORMAT_RGBA32F = 11,
    IVP_FORMAT_NV12 = 16,
    IVP_FORMAT_NV21 = 17,
    IVP_FORMAT_I420 = 18,
    IVP_FORMAT_YUY2 = 19,
    IVP_FORMAT_P010 = 20,
    IVP_FORMAT_RGB10LE = 21,   /* packed 3x uint16 LE (HDR10 PQ10 output) */
    IVP_FORMAT_BYTES = 22,     /* opaque byte blob (see IVP_OP_QUERY_PERF) */
    IVP_FORMAT_VENDOR_BASE = 0x10000
};

// Descriptor for one image plane. `size` is the byte length (input) or the
// output capacity (IVP_ROLE_OUTPUT). `stride` is bytes per row; 0 means tightly
// packed. `offset` is the buffer's byte offset inside the wire payload and is
// only meaningful on the wire (it is 0 in the in-process plugin ABI).
typedef struct IvpBufferDesc
{
    uint32_t struct_size;
    uint32_t role;       // IVP_ROLE_*
    uint32_t format;     // IVP_FORMAT_*
    uint32_t flags;      // IVP_BUFFER_FLAG_*
    int32_t width;
    int32_t height;
    int32_t channels;
    int32_t stride;
    uint64_t size;
    uint64_t offset;
} IvpBufferDesc;

IVP_STATIC_ASSERT(sizeof(IvpBufferDesc) == 48, "IvpBufferDesc must be 48 bytes");

// ---------------------------------------------------------------------------
// Operations and configuration
// ---------------------------------------------------------------------------

// Opcodes understood by the sandbox. Vendor plugins may use
// IVP_OP_VENDOR_BASE and above for private operations.
enum
{
    IVP_OP_FORMAT_CONVERT = 1,
    IVP_OP_SCALE = 2,
    IVP_OP_DENOISE = 3,
    IVP_OP_RESTORE = 4,
    IVP_OP_DEBLUR = 5,
    IVP_OP_POSTPROCESS = 6,
    IVP_OP_WATERMARK = 7,
    IVP_OP_SDR2HDR = 8,
    IVP_OP_HDR2SDR = 9,
    // Reads the plugin's own performance snapshot into one output buffer of
    // IVP_FORMAT_BYTES. The blob layout is imageplugin/perf.h; the plugin owns
    // the counters, so this is the only way the host learns intra-plugin time.
    IVP_OP_QUERY_PERF = 10,
    // Inferential (neural) image operations. They are separate opcodes instead
    // of new modes on IVP_OP_SCALE/DENOISE on purpose: the client picks the
    // plugin for an opcode by manifest priority, so folding AI into a classic
    // opcode would silently route every call to whichever plugin wins that
    // opcode and leave the user no way to choose a backend. Distinct opcodes
    // keep both implementations addressable from the same manifest.
    IVP_OP_AI_SUPERRES = 11,   /* IvpAiConfig, RGBA8 in/out, scale 2x/4x      */
    IVP_OP_AI_RESTORE = 12,    /* IvpAiConfig, RGBA8 in/out, same size        */
    IVP_OP_AI_DENOISE = 13,    /* IvpAiConfig, RGBA8 in/out, same size        */
    IVP_OP_AI_MATTING = 14,    /* reserved: alpha/foreground extraction       */
    IVP_OP_AI_INPAINT = 15,    /* reserved: object removal with a mask input  */
    IVP_OP_AI_SEGMENT = 16,    /* reserved: semantic mask                     */
    IVP_OP_AI_CAPTION = 17,    /* reserved: text result in IVP_FORMAT_BYTES   */
    // Enumerates the models a plugin can run, into one output buffer of
    // IVP_FORMAT_BYTES. The blob layout is imageplugin/ai.h.
    IVP_OP_QUERY_MODELS = 18,
    IVP_OP_VENDOR_BASE = 0x10000
};

// Configuration kinds. The blob layout for a kind is defined by the SDK
// headers (the imagegl/*.h config structs) or by the vendor for
// IVP_CONFIG_VENDOR_BASE and above. The transport treats the blob as opaque.
enum
{
    IVP_CONFIG_DEFAULT = 0,
    IVP_CONFIG_FORMAT_CONVERT = 1,
    IVP_CONFIG_SCALE = 2,
    IVP_CONFIG_DENOISE = 3,
    IVP_CONFIG_RESTORE = 4,
    IVP_CONFIG_DEBLUR = 5,
    IVP_CONFIG_POSTPROCESS = 6,
    IVP_CONFIG_WATERMARK = 7,
    IVP_CONFIG_SDR2HDR = 8,
    IVP_CONFIG_HDR2SDR = 9,
    IVP_CONFIG_QUERY_PERF = 10,   /* IvpQueryPerfConfig (configs.h) */
    IVP_CONFIG_AI = 11,           /* IvpAiConfig (configs.h) */
    IVP_CONFIG_QUERY_MODELS = 12, /* IvpQueryModelsConfig (configs.h) */
    IVP_CONFIG_VENDOR_BASE = 0x10000
};

// Capability bits reported during the handshake (bit per IVP_OP_*).
#define IVP_CAP_BIT(op) (1u << ((op) - 1))

enum
{
    IVP_CAP_FORMAT_CONVERT = IVP_CAP_BIT(IVP_OP_FORMAT_CONVERT),
    IVP_CAP_SCALE = IVP_CAP_BIT(IVP_OP_SCALE),
    IVP_CAP_DENOISE = IVP_CAP_BIT(IVP_OP_DENOISE),
    IVP_CAP_RESTORE = IVP_CAP_BIT(IVP_OP_RESTORE),
    IVP_CAP_DEBLUR = IVP_CAP_BIT(IVP_OP_DEBLUR),
    IVP_CAP_POSTPROCESS = IVP_CAP_BIT(IVP_OP_POSTPROCESS),
    IVP_CAP_WATERMARK = IVP_CAP_BIT(IVP_OP_WATERMARK),
    IVP_CAP_SDR2HDR = IVP_CAP_BIT(IVP_OP_SDR2HDR),
    IVP_CAP_HDR2SDR = IVP_CAP_BIT(IVP_OP_HDR2SDR),
    IVP_CAP_QUERY_PERF = IVP_CAP_BIT(IVP_OP_QUERY_PERF),
    IVP_CAP_AI_SUPERRES = IVP_CAP_BIT(IVP_OP_AI_SUPERRES),
    IVP_CAP_AI_RESTORE = IVP_CAP_BIT(IVP_OP_AI_RESTORE),
    IVP_CAP_AI_DENOISE = IVP_CAP_BIT(IVP_OP_AI_DENOISE),
    IVP_CAP_AI_MATTING = IVP_CAP_BIT(IVP_OP_AI_MATTING),
    IVP_CAP_AI_INPAINT = IVP_CAP_BIT(IVP_OP_AI_INPAINT),
    IVP_CAP_AI_SEGMENT = IVP_CAP_BIT(IVP_OP_AI_SEGMENT),
    IVP_CAP_AI_CAPTION = IVP_CAP_BIT(IVP_OP_AI_CAPTION),
    IVP_CAP_QUERY_MODELS = IVP_CAP_BIT(IVP_OP_QUERY_MODELS),
    IVP_CAP_VENDOR = 0x80000000u
};

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_TYPES_H
