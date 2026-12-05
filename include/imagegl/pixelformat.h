#ifndef GLPIXELFORMAT_H
#define GLPIXELFORMAT_H

namespace ImageGL
{

/**
 * @brief The pixel layouts the ImageGL GPU stages accept and produce.
 *
 * This is ImageGL's own vocabulary, deliberately not ImageViewer's
 * Format::ImgFormat. That enum is the application's dictionary (file formats,
 * every YUV sub-sampling, Bayer patterns, packed RGB variants); the GPU path
 * only ever handles the layouts below, and anything else is converted on the
 * application side before the pixels are handed over. Keeping a separate enum
 * means adding a format to ImageViewer never changes this API, and anything
 * unsupported is rejected with a clear error instead of being mis-rendered.
 *
 * The numeric values are part of the contract with image-plugin-sdk's
 * IVP_FORMAT_* constants, so a plugin can cast an opcode payload straight to
 * PixelFormat. Do not renumber; add new values at the end of a group.
 */
enum class PixelFormat : int
{
    Unknown = 0,

    RGBA8 = 1,     // 4 components x 8 bit, packed
    RGB8 = 2,      // 3 components x 8 bit, packed
    BGRA8 = 3,
    BGR8 = 4,
    GRAY8 = 5,     // 1 x 8 bit
    GRAY16 = 6,    // 1 x 16 bit

    NV12 = 16,     // Y plane + interleaved UV, 4:2:0, 8 bit per sample
    NV21 = 17,     // same layout, V before U
    I420 = 18,     // Y / U / V planes, 4:2:0, 8 bit
    YUY2 = 19,     // packed 4:2:2: Y0 U Y1 V
    P010 = 20,     // 10 bit 4:2:0 stored in 16 bit containers
    RGB10LE = 21,  // packed 3 x 10 bit in 16 bit LE containers (HDR10 output)
};

} // namespace ImageGL

#endif // GLPIXELFORMAT_H
