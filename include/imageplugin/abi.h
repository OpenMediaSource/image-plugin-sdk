#ifndef IMAGEPLUGIN_ABI_H
#define IMAGEPLUGIN_ABI_H

// ImagePluginSDK — stable C ABI between the ImageViewer host and image plugins.
//
// Rules for every type and function in this header:
//   * Only plain-old-data (POD) types cross the module boundary.
//   * Never pass STL containers, exceptions, or ownership of heap memory.
//   * Buffers are allocated by the caller; the plugin never stores them.
//   * Fields are only appended; never reorder or remove. Bump
//     IV_PLUGIN_ABI_VERSION for any breaking change.

#include <cstddef>
#include <cstdint>

#include "imagegl/glbackend.h"
#include "imagegl/gldeblur.h"
#include "imagegl/gldenoise.h"
#include "imagegl/glformattrans.h"
#include "imagegl/glhdr2sdr.h"
#include "imagegl/glheadless.h"
#include "imagegl/glpostprocess.h"
#include "imagegl/glrestore.h"
#include "imagegl/glscale.h"
#include "imagegl/glsdr2hdr.h"
#include "imagegl/glwatermark.h"

#define IV_PLUGIN_ABI_VERSION 1

#if defined(_WIN32)
#  define IV_PLUGIN_EXPORT __declspec(dllexport)
#else
#  define IV_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

extern "C" {

// -------------------------------------------------------------------------
// License
// -------------------------------------------------------------------------

typedef enum IvLicenseState
{
    IV_LICENSE_MISSING = 0,
    IV_LICENSE_VALID = 1,
    IV_LICENSE_EXPIRED = 2,
    IV_LICENSE_MACHINE_MISMATCH = 3,
    IV_LICENSE_INVALID = 4,
    IV_LICENSE_ERROR = 5
} IvLicenseState;

// Feature bits reserved for per-feature licensing. The first release licenses
// the whole GPU plugin, so a valid code sets IV_LICENSE_FEATURE_ALL.
enum
{
    IV_LICENSE_FEATURE_ALL = 0x1
};

typedef struct IvLicenseInfo
{
    int struct_size;
    int state;                 // IvLicenseState
    unsigned int features;     // IV_LICENSE_FEATURE_* bitmask
    int64_t expires_at;        // unix seconds, 0 = perpetual
    char machine_id[65];       // NUL-terminated
    char edition[32];          // NUL-terminated, e.g. "gpu"
} IvLicenseInfo;

// -------------------------------------------------------------------------
// Plugin descriptor / entry points
// -------------------------------------------------------------------------

typedef struct IvPluginDescriptor
{
    uint32_t abi_version;
    uint32_t struct_size;
    const char* name;          // "imageviewer.gpu"
    const char* version;       // informational, e.g. "1.0.0"
    const char* license_file;  // default license file name, e.g. "gpu.lic"
} IvPluginDescriptor;

// GPU service table. Function pointers mirror the public ImageGL API; the
// plugin implements them and the host calls them through this table.
typedef struct IvGpuApi
{
    uint32_t struct_size;

    // Process-wide GPU switch.
    void (*set_gpu_enabled)(bool enabled);
    bool (*gpu_enabled)(void);

    // Headless OpenGL context.
    int (*headless_init)(void);
    void (*headless_shutdown)(void);
    bool (*headless_available)(void);
    bool (*make_headless_current)(void);
    void (*make_headless_not_current)(void);

    // Format conversion.
    int (*format_convert)(const unsigned char* src, int src_format,
                          int width, int height,
                          unsigned char* dst, int dst_format);
    size_t (*format_convert_output_size)(int width, int height, int dst_format);
    bool (*format_convert_supported)(int src_format, int dst_format);
    const char* (*format_last_error)(void);

    // Scale.
    int (*scale_configure)(const ImageGL::GlScaleConfig* config);
    int (*scale_get_config)(ImageGL::GlScaleConfig* out);
    void (*scale_reset_config)(void);
    bool (*scale_available)(void);
    const char* (*scale_last_error)(void);
    int (*scale)(const unsigned char* src, int src_w, int src_h,
                 unsigned char* dst, int dst_w, int dst_h);

    // Denoise.
    int (*denoise_configure)(const ImageGL::GlDenoiseConfig* config);
    int (*denoise_get_config)(ImageGL::GlDenoiseConfig* out);
    void (*denoise_reset_config)(void);
    bool (*denoise_available)(void);
    const char* (*denoise_last_error)(void);
    int (*denoise)(const unsigned char* src, int width, int height,
                   unsigned char* dst);

    // Restore.
    int (*restore_configure)(const ImageGL::GlRestoreConfig* config);
    int (*restore_get_config)(ImageGL::GlRestoreConfig* out);
    void (*restore_reset_config)(void);
    bool (*restore_available)(void);
    const char* (*restore_last_error)(void);
    int (*restore)(const unsigned char* src, int width, int height,
                   unsigned char* dst);

    // Deblur.
    int (*deblur_configure)(const ImageGL::GlDeblurConfig* config);
    int (*deblur_get_config)(ImageGL::GlDeblurConfig* out);
    void (*deblur_reset_config)(void);
    bool (*deblur_available)(void);
    const char* (*deblur_last_error)(void);
    int (*deblur)(const unsigned char* src, int width, int height,
                  unsigned char* dst);

    // Video post-process.
    int (*postprocess_configure)(const ImageGL::GlVideoPostConfig* config);
    int (*postprocess_get_config)(ImageGL::GlVideoPostConfig* out);
    void (*postprocess_reset_config)(void);
    bool (*postprocess_available)(void);
    const char* (*postprocess_last_error)(void);
    int (*postprocess)(const unsigned char* src, int width, int height,
                       unsigned char* dst);

    // Text watermark.
    int (*watermark_configure)(const ImageGL::GlWatermarkConfig* config);
    int (*watermark_get_config)(ImageGL::GlWatermarkConfig* out);
    void (*watermark_reset_config)(void);
    bool (*watermark_available)(void);
    const char* (*watermark_last_error)(void);
    int (*watermark)(const unsigned char* src, int width, int height,
                     unsigned char* dst);

    // SDR -> HDR10.
    int (*sdr2hdr_configure)(const ImageGL::GlSdr2HdrConfig* config);
    int (*sdr2hdr_get_config)(ImageGL::GlSdr2HdrConfig* out);
    void (*sdr2hdr_reset_config)(void);
    bool (*sdr2hdr_available)(void);
    const char* (*sdr2hdr_last_error)(void);
    size_t (*sdr2hdr_output_size)(int width, int height);
    int (*sdr2hdr_convert)(const unsigned char* src, int src_format,
                           int width, int height, unsigned char* dst);

    // HDR -> SDR.
    int (*hdr2sdr_configure)(const ImageGL::GlHdr2SdrConfig* config);
    int (*hdr2sdr_get_config)(ImageGL::GlHdr2SdrConfig* out);
    void (*hdr2sdr_reset_config)(void);
    bool (*hdr2sdr_available)(void);
    const char* (*hdr2sdr_last_error)(void);
    size_t (*hdr2sdr_output_size)(int width, int height, int dst_channels);
    int (*hdr2sdr_tone_map)(const uint16_t* src, int width, int height,
                            int src_channels, int src_stride,
                            int bits_per_channel, bool bt2020_primaries,
                            ImageGL::GlHdr2SdrTransfer transfer,
                            unsigned char* dst, int dst_channels);
    int (*hdr2sdr_radiance)(const float* src, int width, int height,
                            int src_channels, unsigned char* dst,
                            int dst_channels);
} IvGpuApi;

typedef struct IvPluginApi
{
    const IvPluginDescriptor* (*descriptor)(void);
    // Returns an opaque plugin instance; destroy it with destroy(). The host
    // never frees this pointer directly.
    void* (*create)(void);
    void (*destroy)(void* instance);
    int (*activate_license)(void* instance, const char* code);
    int (*get_license_info)(void* instance, IvLicenseInfo* out);
    const IvGpuApi* (*gpu_api)(void* instance);
} IvPluginApi;

// The single exported symbol every plugin must provide.
IV_PLUGIN_EXPORT const IvPluginApi* ivPluginGetApi(uint32_t host_abi_version);

} // extern "C"

#endif // IMAGEPLUGIN_ABI_H
