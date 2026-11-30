#ifndef POE_TEXTURE_H
#define POE_TEXTURE_H
#include <stdint.h>
#include <stdio.h>
typedef struct {
    uint16_t width, height, gpu_width, gpu_height;
    uint32_t data_size;
    uint8_t *pixels; /* GPU_RGBA8 byte order: A, B, G, R */
} PoeTextureAsset;
int poe_texture_read(FILE *stream, PoeTextureAsset *out);
void poe_texture_free(PoeTextureAsset *asset);
#endif
