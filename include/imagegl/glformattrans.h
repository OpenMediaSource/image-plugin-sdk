#ifndef GLFORMATTRANS_H
#define GLFORMATTRANS_H

#include "pixelformat.h"

#include <cstddef>

namespace ImageGL
{

/**
 * @brief Last GPU format conversion error.
 */
const char* GlFormatLastError(void);

/**
 * @brief Convert raw pixels between PixelFormat layouts on the GPU.
 *
 * Supported source formats are the ones with a conversion shader (query with
 * GlFormatConvertSupported()); they can be rendered to RGBA8 or RGB8. RGBA8 and
 * RGB8 sources can additionally be encoded to NV12, P010 and YUY2. Any other
 * pair fails with a descriptive GlFormatLastError() message - converting an
 * unsupported layout is the caller's job, not something this plugin guesses at.
 *
 * The implementation acquires the headless OpenGL context when necessary and
 * restores the previous context on return.
 *
 * @param src        Raw source pixels.
 * @param srcFormat  Source pixel format.
 * @param width      Image width in pixels.
 * @param height     Image height in pixels.
 * @param srcStride  Bytes between row starts; 0 means tightly packed. A padded
 *                   stride is only accepted for single-plane (packed) formats.
 * @param dst        Destination buffer, sized with GlFormatConvertOutputSize().
 * @param dstFormat  Destination pixel format.
 * @param dstStride  Bytes between output row starts; 0 means tightly packed.
 *                   Only single-plane destinations support a padded stride.
 * @return 0 on success, -1 on failure (see GlFormatLastError()).
 */
int GlFormatConvert(const unsigned char* src, PixelFormat srcFormat,
                    int width, int height, size_t srcStride,
                    unsigned char* dst, PixelFormat dstFormat,
                    size_t dstStride);

/**
 * @brief Bytes required in the destination buffer for a conversion.
 *
 * RGBA8: width * height * 4. RGB8: width * height * 3. NV12:
 * width * height * 3 / 2. P010: width * height * 3. YUY2: width * height * 2.
 * The YUV sizes assume even dimensions (YUY2 only requires an even width) and
 * return 0 otherwise. With @p dstStride != 0 the result is stride * height.
 */
size_t GlFormatConvertOutputSize(PixelFormat dst, int width, int height,
                                 size_t dstStride = 0);

/**
 * @brief Whether this build can convert @p srcFormat to @p dstFormat on the GPU.
 *
 * True when the source format has a conversion shader and the destination is
 * RGBA8 or RGB8, or when the source is RGBA8/RGB8 and the destination is NV12,
 * P010 or YUY2.
 */
bool GlFormatConvertSupported(PixelFormat src, PixelFormat dst);

} // namespace ImageGL

#endif // GLFORMATTRANS_H
