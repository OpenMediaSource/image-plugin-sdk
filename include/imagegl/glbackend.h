#ifndef GLBACKEND_H
#define GLBACKEND_H

namespace ImageGL
{

/**
 * @brief Backend selection shared by the GPU image stages.
 */
typedef enum GlGpuBackend
{
    GL_GPU_BACKEND_AUTO = 0,    /* use the GPU pipeline when available */
    GL_GPU_BACKEND_ANIME4K = 1, /* require the Anime4K GPU pipeline */
    GL_GPU_BACKEND_CPU = 2      /* never use the GPU pipeline */
} GlGpuBackend;

/**
 * @brief Process-wide GPU enable switch.
 *
 * Defaults to enabled so library consumers and unit tests are unaffected. The
 * application sets this to false in the Basic edition; every GPU entry point
 * then refuses to run (headless context creation included). High level
 * Image::Im* APIs are CPU-only and do not consult this switch.
 */
void SetGpuEnabled(bool enabled);

/**
 * @brief Whether GPU acceleration is currently permitted.
 */
bool GlGpuEnabled();

} // namespace ImageGL

#endif // GLBACKEND_H
