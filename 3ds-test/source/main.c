#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include "poe_mesh.h"
#include "poe_texture.h"
#include "ben10_shbin.h"

#define CLEAR_COLOR 0x182638FF
#define DISPLAY_TRANSFER_FLAGS (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

typedef struct { float x, y, z, u, v; } Vertex;

static const Vertex cube_vertices[] = {
    {-0.5f, -0.5f, 0.5f, 0.0f, 0.0f},{0.5f, -0.5f, 0.5f, 0.0f, 0.0f},{0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
    {0.5f, 0.5f, 0.5f, 0.0f, 0.0f},{-0.5f, 0.5f, 0.5f, 0.0f, 0.0f},{-0.5f, -0.5f, 0.5f, 0.0f, 0.0f},
    {-0.5f, -0.5f, -0.5f, 0.0f, 0.0f},{-0.5f, 0.5f, -0.5f, 0.0f, 0.0f},{0.5f, 0.5f, -0.5f, 0.0f, 0.0f},
    {0.5f, 0.5f, -0.5f, 0.0f, 0.0f},{0.5f, -0.5f, -0.5f, 0.0f, 0.0f},{-0.5f, -0.5f, -0.5f, 0.0f, 0.0f},
    {0.5f, -0.5f, -0.5f, 0.0f, 0.0f},{0.5f, 0.5f, -0.5f, 0.0f, 0.0f},{0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
    {0.5f, 0.5f, 0.5f, 0.0f, 0.0f},{0.5f, -0.5f, 0.5f, 0.0f, 0.0f},{0.5f, -0.5f, -0.5f, 0.0f, 0.0f},
    {-0.5f, -0.5f, -0.5f, 0.0f, 0.0f},{-0.5f, -0.5f, 0.5f, 0.0f, 0.0f},{-0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
    {-0.5f, 0.5f, 0.5f, 0.0f, 0.0f},{-0.5f, 0.5f, -0.5f, 0.0f, 0.0f},{-0.5f, -0.5f, -0.5f, 0.0f, 0.0f},
    {-0.5f, 0.5f, -0.5f, 0.0f, 0.0f},{-0.5f, 0.5f, 0.5f, 0.0f, 0.0f},{0.5f, 0.5f, 0.5f, 0.0f, 0.0f},
    {0.5f, 0.5f, 0.5f, 0.0f, 0.0f},{0.5f, 0.5f, -0.5f, 0.0f, 0.0f},{-0.5f, 0.5f, -0.5f, 0.0f, 0.0f},
    {-0.5f, -0.5f, -0.5f, 0.0f, 0.0f},{0.5f, -0.5f, -0.5f, 0.0f, 0.0f},{0.5f, -0.5f, 0.5f, 0.0f, 0.0f},
    {0.5f, -0.5f, 0.5f, 0.0f, 0.0f},{-0.5f, -0.5f, 0.5f, 0.0f, 0.0f},{-0.5f, -0.5f, -0.5f, 0.0f, 0.0f}
};

static DVLB_s *shader_dvlb;
static shaderProgram_s shader_program;
static int u_projection, u_model_view;
static C3D_Mtx projection;
static void *vbo;
static void *mesh_vbo;
static PoeMesh player_mesh;
static C3D_Tex player_texture;
static int player_texture_loaded = 0;
static float player_uv_scale[2] = {1.0f, 1.0f};
static int player_mesh_loaded = 0;
static PrintConsole bottom_console;
static float player_x = 0.0f, player_z = 0.0f;
static float enemy_x = 2.2f, enemy_z = -1.5f;
static int enemy_hp = 5;
static float fps_estimate = 0.0f;
typedef enum { STATE_TITLE, STATE_LEVELS, STATE_PLAYING, STATE_PAUSED, STATE_STAGE_CLEAR, STATE_MESH_VIEWER } GameState;
static GameState game_state = STATE_TITLE;
static int selected_stage = 0;
static int unlocked_stage = 0;
static const char *stage_names[] = {"Canyon Lookout", "City on Edge", "Null Void"};
static const char *stage_status[] = {"DISPONIVEL (amostra R4M)", "BLOQUEADA (assets pendentes)", "BLOQUEADA (assets pendentes)"};

#define CANDIDATE_DIR "sdmc:/3ds/ben10/candidates/meshes"
#define VIEWER_MAX_CANDIDATES 128
static char viewer_files[VIEWER_MAX_CANDIDATES][96];
static int viewer_file_count = 0;
static char viewer_textures[64][96];
static int viewer_texture_count = 0, viewer_texture_selected = -1;
static C3D_Tex viewer_texture;
static int viewer_texture_loaded = 0;
static float viewer_uv_scale[2] = {1.0f, 1.0f};
static int viewer_selected = -1;
static float viewer_yaw = 0.0f, viewer_pitch = 0.0f, viewer_zoom = 1.0f;
static float viewer_center[3] = {0.0f, 0.0f, 0.0f};
static float viewer_scale = 1.0f;
static char viewer_message[96] = "Pressione SELECT no menu para abrir";


static void draw_box(float x, float y, float z, float sx, float sy, float sz,
                     float r, float g, float b) {
    C3D_Mtx model;
    Mtx_Identity(&model);
    Mtx_Translate(&model, -player_x, -2.1f, -7.5f + player_z * 0.35f, true);
    Mtx_Translate(&model, x, y, z, true);
    Mtx_Scale(&model, sx, sy, sz);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_model_view, &model);
    C3D_FixedAttribSet(1, r, g, b, 1.0f);
    C3D_DrawArrays(GPU_TRIANGLES, 0, 36);
}

static void init_scene(void) {
    shader_dvlb = DVLB_ParseFile((u32*)ben10_shbin, ben10_shbin_size);
    shaderProgramInit(&shader_program);
    shaderProgramSetVsh(&shader_program, &shader_dvlb->DVLE[0]);
    C3D_BindProgram(&shader_program);
    u_projection = shaderInstanceGetUniformLocation(shader_program.vertexShader, "projection");
    u_model_view = shaderInstanceGetUniformLocation(shader_program.vertexShader, "modelView");

    C3D_AttrInfo *attrs = C3D_GetAttrInfo();
    AttrInfo_Init(attrs);
    AttrInfo_AddLoader(attrs, 0, GPU_FLOAT, 3);
    AttrInfo_AddFixed(attrs, 1);
    AttrInfo_AddLoader(attrs, 2, GPU_FLOAT, 2);
    vbo = linearAlloc(sizeof(cube_vertices));
    memcpy(vbo, cube_vertices, sizeof(cube_vertices));
    C3D_BufInfo *buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf, vbo, sizeof(Vertex), 2, 0x20);
    C3D_DepthMap(true, -1.0f, 0.0f);
    C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_TexEnv *env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
    C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    Mtx_PerspTilt(&projection, C3D_AngleFromDegrees(55.0f), C3D_AspectRatioTop, 0.1f, 80.0f, false);
}


static void draw_imported_player(void) {
    if (!player_mesh_loaded || !mesh_vbo) return;
    C3D_Mtx model;
    Mtx_Identity(&model);
    Mtx_Translate(&model, -player_x, -2.1f, -7.5f + player_z * 0.35f, true);
    Mtx_Translate(&model, player_x, 0.0f, player_z, true);
    Mtx_Scale(&model, 0.65f, 0.65f, 0.65f);
    C3D_BufInfo *buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf, mesh_vbo, sizeof(Vertex), 2, 0x20);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_model_view, &model);
    if (player_texture_loaded) {
        C3D_TexBind(0, &player_texture);
        C3D_TexEnv *env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    } else {
        C3D_FixedAttribSet(1, 0.16f, 0.72f, 0.28f, 1.0f);
    }
    C3D_DrawArrays(GPU_TRIANGLES, 0, player_mesh.triangle_count * 3);
    if (player_texture_loaded) {
        C3D_TexEnv *env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    }
}

static int load_external_player_mesh(void) {
    FILE *f = fopen("sdmc:/3ds/ben10/player.ppmg", "rb");
    if (!f) return 0;
    int valid = poe_mesh_read(f, &player_mesh);
    fclose(f);
    if (!valid) {
        poe_mesh_free(&player_mesh);
        return 0;
    }
    mesh_vbo = linearAlloc(player_mesh.triangle_count * 3 * sizeof(Vertex));
    if (!mesh_vbo) {
        poe_mesh_free(&player_mesh);
        return 0;
    }
    Vertex *dst = (Vertex*)mesh_vbo;
    for (u32 i = 0; i < player_mesh.triangle_count; ++i) {
        for (u32 j = 0; j < 3; ++j) {
            const PoeMeshVertex *src = &player_mesh.vertices[player_mesh.triangles[i].index[j]];
            dst[i*3+j] = (Vertex){src->position[0], src->position[1], src->position[2],
                                src->uv[0] * player_uv_scale[0], src->uv[1] * player_uv_scale[1]};
        }
    }
    GSPGPU_FlushDataCache(mesh_vbo, player_mesh.triangle_count * 3 * sizeof(Vertex));
    player_mesh_loaded = 1;
    return 1;
}

static int load_external_player_texture(void) {
    FILE *f = fopen("sdmc:/3ds/ben10/player.pica_tex", "rb");
    PoeTextureAsset asset;
    if (!f) return 0;
    int valid = poe_texture_read(f, &asset);
    fclose(f);
    if (!valid) return 0;
    if (!C3D_TexInit(&player_texture, asset.gpu_width, asset.gpu_height, GPU_RGBA8)) {
        poe_texture_free(&asset);
        return 0;
    }
    memcpy(player_texture.data, asset.pixels, asset.data_size);
    C3D_TexFlush(&player_texture);
    player_uv_scale[0] = (float)asset.width / (float)asset.gpu_width;
    player_uv_scale[1] = (float)asset.height / (float)asset.gpu_height;
    C3D_TexSetFilter(&player_texture, GPU_LINEAR, GPU_NEAREST);
    player_texture_loaded = 1;
    poe_texture_free(&asset);
    return 1;
}

static void scan_candidate_meshes(void) {
    DIR *dir = opendir(CANDIDATE_DIR);
    struct dirent *entry;
    viewer_file_count = 0;
    if (!dir) {
        snprintf(viewer_message, sizeof(viewer_message), "Pasta candidates/meshes ausente");
        return;
    }
    while ((entry = readdir(dir)) != NULL && viewer_file_count < VIEWER_MAX_CANDIDATES) {
        size_t n = strlen(entry->d_name);
        if (n < 6 || strcmp(entry->d_name + n - 5, ".ppmg") != 0) continue;
        if (strchr(entry->d_name, '/') || strchr(entry->d_name, '\\')) continue;
        snprintf(viewer_files[viewer_file_count], sizeof(viewer_files[0]), "%s", entry->d_name);
        viewer_file_count++;
    }
    closedir(dir);
    for (int i = 0; i < viewer_file_count; ++i)
        for (int j = i + 1; j < viewer_file_count; ++j)
            if (strcmp(viewer_files[i], viewer_files[j]) > 0) {
                char temp[96];
                memcpy(temp, viewer_files[i], sizeof(temp));
                memcpy(viewer_files[i], viewer_files[j], sizeof(temp));
                memcpy(viewer_files[j], temp, sizeof(temp));
            }
    snprintf(viewer_message, sizeof(viewer_message), "%d malhas encontradas", viewer_file_count);
}

static void unload_viewer_texture(void) {
    if (viewer_texture_loaded) { C3D_TexDelete(&viewer_texture); viewer_texture_loaded = 0; }
    viewer_texture_selected = -1;
}

static void scan_candidate_textures(void) {
    DIR *dir = opendir("sdmc:/3ds/ben10/candidates/textures");
    struct dirent *entry;
    viewer_texture_count = 0;
    if (!dir) return;
    while ((entry = readdir(dir)) != NULL && viewer_texture_count < 64) {
        size_t n = strlen(entry->d_name);
        if (n < 10 || strcmp(entry->d_name + n - 9, ".pica_tex") != 0) continue;
        if (strchr(entry->d_name, '/') || strchr(entry->d_name, '\\')) continue;
        snprintf(viewer_textures[viewer_texture_count], sizeof(viewer_textures[0]), "%s", entry->d_name);
        viewer_texture_count++;
    }
    closedir(dir);
    for (int i = 0; i < viewer_texture_count; ++i)
        for (int j = i + 1; j < viewer_texture_count; ++j)
            if (strcmp(viewer_textures[i], viewer_textures[j]) > 0) {
                char temp[96];
                memcpy(temp, viewer_textures[i], sizeof(temp));
                memcpy(viewer_textures[i], viewer_textures[j], sizeof(temp));
                memcpy(viewer_textures[j], temp, sizeof(temp));
            }
}

static int load_viewer_texture(int index) {
    char path[192];
    PoeTextureAsset asset;
    if (index < 0 || index >= viewer_texture_count) return 0;
    unload_viewer_texture();
    snprintf(path, sizeof(path), "sdmc:/3ds/ben10/candidates/textures/%s", viewer_textures[index]);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int valid = poe_texture_read(f, &asset);
    fclose(f);
    if (!valid) return 0;
    if (!C3D_TexInit(&viewer_texture, asset.gpu_width, asset.gpu_height, GPU_RGBA8)) {
        poe_texture_free(&asset);
        return 0;
    }
    memcpy(viewer_texture.data, asset.pixels, asset.data_size);
    C3D_TexFlush(&viewer_texture);
    C3D_TexSetFilter(&viewer_texture, GPU_LINEAR, GPU_NEAREST);
    viewer_uv_scale[0] = (float)asset.width / (float)asset.gpu_width;
    viewer_uv_scale[1] = (float)asset.height / (float)asset.gpu_height;
    viewer_texture_loaded = 1;
    viewer_texture_selected = index;
    /* Rebuild only UV fields so changing the preview texture updates padding scale. */
    if (player_mesh_loaded && mesh_vbo) {
        Vertex *dst = (Vertex*)mesh_vbo;
        for (u32 i = 0; i < player_mesh.triangle_count; ++i)
            for (u32 j = 0; j < 3; ++j) {
                const PoeMeshVertex *src = &player_mesh.vertices[player_mesh.triangles[i].index[j]];
                dst[i*3+j].u = src->uv[0] * viewer_uv_scale[0];
                dst[i*3+j].v = src->uv[1] * viewer_uv_scale[1];
            }
        GSPGPU_FlushDataCache(mesh_vbo, player_mesh.triangle_count * 3 * sizeof(Vertex));
    }
    poe_texture_free(&asset);
    return 1;
}

static void unload_viewer_mesh(void) {
    if (mesh_vbo) { linearFree(mesh_vbo); mesh_vbo = NULL; }
    if (player_mesh_loaded) { poe_mesh_free(&player_mesh); player_mesh_loaded = 0; }
    viewer_selected = -1;
}

static int load_viewer_mesh(int index) {
    char path[192];
    FILE *f;
    if (index < 0 || index >= viewer_file_count) return 0;
    unload_viewer_mesh();
    snprintf(path, sizeof(path), "%s/%s", CANDIDATE_DIR, viewer_files[index]);
    f = fopen(path, "rb");
    if (!f) { snprintf(viewer_message, sizeof(viewer_message), "Falha ao abrir %s", viewer_files[index]); return 0; }
    if (!poe_mesh_read(f, &player_mesh)) {
        fclose(f);
        snprintf(viewer_message, sizeof(viewer_message), "PPMG invalido: %.60s", viewer_files[index]);
        return 0;
    }
    fclose(f);
    mesh_vbo = linearAlloc(player_mesh.triangle_count * 3 * sizeof(Vertex));
    if (!mesh_vbo) {
        poe_mesh_free(&player_mesh);
        snprintf(viewer_message, sizeof(viewer_message), "Memoria insuficiente para a malha");
        return 0;
    }
    float mins[3] = {INFINITY, INFINITY, INFINITY};
    float maxs[3] = {-INFINITY, -INFINITY, -INFINITY};
    for (u32 i = 0; i < player_mesh.vertex_count; ++i)
        for (int axis = 0; axis < 3; ++axis) {
            float value = player_mesh.vertices[i].position[axis];
            if (value < mins[axis]) mins[axis] = value;
            if (value > maxs[axis]) maxs[axis] = value;
        }
    float longest = 0.0f;
    for (int axis = 0; axis < 3; ++axis) {
        viewer_center[axis] = (mins[axis] + maxs[axis]) * 0.5f;
        float extent = maxs[axis] - mins[axis];
        if (extent > longest) longest = extent;
    }
    if (!isfinite(longest) || longest < 1.0e-6f) longest = 1.0f;
    viewer_scale = 2.4f / longest;
    Vertex *dst = (Vertex*)mesh_vbo;
    for (u32 i = 0; i < player_mesh.triangle_count; ++i)
        for (u32 j = 0; j < 3; ++j) {
            const PoeMeshVertex *src = &player_mesh.vertices[player_mesh.triangles[i].index[j]];
            dst[i*3+j] = (Vertex){src->position[0], src->position[1], src->position[2], src->uv[0] * viewer_uv_scale[0], src->uv[1] * viewer_uv_scale[1]};
        }
    GSPGPU_FlushDataCache(mesh_vbo, player_mesh.triangle_count * 3 * sizeof(Vertex));
    player_mesh_loaded = 1;
    viewer_selected = index;
    viewer_yaw = 0.0f; viewer_pitch = 0.0f; viewer_zoom = 1.0f;
    snprintf(viewer_message, sizeof(viewer_message), "Malha %d/%d carregada", index + 1, viewer_file_count);
    return 1;
}

static void save_viewer_texture_assignment(void) {
    if (viewer_selected < 0 || viewer_selected >= viewer_file_count ||
        viewer_texture_selected < 0 || viewer_texture_selected >= viewer_texture_count) {
        snprintf(viewer_message, sizeof(viewer_message), "Selecione uma malha e uma textura");
        return;
    }
    FILE *f = fopen("sdmc:/3ds/ben10/candidates/visual_texture_assignments.tsv", "a+");
    if (!f) {
        snprintf(viewer_message, sizeof(viewer_message), "Falha ao salvar atribuicao no SD");
        return;
    }
    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0)
        fputs("mesh_file\ttexture_file\tstatus\n", f);
    fprintf(f, "%s\t%s\tVISUAL_MATCH_CONFIRMED_BY_USER\n",
            viewer_files[viewer_selected], viewer_textures[viewer_texture_selected]);
    fclose(f);
    snprintf(viewer_message, sizeof(viewer_message), "Vinculo visual salvo em visual_texture_assignments.tsv");
}

static void draw_viewer_mesh(void) {
    if (!player_mesh_loaded || !mesh_vbo) return;
    C3D_Mtx model;
    Mtx_Identity(&model);
    Mtx_Translate(&model, 0.0f, 0.0f, -4.5f, true);
    Mtx_RotateY(&model, viewer_yaw, true);
    Mtx_RotateX(&model, viewer_pitch, true);
    Mtx_Scale(&model, viewer_scale * viewer_zoom, viewer_scale * viewer_zoom, viewer_scale * viewer_zoom);
    Mtx_Translate(&model, -viewer_center[0], -viewer_center[1], -viewer_center[2], true);
    C3D_BufInfo *buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf, mesh_vbo, sizeof(Vertex), 2, 0x20);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_model_view, &model);
    if (viewer_texture_loaded) {
        C3D_TexBind(0, &viewer_texture);
        C3D_TexEnv *env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    } else {
        C3D_FixedAttribSet(1, 0.72f, 0.84f, 0.96f, 1.0f);
    }
    C3D_DrawArrays(GPU_TRIANGLES, 0, player_mesh.triangle_count * 3);
    if (viewer_texture_loaded) {
        C3D_TexEnv *env = C3D_GetTexEnv(0);
        C3D_TexEnvInit(env);
        C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    }
}

static void draw_scene(void) {
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_projection, &projection);
    // A simple arena floor and boundary markers.
    draw_box(0.0f, -0.65f, -1.0f, 9.0f, 0.25f, 9.0f, 0.20f, 0.25f, 0.29f);
    draw_box(-4.25f, -0.1f, -1.0f, 0.18f, 1.0f, 9.0f, 0.12f, 0.35f, 0.42f);
    draw_box( 4.25f, -0.1f, -1.0f, 0.18f, 1.0f, 9.0f, 0.12f, 0.35f, 0.42f);

    // Prefer a converted static mesh from SD; keep procedural geometry as fallback.
    if (player_mesh_loaded) {
        draw_imported_player();
    } else {
        draw_box(player_x, 0.05f, player_z, 0.78f, 1.05f, 0.42f, 0.12f, 0.62f, 0.25f);
        draw_box(player_x, 0.78f, player_z, 0.48f, 0.48f, 0.42f, 0.86f, 0.72f, 0.53f);
        draw_box(player_x - 0.48f, 0.05f, player_z, 0.24f, 0.9f, 0.28f, 0.10f, 0.12f, 0.16f);
        draw_box(player_x + 0.48f, 0.05f, player_z, 0.24f, 0.9f, 0.28f, 0.10f, 0.12f, 0.16f);
        draw_box(player_x - 0.22f, -0.72f, player_z, 0.28f, 0.55f, 0.32f, 0.08f, 0.10f, 0.14f);
        draw_box(player_x + 0.22f, -0.72f, player_z, 0.28f, 0.55f, 0.32f, 0.08f, 0.10f, 0.14f);
        draw_box(player_x, 0.1f, player_z - 0.23f, 0.22f, 0.22f, 0.08f, 0.18f, 0.95f, 0.24f);
    }

    if (enemy_hp > 0) {
        draw_box(enemy_x, 0.0f, enemy_z, 0.9f, 1.25f, 0.65f, 0.65f, 0.16f, 0.12f);
        draw_box(enemy_x, 0.78f, enemy_z, 0.55f, 0.45f, 0.5f, 0.78f, 0.28f, 0.18f);
    }
}

static void update_game(float dt, u32 held, u32 down) {
    float speed = 2.7f * dt;
    if (held & KEY_LEFT) player_x -= speed;
    if (held & KEY_RIGHT) player_x += speed;
    if (held & KEY_UP) player_z -= speed;
    if (held & KEY_DOWN) player_z += speed;
    circlePosition circle;
    hidCircleRead(&circle);
    player_x += ((float)circle.dx / 156.0f) * speed;
    player_z -= ((float)circle.dy / 156.0f) * speed;
    player_x = fmaxf(-3.5f, fminf(3.5f, player_x));
    player_z = fmaxf(-4.0f, fminf(2.5f, player_z));

    if ((down & KEY_A) && enemy_hp > 0) {
        float dx = player_x - enemy_x, dz = player_z - enemy_z;
        if ((dx * dx + dz * dz) < 5.0f) enemy_hp--;
    }
    if (down & KEY_X) enemy_hp = 5;
    if (enemy_hp > 0) {
        float dx = player_x - enemy_x, dz = player_z - enemy_z;
        float distance = sqrtf(dx * dx + dz * dz);
        if (distance > 1.15f && distance > 0.001f) {
            enemy_x += (dx / distance) * 0.45f * dt;
            enemy_z += (dz / distance) * 0.45f * dt;
        }
    }
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, &bottom_console);
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        gfxExit();
        return 1;
    }
    C3D_RenderTarget *target = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);
    load_external_player_texture();
    load_external_player_mesh();
    init_scene();

    u64 previous = svcGetSystemTick();
    u64 fps_start = previous;
    unsigned int fps_frames = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if (down & KEY_START) break;
        u64 now = svcGetSystemTick();
        float dt = (float)((double)(now - previous) / (double)SYSCLOCK_ARM11);
        previous = now;
        if (dt > 0.05f) dt = 0.05f;
        switch (game_state) {
            case STATE_TITLE:
                if (down & KEY_A) game_state = STATE_LEVELS;
                if (down & KEY_SELECT) { scan_candidate_meshes(); scan_candidate_textures(); if (viewer_texture_count > 0) load_viewer_texture(0); if (viewer_file_count > 0) load_viewer_mesh(0); game_state = STATE_MESH_VIEWER; }
                break;
            case STATE_LEVELS:
                if (down & KEY_UP) selected_stage = (selected_stage + 2) % 3;
                if (down & KEY_DOWN) selected_stage = (selected_stage + 1) % 3;
                if (down & KEY_B) game_state = STATE_TITLE;
                if ((down & KEY_A) && selected_stage <= unlocked_stage) {
                    enemy_hp = 5; enemy_x = 2.2f; enemy_z = -1.5f;
                    player_x = 0.0f; player_z = 0.0f; game_state = STATE_PLAYING;
                }
                break;
            case STATE_PLAYING:
                if (down & KEY_B) game_state = STATE_PAUSED;
                update_game(dt, held, down);
                if (enemy_hp <= 0) game_state = STATE_STAGE_CLEAR;
                break;
            case STATE_PAUSED:
                if (down & KEY_A) game_state = STATE_PLAYING;
                if (down & KEY_B) game_state = STATE_LEVELS;
                break;
            case STATE_STAGE_CLEAR: if (down & KEY_A) game_state = STATE_LEVELS; break;
            case STATE_MESH_VIEWER:
                if (down & KEY_B) { unload_viewer_mesh(); unload_viewer_texture(); game_state = STATE_TITLE; }
                if (down & KEY_LEFT && viewer_file_count > 0) load_viewer_mesh((viewer_selected + viewer_file_count - 1) % viewer_file_count);
                if (down & KEY_RIGHT && viewer_file_count > 0) load_viewer_mesh((viewer_selected + 1) % viewer_file_count);
                if (down & KEY_X && viewer_texture_count > 0) load_viewer_texture((viewer_texture_selected + viewer_texture_count - 1) % viewer_texture_count);
                if (down & KEY_Y && viewer_texture_count > 0) load_viewer_texture((viewer_texture_selected + 1) % viewer_texture_count);
                if (down & KEY_A) save_viewer_texture_assignment();
                if (held & KEY_UP) viewer_pitch -= 1.8f * dt;
                if (held & KEY_DOWN) viewer_pitch += 1.8f * dt;
                if (held & KEY_L) viewer_zoom = fmaxf(0.2f, viewer_zoom - 1.2f * dt);
                if (held & KEY_R) viewer_zoom = fminf(5.0f, viewer_zoom + 1.2f * dt);
                circlePosition view_circle; hidCircleRead(&view_circle);
                viewer_yaw += ((float)view_circle.dx / 156.0f) * 2.0f * dt;
                viewer_pitch += ((float)view_circle.dy / 156.0f) * 2.0f * dt;
                break;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C3D_RenderTargetClear(target, C3D_CLEAR_ALL, CLEAR_COLOR, 0);
        C3D_FrameDrawOn(target);
        if (game_state == STATE_MESH_VIEWER) draw_viewer_mesh();
        else draw_scene();
        C3D_FrameEnd(0);

        fps_frames++;
        if ((now - fps_start) > (u64)SYSCLOCK_ARM11) {
            fps_estimate = (float)fps_frames;
            fps_frames = 0;
            fps_start = now;
            consoleSelect(&bottom_console);
            consoleClear();
            printf("BEN 10: PROTECTOR OF EARTH | 3DS\n");
            printf("Citro3D / PICA200 | FPS: %.0f\n\n", fps_estimate);
            if (game_state == STATE_MESH_VIEWER) {
                printf("========= VISUALIZADOR PPMG =========\n\n");
                if (viewer_selected >= 0 && viewer_selected < viewer_file_count)
                    printf("Objeto: %d / %d\n%s\n", viewer_selected + 1, viewer_file_count, viewer_files[viewer_selected]);
                else printf("Nenhuma malha carregada.\n");
                printf("\n%s\n", viewer_message);
                if (viewer_texture_selected >= 0 && viewer_texture_selected < viewer_texture_count)
                    printf("Textura: %d/%d %s\n", viewer_texture_selected + 1, viewer_texture_count, viewer_textures[viewer_texture_selected]);
                else printf("Textura: sem textura (%d candidatas)\n", viewer_texture_count);
                printf("\nD-Pad: malha | X/Y: textura\nA: salvar vinculo visual escolhido\nCircle Pad: rotacionar | L/R: zoom\nB: voltar ao menu\n");
            } else if (game_state == STATE_TITLE) {
                printf("========== MENU PRINCIPAL =========\n\n");
                printf("          BEN 10\n     PROTECTOR OF EARTH\n\n");
                printf("       [ A ] INICIAR\nSELECT: VISUALIZADOR 108 OBJETOS\nSTART: sair\n");
            } else if (game_state == STATE_LEVELS) {
                printf("========== SELECAO DE FASES =========\n\n");
                for (int i = 0; i < 3; ++i)
                    printf("%s %d. %s\n   %s\n", i == selected_stage ? ">" : " ", i + 1, stage_names[i], stage_status[i]);
                printf("\nD-Pad: escolher | A: entrar\nB: voltar\n");
            } else if (game_state == STATE_PAUSED) {
                printf("================ PAUSA ================\n\nA: continuar\nB: selecao de fases\n");
            } else if (game_state == STATE_STAGE_CLEAR) {
                printf("============= FASE CONCLUIDA ===========\n\nCANYON LOOKOUT\nINIMIGO DERROTADO!\nA: voltar a selecao\n");
            } else {
                printf("FASE 1: CANYON LOOKOUT\nCircle Pad/D-Pad: mover\nA: atacar | X: reiniciar inimigo\nB: pausar | START: sair\n");
                printf("Vida do inimigo: %d / 5\n", enemy_hp);
                printf("Malha PPMG SD: %s\n", player_mesh_loaded ? "carregada" : "ausente");
                printf("Textura PICA SD: %s\n", player_texture_loaded ? "carregada" : "ausente");
                printf("Cenario/personagens ainda provisorios.\n");
            }
        }
        gspWaitForVBlank();
    }

    /* Release resources allocated for optional imported PPMG geometry. */
    if (mesh_vbo) {
        linearFree(mesh_vbo);
        mesh_vbo = NULL;
    }
    if (player_mesh_loaded) {
        poe_mesh_free(&player_mesh);
        player_mesh_loaded = 0;
    }
    if (player_texture_loaded) {
        C3D_TexDelete(&player_texture);
        player_texture_loaded = 0;
    }
    if (vbo) {
        linearFree(vbo);
        vbo = NULL;
    }
    shaderProgramFree(&shader_program);
    if (shader_dvlb) {
        DVLB_Free(shader_dvlb);
        shader_dvlb = NULL;
    }
    C3D_RenderTargetDelete(target);
    C3D_Fini();
    gfxExit();
    return 0;
}
