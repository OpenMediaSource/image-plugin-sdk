#ifndef GLFORMATTRANS_H
#define GLFORMATTRANS_H

#include <cstddef>

namespace ImageGL
{

/**
 * @brief Last GPU format conversion error.
 */
const char* GlFormatLastError(void);

/**
 * @brief Convert raw pixels between ImgFormats on the GPU.
 *
 * The interface accepts an arbitrary source/destination format pair. The
 * current implementation supports every source format that has a conversion
 * shader (query with GlFormatConvertSupported()) for the RGBA8 / RGB24
 * destinations. RGBA and RGB24 sources can additionally be encoded to NV12,
 * P010 and YUYV (IMAGE_FORMAT_YUY2); other destination pairs fail with a
 * descriptive GlFormatLastError() message.
 *
 * The implementation acquires the headless OpenGL context when necessary and
 * restores the previous context on return. @p srcFormat / @p dstFormat use the
 * numeric values from Format::ImgFormat (imageformat.h).
 *
 * @param src       Raw source pixels.
 * @param srcFormat Source pixel format.
 * @param width     Image width in pixels.
 * @param height    Image height in pixels.
 * @param dst       Destination buffer, sized with GlFormatConvertOutputSize().
 * @param dstFormat Destination pixel format.
 * @return 0 on success, -1 on failure (see GlFormatLastError()).
 */
int GlFormatConvert(const unsigned char* src, int srcFormat,
                    int width, int height,
                    unsigned char* dst, int dstFormat);

/**
 * @brief Bytes required in the destination buffer for a conversion.
 *
 * RGBA8: width * height * 4. RGB24: width * height * 3. NV12:
 * width * height * 3 / 2. P010: width * height * 3. YUYV: width * height * 2.
 * YUV sizes assume even dimensions (YUYV only requires an even width) and
 * return 0 otherwise. Rows are tightly packed (GL_PACK_ALIGNMENT 1).
 */
size_t GlFormatConvertOutputSize(int width, int height, int dstFormat);

/**
 * @brief Whether this build can convert @p srcFormat to @p dstFormat on the GPU.
 *
 * True when the source format has a conversion shader and the destination is
 * RGBA8 or RGB24, or when the source is RGBA/RGB24 and the destination is
 * NV12, P010 or YUYV.
 */
bool GlFormatConvertSupported(int srcFormat, int dstFormat);

} // namespace ImageGL

#endif // GLFORMATTRANS_H
