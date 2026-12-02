#ifndef GLPOSTPROCESS_H
#define GLPOSTPROCESS_H

#include "glbackend.h"
#include "gldenoise.h"

namespace ImageGL
{

/**
 * @brief Sharpening algorithm exposed by the video post-processing stage.
 */
typedef enum GlSharpenMode
{
    GL_SHARPEN_OFF = 0,
    GL_SHARPEN_DEBLUR_ORIGINAL = 1,
    GL_SHARPEN_DEBLUR_DOG = 2
} GlSharpenMode;

/**
 * @brief Single-pass image effect from the process shader collection.
 *
 * These effects run at the end of the built-in post-processing chain and use
 * the shader defaults for their optional parameters.
 */
typedef enum GlProcessMode
{
    GL_PROCESS_OFF = 0,
    GL_PROCESS_DEFAULT_CODE = 1,
    GL_PROCESS_CRT_SCREEN = 2,
    GL_PROCESS_GAUSSIAN_BLUR = 3,
    GL_PROCESS_BLOOM = 4,
    GL_PROCESS_GRAYSCALE = 5,
    GL_PROCESS_BOX_BLUR = 6,
    GL_PROCESS_CONVOLUTION = 7,
    GL_PROCESS_NOISE_REMOVER = 8,
    GL_PROCESS_RGBA = 9,
    GL_PROCESS_CARTOON = 10,
    GL_PROCESS_EMBOSS_WHITE = 11,
    GL_PROCESS_BUMP = 12,
    GL_PROCESS_MOTION_BLUR = 13,
    GL_PROCESS_RADIAL_BLUR = 14,
    GL_PROCESS_VIGNETTE = 15,
    GL_PROCESS_SEPIA = 16,
    GL_PROCESS_INVERSION = 17,
    GL_PROCESS_FISH_EYE = 18,
    GL_PROCESS_BARREL = 19,
    GL_PROCESS_ANTI_FISH_EYE = 20,
    GL_PROCESS_OUTLINES_WHITE = 21,
    GL_PROCESS_COMIC = 22,
    GL_PROCESS_SIMPLE_CARTOON = 23,
    GL_PROCESS_MONOCHROME_PALETTE = 24,
    GL_PROCESS_CGA_PALETTE = 25,
    GL_PROCESS_EGA_PALETTE = 26,
    GL_PROCESS_VGA_PALETTE = 27
} GlProcessMode;

/**
 * @brief Configuration for the GPU video post-processing stage.
 *
 * Set struct_size to sizeof(GlVideoPostConfig) (0 is also accepted). Strings
 * are copied by GlVideoPostProcessConfigure().
 *
 * The built-in chain runs denoise first, then sharpening, then the process
 * effect. When chain is non-empty it overrides denoise/sharpen/process and
 * runs in the given order. The chain must preserve the image dimensions.
 */
typedef struct GlVideoPostConfig
{
    int struct_size;
    int enabled;
    GlDenoiseMode denoise;
    GlSharpenMode sharpen;
    GlProcessMode process;
    const char* chain;
    GlGpuBackend backend;
    int max_texture_mb;
    int debug_log;
} GlVideoPostConfig;

int GlVideoPostProcessConfigure(const GlVideoPostConfig* config);
int GlVideoPostProcessGetConfig(GlVideoPostConfig* out);
void GlVideoPostProcessResetConfig(void);

bool GlVideoPostProcessIsAvailable(void);
const char* GlVideoPostProcessLastError(void);

/**
 * @brief Run the configured video post-processing stage on RGBA8 pixels.
 *
 * Source and destination must have the same dimensions. The implementation
 * acquires the headless OpenGL context when necessary.
 *
 * @return 0 on success, -1 on failure/disabled.
 */
int GlVideoPostProcess(const unsigned char* src, int width, int height,
                       unsigned char* dst);

} // namespace ImageGL

#endif // GLPOSTPROCESS_H
