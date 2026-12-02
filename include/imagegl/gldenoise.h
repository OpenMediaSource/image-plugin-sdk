#ifndef GLDENOISE_H
#define GLDENOISE_H

#include "glbackend.h"

namespace ImageGL
{

/**
 * @brief Denoise algorithm exposed by the GPU denoise stage.
 */
typedef enum GlDenoiseMode
{
    GL_DENOISE_OFF = 0,
    GL_DENOISE_BILATERAL_MEDIAN = 1,
    GL_DENOISE_BILATERAL_MEAN = 2,
    GL_DENOISE_BILATERAL_MODE = 3
} GlDenoiseMode;

/**
 * @brief Configuration for the GPU denoise stage.
 *
 * Set struct_size to sizeof(GlDenoiseConfig) (0 is also accepted). Strings are
 * copied by GlDenoiseConfigure() and may be released immediately.
 *
 * chain: optional comma or whitespace separated shader chain. When non-empty it
 *        overrides mode and runs in the given order. The chain must preserve
 *        the image dimensions.
 */
typedef struct GlDenoiseConfig
{
    int struct_size;
    int enabled;
    GlDenoiseMode mode;
    const char* chain;
    GlGpuBackend backend;
    int max_texture_mb;
    int debug_log;
} GlDenoiseConfig;

int GlDenoiseConfigure(const GlDenoiseConfig* config);
int GlDenoiseGetConfig(GlDenoiseConfig* out);
void GlDenoiseResetConfig(void);

bool GlDenoiseIsAvailable(void);
const char* GlDenoiseLastError(void);

/**
 * @brief Run the configured denoise stage on RGBA8 pixels.
 *
 * Source and destination must have the same dimensions. The implementation
 * acquires the headless OpenGL context when necessary.
 *
 * @return 0 on success, -1 on failure/disabled.
 */
int GlDenoise(const unsigned char* src, int width, int height,
              unsigned char* dst);

} // namespace ImageGL

#endif // GLDENOISE_H
