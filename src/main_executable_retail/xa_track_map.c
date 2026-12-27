/*
 * xa_track_map.c -- the resident XA streaming routines (Main Executable): Xa_Init 8003564C, Xa_Play 80035760,
 * Xa_SeekFile 80035930, Xa_Update 80035AA8.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/xa_track_map.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The CD calls are stubs in the proof (their command and parameter bytes are recorded).
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;

typedef struct { u8 minute, second, sector, track; } CdlLOC;
typedef struct { CdlLOC pos; u32 size; char name[16]; } CdlFILE;

int  CdInit(void);                                      /* 80040DFC PsyQ LIBCD: 1 when the drive answered */
CdlFILE *CdSearchFile(CdlFILE *fp, const char *name);   /* 80040FCC PsyQ LIBCD: 0 not found, -1 busy */
int  CdControl(int com, const u8 *param, u8 *result);   /* 80043F5C PsyQ LIBCD */
int  CdControlB(int com, const u8 *param, u8 *result);  /* 800441CC PsyQ LIBCD: 0 until the drive takes it */
void Xa_Stop(void);                                     /* 800356F8 Likely: Xa_StopNow, then idle state */
void Xa_StopNow(void);                                  /* 800358C8 Confirmed: mute, CdlPause, g_XaTrack = -1 */
void Xa_ResumeTrack(void);                              /* 800359F8 Speculative: Xa_Update(1) calls it first */
void Xa_ApplyCdMixVolume(int volume);                   /* 800359A0 Confirmed */
void Xa_ApplyTrackVolume(int track);                    /* 80035BE0 Confirmed (xa_volume_native.c) */
int  Xa_Play(int track, int flag);

extern s16 g_XaLoop;            /* 8008A348: & 1 restart at the end, & 2 fading out */
extern s32 g_XaStartSector;     /* 8008A34C: BCD min:sec:sector of the playing file, as one word */
extern s16 g_XaTrack;           /* 8008A350: playing track, -1 none */
extern s32 g_XaClock;           /* 8008A354: 60 ticks a second since the start */
extern s32 g_XaSector;          /* 8008A358 */
extern u8  g_XaFadeTotal;       /* 8008A330: fade length in frames */
extern u8  g_XaFadeLeft;        /* 8008A331 */
extern u8  g_XaMasterVolume;    /* 8008A332: the SOUND menu's music level */
extern u8  g_XaVolume;          /* 8008A35C: applied level (master x track level / 127) */
extern u8  g_XaChannel;         /* 8008A35D */

/* Retail tables: 4 XA files, 32 tracks */
extern CdlLOC g_XaFilePosRetail[4];            /* 8008A338 */
extern const char *g_XaFileNamesRetail[4];     /* 80056B78 */
extern u16 g_XaLengthRetail[32];               /* 80056B88: seconds a track may play */
#define XA_TRACKS    32
#define XA_FILES     4
#define g_XaFilePos  g_XaFilePosRetail
#define g_XaLength   g_XaLengthRetail

enum { CdlMute = 0x0B, CdlDemute = 0x0C, CdlSetfilter = 0x0D, CdlSetmode = 0x0E, CdlSeekL = 0x15, CdlReadS = 0x1B };

#define XA_PHYSICAL(track) (track)

/* 8003564C Xa_Init, Confirmed: wait for libcd, find every XA file and keep its position, stop, full volume. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 50 words, 28 bytes longer. */
int Xa_Init(void)
{
    CdlFILE fp;
    int i;
    while (!CdInit())
        ;
    for (i = 0; i < XA_FILES; i++) {
    retry:
        if ((u32)((int)CdSearchFile(&fp, g_XaFileNamesRetail[i]) + 1) < 2)
            goto retry;
        g_XaFilePos[i] = fp.pos;
    }
    Xa_Stop();
    g_XaMasterVolume = 0x7F;
    Xa_ApplyCdMixVolume(0x7F);
    return 0;
}

/* 80035760 Xa_Play(track, flag), Confirmed: start XA track `track` (file track / 8, channel track % 8); refused (-1)
 * when the track is out of range or another track plays. flag & 1: Xa_Update restarts it at its end. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 90 words, 36 bytes shorter. */
int Xa_Play(int track, int flag)
{
    u8 filter[2], mode;
    unsigned physical;
    
    if (track >= XA_TRACKS || g_XaTrack != -1)
        return -1;
    CdControl(CdlMute, 0, 0);
    physical = XA_PHYSICAL(track);
    filter[0] = 1;
    filter[1] = physical & 7;
    g_XaChannel = filter[1];
    CdControlB(CdlSetfilter, filter, 0);
    mode = 0xC8;                   /* double speed, XA-ADPCM, filter */
    CdControlB(CdlSetmode, &mode, 0);
    while (!CdControlB(CdlReadS, (const u8 *)&g_XaFilePos[track / 8], 0))
        ;
    CdControl(CdlDemute, 0, 0);
    g_XaTrack = track;                /* the logical track: Xa_Update, the length and level tables keep using it */
    g_XaLoop = flag & 1;
    g_XaSector = g_XaFilePos[track / 8].sector + (g_XaFilePos[track / 8].second << 8);
        g_XaSector += g_XaFilePos[track / 8].minute << 16;
    g_XaClock = 0;
    g_XaStartSector = g_XaSector;
    return 0;
}

/* 80035930 Xa_SeekFile(track), Confirmed: when no track plays, CdlSeekL to the track's file until the drive takes it
 * (primes the drive for the select screens' music). */
void Xa_SeekFile(int track)
{
    if (g_XaTrack != -1)
        return;
    while (!CdControlB(CdlSeekL, (const u8 *)&g_XaFilePos[XA_PHYSICAL(track) / 8], 0))
        ;
}

/* 80035AA8 Xa_Update(resume), Confirmed: once a frame. At the track's length (seconds) a looping track restarts and
 * any other stops; while fading (g_XaLoop & 2) the level steps down to 0 and the track stops. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 31 of 79 words, 4 bytes longer. */
void Xa_Update(int resume)
{
    int v;
    if (resume == 1)
        Xa_ResumeTrack();
    if (g_XaTrack != -1) {
        v = g_XaClock / 60;
        if (v >= g_XaLength[g_XaTrack]) {
            if (g_XaLoop & 1) {
                v = g_XaTrack;
                g_XaTrack = -1;
                Xa_Play(v, 1);
            } else {
                Xa_StopNow();
            }
        }
        if (g_XaLoop & 2) {
            if (g_XaFadeLeft == 0) {
                g_XaFadeTotal = 0;
                g_XaFadeLeft = 0;
                Xa_StopNow();
            } else {
                g_XaFadeLeft--;
                v = g_XaFadeLeft;
                v = (v << 12) * g_XaVolume / g_XaFadeTotal >> 12;
                Xa_ApplyCdMixVolume(v & 0xFF);
            }
        }
    }
}
