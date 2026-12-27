/*
 * sound_core.c -- the resident sound-bank and SFX-voice helpers (Main Executable 8002CDF4..8002D613): bank groups,
 * the voice slot table g_SfxSlots, SFX / reverb volume through the libsnd utility calls.
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/sound_core.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The libsnd / libspu calls are stubs or models in the proof (never the SPU): SsVabClose, SsUtAllKeyOff,
 * SpuGetAllKeysStatus (a model writing the 24 voice status bytes), SsUtKeyOffV, SsUtSetVVol, SsUtSetReverbType,
 * SsUtReverbOn (8003CD0C, Likely: an 8-word body calling SpuSetReverb(1)) and SsSetRVol. The game routines
 * Sound_RegisterBankSfx 8002CBE0 and Sound_SetReverbDepth 8002D518 are stubs too.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

/* One registered SFX (12 bytes; sfx_lookup.c has the field roles). Only +0 is read here. */
typedef struct SfxEntry { s16 vab; s16 program; u16 id; u16 attr; u16 pitch; u16 pad; } SfxEntry;

extern SfxEntry g_SfxTable[0x6E];   /* 80080678 */
extern s32 g_SfxTableCount;         /* 8006EE98: entries registered (Sound_RegisterBankSfx appends) */
extern s32 g_SoundBankVab[10];      /* 8006EEA0: header-heap address of each open bank's VAB header (Sound_RegisterBankSfx
                                     * stores the cursor there before copying; sfx_lookup.c calls it g_SoundBankHeader). The
                                     * name says "Vab" from an earlier reading; corrected 2026-12-03, name kept */
extern s32 g_SoundBankCount;        /* 8006EEE0: banks opened */
extern s32 g_SoundBankCurrent;      /* 80080670: the header heap's bump cursor (sfx_lookup.c g_SoundHeaderCursor):
                                     * Sound_CloseBanksFrom rewinds it to bank `first`'s header (corrected 2026-12-03) */
extern u16 g_SfxSlots[24][4];       /* 8006EEE8: +0 vab | 0x8000 (0xFFFF free), +2 program, +4 pitch, +6 id */
extern s8  g_SpuVoiceStatus[24];    /* 8006EEC8: SpuGetAllKeysStatus result (SPU_ON 1, OFF 0, OFF_ENV_ON 2, ON_ENV_OFF 3) */
extern s16 g_SfxMasterVolume;       /* 8006EFA8 */
extern s16 g_SfxOptionVolume;       /* 80080BA0: the SOUND menu's effect level */
extern u8  g_SoundMode;             /* 8005E6B8: 0 stereo, 1 mono (both channels at the louder level) */

int  Sound_RegisterBankSfx(const void *vh, int size, const void *vb, const void *sedt);   /* 8002CBE0 */
int  Sound_SetReverbDepth(s16 left, s16 right);                                          /* 8002D518 */
int  SsVabClose(s16 vab);                                                                /* 8003F27C */
void SsUtAllKeyOff(s16 mode);                                                            /* 8003B09C */
void SpuGetAllKeysStatus(s8 *status);                                                    /* 80038400 */
int  SsUtKeyOffV(s16 voice);                                                             /* 8003C0C8 */
int  SsUtSetVVol(int voice, int left, int right);                                        /* 8003CD2C */
int  SsUtSetReverbType(s16 type);                                                        /* 8003CB7C */
void SsUtReverbOn(void);                                                                 /* 8003CD0C */
int  SsSetRVol(int left, int right);                                                     /* 800398DC */

void Sfx_StopAll(void);
int  Sound_SetMixLevel(int left, int right);

/* 8002CDF4 Sound_OpenBankGroup(group, index), Likely. A bank group is {?, words of the offset tables, then three word
 * tables of n = words / 3 entries}: for bank `index` the VH starts at group + t0[index] and runs to
 * group + t0[index + 1] (for the last bank that reads t1[0]: kept), the VB at group + t1[index], the SEDT table at
 * group + t2[index]. Returns Sound_RegisterBankSfx's result as s16, or -1 for an index outside the group (unsigned). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 39 words, 8 bytes longer. */
int Sound_OpenBankGroup(const u8 *group, u32 index)
{
    u32 n = ((const u32 *)group)[1] / 3;             /* multu 0xAAAAAAAB, mfhi >> 1 */
    const s32 *t = (const s32 *)(group + 8);
    const u8 *vh, *vb, *sedt;
    s32 at, size;

    if (index >= n)
        return -1;
    at = t[index];
    size = t[index + 1] - at;
    vh = group + at;
    at = (t + n)[index];
    vb = group + at;
    at = (t + n * 2)[index];
    sedt = group + at;
    return (s16)Sound_RegisterBankSfx(vh, size, vb, sedt);
}

/* 8002CE88 Sound_CloseBanksFrom(first), Likely. Stops every SFX voice, then (only when banks first.. are open)
 * rewinds the header heap to bank `first`'s header, closes the libsnd VABs first..count-1 (by number, as opened), cuts the SFX table back to
 * the first entry (from 1) whose VAB is >= first (entry 0's VAB >= first: no SFX left; no such entry: count kept) and
 * leaves `first` banks open. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 34 of 69 words, 20 bytes longer. */
void Sound_CloseBanksFrom(int first_)
{
    s16 first = (s16)first_;
    int i;

    Sfx_StopAll();
    if (first >= g_SoundBankCount)
        return;
    g_SoundBankCurrent = g_SoundBankVab[first];
    i = first;
    do
        SsVabClose((s16)i);
    while (++i < g_SoundBankCount);
    for (i = 0; i < 0x6E; i++)
        if (g_SfxTable[i].vab >= first) {
            g_SfxTableCount = i;
            break;
        }
    g_SoundBankCount = first;
}

/* 8002CF88 Sfx_StopAll, Likely: all voices keyed off, every slot free (slot 23 down to 0). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 15 of 17 words, same size. */
void Sfx_StopAll(void)
{
    int i;

    SsUtAllKeyOff(0);
    for (i = 0; i < 24; i++)
        g_SfxSlots[i][0] = 0xFFFF;
}

/* 8002CFCC Sound_UpdateVoiceSlots, Likely (once a frame): a slot whose voice is off (status 0) or key-off with the
 * envelope still on (3) is freed; any other status clears the slot's 0x8000 "just keyed" bit. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 7 of 34 words, 4 bytes longer. */
void Sound_UpdateVoiceSlots(void)
{
    int i;

    SpuGetAllKeysStatus(g_SpuVoiceStatus);
    for (i = 0; i < 24; i++) {
        if (g_SpuVoiceStatus[i] == 0 || g_SpuVoiceStatus[i] == 3)
            g_SfxSlots[i][0] = 0xFFFF;
        else
            g_SfxSlots[i][0] &= 0x7FFF;
    }
}

/* 8002D2DC Sfx_StopVoice(slot), name Likely (sound_options.c calls it Sfx_Stop; unnamed in the annotations): a busy
 * slot's voice is keyed off; when libsnd accepts (0) the slot is freed. Returns -1 for a free slot, else
 * SsUtKeyOffV's result. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 18 of 24 words, same size. */
int Sfx_StopVoice(int slot_)
{
    s16 slot = (s16)slot_;
    int r;

    if (g_SfxSlots[slot][0] == 0xFFFF)
        return -1;
    r = SsUtKeyOffV(slot);
    if (r == 0)
        g_SfxSlots[slot][0] = 0xFFFF;
    return r;
}

/* Arguments: every routine here narrows its s16 arguments itself (sll / sra 16), so the C takes int and casts (a
 * caller's upper bits are ignored, as in the binary).
 *
 * The two volume routines scale by the master and option levels (32-bit products, wrapping) and keep bits 19..31;
 * in mono both channels take the louder one (narrowed to s16). */
static int scale_volume(s16 v)
{
    return (s32)((u32)((s32)v * g_SfxMasterVolume) * (u32)(s32)g_SfxOptionVolume) >> 19;
}

/* 8002D3C0 Sfx_SetSlotVolume(slot, left, right), Likely. Returns -1 for a free slot, else SsUtSetVVol's result. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 34 of 53 words, 8 bytes shorter. */
int Sfx_SetSlotVolume(int slot_, int left_, int right_)
{
    s16 left = (s16)left_, right = (s16)right_, slot = (s16)slot_;
    s16 l, r;

    if (g_SfxSlots[slot][0] == 0xFFFF)
        return -1;
    l = (left * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
    r = (right * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
    if (g_SoundMode == 1) {
        r = (s16)(r < l ? l : r);
        l = r;
    }
    return SsUtSetVVol(slot, l, r);
}

/* 8002D494 Sound_SetReverb(type, depth_left, depth_right), Likely. Sets the reverb type; only when libsnd took it
 * (returned the type): reverb on, the depth (Sound_SetReverbDepth), reverb volume 0. Returns the type or -1. */
int Sound_SetReverb(int type_, int depth_left_, int depth_right_)
{
    s16 type = (s16)type_, depth_left = (s16)depth_left_, depth_right = (s16)depth_right_;
    int r = SsUtSetReverbType(type);

    if (r != type)
        return -1;
    SsUtReverbOn();
    Sound_SetReverbDepth(depth_left, depth_right);
    Sound_SetMixLevel(0, 0);
    return r;
}

/* 8002D574 Sound_SetMixLevel(left, right): the reverb return volume (SsSetRVol), name kept (Unknown -> Likely
 * "Sound_SetReverbVolume"); the same scaling as Sfx_SetSlotVolume. Returns SsSetRVol's result. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 40 words, 36 bytes shorter. */
int Sound_SetMixLevel(int left_, int right_)
{
    s16 left = (s16)left_, right = (s16)right_;
    int l = (left * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
    int r = (right * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;

    if (g_SoundMode == 1) {
        r = (s16)(r < l ? l : r);
        l = r;
    }
    return SsSetRVol(l, r);
}
