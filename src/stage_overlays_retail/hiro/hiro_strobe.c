/* hiro_strobe.c -- the strobe of Hiro's stage (stage kind 8; BUST2.BIN entry 235 item 0, loaded at 801DB1B8).
 *
 * In the second special section of the song (g_StageFeverCueKind 1) the stage's draw callback 801DB7D8 calls
 * HiroStrobe_Step once a picture. For 64 pictures it shows the scene in one picture of 8 and a black screen in the other
 * 7, with the dancers and the whole stage model switched off. After the eighth flash HiroStrobe_End puts everything back
 * and starts the mirror ball.
 */
#include "../shorty/shorty_stage.h"

typedef struct { u8 pad00, shown; } HiroDancer;     /* a dancer, as far as this file reads it: +1 nonzero = drawn */

typedef struct {                /* 801E58AC */
    u16 timer;                  /* +0 pictures since the start */
    u8 flashes;                 /* +2 lit pictures so far; 10 = the strobe is over */
    u8 shown[2][2];             /* +3 the dancers' own "drawn" flags, kept from before */
    u8 lit;                     /* +7 1 = this picture shows the scene (801DB7D8 then draws its effects) */
} HiroStrobe;

typedef struct { u8 pad00[0x60]; u8 picture; } HiroScreen;  /* +0x60: 2 or more = the big screen shows a picture */

extern HiroStrobe g_HiroStrobe;             /* 801E58AC */
extern HiroScreen g_HiroScreen;             /* 801E5BAC */
extern s16 g_HiroBallMoves;                 /* 801E5B66 above 0 = 801DB394 moves the mirror ball */
extern u8 g_HiroStrobeBlack[4];             /* 801E4520 0, 0, 0, and 255 = not see-through */
extern RECT g_HiroStrobeRect;               /* 801E4524 0, 0, 512, 240 */
extern HiroDancer *g_DancerObjects[2][2];   /* 80060E30 [side][0 dancer, 1 companion] */
extern u32 *g_OrderingTableTop;             /* 8006EE74 */
void Tile_AddRect(RECT *rect, u8 *rgb, u32 *ot);                  /* 8002E96C */

/* 801E1EEC: no strobe; remember which dancers are drawn. */
void HiroStrobe_Init(void)
{
    s32 side, i;

    g_HiroStrobe.timer = 0;
    g_HiroStrobe.lit = 1;
    g_HiroStrobe.flashes = 0;
    for (side = 0; side < 2; side++)
        for (i = 0; i < 2; i++)
            if (g_DancerObjects[side][i] != 0)
                g_HiroStrobe.shown[side][i] = g_DancerObjects[side][i]->shown;
}

/* 801E1F70: the strobe is over. */
void HiroStrobe_End(StageRecordHead *stage)
{
    s32 side, i;

    g_HiroStrobe.timer = 0;
    g_HiroStrobe.lit = 1;
    g_HiroStrobe.flashes = 10;
    g_HiroBallMoves = 1;
    for (side = 0; side < 2; side++)
        for (i = 0; i < 2; i++)
            if (g_DancerObjects[side][i] != 0)
                g_DancerObjects[side][i]->shown = g_HiroStrobe.shown[side][i];
    for (i = 0; i < stage->nodes; i++)
        stage->draw[i] = 1;
    if (g_HiroScreen.picture < 2)
        for (i = 0; i < 6; i++)
            stage->draw[i] = 0;
}

/* 801E2078: one picture of the strobe. */
void HiroStrobe_Step(StageRecordHead *stage)
{
    s32 i, k;

    if ((g_HiroStrobe.timer & 7) == 0) {
        g_HiroStrobe.lit = 1;
        g_HiroStrobe.flashes++;
        for (i = 0; i < 2; i++)
            for (k = 0; k < 2; k++)
                if (g_HiroStrobe.shown[i][k] == 1 && g_DancerObjects[i][k] != 0)
                    g_DancerObjects[i][k]->shown = 1;
        for (i = 0; i < stage->nodes; i++)
            stage->draw[i] = 1;
        stage->draw[7] = 0;
        stage->draw[8] = 0;
        if (g_HiroScreen.picture < 2)
            for (i = 0; i < 6; i++)
                stage->draw[i] = 0;
    } else {
        g_HiroStrobe.lit = 0;
        for (i = 0; i < 2; i++)
            for (k = 0; k < 2; k++)
                if (g_HiroStrobe.shown[i][k] == 1 && g_DancerObjects[i][k] != 0)
                    g_DancerObjects[i][k]->shown = 0;
        for (i = 0; i < stage->nodes; i++)
            stage->draw[i] = 0;
        Tile_AddRect(&g_HiroStrobeRect, g_HiroStrobeBlack, g_OrderingTableTop + 3);
    }
    g_HiroStrobe.timer++;
}
