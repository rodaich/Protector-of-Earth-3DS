#include "poe_mesh.h"
#include <stdio.h>

int main(int argc, char **argv) {
    FILE *f;
    PoeMesh mesh;
    if (argc != 2) {
        fprintf(stderr, "usage: ppmg_file_validator file.ppmg\n");
        return 2;
    }
    f = fopen(argv[1], "rb");
    if (!f) {
        perror(argv[1]);
        return 2;
    }
    if (!poe_mesh_read(f, &mesh)) {
        fprintf(stderr, "PPMG rejected: %s\n", argv[1]);
        fclose(f);
        return 1;
    }
    fclose(f);
    printf("OK %s vertices=%lu triangles=%lu\n", argv[1],
           (unsigned long)mesh.vertex_count,
           (unsigned long)mesh.triangle_count);
    poe_mesh_free(&mesh);
    return 0;
}
