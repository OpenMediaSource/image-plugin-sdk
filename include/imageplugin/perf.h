#ifndef IMAGEPLUGIN_PERF_H
#define IMAGEPLUGIN_PERF_H

// ImagePluginSDK - plugin performance snapshot (IVP_OP_QUERY_PERF).
//
// The host never derives plugin timings locally: it asks with
// IVP_OP_QUERY_PERF and the plugin serializes this blob into the single
// IVP_FORMAT_BYTES output buffer. One blob, three back-to-back sections:
//
//     IvpPerfHeader
//     IvpPerfRecord[record_count]     // one aggregate per opcode
//     IvpPerfSample[sample_count]     // newest retained samples, seq ascending
//
// Rules:
//   * Fixed-width integers only; the blob is host-endian (both sides are the
//     same machine, pointers never cross the boundary).
//   * `record_size` / `sample_size` are the strides to walk each array with, so
//     a newer plugin may append fields and an older host still parses what it
//     knows. Never reorder or remove fields.
//   * The host must validate the header and every section bound before it
//     trusts a single value; a malformed blob is rejected whole.

#include "configs.h"

#ifdef __cplusplus
extern "C" {
#endif

// 'IVPF' read as a little-endian uint32_t.
#define IVP_PERF_MAGIC 0x46505649u

// Snapshot layout version. Bump only for a breaking change: appended fields are
// covered by record_size/sample_size instead.
#define IVP_PERF_VERSION 1u

#define IVP_PERF_NAME_MAX 32
#define IVP_MAX_PERF_RECORDS 32

// A plugin that keeps more than 512 samples is free to, but the reference ring
// is 512; hosts size their output buffer around that.
#define IVP_PERF_REFERENCE_SAMPLES 512

enum
{
    // Sample ring did not fit the output capacity and was cut on a record
    // boundary.
    IVP_PERF_FLAG_TRUNCATED = 0x1,
    // gpu_* fields carry real GPU time; when clear they are 0 by definition and
    // the host must hide the GPU column instead of drawing zeros.
    IVP_PERF_FLAG_GPU_TIMING = 0x2
};

typedef struct IvpPerfHeader
{
    uint32_t magic;          // IVP_PERF_MAGIC
    uint32_t version;        // IVP_PERF_VERSION
    uint32_t struct_size;    // sizeof(IvpPerfHeader)
    uint32_t record_size;    // stride of IvpPerfRecord[]
    uint32_t record_count;
    uint32_t sample_size;    // stride of IvpPerfSample[]
    uint32_t sample_count;
    uint32_t flags;          // IVP_PERF_FLAG_*
    uint64_t uptime_us;      // plugin instance age
    uint64_t total_calls;    // every opcode since creation or last reset
    uint64_t dropped_samples;
    uint32_t capabilities;   // reserved: optional sampling features
    uint32_t reserved;
} IvpPerfHeader;

IVP_STATIC_ASSERT(sizeof(IvpPerfHeader) == 64, "IvpPerfHeader must be 64 bytes");

// Per-opcode aggregate. `count` counts completed calls including failures;
// failures is a subset of it, not an addition. Average is total_us / count: it is
// not stored, so the two figures can never disagree.
typedef struct IvpPerfRecord
{
    uint32_t struct_size;
    uint32_t opcode;         // IVP_OP_*
    uint64_t count;
    uint64_t failures;
    double last_us;
    double min_us;
    double max_us;
    double total_us;
    double gpu_last_us;      // 0 when unavailable
    double gpu_total_us;
    char name[IVP_PERF_NAME_MAX];   // "scale", "sdr2hdr", ...; empty if unknown
} IvpPerfRecord;

IVP_STATIC_ASSERT(sizeof(IvpPerfRecord) == 104, "IvpPerfRecord must be 104 bytes");

// One retained call. `start_us` is the plugin's own steady clock and is only
// meaningful relative to other samples from the same instance.
typedef struct IvpPerfSample
{
    uint32_t struct_size;
    uint32_t opcode;
    uint64_t seq;            // monotonic per instance; hosts dedupe on it
    uint64_t start_us;
    uint64_t duration_us;
    uint64_t gpu_us;         // 0 when unavailable
} IvpPerfSample;

IVP_STATIC_ASSERT(sizeof(IvpPerfSample) == 40, "IvpPerfSample must be 40 bytes");

// Recommended output capacity: header + 10 aggregates + a full reference ring.
#define IVP_PERF_SNAPSHOT_BYTES \
    (sizeof(IvpPerfHeader) + IVP_MAX_PERF_RECORDS * sizeof(IvpPerfRecord) + \
     IVP_PERF_REFERENCE_SAMPLES * sizeof(IvpPerfSample))

#ifdef __cplusplus
} // extern "C"
#endif

#endif // IMAGEPLUGIN_PERF_H
