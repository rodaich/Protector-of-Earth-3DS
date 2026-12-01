#ifndef POE_GE_TEXTURE_H
#define POE_GE_TEXTURE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { POE_GE_TEX_OK=0, POE_GE_TEX_INVALID=1, POE_GE_TEX_UNSUPPORTED=2, POE_GE_TEX_BOUNDS=3 } PoeGeTextureResult;
/* PSP GE formats 0..7: 5650, 5551, 4444, 8888, T4, T8, T16, T32.
 * Output is tightly packed RGBA8888. CLUT entries use the selected direct
 * color format (0..3). Swizzled input follows PSP 16-byte x 8-row blocks.
 */
PoeGeTextureResult poe_ge_texture_decode(const uint8_t *src,size_t src_size,
 uint32_t width,uint32_t height,uint32_t buffer_width,uint8_t format,int swizzled,
 const uint8_t *clut,size_t clut_size,uint8_t clut_format,uint32_t clut_entries,
 uint8_t *rgba,size_t rgba_size);
#ifdef __cplusplus
}
#endif
#endif
