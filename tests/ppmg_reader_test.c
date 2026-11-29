#include "poe_mesh.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    FILE *f;
    PoeMesh mesh;
    int valid;
    int expect_invalid = argc > 2 && strcmp(argv[2], "reject") == 0;
    if (argc < 2) return 10;
    f = fopen(argv[1], "rb");
    if (!f) return 11;
    valid = poe_mesh_read(f, &mesh);
    fclose(f);
    if (expect_invalid) {
        if (valid) poe_mesh_free(&mesh);
        return valid ? 1 : 0;
    }
    if (!valid) return 2;
    if (mesh.vertex_count != 3 || mesh.triangle_count != 1) {
        poe_mesh_free(&mesh);
        return 3;
    }
    poe_mesh_free(&mesh);
    return 0;
}
