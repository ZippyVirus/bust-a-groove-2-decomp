/*
 * anim_fit_step.c -- timing the step to an animation clip's next key frame (Main Executable 8002A9CC, 8002AA5C).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/anim_fit_step.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * A clip header (actor +0x82C: table of clip pointers, indexed by the current clip id at actor +0x154C)
 * holds its frame count at +2 and, from +6, one u16 per frame: non-zero marks a key frame (the value is
 * the key's target). actor +0x828 points at a u16 table of each clip's length.
 *
 * Anim_FitStep is called by Anim_StepClip (8002ABA8) to plan the stretch from the controller's current
 * frame to the next key: it spreads the controller's duration over the clip's frames, measures how many
 * ticks lie between the two frames, and stores the per-tick step in 20.12 fixed point (then << 16).
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct AnimCtrl {               /* Likely field meanings; offsets Confirmed by these routines */
    u8 *actor;                          /* +0x00 */
    u8 pad04[6];
    u8 frame;                           /* +0x0A current frame index in the clip */
    u8 hold;                            /* +0x0B non-zero: go straight to the clip's end */
    u8 pad0C[8];
    s32 step;                           /* +0x14 per-tick step, (12-bit fraction) << 16 */
    s32 span;                           /* +0x18 ticks to the next key, -1 when that key is the clip's end */
    s32 duration;                       /* +0x1C the clip's whole duration in ticks */
    u8 pad20[4];
    s32 key;                            /* +0x24 the target value of the key being approached */
} AnimCtrl;

#define CLIP_ID(a)      (*(s32 *)((a) + 0x154C))
#define CLIP(a)         (((u8 **)*(u8 **)((a) + 0x82C))[CLIP_ID(a)])
#define CLIP_FRAMES(c)  (*(u16 *)((c) + 2))
#define CLIP_KEY(c, i)  (((struct { u16 id, frames, unk; u16 key[1]; } *)(c))->key[i])
#define CLIP_LENGTH(a)  (((u16 *)*(u8 **)((a) + 0x828))[CLIP_ID(a)])

/* ------------------------------------------------------------------------ */
/* 8002A9CC  Clip_NextKey                                Confirmed           */
/* From frame `from`, the first frame whose key word is non-zero: *key = that
 * word and returns its index + 1. None before the last frame: *key = the
 * clip's length - 1 and returns the frame count.                            */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 28 of 36 words, same size. */
u32 Clip_NextKey(u8 *actor, u32 from, s32 *key)
{
    u32 frames = CLIP_FRAMES(CLIP(actor));

    for (;;) {
        u32 value;
        if (!(from < frames - 1)) {
            *key = CLIP_LENGTH(actor) - 1;
            return frames;
        }
        value = CLIP_KEY(CLIP(actor), from);
        from++;
        if (value != 0) {
            *key = value;
            return from;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 8002AA5C  Anim_FitStep                                Confirmed           */
/* Worked example: 20 frames, duration 600 ticks, frame 4, next key at index
 * 9 (returns 10): ticks = 600*10/20 - 600*4/20 = 300 - 120 = 180; with key
 * 0x5000 and the previous key 0x2000, step = (0x3000 << 12) / 180 << 16.     */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 74 of 84 words, 4 bytes longer. */
void Anim_FitStep(AnimCtrl *c)
{
    u8 *actor = c->actor;
    u32 frames = CLIP_FRAMES(CLIP(actor));
    u32 next, ticks;
    s32 key;

    if (c->hold == 0) {
        next = Clip_NextKey(actor, c->frame, &key);
    } else {
        key = CLIP_LENGTH(actor) - 1;
        next = CLIP_FRAMES(CLIP(actor));
    }
    ticks = (u32)(c->duration * next) / frames - (u32)(c->duration * c->frame) / frames;
    c->step = (((u32)(key - c->key) << 12) / ticks) << 16;
    if (frames == next)
        c->span = -1;
    else
        c->span = ticks;
    c->frame = next;
    c->key = key;
}
