#ifndef IMAGELOADER_LOADER_CONTRACT_H
#define IMAGELOADER_LOADER_CONTRACT_H

// ImageLoader vendor contract - the loading half of the plugin ecosystem.
//
// The nine standard opcodes in imageplugin/types.h all mean "a full frame is
// already in a buffer, transform it once". None of them can express "read a
// block by coordinate" or "sample a viewport out of a data source", and bending
// IVP_OP_SCALE into that role would muddy both buffer conventions. Loading
// therefore lives in the vendor opcode space, which keeps
// IVP_PLUGIN_ABI_VERSION at 1, keeps the single exported symbol
// ivPluginGetApiV1, and lets a host that does not understand loading ignore the
// plugin entirely.
//
// Both sides pin the same SDK tag, so this header is the single declaration
// site: the plugin implementation and the host integration compile against it
// instead of carrying copies.
//
// Rules that apply here exactly as they do to the rest of the SDK:
//   * Plain-old-data only; fixed-width integers; no pointers, no bool, no
//     enum-typed fields (they are all uint32_t carrying the constants below).
//   * Every structure starts with struct_size and is append-only: a newer peer
//     may add fields, an older peer reads up to its own struct_size.
//   * All 32-bit reserved fields must be written as zero and ignored on read.
//   * Buffers point into memory owned by the caller for one call only.

#include "imageplugin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Version and identity
// ---------------------------------------------------------------------------

// Version of this vendor contract. 1 was the initial draft; 2 adds
// IVP_LOAD_READ_VIEW, the hardware-backend report and the viewport metadata;
// 3 adds host-delivered memory budgets (IvpLoadOpenRequest, IVP_LOAD_SET_BUDGET)
// and the peak-memory report of IvpLoadInstanceDesc; 4 gives the spare dword of
// IvpLoadViewInfo a meaning (decode_us) so a host can tell decode time from
// sampling time inside one READ_VIEW -- the size of the struct does not change.
// Append-only: fields and opcodes may be added, never reordered or removed.
// A breaking change bumps this number, not IVP_PLUGIN_ABI_VERSION.
#define IVP_LOAD_CONTRACT_VERSION 4u

// Product tag a license for the loader plugin carries. Host-side license
// lookups and issuance records must spell it exactly like this.
#define IVP_LOAD_PRODUCT "imageloader-plugin"

// Plugin name advertised in IvpPluginInfo.name. Informational only: the host
// manifest entry ID is a configuration choice, not part of the contract.
#define IVP_LOAD_PLUGIN_NAME "imageviewer.loader"

// ---------------------------------------------------------------------------
// Opcodes and configuration kinds
// ---------------------------------------------------------------------------
//
// IVP_CAP_BIT(op) is 1u << (op - 1), which cannot describe an opcode above 32,
// so the handshake only sets IVP_CAP_VENDOR and the concrete set is reported by
// IVP_LOAD_INFO through contract_version and its capability bits.

enum
{
    // Reads the header and index only; never decodes pixels.
    IVP_LOAD_PROBE = IVP_OP_VENDOR_BASE + 1,
    // Opens a data source, builds the tile index and picks decoder backends.
    IVP_LOAD_OPEN = IVP_OP_VENDOR_BASE + 2,
    // Reports handle capabilities, active backend, statistics and cache state.
    IVP_LOAD_INFO = IVP_OP_VENDOR_BASE + 3,
    // Decodes one raw tile. Kept for tests and for CPU fallback paths.
    IVP_LOAD_READ_TILE = IVP_OP_VENDOR_BASE + 4,
    // Prefetch hint; returns no pixels.
    IVP_LOAD_PREFETCH = IVP_OP_VENDOR_BASE + 5,
    // Releases the handle, its GPU resources and cached tiles.
    IVP_LOAD_CLOSE = IVP_OP_VENDOR_BASE + 6,
    // Selects a pyramid level, samples and scales, and returns one viewport
    // image at the requested display size. This is the normal viewing path.
    IVP_LOAD_READ_VIEW = IVP_OP_VENDOR_BASE + 7,
    // Adjusts the live CPU/GPU budgets of an open handle. Sent again whenever
    // the host's own memory pressure changes; shrinking evicts before returning.
    IVP_LOAD_SET_BUDGET = IVP_OP_VENDOR_BASE + 8
};

// One configuration kind per opcode. A source path never travels in the config
// blob: IvpConfigBlob.data points into host memory in-process but is a payload
// offset on the wire, so PROBE and OPEN take the path as a UTF-8 buffer in
// slot [0] instead (desc.size = byte count, no trailing NUL).
enum
{
    IVP_LOAD_CONFIG_PROBE = IVP_CONFIG_VENDOR_BASE + 1,
    IVP_LOAD_CONFIG_OPEN = IVP_CONFIG_VENDOR_BASE + 2,
    IVP_LOAD_CONFIG_INFO = IVP_CONFIG_VENDOR_BASE + 3,
    IVP_LOAD_CONFIG_READ_TILE = IVP_CONFIG_VENDOR_BASE + 4,
    IVP_LOAD_CONFIG_PREFETCH = IVP_CONFIG_VENDOR_BASE + 5,
    IVP_LOAD_CONFIG_CLOSE = IVP_CONFIG_VENDOR_BASE + 6,
    IVP_LOAD_CONFIG_READ_VIEW = IVP_CONFIG_VENDOR_BASE + 7,
    IVP_LOAD_CONFIG_SET_BUDGET = IVP_CONFIG_VENDOR_BASE + 8
};

// Capabilities reported by IVP_LOAD_INFO. These describe what this
// implementation can do, not which opcodes exist.
enum
{
    // READ_VIEW can select a level, sample and scale in one call.
    IVP_LOAD_CAP_VIEW_SAMPLE = 1u << 0,
    // Outputs may be written into a host-provided shared arena.
    IVP_LOAD_CAP_SHARED_OUTPUT = 1u << 1,
    // At least one hardware decode backend is available in this process.
    IVP_LOAD_CAP_HARDWARE_DECODE = 1u << 2,
    // A tile or viewport may be reported before the whole request is done.
    IVP_LOAD_CAP_PROGRESSIVE = 1u << 3,
    // The source itself provides a pyramid, so READ_VIEW can pick a coarse
    // level instead of downsampling level 0.
    IVP_LOAD_CAP_NATIVE_PYRAMID = 1u << 4,
    // The host may deliver CPU/GPU budgets through IvpLoadOpenRequest and
    // IVP_LOAD_SET_BUDGET. A plugin without this bit ignores both and always
    // runs on its own defaults, so the host must check it instead of assuming
    // that a newer contract version is present (the handshake compares only
    // IVP_PLUGIN_ABI_VERSION).
    IVP_LOAD_CAP_HOST_BUDGET = 1u << 5
};

// ---------------------------------------------------------------------------
// Enumerations carried as uint32_t
// ---------------------------------------------------------------------------

// Container as detected by PROBE. Values describe the file layout, not the
// codec: a BigTIFF can carry JPEG or JPEG 2000 tiles.
enum
{
    IVP_LOAD_CONTAINER_UNKNOWN = 0,
    IVP_LOAD_CONTAINER_TIFF = 1,      /* classic TIFF, strips or tiles */
    IVP_LOAD_CONTAINER_BIGTIFF = 2,   /* BigTIFF, the v0.1 target */
    IVP_LOAD_CONTAINER_JPEG = 3,
    IVP_LOAD_CONTAINER_JPEG2000 = 4,  /* JP2 box / raw J2K / JPH codestream */
    IVP_LOAD_CONTAINER_JPEGXL = 5,
    IVP_LOAD_CONTAINER_AVIF = 6,
    IVP_LOAD_CONTAINER_HEIF = 7,
    IVP_LOAD_CONTAINER_PNG = 8,
    IVP_LOAD_CONTAINER_WEBP = 9
};

// Compression of one level's tile data (IvpLoadLevelDesc.compression).
enum
{
    IVP_LOAD_CODEC_UNKNOWN = 0,
    IVP_LOAD_CODEC_TIFF_NONE = 1,
    IVP_LOAD_CODEC_TIFF_LZW = 2,
    IVP_LOAD_CODEC_TIFF_DEFLATE = 3,
    IVP_LOAD_CODEC_TIFF_PACKBITS = 4,
    IVP_LOAD_CODEC_JPEG = 10,
    IVP_LOAD_CODEC_JPEG2000 = 11,
    IVP_LOAD_CODEC_HTJ2K = 12,
    IVP_LOAD_CODEC_JPEG_XL = 13,
    IVP_LOAD_CODEC_AV1 = 14,
    IVP_LOAD_CODEC_HEVC = 15,
    IVP_LOAD_CODEC_PNG = 16,
    IVP_LOAD_CODEC_WEBP = 17
};

// Resampling filter for READ_VIEW.
enum
{
    IVP_LOAD_FILTER_AUTO = 0,
    IVP_LOAD_FILTER_NEAREST = 1,   /* DRAFT / 1:1 fast path */
    IVP_LOAD_FILTER_BILINEAR = 2,
    IVP_LOAD_FILTER_BICUBIC = 3,
    IVP_LOAD_FILTER_AREA = 4,      /* preferred when shrinking: antialiased */
    IVP_LOAD_FILTER_LANCZOS3 = 5   /* HIGH quality */
};

// Quality tier for READ_VIEW. DRAFT is for in-flight gestures: return something
// usable fast, refine later under a newer view_id.
enum
{
    IVP_LOAD_QUALITY_DRAFT = 0,
    IVP_LOAD_QUALITY_NORMAL = 1,
    IVP_LOAD_QUALITY_HIGH = 2
};

// Decoder backend preference / report.
enum
{
    IVP_LOAD_BACKEND_AUTO = 0,
    IVP_LOAD_BACKEND_HARDWARE = 1,
    IVP_LOAD_BACKEND_GPU_COMPUTE = 2,
    IVP_LOAD_BACKEND_CPU = 3
};

// READ_VIEW request flags (IvpLoadViewRequest.flags).
enum
{
    IVP_LOAD_VIEW_ALLOW_PARTIAL = 0x1,  /* missing tiles may stay blank + PARTIAL */
    IVP_LOAD_VIEW_ALLOW_UPSCALE = 0x2,  /* scale > 1 may upsample to dst size */
    IVP_LOAD_VIEW_NATIVE_CROP = 0x4,    /* return 1:1 source pixels when magnifying */
    IVP_LOAD_VIEW_FLIP_X = 0x8,
    IVP_LOAD_VIEW_FLIP_Y = 0x10,
    IVP_LOAD_VIEW_NO_CACHE = 0x20       /* do not retain decoded tiles */
};

// Source-level flags (IvpLoadSourceDesc.flags).
enum
{
    IVP_LOAD_SOURCE_NATIVE_PYRAMID = 0x1,
    IVP_LOAD_SOURCE_SINGLE_BLOCK = 0x2,   /* no random access: needs v0.5 pretiling */
    IVP_LOAD_SOURCE_MULTI_PAGE = 0x4,
    IVP_LOAD_SOURCE_GRID = 0x8,           /* AVIF/HEIF grid of independent frames */
    IVP_LOAD_SOURCE_NO_RANDOM_ACCESS = 0x10,
    IVP_LOAD_SOURCE_PREVIEW_AVAILABLE = 0x20
};

// Per-level flags (IvpLoadLevelDesc.flags).
enum
{
    IVP_LOAD_LEVEL_HARDWARE_CANDIDATE = 0x1,
    IVP_LOAD_LEVEL_NATIVE_PYRAMID = 0x2,
    IVP_LOAD_LEVEL_RESOLUTION_LEVELS = 0x4,  /* J2K DWT resolution levels */
    IVP_LOAD_LEVEL_GRID = 0x8,
    IVP_LOAD_LEVEL_NO_RANDOM_ACCESS = 0x10,
    IVP_LOAD_LEVEL_PREVIEW_AVAILABLE = 0x20
};

// READ_VIEW result flags (IvpLoadViewInfo.flags): what the caller actually got.
enum
{
    IVP_LOAD_INFO_PARTIAL = 0x1,        /* some tiles missing, area left blank */
    IVP_LOAD_INFO_UPSCALED = 0x2,       /* served above native resolution */
    IVP_LOAD_INFO_LOD_BLEND = 0x4,      /* blended adjacent levels */
    IVP_LOAD_INFO_HW_FALLBACK = 0x8,    /* hardware decode failed, CPU used */
    IVP_LOAD_INFO_OUT_OF_BOUNDS = 0x10, /* viewport extended past level 0 */
    IVP_LOAD_INFO_APPROXIMATE = 0x20,   /* DRAFT-quality answer, refine later */
    IVP_LOAD_INFO_NEEDS_PRETILE = 0x40, /* source has no random access */
    IVP_LOAD_INFO_PREPROCESSED = 0x80   /* served from a prepared pyramid */
};

// ---------------------------------------------------------------------------
// Structures
// ---------------------------------------------------------------------------

// OPEN configuration (IVP_LOAD_CONFIG_OPEN), optional.
//
// OPEN historically carried no configuration: the path travels in buffer [0] and
// the plugin used its built-in budgets. Because the tile cache is constructed
// during OPEN, a budget can only take effect here or through SET_BUDGET later,
// never per READ_VIEW call. A host that leaves config.size at 0 (or sends the
// bare IVP_LOAD_CONFIG_OPEN kind) keeps the defaults, so this struct is a pure
// append: the plugin reads it only when config.size >= sizeof(IvpLoadOpenRequest).
typedef struct IvpLoadOpenRequest
{
    uint32_t struct_size;
    uint32_t flags;             /* reserved, must be 0 */
    uint64_t cpu_budget_bytes;  /* 0 = plugin default */
    uint64_t gpu_budget_bytes;  /* 0 = plugin default (auto from adapter memory) */
} IvpLoadOpenRequest;

IVP_STATIC_ASSERT(sizeof(IvpLoadOpenRequest) == 24, "IvpLoadOpenRequest must be 24 bytes");

// SET_BUDGET configuration (IVP_LOAD_CONFIG_SET_BUDGET). No buffers.
//
// Budgets are a resource statement from the host ("this is what I can spare"),
// not a request parameter, so the plugin clamps a too-small value up to its own
// floor and reports the effective value back through IVP_LOAD_INFO instead of
// failing the call; the host reads that field rather than retrying. A side whose
// field is 0 keeps its current budget, so one side may be adjusted alone.
// Shrinking must evict before returning: INFO.cpu_cache_bytes/gpu_cache_bytes
// never exceed the new budget afterwards.
typedef struct IvpLoadBudgetRequest
{
    uint32_t struct_size;
    uint32_t handle;
    uint32_t flags;             /* reserved, must be 0 */
    uint32_t reserved;
    uint64_t cpu_budget_bytes;  /* 0 = leave unchanged */
    uint64_t gpu_budget_bytes;  /* 0 = leave unchanged */
} IvpLoadBudgetRequest;

IVP_STATIC_ASSERT(sizeof(IvpLoadBudgetRequest) == 32, "IvpLoadBudgetRequest must be 32 bytes");

// READ_TILE configuration (IVP_LOAD_CONFIG_READ_TILE).
typedef struct IvpLoadTileRequest
{
    uint32_t struct_size;
    uint32_t handle;          /* handle returned by OPEN */
    uint32_t level;           /* pyramid level, 0 = full resolution */
    uint32_t tile_x;
    uint32_t tile_y;
    uint32_t format;          /* requested IVP_FORMAT_*; UNKNOWN = source native */
    uint32_t flags;           /* reserved, must be 0 */
    uint32_t max_tile_pixels; /* decode ceiling so edge tiles cannot blow up */
} IvpLoadTileRequest;

IVP_STATIC_ASSERT(sizeof(IvpLoadTileRequest) == 32, "IvpLoadTileRequest must be 32 bytes");

// One pyramid level as reported by PROBE (trailing array of IvpLoadSourceDesc).
typedef struct IvpLoadLevelDesc
{
    uint32_t struct_size;
    uint32_t width;
    uint32_t height;
    uint32_t tile_width;    /* 0 = this level is not tileable */
    uint32_t tile_height;
    uint32_t tiles_x;       /* ceil(width / tile_width) */
    uint32_t tiles_y;
    uint32_t format;        /* IVP_FORMAT_* the level decodes to natively */
    uint32_t compression;   /* IVP_LOAD_CODEC_* */
    uint32_t codec_profile; /* JPEG baseline/progressive, J2K part, VarDCT, ... */
    uint32_t flags;         /* IVP_LOAD_LEVEL_* */
} IvpLoadLevelDesc;

IVP_STATIC_ASSERT(sizeof(IvpLoadLevelDesc) == 44, "IvpLoadLevelDesc must be 44 bytes");

// PROBE result, written to output buffer [0] and followed in the same buffer by
// level_count IvpLoadLevelDesc records.
typedef struct IvpLoadSourceDesc
{
    uint32_t struct_size;
    uint32_t contract_version; /* IVP_LOAD_CONTRACT_VERSION */
    uint32_t container;        /* IVP_LOAD_CONTAINER_* */
    uint32_t flags;            /* IVP_LOAD_SOURCE_* */
    uint32_t level_count;
    uint32_t reserved;
    uint64_t width;            /* level 0 */
    uint64_t height;
    uint64_t pixel_count;
} IvpLoadSourceDesc;

IVP_STATIC_ASSERT(sizeof(IvpLoadSourceDesc) == 48, "IvpLoadSourceDesc must be 48 bytes");

// OPEN / INFO result, written to output buffer [0].
//
// The level table is deliberately NOT repeated here: PROBE already reported it,
// and carrying the same variable-length array in two opcodes invites the two
// copies to disagree. INFO exists to describe the live instance, so it reports
// only state that changes after OPEN.
typedef struct IvpLoadInstanceDesc
{
    uint32_t struct_size;
    uint32_t contract_version;
    uint32_t handle;
    uint32_t capabilities;    /* IVP_LOAD_CAP_* */
    uint32_t backend_active;  /* IVP_LOAD_BACKEND_* actually serving calls */
    uint32_t flags;           /* reserved, must be 0 */
    uint32_t reserved;
    uint64_t width;
    uint64_t height;
    uint64_t pixel_count;
    uint64_t cpu_budget_bytes;
    uint64_t gpu_budget_bytes;
    uint64_t cpu_cache_bytes;
    uint64_t gpu_cache_bytes;
    uint64_t cache_hits;
    uint64_t cache_misses;
    uint64_t hardware_fallbacks;
    uint32_t last_decode_us;
    uint32_t last_view_us;
    uint64_t cpu_peak_bytes;  /* peak CPU bytes, decoder scratch included */
    uint64_t gpu_peak_bytes;  /* peak GPU bytes, surfaces and staging included */
} IvpLoadInstanceDesc;

IVP_STATIC_ASSERT(sizeof(IvpLoadInstanceDesc) == 136, "IvpLoadInstanceDesc must be 136 bytes");

// One prefetch hint. PREFETCH carries a header plus a trailing array of these
// packed into the same config blob.
typedef struct IvpLoadPrefetchItem
{
    uint32_t level;
    uint32_t tile_x;
    uint32_t tile_y;
    uint32_t flags; /* reserved, must be 0 */
} IvpLoadPrefetchItem;

IVP_STATIC_ASSERT(sizeof(IvpLoadPrefetchItem) == 16, "IvpLoadPrefetchItem must be 16 bytes");

// PREFETCH configuration (IVP_LOAD_CONFIG_PREFETCH), followed by item_count
// IvpLoadPrefetchItem records in the same blob.
typedef struct IvpLoadPrefetchRequest
{
    uint32_t struct_size;
    uint32_t handle;
    uint32_t item_count;
    uint32_t reserved;
} IvpLoadPrefetchRequest;

IVP_STATIC_ASSERT(sizeof(IvpLoadPrefetchRequest) == 16, "IvpLoadPrefetchRequest must be 16 bytes");

// READ_VIEW configuration (IVP_LOAD_CONFIG_READ_VIEW).
//
// Viewport coordinates are level 0 source pixels, origin top-left, x right,
// y down, pixel centres at (x + 0.5, y + 0.5). double is used because a
// 100k x 100k image needs sub-pixel panning and fine zoom ratios; non-finite
// values and negative extents are rejected with IVP_STATUS_INVALID_ARGUMENT.
typedef struct IvpLoadViewRequest
{
    uint32_t struct_size;
    uint32_t handle;
    uint64_t view_id;           /* host gesture generation; stale work is dropped */
    double src_x;               /* viewport top-left in level 0 pixels */
    double src_y;
    double src_width;           /* viewport extent in source pixels, may be fractional */
    double src_height;
    uint32_t dst_width;         /* requested on-screen viewport size */
    uint32_t dst_height;
    uint32_t format;            /* IVP_FORMAT_*; UNKNOWN = plugin picks a display format */
    uint32_t rotation;          /* 0/90/180/270, clockwise, about the viewport centre */
    uint32_t filter;            /* IVP_LOAD_FILTER_* */
    uint32_t quality;           /* IVP_LOAD_QUALITY_* */
    uint32_t flags;             /* IVP_LOAD_VIEW_* */
    uint32_t preferred_backend; /* IVP_LOAD_BACKEND_* */
    uint32_t color_space;       /* 0 = default/sRGB */
    uint32_t reserved;
} IvpLoadViewRequest;

IVP_STATIC_ASSERT(sizeof(IvpLoadViewRequest) == 88, "IvpLoadViewRequest must be 88 bytes");

// Optional READ_VIEW output metadata, output buffer [1] as IVP_FORMAT_BYTES.
typedef struct IvpLoadViewInfo
{
    uint32_t struct_size;
    uint32_t level;            /* level actually used as the main source */
    uint32_t flags;            /* IVP_LOAD_INFO_* */
    uint32_t quality_achieved; /* IVP_LOAD_QUALITY_* actually delivered */
    uint64_t source_bytes;     /* compressed bytes read for this request */
    uint64_t tiles_hit;
    uint64_t tiles_decoded;
    uint64_t tiles_missing;
    uint32_t elapsed_us;       /* whole request, plugin entry to last pixel */
    /* Microseconds this request spent acquiring tiles: cache lookups plus the
       reads and decodes that were misses, across the worker pool, so it is wall
       time and not summed thread time. elapsed_us - decode_us is therefore what
       sampling, blending and assembly cost together -- the split a host needs to
       tell "still paying for decode" from "paying for resampling", e.g. when
       deciding whether a pan is cheap enough to re-render at full quality.
       Zero when the request had no tile to acquire. Was a reserved dword while
       the contract was 3; hosts that predate contract 4 read it as 0. */
    uint32_t decode_us;
} IvpLoadViewInfo;

IVP_STATIC_ASSERT(sizeof(IvpLoadViewInfo) == 56, "IvpLoadViewInfo must be 56 bytes");

// ---------------------------------------------------------------------------
// Buffer conventions
// ---------------------------------------------------------------------------
//
// PROBE      : config IVP_LOAD_CONFIG_PROBE (or IVP_CONFIG_DEFAULT).
//              [0] in  : UTF-8 path (desc.size = bytes, no NUL)
//              [0] out : IvpLoadSourceDesc + level_count IvpLoadLevelDesc
// OPEN       : config IVP_LOAD_CONFIG_OPEN, optionally followed by an
//              IvpLoadOpenRequest when config.size >= sizeof(IvpLoadOpenRequest);
//              an empty config means "plugin defaults".
//              [0] in  : UTF-8 path
//              [0] out : IvpLoadInstanceDesc
// INFO       : config IVP_LOAD_CONFIG_INFO, handle in config or in the request.
//              [0] out : IvpLoadInstanceDesc
// READ_TILE  : config IvpLoadTileRequest.
//              [0] out : pixels; may carry IVP_BUFFER_FLAG_QUERY_SIZE, in which
//                        case the plugin fills only width/height/stride/size/format
// PREFETCH   : config IvpLoadPrefetchRequest + items. No buffers.
// CLOSE      : config IVP_LOAD_CONFIG_CLOSE. No buffers.
// READ_VIEW  : config IvpLoadViewRequest.
//              [0] out : viewport pixels at the requested display size
//              [1] out : optional IvpLoadViewInfo; omit to skip metadata
// SET_BUDGET : config IvpLoadBudgetRequest. No buffers.
//
// READ_VIEW output sizing follows the two-phase rule of the wire protocol: send
// the request once with IVP_BUFFER_FLAG_QUERY_SIZE to learn the exact size
// (NATIVE_CROP may shrink it below dst_width x dst_height), then send it again
// with a buffer of that size, or with a shared-arena output when the handshake
// negotiated IVP_ACK_FLAG_SHARED_ARENA.

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGELOADER_LOADER_CONTRACT_H
