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
typedef struct SfxEntry { s16 vab; s16 program; u16 id; u16 attr; u32 pitch; } SfxEntry;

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
/* NONMATCHING (CC1PSX 2.95.2 -O2): 26 of 37 words, same size;
 * the three table loads take other registers. */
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
/* NONMATCHING (CC1PSX 2.95.2 -O2): 61 of 64 words, same size;
 * v0 and v1 swapped in three instructions. */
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
void Sfx_StopAll(void)
{
    int i;

    SsUtAllKeyOff(0);
    for (i = 0; i < 24; i++)
        g_SfxSlots[i][0] = 0xFFFF;
}

/* 8002CFCC Sound_UpdateVoiceSlots, Likely (once a frame): a slot whose voice is off (status 0) or key-off with the
 * envelope still on (3) is freed; any other status clears the slot's 0x8000 "just keyed" bit. */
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
int Sound_SetMixLevel(int left_, int right_)
{
    s16 left = left_, right = right_;

    left = (left * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
    right = (right * g_SfxMasterVolume * g_SfxOptionVolume) >> 19;
    if (g_SoundMode == 1) {
        left = right = right < left ? left : right;
    }
    return SsSetRVol(left, right);
}

/* 8002CACC Sound_Reset, Likely (Game_Main, once, after Sound_Init): every voice off, all volumes at their start values, no bank
 * and no effect registered, every voice slot free. */
extern s16 g_Volume674;             /* 80080674: 0x7F here; nothing in C reads it yet */
extern s16 g_Volume6EEC0;           /* 8006EEC0: the same */
extern u8  g_SoundHeaderHeap[0x116C0];   /* 8006EFB0: the headers of the open banks, one behind the other */
void SsSetMVol(s16 left, s16 right);                                                     /* 8003988C */
void SsSetMono(void);                                                                    /* 8003F25C */
void SsSetStereo(void);                                                                  /* 8003F26C */
void Sound_SetCdReverb(s32 on);                                                          /* 8002D614 */

void Sound_Reset(void)
{
    int i;

    SsUtAllKeyOff(0);
    g_Volume674 = 0x7F;
    g_Volume6EEC0 = 0x7F;
    g_SfxMasterVolume = 0x1000;
    g_SfxOptionVolume = 0x5A;
    g_SoundBankCount = 0;
    g_SoundBankCurrent = (s32)g_SoundHeaderHeap;
    SsSetMVol(0x7F, 0x7F);
    if (g_SoundMode == 1)
        SsSetMono();
    else
        SsSetStereo();
    Sound_SetCdReverb(0);
    g_SfxTableCount = 0;
    for (i = 0; i < 0x6E; i++)
        g_SfxTable[i].vab = -1;
    for (i = 0; i < 24; i++)
        g_SfxSlots[i][0] = 0xFFFF;
    for (i = 0; i < 8; i++)
        g_SoundBankVab[i] = 0;
}

/* 8002CBE0 Sound_RegisterBankSfx(header, header size, samples, effects), Likely (Sound_OpenBankGroup): opens one bank of sounds.
 * The header is copied to the header heap, because libsnd keeps reading it; the samples go to the sound chip's own memory.
 * Then the bank's effects are added to the one table in which Sfx_Play looks for a number. Effect i plays program i of the
 * bank, and bits 6..12 of its `attr` take that program's volume.
 * Returns the bank's number, or -1. SystemError('V', n) reports which step failed: 0 the heap is full, 1 no bank free, 2 the
 * samples do not fit, 3 more than 110 effects, 4 the transfer did not end. */
typedef struct { u8 tones, mvol, prior, mode, mpan, reserved0; s16 attr; u32 reserved1, reserved2; } ProgAtr;
typedef struct {                    /* PsyQ's VagAtr, 0x20 bytes */
    u8 prior, mode, vol, pan, center, shift, min, max, vibW, vibT, porW, porT, pbmin, pbmax, reserved1, reserved2;
    u16 adsr1, adsr2;
    s16 prog, vag, reserved[4];
} VagAtr;
typedef struct { u16 id, attr; u32 pitch; } SfxRow;
typedef struct { u32 count; SfxRow row[1]; } SfxList;
s16  SsVabOpenHead(u8 *header, s16 bank);                                                /* 8003F6AC */
s16  SsVabTransBody(const u8 *body, s16 bank);                                           /* 8003FE7C */
s16  SsVabTransCompleted(s16 wait);                                                      /* 8004002C */
s16  SsUtGetVagAtr(s16 bank, s16 program, s16 tone, VagAtr *attr);                       /* 8003BB1C */
void SystemError(u8 code, s32 n);                                                        /* 8004B64C  BIOS */
void *Memcpy_Fast(void *dst, const void *src, u32 n);                                    /* 8001F038 */

int Sound_RegisterBankSfx(const void *vh, int size, const void *vb, const void *sedt)
{
    const SfxList *list = sedt;
    VagAtr tone;
    const SfxRow *row;
    u32 i, count;
    s16 bank;

    if (g_SoundBankCurrent + size - (s32)g_SoundHeaderHeap > 0x116C0) {
        SystemError('V', 0);
        return -1;
    }
    g_SoundBankVab[g_SoundBankCount] = g_SoundBankCurrent;
    Memcpy_Fast((void *)g_SoundBankCurrent, vh, size);
    bank = SsVabOpenHead((u8 *)g_SoundBankCurrent, -1);
    if (bank < 0) {
        SystemError('V', 1);
        return -1;
    }
    g_SoundBankCurrent += size;
    if (SsVabTransBody(vb, bank) != bank) {
        SystemError('V', 2);
        return -1;
    }
    count = list->count;
    if (count + g_SfxTableCount >= 0x6E) {
        SystemError('V', 3);
        return -1;
    }
    row = list->row;
    for (i = 0; i < count; i++) {
        SsUtGetVagAtr(bank, i, 0, &tone);
        g_SfxTable[i + g_SfxTableCount].vab = bank;
        g_SfxTable[i + g_SfxTableCount].program = i;
        g_SfxTable[i + g_SfxTableCount].id = row->id;
        { int vol = tone.vol << 6; g_SfxTable[i + g_SfxTableCount].attr = (row->attr & 0xC03F) | vol; }
        g_SfxTable[i + g_SfxTableCount].pitch = row->pitch;
        row++;
    }
    g_SfxTableCount += count;
    if (SsVabTransCompleted(1) == -1) {
        SystemError('V', 4);
        return -1;
    }
    g_SoundBankCount++;
    return bank;
}

/* 8002D33C Sfx_SetSlotPitch(slot, pitch), Likely: bends the sound that plays in a voice slot from the pitch it was started with to a
 * new one. A pitch is note * 128 + fine. Returns -1 for a free slot or a negative pitch, else SsUtChangePitch's
 * result. Nothing on the disc calls it. */
int SsUtChangePitch(s16 voice, s16 vab, s16 program, s16 old_note, s16 old_fine, s16 note, s16 fine);    /* 8003B9EC */
int Sfx_SetSlotPitch(int slot_, int pitch_)
{
    s16 slot = (s16)slot_, pitch = (s16)pitch_;

    if (g_SfxSlots[slot][0] == 0xFFFF || pitch < 0)
        return -1;
    return SsUtChangePitch(slot, g_SfxSlots[slot][0] & 0x7FFF, g_SfxSlots[slot][1], g_SfxSlots[slot][2] >> 7,
                           g_SfxSlots[slot][2] & 0x7F, pitch >> 7, pitch & 0x7F);
}
