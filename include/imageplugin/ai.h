#ifndef IMAGEPLUGIN_AI_H
#define IMAGEPLUGIN_AI_H

// ImagePluginSDK - model manifest (IVP_OP_QUERY_MODELS).
//
// The AI plugin owns its model list, so the host cannot guess it: which models
// are installed, which opcodes each one serves, how much VRAM it needs and what
// its weights hash to are all plugin facts. The host asks with
// IVP_OP_QUERY_MODELS and the plugin serializes this blob into the single
// IVP_FORMAT_BYTES output buffer. One blob, two back-to-back sections:
//
//     IvpAiModelHeader
//     IvpAiModelInfo[record_count]
//
// The layout mirrors perf.h on purpose: a query is an ordinary INVOKE, so
// neither IVP_PROTOCOL_VERSION nor IVP_PLUGIN_ABI_VERSION moves and a peer that
// never asks keeps working. A plugin without IVP_CAP_QUERY_MODELS answers
// IVP_STATUS_UNSUPPORTED and the host must not spend a round trip guessing.
//
// Rules:
//   * Fixed-width integers only; no pointers, no bool, no size_t.
//   * `record_size` is the stride to walk the records with, so a newer plugin
//     may append fields and an older host still parses what it knows. Never
//     reorder or remove fields.
//   * Strings are fixed arrays, NUL-terminated, UTF-8. A shorter array is not a
//     compatibility break; a longer one is.
//   * The host must validate the header and the section bound before it trusts
//     a single record; a malformed blob is rejected whole.

#include "configs.h"

#ifdef __cplusplus
extern "C" {
#endif

// 'IVPA' read as a little-endian uint32_t.
#define IVP_AI_MODELS_MAGIC 0x41505649u

// Manifest layout version. Bump only for a breaking change: appended fields are
// covered by record_size instead.
#define IVP_AI_MODELS_VERSION 1u

#define IVP_AI_MAX_MODELS 32
#define IVP_AI_NAME_MAX 64
#define IVP_AI_VERSION_MAX 32
#define IVP_AI_LICENSE_MAX 48
#define IVP_AI_SHA256_HEX_MAX 65
#define IVP_AI_REASON_MAX 96

enum
{
    // The weights are present on disk; without this bit the record only says
    // what the plugin is configured for, not what it can actually load.
    IVP_AI_MODEL_FLAG_INSTALLED = 0x1,
    // Callable right now (installed, license accepted, backend present). The
    // host must not offer a model that lacks this bit, and `reason` explains it.
    IVP_AI_MODEL_FLAG_AVAILABLE = 0x2,
    // Worth using a GPU provider when the host has one; a CPU-only host may
    // prefer a different model of the same family instead.
    IVP_AI_MODEL_FLAG_GPU_PREFERRED = 0x4
};

typedef struct IvpAiModelHeader
{
    uint32_t magic;          // IVP_AI_MODELS_MAGIC
    uint32_t version;        // IVP_AI_MODELS_VERSION
    uint32_t struct_size;    // sizeof(IvpAiModelHeader)
    uint32_t record_size;    // stride of IvpAiModelInfo[]
    uint32_t record_count;
    uint32_t flags;          // reserved, must be 0
    uint64_t total_weight_bytes;
    uint64_t total_vram_bytes;
    uint32_t capabilities;   // IVP_CAP_* of the reporting plugin
    uint32_t reserved;
} IvpAiModelHeader;

IVP_STATIC_ASSERT(sizeof(IvpAiModelHeader) == 48, "IvpAiModelHeader must be 48 bytes");

// One model. `op_mask` uses IVP_CAP_BIT(IVP_OP_AI_*) so a model that serves
// both super-resolution and denoise says so without a second record;
// `backend_mask` is 1 << IVP_AI_BACKEND_* for the providers it was exported
// for. `vram_bytes` is the plugin's own estimate at its default tile size, i.e.
// a number to plan with, not a promise the allocator keeps.
typedef struct IvpAiModelInfo
{
    uint32_t struct_size;
    uint32_t op_mask;        // IVP_CAP_BIT(IVP_OP_AI_*)
    uint32_t backend_mask;   // 1 << IVP_AI_BACKEND_*
    int32_t scale;           // 0 = not an upscaler, else 2/4/...
    int32_t min_width;
    int32_t min_height;
    int32_t max_width;       // 0 = unlimited
    int32_t max_height;      // 0 = unlimited
    uint32_t tile_size;      // recommended tile edge, 0 = plugin default
    uint32_t overlap;        // recommended padding per side, 0 = plugin default
    uint64_t weight_bytes;
    uint64_t vram_bytes;
    uint32_t flags;          // IVP_AI_MODEL_FLAG_*
    uint32_t reserved;
    char id[IVP_AI_MODEL_ID_MAX];
    char name[IVP_AI_NAME_MAX];
    char version[IVP_AI_VERSION_MAX];
    char license[IVP_AI_LICENSE_MAX];
    char sha256[IVP_AI_SHA256_HEX_MAX];  // lowercase hex of the weight file
    char reason[IVP_AI_REASON_MAX];      // why it is unavailable, empty when ok
} IvpAiModelInfo;

IVP_STATIC_ASSERT(sizeof(IvpAiModelInfo) == 440, "IvpAiModelInfo must be 440 bytes");

// Recommended output capacity for a manifest with `n` models. The host sizes
// its buffer around this; a plugin that cannot fit must truncate on a record
// boundary and shrink `desc.size`, never emit a half record.
#define IVP_AI_MODELS_BYTES(n) \
    (sizeof(IvpAiModelHeader) + (size_t)(n) * sizeof(IvpAiModelInfo))

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_AI_H
