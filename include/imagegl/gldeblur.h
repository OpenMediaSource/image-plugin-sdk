#ifndef GLDEBLUR_H
#define GLDEBLUR_H

#include "glbackend.h"

namespace ImageGL
{

/**
 * @brief Deblur algorithm exposed by the GPU deblur stage.
 */
typedef enum GlDeblurMode
{
    GL_DEBLUR_OFF = 0,
    GL_DEBLUR_ORIGINAL = 1,
    GL_DEBLUR_DOG = 2
} GlDeblurMode;

/**
 * @brief Configuration for the GPU deblur stage.
 *
 * Set struct_size to sizeof(GlDeblurConfig) (0 is also accepted). Strings are
 * copied by GlDeblurConfigure() and may be released immediately.
 *
 * chain: optional comma or whitespace separated shader chain. When non-empty
 *        it overrides mode and runs in the given order. The chain must
 *        preserve the image dimensions.
 */
typedef struct GlDeblurConfig
{
    int struct_size;
    int enabled;
    GlDeblurMode mode;
    const char* chain;
    GlGpuBackend backend;
    int max_texture_mb;
    int debug_log;
} GlDeblurConfig;

int GlDeblurConfigure(const GlDeblurConfig* config);
int GlDeblurGetConfig(GlDeblurConfig* out);
void GlDeblurResetConfig(void);

bool GlDeblurIsAvailable(void);
const char* GlDeblurLastError(void);

/**
 * @brief Run the configured deblur stage on RGBA8 pixels.
 *
 * Source and destination must have the same dimensions. The implementation
 * acquires the headless OpenGL context when necessary and requires OpenGL 3.3.
 *
 * @return 0 on success, -1 on failure/disabled.
 */
int GlDeblur(const unsigned char* src, int width, int height,
             unsigned char* dst);

} // namespace ImageGL

#endif // GLDEBLUR_H
