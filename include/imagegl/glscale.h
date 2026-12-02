#ifndef GLSCALE_H
#define GLSCALE_H

#include "glbackend.h"

namespace ImageGL
{

/**
 * @brief Configuration for the GPU scaling stage.
 *
 * Set struct_size to sizeof(GlScaleConfig) (0 is also accepted). All strings
 * are copied by GlScaleConfigure() and may be released immediately.
 *
 * preset: "off", "hq-a", "hq-b", "hq-c", "hq-d", "fast-a", "fast-b",
 *         "fast-c" or "fast-d". The -d presets lead with the Anime4K
 *         Upscale+Denoise CNN shaders (denoise while upscaling).
 * chain:  optional comma or whitespace separated list of Anime4K shader file
 *         names (for example "Anime4K_Restore_CNN_M,Anime4K_Upscale_CNN_x2_M").
 *         When non-empty the chain overrides preset and runs in the given order.
 * allow_approximate: allow targets that are not an exact 2x/4x scale. The GPU
 *         pipeline runs at the nearest exact factor and the result is resampled
 *         to the requested size on the CPU.
 * max_texture_mb: upper bound for GPU intermediate textures in megabytes
 *         (0 = unlimited).
 * debug_log: write diagnostics to gl_debug.log (0 = off).
 */
typedef struct GlScaleConfig
{
    int struct_size;
    int enabled;
    const char* preset;
    const char* chain;
    GlGpuBackend backend;
    int allow_approximate;
    int max_texture_mb;
    int debug_log;
} GlScaleConfig;

/**
 * @brief Apply a new scaling configuration.
 *
 * The configuration is validated before it is installed. On failure the
 * previous configuration is kept and the reason is available through
 * GlScaleLastError().
 *
 * @return 0 on success, -1 on invalid arguments/configuration.
 */
int GlScaleConfigure(const GlScaleConfig* config);

/**
 * @brief Read the active scaling configuration.
 *
 * String pointers returned in @p out are owned by the library and remain valid
 * until the next GlScaleGetConfig() call on the same thread.
 *
 * @return 0 on success, -1 on invalid arguments.
 */
int GlScaleGetConfig(GlScaleConfig* out);

/**
 * @brief Restore the default scaling configuration (disabled).
 */
void GlScaleResetConfig(void);

/**
 * @brief Check whether the optional GPU scaler shaders are available.
 */
bool GlScaleIsAvailable(void);

/**
 * @brief Last GPU scaling error.
 */
const char* GlScaleLastError(void);

/**
 * @brief Run the configured GPU scaler on RGBA8 pixels.
 *
 * The implementation acquires the headless context when necessary and restores
 * the previous context on return. Targets must be an exact 2x/4x scale unless
 * GlScaleConfig::allow_approximate is set, in which case the GPU pipeline runs
 * at the nearest exact factor and the result is resampled on the CPU.
 *
 * @return 0 on success, -1 on failure/disabled.
 */
int GlScale(const unsigned char* src, int srcW, int srcH,
            unsigned char* dst, int dstW, int dstH);

} // namespace ImageGL

#endif // GLSCALE_H
