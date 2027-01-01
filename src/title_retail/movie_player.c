/* Retail USA Title and Options: the movie player. It follows the streaming sample of Sony's PsyQ library.
 *
 * Five stations work at the same time, each feeding the next:
 *   disc -> ring buffer (32 sectors) -> Movie_NextVlc unpacks a frame's codes -> the MDEC chip turns them into pixels,
 *   one strip of 16 x 240 pixels at a time -> Movie_StripDone copies the strip into video memory.
 * While one picture is built up in the one half of video memory, the other half is on the screen. A pixel has three bytes
 * here and video memory counts in units of two, so every width in it is 3/2 of the width in pixels: 320 becomes 480 and
 * a strip of 16 becomes 24. */
#include "bag2_options.h"

typedef struct { s16 x, y, w, h; } RECT;
typedef struct { RECT disp, screen; u8 isinter, isrgb24, pad0, pad1; } DISPENV;
typedef struct { u8 opaque[0x5C]; } DRAWENV;
typedef struct { u8 minute, second, sector, track; } CdlLOC;
typedef struct { CdlLOC pos; u32 size; char name[16]; } CdlFILE;
typedef struct {                /* PsyQ LIBCD.H StHEADER: first 32 bytes of each video sector */
    u16 id, type;
    u16 secCount, nSectors;
    u32 frameCount;             /* +08 */
    u32 frameSize;
    u16 width, height;          /* +10 */
    u32 headm, headv;
} StHEADER;

typedef struct DecEnv {
    u32 *vlcbuf[2];             /* +00 unpacked codes of two frames */
    s32 vlcid;                  /* +08 the one filled last */
    u32 *imgbuf;                /* +0C pixels of one strip */
    RECT rect[2];               /* +10 the two pictures in video memory */
    s32 rectid;                 /* +20 the one being built */
    RECT slice;                 /* +24 place of the current strip */
    s32 isdone;                 /* +2C 1 = the picture is complete */
} DecEnv;

extern u32 g_MovieEndFrame;     /* 80191BF0 */
extern u32 *g_MovieVlcTable;    /* 80191BF4 */
extern s32 g_MovieEnded;        /* 80191BF8 */
extern s32 g_MovieFirstStrip;   /* 80191BFC */
extern DecEnv g_MovieDec;       /* 80191C00 */
extern s32 g_MovieWidth;        /* 8009C630 size of the last frame, pixels */
extern s32 g_MovieHeight;       /* 8009C634 */
extern s32 g_MovieActive;       /* 8005E6A0 */
extern DISPENV g_DispEnv[2];    /* 8005E788 */
extern DRAWENV g_DrawEnv[2];    /* 8005E6D0 */
extern s32 StCdIntrFlag;        /* 8008B6BC */
extern s16 g_MasterVolumeLeft;  /* 80080674 */
extern s16 g_MasterVolumeRight; /* 8006EEC0 */

/* PsyQ */
int  ClearImage(RECT *rect, u8 r, u8 g, u8 b);  /* 8004810C */
int  DrawSync(int mode);                        /* 80047F88 */
int  VSync(int mode);                           /* 8004010C */
void SetDispMask(int on);                       /* 80047EF0 */
DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);       /* 8004ACBC */
DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h);       /* 8004ABFC */
DISPENV *PutDispEnv(DISPENV *env);              /* 800487B8 */
DRAWENV *PutDrawEnv(DRAWENV *env);              /* 800485EC */
CdlFILE *CdSearchFile(CdlFILE *file, const char *name);                 /* 80040FCC */
int  CdControl(u8 com, const u8 *param, u8 *result);                    /* 80043F5C */
int  CdControlB(u8 com, const u8 *param, u8 *result);                   /* 800441CC */
void *CdReadyCallback(void (*func)(void));      /* 80043F3C */
void *CdDataCallback(void (*func)(void));       /* 8004433C */
int  CdRead2(int mode);                         /* 8004193C */
void StSetRing(u32 *ring, u32 sectors);         /* 80040DCC */
void StSetStream(u32 mode, u32 start, u32 end, void (*func1)(void), void (*func2)(void));       /* 80041B3C */
u32  StGetNext(u32 **data, u32 **header);       /* 80041CBC */
u32  StFreeRing(u32 *data);                     /* 80041BCC */
void StCdInterrupt(void);                       /* 80041D9C */
void SsSetMVol(s16 left, s16 right);            /* 8003988C */
/* LIBPRESS, linked into this overlay */
void DecDCTReset(int mode);                     /* 8009B084 */
void DecDCTin(u32 *codes, int mode);            /* 8009B1DC */
void DecDCTout(u32 *pixels, int words);         /* 8009B258 */
void *DecDCToutCallback(void (*func)(void));    /* 8009B320 */
int  DecDCTvlc2(u32 *stream, u32 *codes, u32 *table);                   /* 8009B744 */
void DecDCTvlcBuild(u32 *table);                /* 8009BA94 */

void Display_SetSize(int w, int h);             /* 8001ED78 */
void Display_Init(void);                        /* 8001EDAC */

void Movie_Start(const char *name, u8 *buffer, u32 end_frame);          /* 80097E80 */
void Movie_Update(void);                        /* 800981B8 */
void Movie_Stop(void);                          /* 800982EC */
void Movie_StripDone(void);                     /* 800983D4 */
int  Movie_NextVlc(DecEnv *dec);                /* 800985A4 */
u32 *Movie_NextFrame(DecEnv *dec);              /* 8009862C */
void Movie_Sync(DecEnv *dec, int mode);         /* 80098764 */

#define CdlPause        0x09
#define CdlDemute       0x0C
#define CdlSetmode      0x0E
#define CdlSeekL        0x15
#define CdlModeRT       0x40
#define CdlModeSpeed    0x80
#define CdlModeStream   0x100
#ifndef WAIT_TIME               /* the behaviour tests use a shorter one */
#define WAIT_TIME       0x800000        /* tries before giving up */
#endif
#define DEC_RGB24       1

#define setRECT(r, _x, _y, _w, _h) (r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h)
/* Words of one strip: 16 x 16 pixels of three bytes are 192 words. */
#define STRIP_WORDS(s) ((((s).h - 1) / 16 + 1) * (((((s).w - 1) / 24 + 1) * 3) << 6))

/* 80097E80: opens the movie `name` and shows its first picture. `end_frame` is the frame number that ends it.
 * `buffer` is cut into: codes 64 KB, codes 64 KB, one strip, the table of the code unpacker, the ring buffer. */
void Movie_Start(const char *name, u8 *buffer, u32 end_frame)
{
    CdlFILE file;
    CdlLOC loc;
    RECT rect;
    CdlFILE *found;

    setRECT(&rect, 0, 0, 512, 480);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    g_MovieEndFrame = end_frame;
    g_MovieFirstStrip = 1;
    g_MovieActive = 1;
search:
    found = CdSearchFile(&file, name);
    if (found == 0 || found == (CdlFILE *)-1)
        goto search;

    g_MovieDec.vlcbuf[0] = (u32 *)buffer;
    buffer += 0x10000;
    g_MovieDec.vlcbuf[1] = (u32 *)buffer;
    buffer += 0x10000;
    g_MovieDec.imgbuf = (u32 *)buffer;
    buffer += 0x5A00;
    g_MovieVlcTable = (u32 *)buffer;
    buffer += 0x11000;
    loc.minute = file.pos.minute;
    loc.second = file.pos.second;
    loc.sector = file.pos.sector;
    DecDCTvlcBuild(g_MovieVlcTable);
    g_MovieDec.vlcid = 0;
    g_MovieDec.rectid = 0;
    g_MovieDec.isdone = 0;
    setRECT(&g_MovieDec.rect[0], 0, 0, 480, 240);
    setRECT(&g_MovieDec.rect[1], 0, 240, 480, 240);
    setRECT(&g_MovieDec.slice, 0, 0, 24, 240);

    /* each picture is shown while the other one is drawn */
    SetDefDispEnv(&g_DispEnv[0], g_MovieDec.rect[0].x, g_MovieDec.rect[0].y, g_MovieDec.rect[0].w, g_MovieDec.rect[0].h);
    g_DispEnv[0].isrgb24 = 1;
    g_DispEnv[0].isinter = 0;
    SetDefDrawEnv(&g_DrawEnv[0], g_MovieDec.rect[1].x, g_MovieDec.rect[1].y, g_MovieDec.rect[1].w, g_MovieDec.rect[1].h);
    SetDefDispEnv(&g_DispEnv[1], g_MovieDec.rect[1].x, g_MovieDec.rect[1].y, g_MovieDec.rect[1].w, g_MovieDec.rect[1].h);
    g_DispEnv[1].isrgb24 = 1;
    g_DispEnv[1].isinter = 0;
    SetDefDrawEnv(&g_DrawEnv[1], g_MovieDec.rect[0].x, g_MovieDec.rect[0].y, g_MovieDec.rect[0].w, g_MovieDec.rect[0].h);
    Display_SetSize(320, 240);

    DecDCTReset(0);
    g_MovieEnded = 0;
    DecDCToutCallback(Movie_StripDone);
    StSetRing((u32 *)buffer, 32);
    StSetStream(DEC_RGB24, 1, 0xFFFFFFFF, 0, 0);
    while (CdControl(CdlSeekL, (u8 *)&loc, 0) == 0)
        ;
    while (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT) == 0)
        ;
    Movie_NextVlc(&g_MovieDec);
    DecDCTin(g_MovieDec.vlcbuf[g_MovieDec.vlcid], DEC_RGB24);
    DecDCTout(g_MovieDec.imgbuf, STRIP_WORDS(g_MovieDec.slice));
    Movie_NextVlc(&g_MovieDec);
    Movie_Sync(&g_MovieDec, 0);
    CdControl(CdlDemute, 0, 0);
    g_UnknownE6CC = 0;
    SetDispMask(1);
}

/* 800981B8: one frame: show the finished picture, start the next one, and unpack the codes of the one after it. */
void Movie_Update(void)
{
    int id;

    if (g_MovieActive == 0)
        return;
    id = g_MovieDec.rectid ? 0 : 1;
    PutDispEnv(&g_DispEnv[id]);
    PutDrawEnv(&g_DrawEnv[id]);
    DecDCTin(g_MovieDec.vlcbuf[g_MovieDec.vlcid], DEC_RGB24);
    DecDCTout(g_MovieDec.imgbuf, STRIP_WORDS(g_MovieDec.slice));
    Movie_NextVlc(&g_MovieDec);
    Movie_Sync(&g_MovieDec, 0);
    if (g_MovieEnded == 1)
        Movie_Stop();
}

/* 800982EC: ends the movie: callbacks off, the drive paused at double speed, video memory black, the game's display and
 * master volume back. */
void Movie_Stop(void)
{
    u8 mode[8];
    RECT rect;

    if (g_MovieActive == 0)
        return;
    SetDispMask(0);
    SsSetMVol(0, 0);
    DecDCToutCallback(0);
    CdDataCallback(0);
    CdReadyCallback(0);
    CdControlB(CdlPause, 0, 0);
    mode[0] = CdlModeSpeed;
    CdControlB(CdlSetmode, mode, 0);
    setRECT(&rect, 0, 0, 512, 480);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    Display_Init();
    VSync(0);
    SetDispMask(1);
    SsSetMVol(g_MasterVolumeLeft, g_MasterVolumeRight);
    g_MovieActive = 0;
}

/* 800983D4: called by the MDEC each time a strip is ready. Copies it into video memory and asks for the next one; after
 * the last strip it changes to the other picture. A width that is no multiple of 16 pixels makes the first step narrower. */
void Movie_StripDone(void)
{
    s16 odd;

    if (StCdIntrFlag) {         /* a disc interrupt was put off: the copy from the drive must not meet the MDEC's */
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    LoadImage((s16 *)&g_MovieDec.slice, g_MovieDec.imgbuf);
    if (g_MovieFirstStrip && (odd = g_MovieDec.rect[g_MovieDec.rectid].w % 24)) {
        g_MovieDec.slice.x += odd * 3 / 2;
        g_MovieFirstStrip = 0;
    } else {
        g_MovieDec.slice.x += 24;
    }
    if (g_MovieDec.slice.x < g_MovieDec.rect[g_MovieDec.rectid].x + g_MovieDec.rect[g_MovieDec.rectid].w) {
        DecDCTout(g_MovieDec.imgbuf, STRIP_WORDS(g_MovieDec.slice));
    } else {
        g_MovieDec.isdone = 1;
        g_MovieDec.rectid = g_MovieDec.rectid ? 0 : 1;
        g_MovieDec.slice.x = g_MovieDec.rect[g_MovieDec.rectid].x;
        g_MovieDec.slice.y = g_MovieDec.rect[g_MovieDec.rectid].y;
        g_MovieFirstStrip = 1;
    }
}

/* 800985A4: unpacks the next frame's codes into the buffer that is not in use. -1 = the disc delivered nothing. */
int Movie_NextVlc(DecEnv *dec)
{
    int tries = WAIT_TIME;
    u32 *frame;

    while ((frame = Movie_NextFrame(dec)) == 0) {
        if (--tries == 0)
            return -1;
    }
    dec->vlcid = dec->vlcid ? 0 : 1;
    DecDCTvlc2(frame, dec->vlcbuf[dec->vlcid], g_MovieVlcTable);
    StFreeRing(frame);
    return 0;
}

/* 8009862C: the next complete frame in the ring buffer, 0 = none arrived. Takes the picture's size from its header. */
u32 *Movie_NextFrame(DecEnv *dec)
{
    RECT rect;
    u32 *data;
    StHEADER *header;
    int tries = WAIT_TIME;

    while (StGetNext(&data, (u32 **)&header)) {
        if (--tries == 0)
            return 0;
    }
    if (header->frameCount >= g_MovieEndFrame)
        g_MovieEnded = 1;
    if (g_MovieWidth != header->width || g_MovieHeight != header->height) {
        setRECT(&rect, 0, 0, 480, 480);
        ClearImage(&rect, 0, 0, 0);
        g_MovieWidth = header->width;
        g_MovieHeight = header->height;
    }
    dec->rect[0].w = dec->rect[1].w = g_MovieWidth * 3 / 2;
    dec->rect[0].h = dec->rect[1].h = g_MovieHeight;
    dec->slice.h = g_MovieHeight;
    return data;
}

/* 80098764: waits until the picture is complete. After too many tries it goes on as if it were. */
void Movie_Sync(DecEnv *dec, int mode)
{
    volatile u32 tries = WAIT_TIME;

    while (dec->isdone == 0) {
        if (--tries == 0) {
            dec->isdone = 1;
            dec->rectid = dec->rectid ? 0 : 1;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}