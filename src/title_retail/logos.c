/* Retail USA Title and Options: the logos shown after power-on, main states 2 and 3.
 *
 * Four pictures, each 512 x 240 and stored as two halves, one after the other: one second in from black, one second
 * still, one second out. A fade is a rectangle over the whole screen whose colour is subtracted from the picture. */
#include "bag2_options.h"

extern s32 g_FlowTime;          /* 8005E7C0 frames in the current step. It is g_FlowSubStep in the other files;
                                 * the name decides two registers in Logos_DrawOne, and retail's cannot be that one. */
extern s32 g_MovieActive;       /* 8005E6A0 1 = the movie player owns the display (the main loop draws nothing) */
extern s32 g_LogoSprite;        /* 801919F0 left half of the current logo, 0 2 4 6 */
extern TimSprite g_LogoSprites[];       /* 8009BB84 eight halves, filled from archive row 9 */

u32 Archive_LoadEntrySize(int entry, void *dest);       /* 8001F6C0 */
/* A flat rectangle. The 4th byte of `rgb_mode` is the blend mode + 1. */
void Tile_AddRect(const s16 *rect, const u8 *rgb_mode, u32 *ot);        /* 8002E96C */
void Display_SetSize(int w, int h);             /* 8001ED78 */
void Frame_EndCleanup(void);                    /* 8002C9CC */
void Movie_Start(const char *name, u8 *buffer, u32 end_frame);          /* 80097E80 */
void Movie_Update(void);                        /* 800981B8 */

void Logos_Init(void);                          /* 8008F858 */
void Logos_Update(void);                        /* 8008F92C */
void Logos_PlayMovie(void);                     /* 8008F9B0 */
void Logos_DrawOne(void);                       /* 8008FA48 */
void Logos_Finish(void);                        /* 8008FEF8 */

#define LOGO_FRAMES 60          /* length of each step */

/* The two halves of the current logo. Taking the address first keeps retail's order of the two address loads. */
#define LEFT (&g_LogoSprites[0])[g_LogoSprite]
#define RIGHT (&g_LogoSprites[1])[g_LogoSprite]

/* 8008F858: main state 2. The archive is loaded until its magic is right and unpacked behind itself. */
void Logos_Init(void)
{
    u8 info[8];
    u8 *info_at;
    u32 size;
    u8 *unpacked;

    Xa_Stop();
    g_UnknownE6CC = 0;
    Frame_ResetGraphics();
    Display_SetSize(0x200, 0xF0);
    info_at = info;             /* set here, not in the call: retail holds it in a register over the loop */
    do {
        size = Archive_LoadEntrySize(9, g_RankingArchive);
    } while (!IsBpeMagic(g_RankingArchive));
    unpacked = g_RankingArchive + ((size + 3) / 4) * 4;
    Bpe_Decompress(g_RankingArchive, unpacked, info_at);
    TimTable_DecompressUpload(g_LogoSprites, unpacked, 0);
    g_LogoSprite = 0;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_FlowTime = 0;
    g_GlobalState = 3;
}

/* 8008F92C: main state 3, one frame. g_FlowPhase counts the logos. */
void Logos_Update(void)
{
    Xa_Update(0);
    Sound_UpdateVoiceSlots();
    Frame_Begin();
    switch (g_FlowPhase) {
    case 0:
        Logos_DrawOne();
        break;
    case 1:
        Logos_DrawOne();
        break;
    case 2:
        Logos_DrawOne();
        break;
    case 3:
        Logos_DrawOne();
        break;
    default:
        Logos_Finish();
        break;
    }
}

/* 8008F9B0: a logo that is a movie. Nothing calls it, and its file name is empty: left over. */
void Logos_PlayMovie(void)
{
    if (g_FlowStep == 0) {
        Movie_Start("\\.STR;1", g_RankingArchive, 2);
        g_FlowStep = 1;
    }
    Movie_Update();
    if (g_MovieActive == 0) {
        g_UnknownE6CC = 0;
        Frame_ResetGraphics();
        Display_SetSize(0x200, 0xF0);
        g_FlowStep = 0;
        g_FlowTime = 0;
        g_FlowPhase++;
    }
}

/* 8008FA48: one frame of a logo. The last frame draws the black rectangle without the picture. */
void Logos_DrawOne(void)
{
    s16 rect[4];
    u8 colour[4];
    int dark;

    g_FlowTime++;
    switch (g_FlowStep) {
    case 0:
        dark = g_FlowTime * 255 / LOGO_FRAMES;
        if (dark > 255)
            dark = 255;
        dark = 255 - dark;
        colour[0] = dark;
        colour[1] = dark;
        colour[2] = dark;
        colour[3] = 2;
        rect[0] = 0;
        rect[1] = 0;
        rect[2] = 0x200;
        rect[3] = 0xF0;
        Tile_AddRect(rect, colour, g_OrderingTable);
        if (g_FlowTime >= LOGO_FRAMES) {
            g_FlowTime = 0;
            g_FlowStep++;
        }
        break;
    case 1:
        g_FlowStep = 2;
        g_FlowTime = 0;
    case 2:
        if (g_FlowTime >= LOGO_FRAMES) {
            g_FlowTime = 0;
            g_FlowStep++;
        }
        break;
    case 3:
        dark = g_FlowTime * 255 / LOGO_FRAMES;
        if (dark > 255)
            dark = 255;
        colour[0] = dark;
        colour[1] = dark;
        colour[2] = dark;
        colour[3] = 2;
        rect[0] = 0;
        rect[1] = 0;
        rect[2] = 0x200;
        rect[3] = 0xF0;
        Tile_AddRect(rect, colour, g_OrderingTable);
        if (g_FlowTime >= LOGO_FRAMES) {
            g_LogoSprite += 2;
            g_FlowPhase++;
            g_FlowStep = 0;
            g_FlowTime = 0;
            return;
        }
        break;
    }
    SPRITE_ADD(LEFT, 0x80, 0x80, 0x80, 0, 0, LEFT.u, LEFT.v, LEFT.clut, LEFT.w, LEFT.h);
    SPRITE_ADD(RIGHT, 0x80, 0x80, 0x80, 0x100, 0, RIGHT.u, RIGHT.v, RIGHT.clut, RIGHT.w, RIGHT.h);
}

/* 8008FEF8: after the last logo, on to the opening movie (main state 4). */
void Logos_Finish(void)
{
    Frame_EndCleanup();
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_FlowTime = 0;
    g_GlobalState = 4;
}