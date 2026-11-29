#ifndef POE_MESH_H
#define POE_MESH_H
#include <stdint.h>
#include <stdio.h>

#define POE_MESH_MAX_VERTICES 4096u
#define POE_MESH_MAX_TRIANGLES 4096u

typedef struct {
    float position[3];
    float normal[3];
    float uv[2];
} PoeMeshVertex;

typedef struct {
    uint16_t index[3];
} PoeMeshTriangle;

typedef struct {
    uint32_t vertex_count;
    uint32_t triangle_count;
    PoeMeshVertex *vertices;
    PoeMeshTriangle *triangles;
} PoeMesh;

/* PPMG v1 reader adapted from the bounded reader layout in
 * Alexispher/pocketport-anything (MIT License, Copyright 2026 Hcvll).
 * It validates all lengths, indices and floating-point values. */
int poe_mesh_read(FILE *stream, PoeMesh *mesh);
void poe_mesh_free(PoeMesh *mesh);

#endif
