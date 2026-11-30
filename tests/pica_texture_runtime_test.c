#include "poe_texture.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static FILE *make_file(const unsigned char *data, size_t size) {
    FILE *f = tmpfile();
    assert(f);
    assert(fwrite(data, 1, size, f) == size);
    rewind(f);
    return f;
}
int main(void) {
    unsigned char valid[16 + 8 * 8 * 4] = {0};
    PoeTextureAsset asset;
    FILE *f;
    memcpy(valid, "P2TX", 4);
    valid[4] = 1; valid[6] = 1;
    valid[8] = 5; valid[10] = 3;
    valid[12] = 8; valid[14] = 8;
    valid[16] = 0x11;
    f = make_file(valid, sizeof(valid));
    assert(poe_texture_read(f, &asset));
    assert(asset.width == 5 && asset.height == 3);
    assert(asset.gpu_width == 8 && asset.gpu_height == 8);
    assert(asset.data_size == 256 && asset.pixels[0] == 0x11);
    poe_texture_free(&asset);
    fclose(f);
    f = make_file(valid, sizeof(valid) - 1);
    assert(!poe_texture_read(f, &asset));
    fclose(f);
    valid[4] = 2;
    f = make_file(valid, sizeof(valid));
    assert(!poe_texture_read(f, &asset));
    fclose(f);
    valid[4] = 1; valid[12] = 6;
    f = make_file(valid, sizeof(valid));
    assert(!poe_texture_read(f, &asset));
    fclose(f);
    return 0;
}
