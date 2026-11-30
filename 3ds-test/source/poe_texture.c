#include "poe_texture.h"
#include <stdlib.h>
#include <string.h>
#define P2TX_HEADER_SIZE 16u
#define P2TX_VERSION 1u
#define P2TX_FORMAT_ABGR8 1u
#define POE_TEXTURE_MAX_DIMENSION 1024u
static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static int is_power_of_two(uint16_t value) {
    return value >= 8u && value <= POE_TEXTURE_MAX_DIMENSION &&
           (value & (uint16_t)(value - 1u)) == 0;
}
void poe_texture_free(PoeTextureAsset *asset) {
    if (!asset) return;
    free(asset->pixels);
    memset(asset, 0, sizeof(*asset));
}
int poe_texture_read(FILE *stream, PoeTextureAsset *out) {
    uint8_t header[P2TX_HEADER_SIZE];
    uint16_t version, format, width, height, gpu_width, gpu_height;
    uint32_t size;
    uint8_t *pixels;
    if (!stream || !out) return 0;
    memset(out, 0, sizeof(*out));
    if (fread(header, 1, sizeof(header), stream) != sizeof(header)) return 0;
    if (memcmp(header, "P2TX", 4) != 0) return 0;
    version = read_le16(header + 4);
    format = read_le16(header + 6);
    width = read_le16(header + 8);
    height = read_le16(header + 10);
    gpu_width = read_le16(header + 12);
    gpu_height = read_le16(header + 14);
    if (version != P2TX_VERSION || format != P2TX_FORMAT_ABGR8 ||
        width == 0 || height == 0 || width > gpu_width || height > gpu_height ||
        !is_power_of_two(gpu_width) || !is_power_of_two(gpu_height)) return 0;
    size = (uint32_t)gpu_width * (uint32_t)gpu_height * 4u;
    pixels = (uint8_t*)malloc(size);
    if (!pixels) return 0;
    if (fread(pixels, 1, size, stream) != size || fgetc(stream) != EOF || ferror(stream)) {
        free(pixels);
        return 0;
    }
    out->width = width;
    out->height = height;
    out->gpu_width = gpu_width;
    out->gpu_height = gpu_height;
    out->data_size = size;
    out->pixels = pixels;
    return 1;
}
