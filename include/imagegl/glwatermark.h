#ifndef GLWATERMARK_H
#define GLWATERMARK_H

#include "glbackend.h"

namespace ImageGL
{

/**
 * @brief Configuration for the GPU text watermark stage.
 *
 * Set struct_size to sizeof(GlWatermarkConfig) (0 is also accepted). The text
 * string is copied by GlWatermarkConfigure() and may be released immediately.
 *
 * The text is a single line of printable ASCII (32-126). Lowercase letters are
 * rendered in uppercase; unsupported printable characters use '?'. Coordinates
 * use a top-left origin. height is the text height as a fraction of the image
 * height. tile repeats the text using tile_spacing as a gap fraction.
 */
typedef struct GlWatermarkConfig
{
    int struct_size;
    int enabled;
    const char* text;
    int font_pixel_height;      // 0 = default 64; otherwise 8..512
    float color[3];             // RGB, 0..1
    float opacity;              // 0..1, must be greater than 0
    float center_x;             // 0..1
    float center_y;             // 0..1
    float height;               // 0..1, must be greater than 0
    float rotation_degrees;     // clockwise positive
    int tile;                   // 0 = single, 1 = repeat
    float tile_spacing;         // >= 0, relative to text height
    GlGpuBackend backend;
    int max_texture_mb;
    int debug_log;
} GlWatermarkConfig;

/**
 * @brief Apply a new watermark configuration.
 *
 * The configuration is validated before it is installed. On failure the
 * previous configuration is kept and the reason is available through
 * GlWatermarkLastError().
 *
 * @return 0 on success, -1 on invalid arguments/configuration.
 */
int GlWatermarkConfigure(const GlWatermarkConfig* config);

/**
 * @brief Read the active watermark configuration.
 *
 * The text pointer returned in @p out is owned by the library and remains
 * valid until the next GlWatermarkGetConfig() call on the same thread.
 *
 * @return 0 on success, -1 on invalid arguments.
 */
int GlWatermarkGetConfig(GlWatermarkConfig* out);

/**
 * @brief Restore the default watermark configuration (disabled).
 */
void GlWatermarkResetConfig(void);

/**
 * @brief Check whether the watermark shader is available.
 */
bool GlWatermarkIsAvailable(void);

/**
 * @brief Last watermark error.
 */
const char* GlWatermarkLastError(void);

/**
 * @brief Apply the configured watermark to RGBA8 pixels.
 *
 * Source and destination must have the same dimensions. The implementation
 * acquires the headless OpenGL context when necessary and requires OpenGL 3.3.
 * There is no CPU fallback.
 *
 * @return 0 on success, -1 on failure/disabled.
 */
int GlWatermark(const unsigned char* src, int width, int height,
                unsigned char* dst);

} // namespace ImageGL

#endif // GLWATERMARK_H
