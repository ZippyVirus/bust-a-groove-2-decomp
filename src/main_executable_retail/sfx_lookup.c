/*
 * sfx_lookup.c -- the sound-effect lookup of the Main Executable: Sfx_PlayInSlot 8002D050 and Sfx_Play 8002D230.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/sfx_lookup.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * An SFX id is looked up in ONE flat table, in the order the banks were opened, and the FIRST entry with the id
 * plays: there is no per-side or per-character bank choice. So an id that no loaded bank has plays nothing, and an
 * id two loaded banks share plays the earlier bank's sample, whoever asked.
 */
typedef unsigned int u32;
typedef unsigned short u16;
typedef short s16;
typedef unsigned char u8;

/* One registered SFX: 12 bytes, at most 110 (0x6E) in all. */
typedef struct SfxEntry {
    s16 vab;        /* +0 libsnd VAB id of the bank group that registered it */
    s16 program;    /* +2 program = the entry's index in its SEDT table (a SEDT table entry i plays program i) */
    u16 id;         /* +4 the SFX id callers ask for (SEDT table entry +0) */
    u16 attr;       /* +6 SEDT entry +2 & 0xC03F, bits 6..12 = the program's first tone volume (8003BB1C +0x12) */
    u16 pitch;      /* +8 SEDT entry +4: & 0x3FFF = note << 7 | fine (bits 7..13 note, 0..6 fine) */
    u16 pad;        /* +A SEDT entry +6 */
} SfxEntry;

extern SfxEntry g_SfxTable[0x6E];   /* 80080678 */
extern int g_SfxTableCount;         /* 8006EE98 */
extern s16 g_SfxSide;               /* 80080676: set by the clip-event player (8002ABA8) before a character's sound */
extern s16 g_SfxSlots[24][4];       /* 8006EEE8: +0 vab | 0x8000 (0xFFFF free), +2 program, +4 pitch word, +6 id */
extern s16 g_SfxMasterVolume;       /* 8006EFA8 */
extern s16 g_SfxOptionVolume;       /* 80080BA0 */
extern u8 g_PackedPlayer[2];        /* 8008A318: character + (costume << 5) per side */

int SsUtKeyOnV(s16 voice, s16 vab, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr);  /* 8003BD5C */

/* 8002D050 Sfx_PlayInSlot(slot, id, volL, volR, pitch): the first table entry whose id matches is keyed on in voice
 * `slot`; -1 arguments take the entry's own volume / pitch. Returns slot, or -1 when no loaded bank has the id.
 * Both paths clear g_SfxSide. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 9 of 120 words, 16 bytes shorter. */
int Sfx_PlayInSlot(s16 slot, u16 id, s16 volL, s16 volR, s16 pitch)
{
    int i;
    for (i = 0; i < g_SfxTableCount; i++) {
        SfxEntry *e = &g_SfxTable[i];
                 signed char note;

        if (e->id != id)
            continue;
        if (volR < 0 || volL < 0)
            volL = volR = e->attr >> 6 & 0x7F;
        if (pitch < 0)
            pitch = e->pitch & 0x3FFF;
        note = pitch / 128;
        volL = (volL * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
        volR = (volR * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
        SsUtKeyOnV(slot, e->vab, e->program, 0, note, pitch & 0x7F, volL, volR);
        g_SfxSide = 0;
        g_SfxSlots[slot][0] = e->vab | 0x8000;
        g_SfxSlots[slot][1] = e->program;
        g_SfxSlots[slot][2] = pitch;
        g_SfxSlots[slot][3] = id;
        return slot;
    }
    g_SfxSide = 0;
    return -1;
}

/* 8002D230 Sfx_Play(id, volL, volR, pitch): the first free slot of 0..13 (slots 14.. are reserved: 14 = the result
 * announcer, 15/16 = Game Flow's looping pair). Returns the slot, or -1 (all busy, or the id is not loaded). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 43 words, 36 bytes shorter. */
int Sfx_Play(u16 id, s16 volL, s16 volR, s16 pitch)
{
    int slot = -1;
    s16 i;

    for (i = 0; i < 14; i++)
        if ((u16)g_SfxSlots[i][0] == 0xFFFF) {
            slot = i;
            break;
        }
    if (slot == -1)
        return -1;
    return Sfx_PlayInSlot(slot, id, volL, volR, pitch);
}
