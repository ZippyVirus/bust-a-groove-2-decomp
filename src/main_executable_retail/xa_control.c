/*
 * xa_control.c -- the XA music stop, CD mixer volume and fade request (Main Executable 800356F8, 800359A0, 80035A80).
 *
 * DECOMPILED 2026-11-27 from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/xa_control.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The other XA routines (Xa_Init, Xa_Play, Xa_SeekFile, Xa_Update) are in xa_track_map.c, Xa_ApplyTrackVolume in
 * xa_volume_native.c.
 *
 * The CD library calls are stubs in the proof (never the drive): CdControl records its command and parameter words,
 * CdMix records the four attenuation bytes it is given. Xa_StopNow 800358C8 (pause until the drive accepts, the
 * playing state reset, the applied volume re-sent) is a stub too.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef int s32;

extern u8  g_XaFadeTotal;       /* 8008A330: fade length in frames */
extern u8  g_XaFadeLeft;        /* 8008A331 */
extern s16 g_XaLoop;            /* 8008A348: & 1 restart at the end, & 2 fading out */
extern s32 g_XaStartSector;     /* 8008A34C */
extern s16 g_XaTrack;           /* 8008A350: playing track, -1 none */
extern s32 g_XaClock;           /* 8008A354 */
extern s32 g_XaSector;          /* 8008A358 */
extern u8  g_XaChannel;         /* 8008A35D */
extern u8  g_SoundMode;         /* 8005E6B8: 0 stereo, 1 mono (sound_core.c) */

void Xa_StopNow(void);                                       /* 800358C8 */
int  CdControl(u8 com, const u8 *param, u8 *result);         /* 80043F5C */
int  CdControlB(u8 com, const u8 *param, u8 *result);        /* 800441CC: 0 until the drive takes the command */
int  CdMix(const u8 *atv);                                   /* 8004431C (CdMix | DsMix by signature) */
int  Xa_ApplyCdMixVolume(unsigned volume);                   /* 800359A0 */

/* 800356F8 Xa_Stop, Likely: stop now, then forget the track (track -1, flags 0, channel 0, clock 0, sector and start
 * -1) and send CdlMute (0x0B). Returns CdControl's result (callers ignore it). */
int Xa_Stop(void)
{
    Xa_StopNow();
    g_XaTrack = -1;
    g_XaLoop = 0;
    g_XaClock = 0;
    g_XaChannel = 0;
    g_XaSector = -1;
    g_XaStartSector = -1;
    return CdControl(0x0B, 0, 0);
}

/* 800359A0 Xa_ApplyCdMixVolume(volume), Confirmed: the CD-to-SPU attenuation (CdlATV order: L->L, L->R, R->R, R->L).
 * Stereo: level on L->L and R->R. Mono: half the (byte) level on all four. Returns CdMix's result. */
int Xa_ApplyCdMixVolume(unsigned volume_)
{
    u8 volume = (u8)volume_;
    u8 atv[4];

    if (g_SoundMode == 0) {
        atv[0] = volume;
        atv[1] = 0;
        atv[2] = volume;
        atv[3] = 0;
    } else {
        atv[0] = volume >> 1;
        atv[1] = volume >> 1;
        atv[2] = volume >> 1;
        atv[3] = volume >> 1;
    }
    return CdMix(atv);
}

/* 80035A80 Xa_RequestFade(frames), Confirmed: a fade-out of `frames` (byte) frames; Xa_Update counts it down (flag 2).
 * Zero is accepted here (what a zero fade then does is Xa_Update's business). */
void Xa_RequestFade(unsigned frames)
{
    u8 n = (u8)frames;

    g_XaFadeTotal = n;
    g_XaFadeLeft = n;
    g_XaLoop |= 2;
}

/* 800358C8 Xa_StopNow, Confirmed: sound off, then CdlPause until the drive accepts it; no track plays any more, and the
 * volume is set again for the next one (a fade may have turned it down). */
extern u8 g_XaVolume;           /* 8008A35C: the applied level */
void Xa_StopNow(void)
{
    CdControl(0x0B, 0, 0);                      /* CdlMute */
    while (CdControlB(0x09, 0, 0) == 0)         /* CdlPause */
        ;
    g_XaTrack = -1;
    g_XaClock = 0;
    g_XaLoop = 0;
    Xa_ApplyCdMixVolume(g_XaVolume);
}

/* 800359F8 Xa_PollPosition, Confirmed: asks the drive which sector it has just read (CdlGetlocL) and keeps minutes, seconds and
 * sector in one word, 0x00MMSSFF. The answer's second byte is a time in BCD, so it is never above 0x59: a negative one
 * means the drive had no answer, and the old place stays. Without a track the place is -1. */
extern u8 g_XaLocation[8];      /* 8008A328: the drive's answer */
void Xa_PollPosition(void)
{
    if (g_XaTrack == -1) {
        g_XaStartSector = -1;
        return;
    }
    CdControlB(0x10, 0, g_XaLocation);
    if (((s8 *)g_XaLocation)[1] >= 0)
        g_XaStartSector = g_XaLocation[2] + (g_XaLocation[1] << 8) + (g_XaLocation[0] << 16);
}
