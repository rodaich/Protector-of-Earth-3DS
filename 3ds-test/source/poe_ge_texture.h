#ifndef POE_GE_TEXTURE_H
#define POE_GE_TEXTURE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { POE_GE_TEX_OK=0, POE_GE_TEX_INVALID=1, POE_GE_TEX_UNSUPPORTED=2, POE_GE_TEX_BOUNDS=3 } PoeGeTextureResult;
/* PSP GE PSM: 0..7 direct/indexed, 8 DXT1, 9 DXT3, 10 DXT5.
 * Output is tightly packed RGBA8888. Indexed formats apply the PSP CLUT
 * shift/mask/start fields before palette lookup. Swizzled direct/indexed
 * formats use PSP 16-byte x 8-row blocks; DXT is currently linear-block only.
 */
PoeGeTextureResult poe_ge_texture_decode_ex(const uint8_t *src,size_t src_size,
 uint32_t width,uint32_t height,uint32_t buffer_width,uint8_t format,int swizzled,
 const uint8_t *clut,size_t clut_size,uint8_t clut_format,uint32_t clut_entries,
 uint8_t clut_shift,uint8_t clut_mask,uint8_t clut_start,
 uint8_t *rgba,size_t rgba_size);
PoeGeTextureResult poe_ge_texture_decode(const uint8_t *src,size_t src_size,
 uint32_t width,uint32_t height,uint32_t buffer_width,uint8_t format,int swizzled,
 const uint8_t *clut,size_t clut_size,uint8_t clut_format,uint32_t clut_entries,
 uint8_t *rgba,size_t rgba_size);
#ifdef __cplusplus
}
#endif
#endif
