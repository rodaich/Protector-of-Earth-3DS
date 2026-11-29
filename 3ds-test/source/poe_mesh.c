#include "poe_mesh.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(FILE *f, void *out, size_t size) {
    return fread(out, 1, size, f) == size;
}
static uint16_t le16(const unsigned char *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static float lefloat(const unsigned char *p) {
    uint32_t bits = le32(p);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

void poe_mesh_free(PoeMesh *mesh) {
    if (!mesh) return;
    free(mesh->vertices);
    free(mesh->triangles);
    memset(mesh, 0, sizeof(*mesh));
}

int poe_mesh_read(FILE *f, PoeMesh *out) {
    unsigned char header[16], row[32], tri[6];
    uint32_t nv, nt, i, j;
    if (!f || !out || sizeof(float) != 4) return 0;
    memset(out, 0, sizeof(*out));
    if (!read_exact(f, header, sizeof(header)) || memcmp(header, "PPMG", 4) ||
        le16(header+4) != 1 || le16(header+6) != 0) return 0;
    nv = le32(header+8);
    nt = le32(header+12);
    if (nv < 3 || nv > POE_MESH_MAX_VERTICES ||
        nt < 1 || nt > POE_MESH_MAX_TRIANGLES) return 0;
    out->vertices = (PoeMeshVertex*)calloc(nv, sizeof(PoeMeshVertex));
    out->triangles = (PoeMeshTriangle*)calloc(nt, sizeof(PoeMeshTriangle));
    if (!out->vertices || !out->triangles) goto fail;
    for (i = 0; i < nv; ++i) {
        if (!read_exact(f, row, sizeof(row))) goto fail;
        for (j = 0; j < 3; ++j) {
            out->vertices[i].position[j] = lefloat(row + j*4);
            out->vertices[i].normal[j] = lefloat(row + 12 + j*4);
            if (!isfinite(out->vertices[i].position[j]) ||
                !isfinite(out->vertices[i].normal[j])) goto fail;
        }
        for (j = 0; j < 2; ++j) {
            out->vertices[i].uv[j] = lefloat(row + 24 + j*4);
            if (!isfinite(out->vertices[i].uv[j])) goto fail;
        }
    }
    for (i = 0; i < nt; ++i) {
        if (!read_exact(f, tri, sizeof(tri))) goto fail;
        for (j = 0; j < 3; ++j) {
            uint16_t index = le16(tri + j*2);
            if (index >= nv) goto fail;
            out->triangles[i].index[j] = index;
        }
    }
    if (fgetc(f) != EOF || ferror(f)) goto fail;
    out->vertex_count = nv;
    out->triangle_count = nt;
    return 1;
fail:
    poe_mesh_free(out);
    return 0;
}
