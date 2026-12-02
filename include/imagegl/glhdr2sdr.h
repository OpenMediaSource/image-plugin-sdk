#ifndef GLHDR2SDR_H
#define GLHDR2SDR_H

#include <cstddef>
#include <cstdint>

namespace ImageGL
{

/**
 * @brief Transfer function of the HDR source samples.
 */
typedef enum GlHdr2SdrTransfer
{
    GL_HDR2SDR_TRANSFER_PQ = 0,    /* SMPTE ST 2084 (HDR10) */
    GL_HDR2SDR_TRANSFER_HLG = 1,   /* ITU-R BT.2100 HLG */
    GL_HDR2SDR_TRANSFER_LINEAR = 2 /* Radiance linear, 1.0 = 100 nits */
} GlHdr2SdrTransfer;

/**
 * @brief Tone mapping operator.
 */
typedef enum GlHdr2SdrOperator
{
    GL_HDR2SDR_BT2390 = 0,
    GL_HDR2SDR_REINHARD = 1,
    GL_HDR2SDR_NONE = 2
} GlHdr2SdrOperator;

/**
 * @brief HDR to SDR tone mapping parameters.
 *
 * The structure is versioned by @ref struct_size. A caller may pass 0 for
 * struct_size when configuring, and should pass sizeof(GlHdr2SdrConfig) when
 * reading the current configuration.
 *
 * The defaults match ImageHdr::MakeDefaultToneMapOptions(): enabled, BT.2390,
 * a 100-nit SDR target, automatic source peak and zero exposure.
 */
typedef struct GlHdr2SdrConfig
{
    int struct_size;
    int enabled;
    GlHdr2SdrOperator op;
    float target_nits;      /* SDR diffuse white, 1..10000 */
    float source_peak_nits; /* 0 = measure the content */
    float exposure;         /* exposure compensation in stops */
} GlHdr2SdrConfig;

/**
 * @brief Set the parameters used by the tone mapping entry points.
 *
 * Invalid values leave the previous configuration unchanged.
 *
 * @return 0 on success, -1 on failure (see GlHdr2SdrLastError()).
 */
int GlHdr2SdrConfigure(const GlHdr2SdrConfig* config);

/**
 * @brief Read the current tone mapping parameters.
 *
 * @return 0 on success, -1 on failure (see GlHdr2SdrLastError()).
 */
int GlHdr2SdrGetConfig(GlHdr2SdrConfig* out);

/**
 * @brief Restore the default tone mapping parameters.
 */
void GlHdr2SdrResetConfig(void);

/**
 * @brief Whether this build can run the GPU tone mapping pass.
 *
 * This checks the process-wide GPU switch, the headless OpenGL 3.3 context
 * and the tone mapping shader. The current config's enabled flag is not
 * checked; the entry points reject a disabled config themselves.
 */
bool GlHdr2SdrIsAvailable(void);

/**
 * @brief Last tone mapping error for the calling thread.
 */
const char* GlHdr2SdrLastError(void);

/**
 * @brief Bytes required for the output of the tone mapping entry points.
 *
 * @param dstChannels 3 (RGB24) or 4 (RGBA); any other value returns 0.
 */
size_t GlHdr2SdrOutputSize(int width, int height, int dstChannels);

/**
 * @brief Tone map 16-bit PQ/HLG samples to 8-bit sRGB on the GPU.
 *
 * The source samples are raw integers in the low bits (0..(1<<bits)-1), not
 * left-aligned. The output is tightly packed and top-down. Alpha is copied
 * through for RGBA input; three-channel input writes an opaque alpha.
 *
 * @param src             Interleaved samples, srcChannels per pixel.
 * @param width           Image width in pixels.
 * @param height          Image height in pixels.
 * @param srcChannels     3 (RGB) or 4 (RGBA).
 * @param srcStride       Bytes per source row; 0 means tightly packed.
 * @param bitsPerChannel  Significant bits (9..16).
 * @param bt2020Primaries True when the source uses BT.2020 primaries.
 * @param transfer        GL_HDR2SDR_TRANSFER_PQ or _HLG.
 * @param dst             [out] Interleaved 8-bit output.
 * @param dstChannels     3 (RGB24) or 4 (RGBA).
 * @return 0 on success, -1 on failure (see GlHdr2SdrLastError()).
 */
int GlToneMapHdr2Sdr(const uint16_t* src, int width, int height,
                      int srcChannels, int srcStride, int bitsPerChannel,
                      bool bt2020Primaries, GlHdr2SdrTransfer transfer,
                      unsigned char* dst, int dstChannels);

/**
 * @brief Tone map Radiance linear float pixels to 8-bit sRGB on the GPU.
 *
 * 1.0 is treated as diffuse white (100 nits). Alpha follows the CPU reference:
 * Radiance alpha is sRGB encoded, while three-channel input writes opaque
 * alpha.
 *
 * @param src         Interleaved linear floats, srcChannels per pixel.
 * @param width       Image width in pixels.
 * @param height      Image height in pixels.
 * @param srcChannels 3 (RGB) or 4 (RGBA).
 * @param dst         [out] Interleaved 8-bit output.
 * @param dstChannels 3 (RGB24) or 4 (RGBA).
 * @return 0 on success, -1 on failure (see GlHdr2SdrLastError()).
 */
int GlToneMapRadiance2Sdr(const float* src, int width, int height,
                           int srcChannels, unsigned char* dst,
                           int dstChannels);

} // namespace ImageGL

#endif // GLHDR2SDR_H
