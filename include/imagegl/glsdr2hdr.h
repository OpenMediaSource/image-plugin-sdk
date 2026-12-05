#ifndef GLSDR2HDR_H
#define GLSDR2HDR_H

#include "pixelformat.h"

#include <cstddef>

namespace ImageGL
{

/**
 * @brief HDR10 (PQ10) conversion parameters.
 *
 * The structure is versioned by @ref struct_size. A caller may pass 0 for
 * struct_size when configuring, and should pass sizeof(GlSdr2HdrConfig) when
 * reading the current configuration.
 */
typedef struct GlSdr2HdrConfig
{
    int struct_size;
    int enabled;
    float sdr_white_nits;
    float diffuse_white_nits;
    float peak_nits;
    float highlight_knee;
    float highlight_gamma;
} GlSdr2HdrConfig;

/**
 * @brief Set the parameters used by GlSdr2HdrConvert().
 *
 * Invalid values leave the previous configuration unchanged.
 *
 * @return 0 on success, -1 on failure (see GlSdr2HdrLastError()).
 */
int GlSdr2HdrConfigure(const GlSdr2HdrConfig* config);

/**
 * @brief Read the current HDR conversion parameters.
 *
 * @return 0 on success, -1 on failure (see GlSdr2HdrLastError()).
 */
int GlSdr2HdrGetConfig(GlSdr2HdrConfig* out);

/**
 * @brief Restore the default HDR conversion parameters.
 */
void GlSdr2HdrResetConfig(void);

/**
 * @brief Whether this build can run the GPU HDR conversion.
 *
 * This checks for a headless OpenGL 3.3+ context and compiles the HDR
 * shader. It does not check whether an AV1 encoder is available.
 */
bool GlSdr2HdrIsAvailable(void);

/**
 * @brief Last HDR conversion error for the calling thread.
 */
const char* GlSdr2HdrLastError(void);

/**
 * @brief Bytes required for the packed RGB10 output of GlSdr2HdrConvert().
 *
 * The result is width * height * 3 * 2, or 0 for invalid dimensions.
 */
size_t GlSdr2HdrConvertOutputSize(int width, int height);

/**
 * @brief Convert an SDR image to HDR10 PQ10 on the GPU.
 *
 * The output is tightly packed RGB, three uint16_t samples per pixel in
 * little-endian byte order, with values in the range 0..1023. Rows are
 * stored top-down. RGBA8 and RGB8 sources are uploaded directly as sRGB;
 * other PixelFormat sources are first converted to RGBA8 with
 * GlFormatConvert().
 *
 * @param src        Source pixels.
 * @param srcFormat  Source PixelFormat value.
 * @param width      Image width in pixels.
 * @param height     Image height in pixels.
 * @param dst        Destination buffer, sized with GlSdr2HdrConvertOutputSize().
 * @return 0 on success, -1 on failure (see GlSdr2HdrLastError()).
 */
int GlSdr2HdrConvert(const unsigned char* src, PixelFormat srcFormat,
                 int width, int height, unsigned char* dst);

} // namespace ImageGL

#endif // GLSDR2HDR_H
