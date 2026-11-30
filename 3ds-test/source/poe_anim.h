#ifndef POE_ANIM_H
#define POE_ANIM_H
#include <stdint.h>

#define POE_ANIM_MAX_BONES 64u
#define POE_ANIM_MAX_TRACKS 64u
#define POE_ANIM_MAX_KEYS 4096u

typedef struct {
    float translation[3];
    float rotation[4]; /* quaternion x,y,z,w */
    float scale[3];
} PoeAnimTRS;

typedef struct {
    int16_t parent; /* -1 for root; parent must precede child */
    PoeAnimTRS bind_pose;
    float inverse_bind[16]; /* column-major */
} PoeAnimBone;

typedef struct {
    float time;
    PoeAnimTRS value;
} PoeAnimKey;

typedef struct {
    uint16_t bone_index;
    uint16_t key_count;
    const PoeAnimKey *keys;
} PoeAnimTrack;

typedef struct {
    float duration;
    uint16_t track_count;
    uint8_t loop;
    const PoeAnimTrack *tracks;
} PoeAnimClip;

typedef struct {
    uint16_t bone_count;
    const PoeAnimBone *bones;
} PoeAnimSkeleton;

/* Generic runtime core. It does not claim to parse the proprietary R4M rig format. */
int poe_anim_validate(const PoeAnimSkeleton *skeleton, const PoeAnimClip *clip);
int poe_anim_build_skin_matrices(const PoeAnimSkeleton *skeleton,
                                 const PoeAnimClip *clip, float time,
                                 float *out_matrices, uint32_t matrix_capacity);
void poe_anim_identity(float out[16]);
#endif
