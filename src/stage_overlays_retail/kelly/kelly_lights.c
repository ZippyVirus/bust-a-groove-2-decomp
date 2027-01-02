/*
 * kelly_lights.c -- the lights of BAG2 Kelly's stage (BUST2.BIN entry 236 item 0, 801DB1B8). Retail reconstruction.
 * The executable fades the lights from what they are to a target within a number of pictures; these set new targets.
 *
 *   801DCCF4  KellyLights_Step           the dancers' lights follow the fifth glow of the street
 *   801DCF30  KellyLights_Flash          every fourth picture bright, else half as bright
 */
#include "kelly_stage.h"

extern LightParam g_LightTargetParam[3];    /* 80060710 */
extern MATRIX g_LightTargetMatrix[3];       /* 80060758 */
extern s32 g_LightTimeA[3];                 /* 800607B8 */
extern s32 g_LightTimeB[3];                 /* 800607C8 */
extern CVECTOR g_LightTargetColour[3];      /* 800607D8 */
extern s32 g_LightTimeC[3];                 /* 800607E8 */
extern s32 g_LightElapsedA[3];              /* 800608A0 */
extern s32 g_LightElapsedB[3];              /* 800608B0 */
extern s32 g_LightElapsedC[3];              /* 800608D0 */
extern CVECTOR g_KellyLightColours[3];      /* 801E6804 */
extern LightParam g_KellyLightParams[3];    /* 801E6870 */
extern MATRIX g_KellyLightDim;              /* 801E68D8 */
extern MATRIX g_KellyLightGlow;             /* 801E68F8 */
extern MATRIX g_KellyLightFlash;            /* 801E6918 */
extern SVECTOR g_KellyLightFlashParam;      /* 801E6938 */

s32 KellyLights_Step(void)                                              /* 801DCCF4 */
{
    s32 i;

    if ((u32)((u16)g_KellyGlows[4].phase - 0x81) >= 0xF3F) {
        for (i = 1; i < 3; i++) {
            Copy32Bytes(&g_LightTargetMatrix[i], &g_KellyLightGlow);
            g_LightElapsedB[i] = 0;
            g_LightTimeB[i] = 16;
            g_LightTargetParam[i].a = g_KellyLightParams[i].a;
            g_LightTargetParam[i].b = g_KellyLightParams[i].b;
            g_LightTargetParam[i].c = g_KellyLightParams[i].c;
            g_LightElapsedA[i] = 0;
            g_LightTimeA[i] = 2;
            g_LightTargetColour[i] = g_KellyLightColours[1];
            g_LightElapsedC[i] = 0;
            g_LightTimeC[i] = 2;
        }
    }
    if ((u32)((u16)g_KellyGlows[4].phase - 0x7C0) < 0xC1) {
        for (i = 1; i < 3; i++) {
            Copy32Bytes(&g_LightTargetMatrix[i], &g_KellyLightDim);
            g_LightElapsedB[i] = 0;
            g_LightTimeB[i] = 16;
        }
    }
    return 1;
}

s32 KellyLights_Flash(void)                                             /* 801DCF30 */
{
    MATRIX m;
    s32 i;

    if (((u16)g_MatchFrameCount & 3) == 0) {
        for (i = 1; i < 3; i++) {
            g_LightTargetParam[i].c = g_KellyLightFlashParam;
            g_LightElapsedA[i] = 0;
            g_LightTimeA[i] = 2;
            Copy32Bytes(&g_LightTargetMatrix[i], &g_KellyLightFlash);
            g_LightElapsedB[i] = 0;
            g_LightTimeB[i] = 2;
        }
    } else {
        m = g_KellyLightFlash;
        m.m[0][0] -= m.m[0][0] >> 1;
        m.m[0][1] -= m.m[0][1] >> 1;
        m.m[0][2] -= m.m[0][2] >> 1;
        m.m[1][0] -= m.m[1][0] >> 1;
        m.m[1][1] -= m.m[1][1] >> 1;
        m.m[1][2] -= m.m[1][2] >> 1;
        m.m[2][0] -= m.m[2][0] >> 1;
        m.m[2][1] -= m.m[2][1] >> 1;
        m.m[2][2] -= m.m[2][2] >> 1;
        for (i = 1; i < 3; i++) {
            g_LightTargetParam[i].c = g_KellyLightFlashParam;
            g_LightElapsedA[i] = 0;
            g_LightTimeA[i] = 2;
            Copy32Bytes(&g_LightTargetMatrix[i], &m);
            g_LightElapsedB[i] = 0;
            g_LightTimeB[i] = 2;
        }
    }
    return 1;
}
