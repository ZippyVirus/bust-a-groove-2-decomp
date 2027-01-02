/*
 * bio_stage.c -- what BAG2 Bi-O's stage does in which scene (BUST2.BIN entry 231 item 0, 801DB1B8). Retail reconstruction.
 */
#include "bio_stage.h"

extern s8 g_StageFeverCueKind;              /* 8005FC03 */
extern u8 g_StageFeverCue;                  /* 8005FC82 */

extern s32 g_BioOriginX;                    /* 801E2820 */
extern u8 g_BioShownNodes[];                /* 801E2B70 ends with 0xFF */
extern u8 g_BioHiddenNodes[];               /* 801E2B88 ends with 0xFF */
extern u16 g_BioLightTick;                  /* 801E2F10 */
extern u16 g_BioLightSide;                  /* 801E2F12 */
extern s16 g_BioFlashDone;                  /* 801E4A3A */
extern s16 g_BioPulsing;                    /* 801E4A3C */
extern s16 g_BioCue3E;                      /* 801E4A3E */
extern s16 g_BioLidOn;                      /* 801E4A40 */
extern s16 g_BioFalling;                    /* 801E4A46 */

void BioStage_DropDancers(void);                                  /* 801DB8CC */

/* 801DB238 */
void BioStage_Setup(StageRecordHead *stage)
{
    s16 i;

    g_BioOriginX = stage->origin[2].vx;
    BioStage_ResetBias();
    BioWalkers_Init();
    BioBanners_Init();
    BioWaves_Init();
    BioGhosts_Init();
    BioFlames_Init();
    BioCurtains_Init();
    for (i = 0; i < 60; i++)
        BioRain_Init(i);
    BioDoors_Init();
    BioLid_Init();
    BioStage_ShowNodes(0);
    BioFade_Init();
    BioStorm_Init();
    BioDrips_Init();
    BioSky_Init();
    BioStage_SetLightPreset(0, 4);
    BioPulse_Init();
    BioSpirits_Init();
    g_BioDancerDrop.fall = 0;
    g_BioDancerDrop.speed = 0;
    g_BioDancerDrop.state = 0;
    g_BioFall.time = 30;
    g_BioFall.result = 0;
    g_BioFall.state = 0;
    g_BioScene = 0;
    g_BioRaining = 0;
    g_BioFlashDone = 0;
    g_BioPulsing = 0;
    g_BioCue3E = 0;
    g_BioLidOn = 0;
    g_BioDusk = 0;
    g_BioStormOn = 0;
    g_BioFalling = 0;
    g_DancerObjects[0]->spot.vx = g_DancerObjects[0]->start.vx;
    g_DancerObjects[0]->spot.vy = g_DancerObjects[0]->start.vy;
    g_DancerObjects[0]->spot.vz = g_DancerObjects[0]->start.vz;
    g_DancerObjects[2]->spot.vx = g_DancerObjects[2]->start.vx;
    g_DancerObjects[2]->spot.vy = g_DancerObjects[2]->start.vy;
    g_DancerObjects[2]->spot.vz = g_DancerObjects[2]->start.vz;
    STAGE_REC(0x58, s16) = -70;
}

/* 801DB424 */
void BioStage_Step(StageRecordHead *stage)
{
    BioStage_EventCamera();
    if (g_StageFeverCueKind == 0) {
        g_BioDusk = 1;
        g_BioStormOn = 1;
    }
    if (g_StageFeverCue == 1) {
        if (g_StageFeverCueKind == 1)
            g_BioFalling = 1;
        if (g_StageFeverCueKind >= 2) {
            g_BioPulsing = 1;
            g_BioCue3E = 1;
            g_BioLidOn = 1;
        }
    }
    switch (g_BioScene) {
    case 0:
        g_BioBelow = 0;
        BioWaves_Step();
        BioTex_Scroll(&g_BioSheets[3], 192, 8, 64, 64, 1, 2, 3, 1);
        BioCurtains_Step();
        if (g_BioRaining == 1)
            BioRain_Step();
        if (g_BioDusk == 1)
            BioStorm_Step();
        if (g_BioFalling == 1) {
            g_BioStorm.mask = 15;
            if (g_BioFlashDone == 0) {
                RECT rect = { 0, 0, 512, 240 };
                CVECTOR c;

                g_BioStorm.r -= 5;
                g_BioStorm.g -= 5;
                g_BioStorm.b -= 5;
                if (g_BioStorm.r < 1) {
                    g_BioStorm.r = g_BioStorm.g = g_BioStorm.b = 0;
                    g_BioFlashDone = 1;
                    Sfx_Play(0x5900, -1, -1, -1);
                    Sfx_Play(0x5901, -1, -1, -1);
                }
                c.r = g_BioStorm.r;
                c.g = g_BioStorm.g;
                c.b = g_BioStorm.b;
                c.cd = 1;
                Tile_AddRect(&rect, &c, g_OrderingTable);
            }
        }
        if (g_BioFlashDone == 1) {
            if (BioDoors_Open() == 1)
                g_BioScene = 1;
        }
        BioSky_Step();
        break;
    case 1:
        if (BioFall_Step() == 1) {
            g_BioScene = 2;
            STAGE_REC(0x58, s16) = 0;
            BioStage_SetLightPreset(2, 64);
        }
        break;
    case 2:
        g_BioBelow = 1;
        g_BioLightTick = (g_BioLightTick + 1) & 3;
        if (g_BioLightTick == 0) {
            BioStage_SetLightPreset(g_BioLightSide + 2, 4);
            g_BioLightSide = (g_BioLightSide + 1) & 1;
        }
        BioFlames_Draw();
        if (g_BioPulsing == 1)
            BioPulse_Step();
        if (g_BioLidOn == 1)
            BioLid_Step();
        BioWalkers_Step(stage);
        BioBanners_Step();
        BioTex_Cycle();
        BioFloor_Draw();
        break;
    }
    BioStage_DropDancers();
    if (g_BioCue3E == 1)
        BioSpirits_Step();
}

/* 801DB7BC */
void BioStage_Nothing(void)
{
}

/* 801DB7C4 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 65 of 66 words, same size; one address half is copied from another register in retail. */
void BioStage_ShowNodes(s16 below)
{
    s32 i;

    if (below == 0) {
        i = 0;
        do {
            g_StageObject->draw[g_BioShownNodes[i]] = 1;
            i++;
        } while (g_BioShownNodes[i] != 0xFF);
        i = 0;
        do {
            g_StageObject->draw[g_BioHiddenNodes[i]] = 0;
            i++;
        } while (g_BioHiddenNodes[i] != 0xFF);
        return;
    }
    i = 0;
    do {
        g_StageObject->draw[g_BioShownNodes[i]] = 0;
        i++;
    } while (g_BioShownNodes[i] != 0xFF);
    i = 0;
    do {
        g_StageObject->draw[g_BioHiddenNodes[i]] = 1;
        i++;
    } while (g_BioHiddenNodes[i] != 0xFF);
    g_StageObject->draw[51] = 0;
}

/* 801DB8CC */
void BioStage_DropDancers(void)
{
    switch (g_BioDancerDrop.state) {
    case 0:
        g_BioDancerDrop.fall = 10;
        g_BioDancerDrop.speed = 0;
        break;
    case 1:
        g_DancerObjects[0]->place[1] -= g_BioDancerDrop.fall;
        g_DancerObjects[2]->place[1] -= g_BioDancerDrop.fall;
        if (g_DancerObjects[1] != 0)
            g_DancerObjects[1]->place[1] -= g_BioDancerDrop.fall;
        if (g_DancerObjects[3] != 0)
            g_DancerObjects[3]->place[1] -= g_BioDancerDrop.fall;
        g_BioDancerDrop.fall += g_BioDancerDrop.speed;
        g_BioDancerDrop.speed += 10;
        if (g_DancerObjects[0]->place[1] < -5999) {
            g_DancerObjects[0]->place[1] = -6000;
            g_DancerObjects[2]->place[1] = -6000;
            if (g_DancerObjects[1] != 0)
                g_DancerObjects[1]->place[1] = -6000;
            if (g_DancerObjects[3] != 0)
                g_DancerObjects[3]->place[1] = -6000;
            g_BioScene = 1;
        }
        break;
    case 2:
        g_BioDancerDrop.state = 3;
        break;
    }
}
