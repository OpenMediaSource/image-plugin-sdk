#ifndef GLRESTORE_H
#define GLRESTORE_H

#include "glbackend.h"

namespace ImageGL
{

/**
 * @brief Restore quality preset exposed by the GPU restore stage.
 *
 * The restore stage runs Anime4K CNN/GAN restore filters at the source
 * resolution (no rescaling) to reduce compression artifacts and blur.
 */
typedef enum GlRestoreMode
{
    GL_RESTORE_OFF = 0,
    GL_RESTORE_CNN_M = 1,
    GL_RESTORE_CNN_L = 2,
    GL_RESTORE_CNN_VL = 3,
    GL_RESTORE_CNN_SOFT_M = 4,
    GL_RESTORE_CNN_SOFT_VL = 5,
    GL_RESTORE_GAN_UL = 6
} GlRestoreMode;

/**
 * @brief Configuration for the GPU restore stage.
 *
 * Set struct_size to sizeof(GlRestoreConfig) (0 is also accepted). Strings are
 * copied by GlRestoreConfigure() and may be released immediately.
 *
 * chain: optional comma or whitespace separated shader chain. When non-empty it
 *        overrides mode and runs in the given order. The chain must preserve
 *        the image dimensions. By default the stage runs
 *        Clamp_Highlights followed by the restore shader for the mode.
 */
typedef struct GlRestoreConfig
{
    int struct_size;
    int enabled;
    GlRestoreMode mode;
    const char* chain;
    GlGpuBackend backend;
    int max_texture_mb;
    int debug_log;
} GlRestoreConfig;

int GlRestoreConfigure(const GlRestoreConfig* config);
int GlRestoreGetConfig(GlRestoreConfig* out);
void GlRestoreResetConfig(void);

bool GlRestoreIsAvailable(void);
const char* GlRestoreLastError(void);

/**
 * @brief Run the configured restore stage on RGBA8 pixels.
 *
 * Source and destination must have the same dimensions. The implementation
 * acquires the headless OpenGL context when necessary and requires OpenGL 3.3.
 *
 * @return 0 on success, -1 on failure/disabled.
 */
int GlRestore(const unsigned char* src, int width, int height,
              unsigned char* dst);

} // namespace ImageGL

#endif // GLRESTORE_H
