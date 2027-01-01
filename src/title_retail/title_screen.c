/* Retail USA Title and Options: the title screen, from its set-up to the choice of a game mode.
 *
 * Title_Init loads the pictures and the song. Title_Update then runs one of three steps a frame: fade in, arrival of the
 * logo, menu. The menu (Title_MenuUpdate) is where a mode is picked; its exit is the way into the 2-player game. */
#include "bag2_options.h"

extern u16 g_PadStatus[2];      /* 800606FC low byte 0 = answered, bits 12..15 = pad type */
extern s32 g_TitleSubstate;     /* 80191C3C 0 fade in, 1 logo drop, 2 menu */
extern s32 g_TitleTwoPads;      /* 80191CC0 both ports hold a pad */
extern void (*g_TitleSteps[])(void);    /* 8009C810 by substate */

extern s32 g_TitleDanceViewSum; /* 80191C30 0 = Dance View is still locked */
extern s32 g_TitleIdleSeconds;  /* 80191C34 without input, the demo starts after this long */
extern s32 g_TitleUnknownC38;   /* 80191C38 only cleared */
extern s32 g_TitleCursor;       /* 80191C40 0 1 player, 1 2 players, 2 practice, 3 dance view, 4 options */
extern s32 g_TitleFade;         /* 80191C44 brightness taken off the screen, 255..0 on the way in */
extern s32 g_TitleLeaving;      /* 80191C48 a choice was made, or the title waited too long */
extern s32 g_TitleChosen;       /* 80191C4C 1 a row was chosen, 0 nobody did anything */
extern s32 g_TitleDropSpeed;    /* 80191C50 pixels per frame, +1 every frame */
extern s32 g_TitleX[10];        /* 80191C60 only cleared */
extern s32 g_TitleY[10];        /* 80191C90 0 = the logo, which falls to 25; 1 = the rows, which rise to 104 */
extern s32 g_TitleShakeAngle;   /* 80191CB8 a quarter turn per frame */
extern s32 g_TitleShakeSize;    /* 80191CBC -2 every frame */
extern s32 g_TitleUnknownCC4;   /* 80191CC4 only cleared */
extern s32 g_TitleRepeat[2];    /* 80191CC8 frames Up and Down have been held */
extern s32 g_TitleSoundBanks;   /* 80191CD0 handle of the title's sound bank */
extern s32 g_TitleLogoSettle;   /* 80191CD4 shift that divides the logo's squash, up to 10 */
extern s16 g_TitleConfirmSfx;   /* 80191CD8 sound slot of the decide sound */
extern s16 g_TitleRowX[5];      /* 80191CE0 */
extern TimSprite g_TitleSprites[];      /* 8009C638 0 rows, 1 and 2 logo halves, 5 side art */
extern u16 g_TitleArchiveEntry; /* 8009C788 BUST2.BIN row of the title's pictures */
extern u16 g_TitleRowStretch[]; /* 8009C78C by frame: added to a row's height */
extern u16 g_TitleRowDrop[];    /* 8009C7E4 by frame: added to a row's y */


void Display_SetSize(int w, int h);             /* 8001ED78 */
/* The match settings of a new game: a campaign, and the modes without one. */
void Campaign_InitNewRun(void);                 /* 8001FE24 */
void Title_InitOtherModes(void);                /* 8001FEF4 */
void Sound_Reset(void);                         /* 8002C9CC */

void Title_Init(void);                          /* 800987F8 */
void Title_Update(void);                        /* 80098A5C */
void Title_FadeInUpdate(void);                  /* 80098BF8 */
void Title_LogoDropUpdate(void);                /* 80098EA8 */
void Title_MenuUpdate(void);                    /* 8009996C */
/* A textured quad with its texture flipped left to right. */
void Title_DrawMirroredQuad(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, int semi, u32 *ot);   /* 8009ACB4 */
/* A source_w x source_h picture drawn w x h; anchor names the side that stays in place. */
void Title_DrawLogoWobble(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 source_w, s16 source_h, s16 w, s16 h, u16 tpage, int semi, int anchor, u32 *ot);   /* 8009AE4C */

#define SIN(angle) g_SinTable[(angle) & 0xFFF]
#define COS(angle) g_SinTable[((angle) & 0xFFF) + 0x400]
#define PAD_TYPE(status) ((status) >> 12)

/* 800987F8: main state 6, or 8 when the opening movie has played to its end. Loads the pictures, starts the song
 * (another one in state 8) and clears the screen's variables. The load is repeated until the archive's checksum is right. */
void Title_Init(void)
{
    void *bank;
    int i, song;

    g_UnknownE6CC = 0;
    Sound_SetReverb(3, 0x7F, 0x7F);
    Frame_ResetGraphics();
    Display_SetSize(0x200, 0xF0);
    do {
        Archive_LoadEntry(g_TitleArchiveEntry, g_RankingArchive);
    } while (!Archive_Valid(g_RankingArchive));
    Archive_GetChild(g_RankingArchive, 0, &bank);
    g_TitleSoundBanks = Sound_OpenBankGroup(bank, 0);
    TimTable_DecompressUpload(g_TitleSprites, g_RankingArchive, 1);
    Xa_Stop();
    song = 12;
    g_TitleIdleSeconds = 22;
    if (g_GlobalState == 8) {
        song = 30;
        g_TitleIdleSeconds = 14;
    }
    Xa_SeekFile(song);
    Xa_ApplyTrackVolume(song);
    Xa_Play(song, 0);
    Sound_SetMixLevel(0x28, 0x28);

    g_TitleDanceViewSum = 0;
    for (i = 0; i < 14; i++)
        g_TitleDanceViewSum += g_SaveFlags.dance_view[i];
    g_TitleUnknownC38 = 0;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_TitleSubstate = 0;
    g_TitleCursor = 0;
    g_TitleLeaving = 1;
    g_TitleFade = 0xFF;
    g_TitleChosen = 1;
    g_TitleDropSpeed = 0;
    g_TitleShakeAngle = 0;
    g_TitleShakeSize = 24;
    g_TitleLogoSettle = 8;
    g_TitleTwoPads = 1;
    g_TitleUnknownCC4 = 0;
    g_TitleRepeat[0] = 0;
    g_TitleRepeat[1] = 0;
    g_GlobalState++;
    for (i = 0; i < 10; i++) {
        g_TitleX[i] = 0;
        g_TitleY[i] = 0;
    }
    g_TitleRowX[0] = 0xA3;
    g_TitleRowX[1] = 0xA3;
    g_TitleRowX[2] = 0xC4;
    g_TitleRowX[3] = 0xB6;
    g_TitleRowX[4] = 0xCE;
}

/* 80098A5C: one frame of the title. The blue background is linked last, so it is drawn first, behind everything. */
void Title_Update(void)
{
    POLY_F4 *back;
    u32 *next;

    g_FlowPhase++;
    g_FlowStep += g_FrameStep;
    Frame_Begin();
    Sound_UpdateVoiceSlots();
    Xa_Update(0);
    g_TitleSteps[g_TitleSubstate]();

    next = g_PrimNext;
    back = (POLY_F4 *)next;
    next += sizeof(POLY_F4) / 4;
    g_PrimNext = next;
    SetPolyF4(back);
    back->r0 = 0x88;
    back->g0 = 0xC0;
    back->b0 = 0xE0;
    back->x0 = back->x2 = 0;
    back->x1 = back->x3 = 0x200;
    back->y0 = back->y1 = 0;
    back->y2 = back->y3 = 0xF0;
    SetSemiTrans(back, 0);
    OT_LINK(g_OrderingTable, back);

    if ((g_PadStatus[0] & 0xFF) == 0 && (g_PadStatus[1] & 0xFF) == 0
        && (PAD_TYPE(g_PadStatus[0]) == 4 || PAD_TYPE(g_PadStatus[0]) == 7)
        && (PAD_TYPE(g_PadStatus[1]) == 4 || PAD_TYPE(g_PadStatus[1]) == 7))
        g_TitleTwoPads = 1;
    else
        g_TitleTwoPads = 0;
}

#define SIDE_ART g_TitleSprites[5]
#define ROWS     g_TitleSprites[0]

/* 80098BF8: the fade in. The side borders appear out of black; the blue comes from Title_Update. When the fade is over,
 * the logo waits above the screen and the rows below it. */
void Title_FadeInUpdate(void)
{
    u32 *next = g_PrimNext;
    POLY_F4 *fade = (POLY_F4 *)next;

    next += sizeof(POLY_F4) / 4;
    g_PrimNext = next + 2;
    SetPolyF4(fade);
    fade->r0 = g_TitleFade;
    fade->g0 = g_TitleFade;
    fade->b0 = g_TitleFade;
    fade->x0 = fade->x2 = 0;
    fade->x1 = fade->x3 = 0x200;
    fade->y0 = fade->y1 = 0;
    fade->y2 = fade->y3 = 0xF0;
    SetSemiTrans(fade, 1);
    SetDrawTPage(next, 1, 1, 0x40);     /* blend mode 2: subtract */
    OT_LINK(g_OrderingTable, fade);
    OT_LINK(g_OrderingTable, next);

    SPRITE_ADD(SIDE_ART, 0x80, 0x80, 0x80, 0, 0, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0);
    Title_DrawMirroredQuad(0x80, 0x80, 0x80, 0x194, 0, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0,
                           SIDE_ART.tpage, 0, g_OrderingTable);
    g_TitleFade -= 0x19;
    if (g_TitleFade < 0) {
        g_TitleY[0] = -100;
        g_TitleY[1] = 0xE5;
        g_TitleSubstate++;
        g_TitleDropSpeed = 1;
    }
}

#define DRAW_LOGO_HALF(sprite, x, y, width, anchor)                                                                 \
    Title_DrawLogoWobble(0x80, 0x80, 0x80, x, y, (sprite).u, (sprite).v, (sprite).clut,                                \
                        width, 0x32, (width) - (COS(g_FlowPhase * 0x400) >> 10),                                    \
                        0x32 - (SIN(g_FlowPhase * 0x400) >> g_TitleLogoSettle), (sprite).tpage, 0, anchor,          \
                        g_OrderingTable)

#define DRAW_ROW(light, row, drop, palette, width)                                                                  \
    Title_DrawLogoWobble(light, light, light, g_TitleRowX[row] + dx, g_TitleY[1] + dy + (drop), ROWS.u,             \
                        ROWS.v + (row) * 0x18, ROWS.clut + (palette), width, 0x18, width,                           \
                        g_TitleRowStretch[g_FlowPhase] + 0x18, ROWS.tpage, 0, 0, g_OrderingTable)

/* 80098EA8: the logo falls and the rows rise, faster every frame; when the logo lands, the whole picture shakes in a
 * random diagonal direction until the shake has died down, and the menu takes over. */
void Title_LogoDropUpdate(void)
{
    int dx = 0, dy = 0;
    int direction = (rand() >> 13) * 0x400 + 0x200;

    if (g_TitleY[0] != 25) {
        g_FlowPhase = 0;
        g_TitleY[0] += g_TitleDropSpeed;
        g_TitleY[1] -= g_TitleDropSpeed;
        g_TitleDropSpeed++;
        if (g_TitleY[0] >= 25) {
            g_TitleY[0] = 25;
            Sfx_Play(0x203, -1, -1, -1);
        }
        if (g_TitleY[1] < 104)
            g_TitleY[1] = 104;
    } else {
        int power;

        g_TitleShakeSize -= 2;
        g_TitleShakeAngle += 0x400;
        if (g_TitleShakeSize < 0) {
            g_TitleShakeSize = 0;
            if (g_FlowPhase >= 20) {
                g_TitleLeaving = 0;
                g_TitleFade = 0;
                g_TitleSubstate++;
            }
        }
        power = SIN(g_TitleShakeAngle) * g_TitleShakeSize;
        dx = (SIN(direction) * power) >> 24;
        dy = (COS(direction) * power) >> 24;
        if ((g_FlowPhase & 7) == 0) {
            g_TitleLogoSettle++;
            if (g_TitleLogoSettle > 10)
                g_TitleLogoSettle = 10;
        }
    }

    SPRITE_ADD(SIDE_ART, 0x80, 0x80, 0x80, dx, dy, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0);
    Title_DrawMirroredQuad(0x80, 0x80, 0x80, dx + 0x194, dy, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0,
                           SIDE_ART.tpage, 0, g_OrderingTable);
    DRAW_LOGO_HALF(g_TitleSprites[1], dx + 0x69, g_TitleY[0] + dy, 0xB0, 2);
    DRAW_LOGO_HALF(g_TitleSprites[2], dx + 0x119, g_TitleY[0] + dy, 0x87, 3);

    DRAW_ROW(0x80, 0, 0, 0, 0xBA);
    if (g_TitleTwoPads == 0)
        DRAW_ROW(0x40, 1, g_TitleRowDrop[g_FlowPhase] + 0x16, 0x40, 0xBA);
    else
        DRAW_ROW(0x80, 1, g_TitleRowDrop[g_FlowPhase] + 0x16, 0x40, 0xBA);
    DRAW_ROW(0x80, 2, g_TitleRowDrop[g_FlowPhase] + 0x2C, 0x40, 0x79);
    if (g_TitleDanceViewSum == 0)
        DRAW_ROW(0x40, 3, g_TitleRowDrop[g_FlowPhase] * 2u + 0x3F, 0x40, 0x94);
    else
        DRAW_ROW(0x80, 3, g_TitleRowDrop[g_FlowPhase] * 2u + 0x3F, 0x40, 0x94);
    DRAW_ROW(0x80, 4, g_TitleRowDrop[g_FlowPhase] * 2u + 0x53, 0x40, 0x65);
}

#define CURSOR_UP                                                       \
    g_FlowStep = 0;                                                     \
    g_TitleCursor--;                                                    \
    if (g_TitleCursor == 1 && g_TitleTwoPads == 0)                      \
        g_TitleCursor--;                                                \
    if (g_TitleCursor == 3 && g_TitleDanceViewSum == 0)                 \
        g_TitleCursor--;                                                \
    if (g_TitleCursor < 0)                                              \
        g_TitleCursor = 4;

#define CURSOR_DOWN                                                     \
    g_FlowStep = 0;                                                     \
    g_TitleCursor++;                                                    \
    if (g_TitleCursor == 1 && g_TitleTwoPads == 0)                      \
        g_TitleCursor++;                                                \
    if (g_TitleCursor == 3 && g_TitleDanceViewSum == 0)                 \
        g_TitleCursor++;                                                \
    if (g_TitleCursor > 4)                                              \
        g_TitleCursor = 0;

/* A press moves at once; a held direction moves again after 20 frames, on every 8th. */
#define CURSOR_INPUT(pressed, held, repeat, MOVE)                       \
    if (pressed) {                                                      \
        MOVE                                                            \
        g_FlowPhase = 0;                                                \
        repeat = 0;                                                     \
        Sfx_Play(0x200, -1, -1, -1);                                    \
    } else if (held) {                                                  \
        if (++repeat > 20 && (g_FlowPhase & 7) == 0) {                  \
            MOVE                                                        \
            Sfx_Play(0x200, -1, -1, -1);                                \
        }                                                               \
    } else {                                                            \
        repeat = 0;                                                     \
    }

/* State 0x21 loads the overlay `mode` and goes on with main state `state`. */
#define GO_TO(mode, state)                                              \
    g_GlobalState = 0x21;                                               \
    g_NextOverlayMode = mode;                                           \
    g_NextState = state

#define DRAW_MENU_ROW(light, row, y, width)                                                                         \
    SPRITE_ADD(ROWS, light, light, light, g_TitleRowX[row], y, ROWS.u, ROWS.v + (row) * 0x18,                         \
               ROWS.clut + palette[row] * 0x40, width, 0x18)

/* 8009996C: the menu. First the input (or the way out, once something was chosen), then the picture: everything is
 * linked at the head of one ordering table entry, so what is linked first lies on top. */
void Title_MenuUpdate(void)
{
    int palette[5];
    int i;

    if (g_TitleLeaving) {
        g_TitleFade += 0x19;
        if (g_TitleFade > 0xFF)
            g_TitleFade = 0xFF;
        /* black, and the song and the decide sound are over */
        if (g_TitleFade >= 0xFF && g_XaTrackPlaying == -1 && g_SfxSlots[g_TitleConfirmSfx].sound == 0xFFFF) {
            Sound_CloseBanksFrom((s16)g_TitleSoundBanks);
            Sound_SetMixLevel(0, 0);
            Sound_Reset();
            if (g_TitleChosen) {
                switch (g_TitleCursor) {
                case 0:                 /* 1 player: Character Select */
                    Campaign_InitNewRun();
                    GO_TO(2, 12);
                    g_GameType = 1;
                    break;
                case 1:                 /* 2 players: Character Select for both pads */
                    Title_InitOtherModes();
                    GO_TO(2, 16);
                    g_GameType = 2;
                    break;
                case 2:                 /* practice */
                    Title_InitOtherModes();
                    GO_TO(2, 12);
                    g_GameType = 3;
                    break;
                case 3:                 /* dance view */
                    Title_InitOtherModes();
                    GO_TO(2, 12);
                    g_GameType = 4;
                    break;
                case 4:                 /* options: the same overlay */
                    g_GlobalState = 0x14;
                    break;
                }
            } else {                    /* the demo */
                g_FlowPhase = 0;
                GO_TO(0, 10);
            }
        }
    } else {
        u16 up = (g_PadWords[0].pressed & 0x1000) + (g_PadWords[1].pressed & 0x1000);
        u16 up_held = (g_PadWords[0].held & 0x1000) + (g_PadWords[1].held & 0x1000);
        u16 down = (g_PadWords[0].pressed & 0x4000) + (g_PadWords[1].pressed & 0x4000);
        u16 down_held = (g_PadWords[0].held & 0x4000) + (g_PadWords[1].held & 0x4000);

        CURSOR_INPUT(up, up_held, g_TitleRepeat[0], CURSOR_UP)
        CURSOR_INPUT(down, down_held, g_TitleRepeat[1], CURSOR_DOWN)
        if (g_TitleCursor == 1 && g_TitleTwoPads == 0)
            g_TitleCursor = 0;          /* a pad was pulled out */
        if (g_GlobalState == 7 && g_XaTrackPlaying == -1)
            g_TitleIdleSeconds = 4;     /* the song is over */

        if (g_PadWords[0].pressed & 0x840) {            /* Cross or Start */
            g_TitleLeaving = 1;
            g_TitleChosen = 1;
            g_ActiveSide = 0;
            g_TitleConfirmSfx = Sfx_Play(0x201, -1, -1, -1);
            Xa_RequestFade(30);
        } else if (g_PadWords[1].pressed & 0x840) {
            g_TitleLeaving = 1;
            g_TitleChosen = 1;
            g_ActiveSide = 1;
            g_TitleConfirmSfx = Sfx_Play(0x201, -1, -1, -1);
            Xa_RequestFade(30);
        } else if (g_FlowStep >= g_TitleIdleSeconds * 60) {
            g_TitleLeaving = 1;
            g_TitleChosen = 0;
            Xa_RequestFade(30);
        }
    }

    {
        u32 *next = g_PrimNext;
        POLY_F4 *fade = (POLY_F4 *)next;

        next += sizeof(POLY_F4) / 4;
        g_PrimNext = next + 2;
        SetPolyF4(fade);
        fade->r0 = g_TitleFade;
        fade->g0 = g_TitleFade;
        fade->b0 = g_TitleFade;
        fade->x0 = fade->x2 = 0;
        fade->x1 = fade->x3 = 0x200;
        fade->y0 = fade->y1 = 0;
        fade->y2 = fade->y3 = 0xF0;
        SetSemiTrans(fade, 1);
        SetDrawTPage(next, 1, 1, 0x40);     /* blend mode 2: subtract */
        OT_LINK(g_OrderingTable, fade);
        OT_LINK(g_OrderingTable, next);
    }

    SPRITE_ADD(SIDE_ART, 0x80, 0x80, 0x80, 0, 0, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0);
    Title_DrawMirroredQuad(0x80, 0x80, 0x80, 0x194, 0, SIDE_ART.u, SIDE_ART.v, SIDE_ART.clut, 0x6C, 0xF0,
                           SIDE_ART.tpage, 0, g_OrderingTable);
#define LOGO_LEFT  g_TitleSprites[1]
#define LOGO_RIGHT g_TitleSprites[2]
    if (g_TitleLogoSettle == 10) {
        SPRITE_ADD(LOGO_LEFT, 0x80, 0x80, 0x80, 0x69, 25, LOGO_LEFT.u, LOGO_LEFT.v, LOGO_LEFT.clut, 0xB0, 0x32);
        SPRITE_ADD(LOGO_RIGHT, 0x80, 0x80, 0x80, 0x119, 25, LOGO_RIGHT.u, LOGO_RIGHT.v, LOGO_RIGHT.clut, 0x87, 0x32);
    } else {
        DRAW_LOGO_HALF(LOGO_LEFT, 0x69, 25, 0xB0, 2);
        DRAW_LOGO_HALF(LOGO_RIGHT, 0x119, 25, 0x87, 3);
    }

    for (i = 0; i < 5; i++) {
        if (g_TitleCursor == i)
            palette[i] = 0;
        else
            palette[i] = 1;
    }
    DRAW_MENU_ROW(0x80, 0, 0x68, 0xBA);
    if (g_TitleTwoPads == 0)
        DRAW_MENU_ROW(0x40, 1, 0x7E, 0xBA)
    else
        DRAW_MENU_ROW(0x80, 1, 0x7E, 0xBA)
    DRAW_MENU_ROW(0x80, 2, 0x94, 0x79);
    if (g_TitleDanceViewSum == 0)
        DRAW_MENU_ROW(0x40, 3, 0xA7, 0x94)
    else
        DRAW_MENU_ROW(0x80, 3, 0xA7, 0x94)
    DRAW_MENU_ROW(0x80, 4, 0xBB, 0x65);

#define COPYRIGHT g_TitleSprites[4]
    SPRITE_ADD(COPYRIGHT, 0x80, 0x80, 0x80, 0x80, 0xD8, COPYRIGHT.u, COPYRIGHT.v, COPYRIGHT.clut, 0x100, 12);
    {
        u32 *next = g_PrimNext;
        POLY_F4 *band = (POLY_F4 *)next;

        next += sizeof(POLY_F4) / 4;
        g_PrimNext = next;
        SetPolyF4(band);
        band->r0 = 0xA8;
        band->g0 = 0xD0;
        band->b0 = 0xE8;
        band->x0 = band->x2 = 0;
        band->x1 = band->x3 = 0x200;
        band->y0 = band->y1 = 0xD6;
        band->y2 = band->y3 = 0xE2;
        SetSemiTrans(band, 0);
        OT_LINK(g_OrderingTable, band);
    }

    if (g_FlowPhase % 3 == 0) {
        g_TitleLogoSettle++;
        if (g_TitleLogoSettle > 10)
            g_TitleLogoSettle = 10;
    }
}

/* 8009ACB4: the right border is the left one's picture, flipped. Blend mode `semi` - 1, 0 = opaque. */
void Title_DrawMirroredQuad(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage, int semi, u32 *ot)
{
    POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;

    g_PrimNext += 10;
    SetPolyFT4(p);
    if (semi != 0) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) * 0x20;
    }
    p->r0 = r; p->g0 = g; p->b0 = b;
    p->x0 = x;
    p->y0 = y;
    p->u0 = p->u2 = u + w - 1;
    p->v0 = p->v1 = v;
    p->clut = clut;
    p->x1 = x + w - 1;
    p->y1 = y;
    p->u1 = p->u3 = u;
    p->tpage = tpage;
    p->x2 = x;
    p->y2 = y + h - 1;
    p->v2 = p->v3 = v + h - 1;
    p->x3 = x + w - 1;
    p->y3 = y + h - 1;
    OT_LINK(ot, p);
}

/* 8009AE4C: anchor 1 keeps the middle of the bottom edge in place, 2 the lower right corner, 3 the bottom edge;
 * anything else the upper left corner. */
void Title_DrawLogoWobble(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 source_w, s16 source_h, s16 w, s16 h, u16 tpage, int semi, int anchor, u32 *ot)
{
    POLY_FT4 *p;

    switch (anchor) {
    case 1:
        x = x + (source_w >> 1) - (w >> 1);
        y = y + source_h - h;
        break;
    case 2:
        x = x + source_w - w;
        y = y + source_h - h;
        break;
    case 3:
        y = y + source_h - h;
        break;
    }
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext += 10;
    SetPolyFT4(p);
    if (semi != 0) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) * 0x20;
    }
    p->r0 = r; p->g0 = g; p->b0 = b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + source_w;
    p->v2 = p->v3 = v + source_h;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    OT_LINK(ot, p);
}
