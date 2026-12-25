#ifndef IMAGEPLUGIN_CONFIGS_H
#define IMAGEPLUGIN_CONFIGS_H

// ImagePluginSDK - fixed-layout configuration blobs.
//
// `IvpInvokeCall.config` / `IvpConfigBlob.data` point at one of these structs.
// They are the wire-safe mirror of the C++ ImageGL::Gl*Config types: pointer
// fields (preset/chain/text strings) become fixed-size arrays and enums so the
// bytes can cross a process boundary without relocation.
//
// Rules:
//   * Only fixed-width fields; no pointers, no bool, no size_t.
//   * `struct_size` is set by the sender and validated by the receiver.
//   * Append fields only; bump IVP_PLUGIN_ABI_VERSION for a breaking change.
//
// The matching IVP_CONFIG_* kind is noted on every struct.

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IVP_CHAIN_MAX 512
#define IVP_WATERMARK_TEXT_MAX 256

// Backend selection (ImageGL::GlGpuBackend).
enum
{
    IVP_BACKEND_AUTO = 0,
    IVP_BACKEND_ANIME4K = 1,
    IVP_BACKEND_CPU = 2
};

// Scale presets (ImageGL preset strings).
enum
{
    IVP_SCALE_PRESET_OFF = 0,
    IVP_SCALE_PRESET_HQ_A = 1,
    IVP_SCALE_PRESET_HQ_B = 2,
    IVP_SCALE_PRESET_HQ_C = 3,
    IVP_SCALE_PRESET_HQ_D = 4,
    IVP_SCALE_PRESET_FAST_A = 5,
    IVP_SCALE_PRESET_FAST_B = 6,
    IVP_SCALE_PRESET_FAST_C = 7,
    IVP_SCALE_PRESET_FAST_D = 8
};

// Denoise modes (ImageGL::GlDenoiseMode).
enum
{
    IVP_DENOISE_OFF = 0,
    IVP_DENOISE_BILATERAL_MEDIAN = 1,
    IVP_DENOISE_BILATERAL_MEAN = 2,
    IVP_DENOISE_BILATERAL_MODE = 3
};

// Restore modes (ImageGL::GlRestoreMode).
enum
{
    IVP_RESTORE_OFF = 0,
    IVP_RESTORE_CNN_M = 1,
    IVP_RESTORE_CNN_L = 2,
    IVP_RESTORE_CNN_VL = 3,
    IVP_RESTORE_CNN_SOFT_M = 4,
    IVP_RESTORE_CNN_SOFT_VL = 5,
    IVP_RESTORE_GAN_UL = 6
};

// Deblur modes (ImageGL::GlDeblurMode).
enum
{
    IVP_DEBLUR_OFF = 0,
    IVP_DEBLUR_ORIGINAL = 1,
    IVP_DEBLUR_DOG = 2
};

// Sharpen modes (ImageGL::GlSharpenMode).
enum
{
    IVP_SHARPEN_OFF = 0,
    IVP_SHARPEN_DEBLUR_ORIGINAL = 1,
    IVP_SHARPEN_DEBLUR_DOG = 2
};

// Single-pass process effects (ImageGL::GlProcessMode).
enum
{
    IVP_PROCESS_OFF = 0,
    IVP_PROCESS_DEFAULT_CODE = 1,
    IVP_PROCESS_CRT_SCREEN = 2,
    IVP_PROCESS_GAUSSIAN_BLUR = 3,
    IVP_PROCESS_BLOOM = 4,
    IVP_PROCESS_GRAYSCALE = 5,
    IVP_PROCESS_BOX_BLUR = 6,
    IVP_PROCESS_CONVOLUTION = 7,
    IVP_PROCESS_NOISE_REMOVER = 8,
    IVP_PROCESS_RGBA = 9,
    IVP_PROCESS_CARTOON = 10,
    IVP_PROCESS_EMBOSS_WHITE = 11,
    IVP_PROCESS_BUMP = 12,
    IVP_PROCESS_MOTION_BLUR = 13,
    IVP_PROCESS_RADIAL_BLUR = 14,
    IVP_PROCESS_VIGNETTE = 15,
    IVP_PROCESS_SEPIA = 16,
    IVP_PROCESS_INVERSION = 17,
    IVP_PROCESS_FISH_EYE = 18,
    IVP_PROCESS_BARREL = 19,
    IVP_PROCESS_ANTI_FISH_EYE = 20,
    IVP_PROCESS_OUTLINES_WHITE = 21,
    IVP_PROCESS_COMIC = 22,
    IVP_PROCESS_SIMPLE_CARTOON = 23,
    IVP_PROCESS_MONOCHROME_PALETTE = 24,
    IVP_PROCESS_CGA_PALETTE = 25,
    IVP_PROCESS_EGA_PALETTE = 26,
    IVP_PROCESS_VGA_PALETTE = 27
};

// HDR transfer function (ImageGL::GlHdr2SdrTransfer).
enum
{
    IVP_HDR2SDR_TRANSFER_PQ = 0,
    IVP_HDR2SDR_TRANSFER_HLG = 1,
    IVP_HDR2SDR_TRANSFER_LINEAR = 2
};

// HDR tone mapping operator (ImageGL::GlHdr2SdrOperator).
enum
{
    IVP_HDR2SDR_OP_BT2390 = 0,
    IVP_HDR2SDR_OP_REINHARD = 1,
    IVP_HDR2SDR_OP_NONE = 2
};

// HDR->SDR input variant.
enum
{
    IVP_HDR2SDR_VARIANT_UINT16 = 0, /* packed low-bit uint16 PQ/HLG */
    IVP_HDR2SDR_VARIANT_RADIANCE = 1 /* linear float Radiance */
};

// IVP_CONFIG_FORMAT_CONVERT
typedef struct IvpFormatConvertConfig
{
    uint32_t struct_size;
    int32_t src_format;   /* IVP_FORMAT_* */
    int32_t dst_format;   /* IVP_FORMAT_* */
    int32_t width;
    int32_t height;
} IvpFormatConvertConfig;

IVP_STATIC_ASSERT(sizeof(IvpFormatConvertConfig) == 20,
    "IvpFormatConvertConfig must be 20 bytes");

// IVP_CONFIG_SCALE
typedef struct IvpScaleConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t preset;            /* IVP_SCALE_PRESET_* */
    int32_t backend;           /* IVP_BACKEND_* */
    int32_t allow_approximate;
    int32_t max_texture_mb;
    int32_t debug_log;
    char chain[IVP_CHAIN_MAX]; /* empty = use preset */
} IvpScaleConfig;

IVP_STATIC_ASSERT(sizeof(IvpScaleConfig) == 540, "IvpScaleConfig must be 540 bytes");

// IVP_CONFIG_DENOISE
typedef struct IvpDenoiseConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t mode;              /* IVP_DENOISE_* */
    int32_t backend;           /* IVP_BACKEND_* */
    int32_t max_texture_mb;
    int32_t debug_log;
    char chain[IVP_CHAIN_MAX];
} IvpDenoiseConfig;

IVP_STATIC_ASSERT(sizeof(IvpDenoiseConfig) == 536, "IvpDenoiseConfig must be 536 bytes");

// IVP_CONFIG_RESTORE
typedef struct IvpRestoreConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t mode;              /* IVP_RESTORE_* */
    int32_t backend;           /* IVP_BACKEND_* */
    int32_t max_texture_mb;
    int32_t debug_log;
    char chain[IVP_CHAIN_MAX];
} IvpRestoreConfig;

IVP_STATIC_ASSERT(sizeof(IvpRestoreConfig) == 536, "IvpRestoreConfig must be 536 bytes");

// IVP_CONFIG_DEBLUR
typedef struct IvpDeblurConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t mode;              /* IVP_DEBLUR_* */
    int32_t backend;           /* IVP_BACKEND_* */
    int32_t max_texture_mb;
    int32_t debug_log;
    char chain[IVP_CHAIN_MAX];
} IvpDeblurConfig;

IVP_STATIC_ASSERT(sizeof(IvpDeblurConfig) == 536, "IvpDeblurConfig must be 536 bytes");

// IVP_CONFIG_POSTPROCESS
typedef struct IvpVideoPostConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t denoise;           /* IVP_DENOISE_* */
    int32_t sharpen;           /* IVP_SHARPEN_* */
    int32_t process;           /* IVP_PROCESS_* */
    int32_t backend;           /* IVP_BACKEND_* */
    int32_t max_texture_mb;
    int32_t debug_log;
    char chain[IVP_CHAIN_MAX];
} IvpVideoPostConfig;

IVP_STATIC_ASSERT(sizeof(IvpVideoPostConfig) == 544, "IvpVideoPostConfig must be 544 bytes");

// IVP_CONFIG_WATERMARK
typedef struct IvpWatermarkConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t font_pixel_height;
    int32_t tile;
    int32_t backend;           /* IVP_BACKEND_* */
    int32_t max_texture_mb;
    int32_t debug_log;
    float color[3];
    float opacity;
    float center_x;
    float center_y;
    float height;
    float rotation_degrees;
    float tile_spacing;
    char text[IVP_WATERMARK_TEXT_MAX];
} IvpWatermarkConfig;

IVP_STATIC_ASSERT(sizeof(IvpWatermarkConfig) == 320, "IvpWatermarkConfig must be 320 bytes");

// IVP_CONFIG_SDR2HDR
typedef struct IvpSdr2HdrConfig
{
    uint32_t struct_size;
    int32_t enabled;
    float sdr_white_nits;
    float diffuse_white_nits;
    float peak_nits;
    float highlight_knee;
    float highlight_gamma;
} IvpSdr2HdrConfig;

IVP_STATIC_ASSERT(sizeof(IvpSdr2HdrConfig) == 28, "IvpSdr2HdrConfig must be 28 bytes");

// IVP_CONFIG_HDR2SDR
typedef struct IvpHdr2SdrConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t op;                /* IVP_HDR2SDR_OP_* */
    int32_t variant;           /* IVP_HDR2SDR_VARIANT_* */
    int32_t transfer;          /* IVP_HDR2SDR_TRANSFER_* */
    int32_t bits_per_channel;
    int32_t bt2020_primaries;
    int32_t dst_channels;      /* 3 or 4 */
    float target_nits;
    float source_peak_nits;
    float exposure;
} IvpHdr2SdrConfig;

IVP_STATIC_ASSERT(sizeof(IvpHdr2SdrConfig) == 44, "IvpHdr2SdrConfig must be 44 bytes");

// IVP_CONFIG_QUERY_PERF
//
// Deliberately carries no absolute timestamp: the plugin's steady clock is not
// the host's, so "since_us" would be fake precision. The host asks for the most
// recent samples and lays out its own timeline from the moment it received the
// snapshot.
typedef struct IvpQueryPerfConfig
{
    uint32_t struct_size;
    uint32_t flags;          /* IVP_PERF_QUERY_* */
    uint32_t opcode_filter;  /* 0 = every opcode */
    uint32_t max_samples;    /* per-snapshot sample budget; 0 = aggregates only */
} IvpQueryPerfConfig;

IVP_STATIC_ASSERT(sizeof(IvpQueryPerfConfig) == 16,
    "IvpQueryPerfConfig must be 16 bytes");

enum
{
    // Include the per-call sample ring in the snapshot.
    IVP_PERF_QUERY_INCLUDE_SAMPLES = 0x1,
    // Clear counters and samples after the snapshot is serialized.
    IVP_PERF_QUERY_RESET = 0x2
};

// ---------------------------------------------------------------------------
// IVP_CONFIG_AI
// ---------------------------------------------------------------------------
//
// Backend selection for the IVP_OP_AI_* family. Kept separate from
// IVP_BACKEND_* above because "GPU" means something different here: the classic
// backends name a GL stage, these name an inference execution provider.
enum
{
    IVP_AI_BACKEND_AUTO = 0,   /* the plugin picks the fastest it has */
    IVP_AI_BACKEND_CPU = 1,    /* ONNX Runtime CPU EP, or an equivalent CPU path */
    IVP_AI_BACKEND_DML = 2,    /* ONNX Runtime DirectML EP (Windows) */
    IVP_AI_BACKEND_CORE_ML = 3,/* ONNX Runtime CoreML EP (macOS) */
    IVP_AI_BACKEND_VULKAN = 4  /* Vulkan compute path (Windows/Linux ARM64) */
};

enum
{
    IVP_AI_PRECISION_AUTO = 0,
    IVP_AI_PRECISION_FP32 = 1,
    IVP_AI_PRECISION_FP16 = 2
};

#define IVP_AI_MODEL_ID_MAX 64

// One call of any IVP_OP_AI_* opcode. The host sends one tile per INVOKE and
// keeps the tiling loop itself, so progress, cancellation and per-tile failure
// stay host concerns; `tile_size`/`overlap` only tell the plugin how to pad a
// tile it is given, never how many tiles to expect.
typedef struct IvpAiConfig
{
    uint32_t struct_size;
    int32_t enabled;
    int32_t backend;         /* IVP_AI_BACKEND_* */
    int32_t scale;           /* 2 or 4 for IVP_OP_AI_SUPERRES; 0 = model default */
    int32_t tile_size;       /* 0 = plugin default */
    int32_t overlap;         /* padding px per side; 0 = model default */
    int32_t max_vram_mb;     /* session/VRAM budget; 0 = plugin default */
    int32_t precision;       /* IVP_AI_PRECISION_* */
    int32_t warmup;          /* nonzero: build the session before timing */
    char model_id[IVP_AI_MODEL_ID_MAX]; /* empty = plugin default model */
} IvpAiConfig;

IVP_STATIC_ASSERT(sizeof(IvpAiConfig) == 100, "IvpAiConfig must be 100 bytes");

// ---------------------------------------------------------------------------
// IVP_CONFIG_QUERY_MODELS
// ---------------------------------------------------------------------------
//
// Enumerates the model manifest (imageplugin/ai.h) into one output buffer of
// IVP_FORMAT_BYTES, mirroring how IVP_OP_QUERY_PERF reports timings: the plugin
// owns the list, so asking is the only way the host learns it.
typedef struct IvpQueryModelsConfig
{
    uint32_t struct_size;
    uint32_t flags;          /* IVP_MODELS_QUERY_*, 0 = defaults */
    uint32_t opcode_filter;  /* 0 = every AI opcode, else IVP_OP_AI_* */
    uint32_t reserved;
} IvpQueryModelsConfig;

IVP_STATIC_ASSERT(sizeof(IvpQueryModelsConfig) == 16,
    "IvpQueryModelsConfig must be 16 bytes");

enum
{
    // Report models that are installed but unusable (missing weights, license
    // not accepted) as well, with the reason attached. Without this bit the
    // host only sees models it can call right now.
    IVP_MODELS_QUERY_INCLUDE_UNAVAILABLE = 0x1
};

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_CONFIGS_H
