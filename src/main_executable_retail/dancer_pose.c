/*
 * dancer_pose.c -- a dancer's start values and the pose between two frames (Main Executable 8002B40C, 8002B6A4, 8002BADC).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/dancer_clip.py, randomized states). The byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Reading one pose out of a clip is slow, and most ticks fall between two frames. So the actor keeps the last two
 * poses it has read (key_pose) with the clip and frame each came from, and only mixes them again.
 */
#include "dancer.h"

typedef struct { u8 kind; } StageObject;

extern StageObject *g_StageObject;     /* 8008A2C8 */
extern u16 g_StageTravel[];            /* 80052CC8 per stage kind: how far a dancer may move from the start (440, or less) */
extern MATRIX g_IdentityMatrix;        /* 80052000 */
extern VECTOR g_UnitScale;             /* 80052030 1.0 on each axis */

void Copy32Bytes(void *dst, const void *src);                                           /* 8001F0C8 */
void Clip_SeekFrame(u8 *sampler, u16 clip, void *data, u32 frame);                      /* 800126B8 */
void Pose_SampleMatrices(u8 *sampler, MATRIX *out, const u8 *map);                      /* 800129DC */
void Pose_CopyValidMatrices(MATRIX *src, MATRIX *dst);                                  /* 800135AC */
void Pose_BlendMatrix(MATRIX *a, MATRIX *b, MATRIX *out, s32 weight, s32 count);        /* 80012140 */
void LoadAverage12(s32 *v0, s32 *v1, s32 p0, s32 p1, s32 *out);                         /* 800479DC PsyQ (GTE) */

#define JOINTS 30

/* ------------------------------------------------------------------------ */
/* 8002B40C  Actor_InitControl                           Confirmed           */
/* Puts a dancer and its clip controller at the start: standing at `start`,
 * clip 0 at frame 0, `size` (4096 = 1.0) as its scale.                       */
void Actor_InitControl(AnimCtrl *c, Actor *actor, VECTOR *start, u16 size)
{
    VECTOR *bind;

    c->actor = actor;
    if (actor != 0 && actor->kind != 0xFF) {
        c->blend = 0x1000;
        c->blend_start = 0x400;
        c->blend_rate = 0x100;
        c->fraction = 0;
        c->rate = 0x8000000;           /* half a frame per tick */
        c->span = -1;
        c->clamp_travel = 1;
        c->silent = 0;
        COPY_VECTOR(c->root_offset, *start);
        c->word_38 = c->word_3C = g_StageTravel[g_StageObject->kind];

        Copy32Bytes(&actor->root, &g_IdentityMatrix);
        actor->root.t[0] = actor->spawn.vx = actor->pos.vx = start->vx;
        actor->root.t[1] = actor->spawn.vy = actor->pos.vy = start->vy;
        actor->root.t[2] = actor->spawn.vz = actor->pos.vz = start->vz;
        Copy32Bytes(&actor->draw, &g_IdentityMatrix);
        actor->scale_a.vx = size;
        actor->scale_a.vy = size;
        actor->scale_a.vz = size;
        actor->scale_base.vx = size;
        actor->scale_base.vy = size;
        actor->scale_base.vz = size;
        COPY_VECTOR(actor->scale_b, g_UnitScale);
        COPY_VECTOR(actor->scale_c, g_UnitScale);
        actor->tween = 0;
        actor->clip = 0;
        actor->frame = 0;
        bind = &actor->nodes->bind;
        actor->bind.vx = bind->vx * size / 4096;
        actor->bind.vy = bind->vy * size / 4096;
        actor->bind.vz = bind->vz * size / 4096;
    }
}

/* ------------------------------------------------------------------------ */
/* 8002B6A4  Actor_SamplePose                            Confirmed           */
/* The dancer's joint matrices for this tick, into actor->pose.
 *
 * Some clips hold a pose only every `step` frames. Then the position is
 * worked out anew on that coarser grid. Worked example: step 4, frame 9,
 * weight 0x800 (half way to 10): position 9.5, so poses 8 and 12, and the
 * weight is (9.5 - 8) / 4 = 0.375.
 *
 * QUIRK: the pose of `next` is noted down under `frame` and the current
 * clip. So the next tick does not find it and reads it from the clip again.  */
void Actor_SamplePose(Actor *actor)
{
    u32 weight = actor->tween;
    u32 frame = actor->frame;
    u32 next = actor->next_frame;
    int from, to, from_slot, to_slot;

    if (actor->clip == actor->next_clip) {
        u32 step = actor->clip_data[actor->clip][6];

        if (step >= 2 && next >= frame) {
            u32 position = (frame << 12) + (((next << 12) - (frame << 12)) * weight >> 12);

            frame = position / (step << 12) * step;
            next = frame + step;
            if (next >= actor->clip_len[actor->clip])
                next = actor->clip_len[actor->clip] - 1;
            if (frame == next)
                weight = 0;
            else
                weight = (position - (frame << 12)) / (next - frame);
        }
    }

    if (weight == 0) {
        Clip_SeekFrame(actor->sampler, actor->clip, actor->clip_data[actor->clip], frame);
        Pose_SampleMatrices(actor->sampler, actor->pose, actor->channel);
        Pose_CopyValidMatrices(actor->pose, actor->key_pose[0]);
        actor->key_clip[0] = actor->clip_data[actor->clip];
        actor->key_frame[0] = frame;
    } else {
        /* 8002B81C: which of the two poses are still there? */
        to = -1;
        from = -1;
        if (actor->clip_data[actor->clip] == actor->key_clip[0] && frame == actor->key_frame[0])
            from = 0;
        else if (actor->clip_data[actor->clip] == actor->key_clip[1] && frame == actor->key_frame[1])
            from = 1;
        if (actor->clip_data[actor->next_clip] == actor->key_clip[0] && next == actor->key_frame[0])
            to = 0;
        else if (actor->clip_data[actor->next_clip] == actor->key_clip[1] && next == actor->key_frame[1])
            to = 1;
        if (from == -1) {
            if (to == -1) {
                from_slot = 0;
                to_slot = 1;
            } else {
                from_slot = to ^ 1;
            }
        } else if (to == -1) {
            to_slot = from ^ 1;
        }

        if (from == -1) {
            Clip_SeekFrame(actor->sampler, actor->clip, actor->clip_data[actor->clip], frame);
            Pose_SampleMatrices(actor->sampler, actor->key_pose[from_slot], actor->channel);
            actor->key_clip[from_slot] = actor->clip_data[actor->clip];
            actor->key_frame[from_slot] = frame;
            from = from_slot;
        }
        if (to == -1) {
            Clip_SeekFrame(actor->sampler, actor->next_clip, actor->clip_data[actor->next_clip], next);
            to = to_slot;
            Pose_SampleMatrices(actor->sampler, actor->key_pose[to], actor->channel);
            actor->key_clip[to] = actor->clip_data[actor->clip];
            actor->key_frame[to] = frame;
        }
        Pose_BlendMatrix(actor->key_pose[to], actor->key_pose[from], actor->pose, weight, JOINTS);
        LoadAverage12(actor->key_pose[to][0].t, actor->key_pose[from][0].t, weight, 0x1000 - weight, actor->pose[0].t);
    }

    /* 8002BA7C: a new clip fades in over the last pose that was drawn */
    if (actor->blend < 0x1000)
        Pose_BlendMatrix(actor->pose, actor->kept, actor->pose, actor->blend, JOINTS);
}

/* ------------------------------------------------------------------------ */
/* 8002BADC  Actor_SamplePoseOnScratchpad                Confirmed           */
/* The same with the stack in the scratchpad, 1 KB of fast memory inside the
 * processor. The old stack pointer waits in its last word.                   */
void Actor_SamplePoseOnScratchpad(Actor *actor)
{
    __asm__ volatile("sw $29, 0(%0)\n\tmove $29, %0" : : "r"(0x1F8003FC) : "memory");
    Actor_SamplePose(actor);
    __asm__ volatile("lw $29, 0($29)\n\tnop" : : : "memory");
}
