/*
 * clip_list.c -- the list of a dancer's or stage's animation clips (Main Executable 800123E8, 80012418, 80012490).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/clip_list.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * How clips arrive: an archive holds a chain of blocks {s32 size, data[size]}, ended by a size of 0. Nothing in the chain
 * says where clip number n starts, so the loader walks it once and keeps a table of pointers. Two more tables follow from
 * it: each clip's length in frames, and where each clip's event records start.
 *
 * A clip's data starts with {s32 size of the motion part, u16 length in frames, ...}. Behind the motion part lies an offset
 * word, and the event records start that many bytes after it. A motion part of size 0 is an empty clip: length 0, no events.
 * Example: clip at 80100000 with size 0x240 and the word 0x10 at 80100240 has its events at 80100250.
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct ClipData {
    s32 motion_size;                    /* +0x00 0 = empty clip */
    u16 length;                         /* +0x04 frames */
} ClipData;

/* ------------------------------------------------------------------------ */
/* 800123E8  ClipList_Append                             Confirmed           */
/* Appends a pointer to each block's data to `list`; returns how many.       */
u32 ClipList_Append(s32 *block, void **list)
{
    u32 count = 0;
    s32 size;

    while ((size = *block++) != 0) {
        *list++ = block;
        block = (s32 *)((u8 *)block + size);
        count++;
    }
    return count;
}

/* ------------------------------------------------------------------------ */
/* 80012418  ClipList_BuildLengths                       Confirmed           */
/* actor +0x820 clip count, +0x824 the clip table, +0x828 the u16 lengths.   */
void ClipList_BuildLengths(u8 *actor)
{
    u32 i;

    for (i = 0; i < *(u32 *)(actor + 0x820); i++) {
        ClipData *clip = (*(ClipData ***)(actor + 0x824))[i];

        if (clip->motion_size == 0)
            (*(u16 **)(actor + 0x828))[i] = 0;
        else
            (*(u16 **)(actor + 0x828))[i] = clip->length;
    }
}

/* ------------------------------------------------------------------------ */
/* 80012490  ClipList_BuildEvents                        Confirmed           */
/* events[i] = the event records of clip i, 0 for an empty clip.             */
void ClipList_BuildEvents(u8 **clips, u8 **events, u32 count)
{
    u32 i;

    for (i = 0; i < count; i++) {
        u8 *clip = *clips++;
        s32 size = *(s32 *)clip;

        if (size == 0) {
            *events = 0;
        } else {
            u8 *records = clip + size;
            *events = records + *(s32 *)records;
        }
        events++;
    }
}
