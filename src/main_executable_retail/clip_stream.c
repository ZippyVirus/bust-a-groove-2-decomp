/*
 * clip_stream.c -- opening and rewinding an animation clip's channel streams (Main Executable 800124E4, 80012654).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/clip_stream.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Both are called by Clip_SeekFrame 800126B8. The sampling state they fill is the one Pose_SampleMatrices
 * (pose_matrices.c) reads: slot 0 is the root position, slot 1 + channel a joint's three angles.
 *
 * Clip layout: +0 offset of the stream data (from +4), +4 u16 frame count, +7 u8 joint-channel count,
 * +8 one byte per channel: the slot - 1 it animates. The data holds, for the root and then for every
 * channel, three axis streams, each {u16 length in bytes incl. this header, s16 first value, ...}.
 * Opening a clip points every axis at the byte after its header, so a stream is decoded later
 * from there; absent slots keep a NULL pointer, which is how Pose_SampleMatrices tells them apart.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;

#define CLIP_SLOTS 31                   /* root + 30 joints */

typedef struct ClipState {
    u8 *clip;                           /* +0x000 */
    u16 param;                          /* +0x004 the caller's second argument */
    u16 frames;                         /* +0x006 clip +4 */
    s32 frame;                          /* +0x008 */
    u8 *start[CLIP_SLOTS][3];           /* +0x00C stream start per slot and axis */
    u8 *cur[CLIP_SLOTS][3];             /* +0x180 decode position (NULL: slot absent) */
    s16 first[CLIP_SLOTS][4];           /* +0x2F4 first value per axis */
    s16 value[CLIP_SLOTS][4];           /* +0x3EC current value per axis */
} ClipState;

/* ------------------------------------------------------------------------ */
/* 800124E4  Clip_Open                                   Confirmed           */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 44 of 92 words, 4 bytes shorter;
 * 34 rows differ: retail finishes the length before the first value. */
void Clip_Open(u8 *clip, u32 param, ClipState *s)
{
    const u8 *map = clip + 8;
    u32 channels, offset, c, axis;
    u8 *p;

    s->param = param;
    s->clip = clip;
    s->frames = *(u16 *)(clip + 4);
    channels = clip[7];
    offset = *(u32 *)clip;
    for (c = 1; c < CLIP_SLOTS; c++) {  /* every joint slot starts absent */
        s->cur[c][0] = 0;
        s->start[c][0] = 0;
    }
    s->frame = 0;
    p = clip + offset + 4;
    for (axis = 0; axis < 3; axis++) {  /* the root's three streams */
        u32 length;
        int first;

        length = p[0] | p[1] << 8;
        p += 2;
        first = p[0] + (p[1] << 8);
        p += 2;
        *(s16 *)((u8 *)s + axis * 2 + 0x2F4) =
            *(s16 *)((u8 *)s + axis * 2 + 0x3EC) = first;
        s->cur[0][axis] = s->start[0][axis] = p;
        p += length - 4;
    }
    for (c = 0; c < channels; c++) {
        for (axis = 0; axis < 3; axis++) {
            u32 length;
            int first;

            length = p[0] | p[1] << 8;
            p += 2;
            first = p[0] + (p[1] << 8);
            p += 2;
            *(s16 *)((u8 *)s + map[c] * 8 + axis * 2 + 0x2FC) =
                *(s16 *)((u8 *)s + map[c] * 8 + axis * 2 + 0x3F4) = first;
            s->cur[map[c] + 1][axis] = s->start[map[c] + 1][axis] = p;
            p += length - 4;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* 80012654  Clip_Rewind                                 Confirmed           */
/* Back to frame 0: every decode position and value returns to its start.    */
typedef struct { u32 w[3]; } ClipCursor;
typedef struct { s16 v[4]; } ClipValue;

void Clip_Rewind(ClipState *s)
{
    u32 k;

    for (k = 0; k < CLIP_SLOTS; k++) {
        u32 a = s->start[k][0], b = s->start[k][1], c = s->start[k][2];

        s->cur[k][0] = a;
        s->cur[k][1] = b;
        s->cur[k][2] = c;
        *(ClipValue *)s->value[k] = *(ClipValue *)s->first[k];
    }
    s->frame = 0;
}
