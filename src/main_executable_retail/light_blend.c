/*
 * light_blend.c -- the three sets of lights and how they fade (Main Executable): Vector_Blend2 80022CD4,
 * Light_Update 80022D48, Light_SetStageLights 80023504.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/light_blend.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * Set 0 lights the stage, set 1 player 1's dancers, set 2 player 2's. A set has three parts: the ambient colour, the colour
 * matrix (one column per light) and the angles of the lights. Each part has its own "now" and "target" value and its own
 * clock, so a stage can fade the colour in 30 frames while the lights turn for 120. A stage writes a target and a time in
 * frames; Light_Update does the rest in every frame, with a 4.12 fixed-point weight:
 *
 *     t = elapsed * 4096 / time         time 120, elapsed 30: t = 1024 = a quarter
 *     value = (now * (4096 - t) + target * t) / 4096
 *
 * Retail's slip, kept here: the angles have a clock of their own, but their weight t is computed from the matrix's clock. If
 * the matrix is done (time 0) while the angles still fade, that divides by zero (`break 7`), so a stage has to give both the
 * same time.
 */
#include "dancer.h"

#define SETS 3

typedef struct { u8 r, g, b, cd; } CVECTOR;
typedef struct { SVECTOR angle[3]; } LightParam;        /* [0] first light, [2] third; the second is opposite the first */
typedef struct {                                        /* the stage object, as far as the lights go */
    u8 head[0x5C];
    MATRIX light;                                       /* +0x5C light directions */
    MATRIX color;                                       /* +0x7C colour matrix */
    CVECTOR back;                                       /* +0x9C ambient colour */
} StageLights;

extern LightParam g_LightTargetParam[SETS];             /* 80060710 */
extern MATRIX g_LightTargetMatrix[SETS];                /* 80060758 */
extern s32 g_LightTimeA[SETS];                          /* 800607B8 angles: length of the fade in frames, 0 = none */
extern s32 g_LightTimeB[SETS];                          /* 800607C8 matrix */
extern CVECTOR g_LightTargetColour[SETS];               /* 800607D8 */
extern s32 g_LightTimeC[SETS];                          /* 800607E8 colour */
extern LightParam g_LightParam[SETS];                   /* 800607F8 the values now (at the start of a fade) */
extern MATRIX g_LightMatrix[SETS];                      /* 80060840 */
extern s32 g_LightElapsedA[SETS];                       /* 800608A0 frames since the fade began */
extern s32 g_LightElapsedB[SETS];                       /* 800608B0 */
extern CVECTOR g_LightColour[SETS];                     /* 800608C0 */
extern s32 g_LightElapsedC[SETS];                       /* 800608D0 */
extern s32 g_FrameStep;                                 /* 8006EE8C vsyncs since the last frame */
extern Actor *g_DancerObjects[2][2];                    /* 80060E30 [side][0 dancer, 1 companion] */
extern StageLights *g_StageObject;                      /* 8008A2C8 */

void Copy32Bytes(void *dst, const void *src);           /* 8001F0C8 */
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);            /* 8001EEF8 returns m */
void LoadAverageCol(CVECTOR *a, CVECTOR *b, s32 p, s32 q, CVECTOR *out);        /* 80047A2C PsyQ */

/* ------------------------------------------------------------------------ */
/* 80022CD4  Vector_Blend2                              Confirmed (name Likely) */
/* out = (a * p + b * q) >> 12 for three shorts, on the GTE: GPF multiplies  */
/* by p, GPL multiplies by q and adds. PsyQ's gte_LoadAverageShort12.        */
void Vector_Blend2(s16 *a, s16 *b, s32 p, s32 q, s16 *out)
{
    __asm__ volatile(
        ".set push\n\t.set noreorder\n\t"
        "lh    $8, 0(%0)\n\t"
        "lh    $9, 2(%0)\n\t"
        "lh    $10, 4(%0)\n\t"
        "mtc2  %2, $8\n\t"              /* IR0 = p */
        "mtc2  $8, $9\n\t"              /* IR1..3 = a */
        "mtc2  $9, $10\n\t"
        "mtc2  $10, $11\n\t"
        ".word 0x4B98003D\n\t"          /* GPF sf 1 */
        "lh    $8, 0(%1)\n\t"
        "lh    $9, 2(%1)\n\t"
        "lh    $10, 4(%1)\n\t"
        "mtc2  %3, $8\n\t"              /* IR0 = q */
        "mtc2  $8, $9\n\t"              /* IR1..3 = b */
        "mtc2  $9, $10\n\t"
        "mtc2  $10, $11\n\t"
        ".word 0x4BA8003E\n\t"          /* GPL sf 1 */
        "nop\n\tnop\n\tnop\n\tnop\n\t"
        "mfc2  $8, $25\n\t"             /* MAC1..3 */
        "mfc2  $9, $26\n\t"
        "mfc2  $10, $27\n\t"
        "sh    $8, 0(%4)\n\t"
        "sh    $9, 2(%4)\n\t"
        "sh    $10, 4(%4)\n\t"
        ".set pop"
        :: "r"(a), "r"(b), "r"(p), "r"(q), "r"(out) : "$8", "$9", "$10", "memory");
}

/* the low 12 bits of an angle with their sign: -2048..2047 (the shorter way round) */
static __inline__ s32 Angle12(s32 x)
{
    return (s16)(x << 4) >> 4;
}

/* ------------------------------------------------------------------------ */
/* 80022D48  Light_Update                                Confirmed           */
/* One frame: advance the nine fades, then hand the lights to the stage and  */
/* to every dancer. An angle is 12 bits, so the difference is cut to 12 bits */
/* with its sign: from 4000 to 100 it turns +196, not -3900.                 */
void Light_Update(void)
{
    CVECTOR colour[SETS];
    MATRIX matrix[SETS];
    LightParam param[SETS];
    MATRIX dir[SETS];
    SVECTOR d;
    MATRIX m;
    u32 i, j;
    s32 t;

    for (i = 0; i < SETS; i++) {
        if (g_LightTimeC[i] == 0) {
            colour[i] = g_LightColour[i];
        } else {
            g_LightElapsedC[i] += g_FrameStep;
            if (g_LightElapsedC[i] >= g_LightTimeC[i]) {
                colour[i] = g_LightColour[i] = g_LightTargetColour[i];
                g_LightTimeC[i] = 0;
            } else {
                t = (g_LightElapsedC[i] << 12) / g_LightTimeC[i];
                LoadAverageCol(&g_LightColour[i], &g_LightTargetColour[i], 0x1000 - t, t, &colour[i]);
            }
        }

        if (g_LightTimeB[i] == 0) {
            Copy32Bytes(&matrix[i], &g_LightMatrix[i]);
        } else {
            g_LightElapsedB[i] += g_FrameStep;
            if (g_LightElapsedB[i] >= g_LightTimeB[i]) {
                Copy32Bytes(&g_LightMatrix[i], &g_LightTargetMatrix[i]);
                Copy32Bytes(&matrix[i], &g_LightTargetMatrix[i]);
                g_LightTimeB[i] = 0;
            } else {
                t = (g_LightElapsedB[i] << 12) / g_LightTimeB[i];
                Vector_Blend2(g_LightMatrix[i].m[0], g_LightTargetMatrix[i].m[0], 0x1000 - t, t, matrix[i].m[0]);
                Vector_Blend2(g_LightMatrix[i].m[1], g_LightTargetMatrix[i].m[1], 0x1000 - t, t, matrix[i].m[1]);
                Vector_Blend2(g_LightMatrix[i].m[2], g_LightTargetMatrix[i].m[2], 0x1000 - t, t, matrix[i].m[2]);
            }
        }

        if (g_LightTimeA[i] == 0) {
            param[i].angle[0] = g_LightParam[i].angle[0];
            param[i].angle[1] = g_LightParam[i].angle[1];
            param[i].angle[2] = g_LightParam[i].angle[2];
        } else {
            g_LightElapsedA[i] += g_FrameStep;
            if (g_LightElapsedA[i] >= g_LightTimeA[i]) {
                param[i].angle[0] = g_LightParam[i].angle[0] = g_LightTargetParam[i].angle[0];
                param[i].angle[1] = g_LightParam[i].angle[1] = g_LightTargetParam[i].angle[1];
                param[i].angle[2] = g_LightParam[i].angle[2] = g_LightTargetParam[i].angle[2];
                g_LightTimeA[i] = 0;
            } else {
                t = (g_LightElapsedB[i] << 12) / g_LightTimeB[i];       /* retail's slip: B, not A */
                for (j = 0; j < 3; j++) {
                    d.vx = (u32)(Angle12(g_LightTargetParam[i].angle[j].vx - g_LightParam[i].angle[j].vx) * t) >> 12;
                    d.vy = (u32)(Angle12(g_LightTargetParam[i].angle[j].vy - g_LightParam[i].angle[j].vy) * t) >> 12;
                    d.vz = (u32)(Angle12(g_LightTargetParam[i].angle[j].vz - g_LightParam[i].angle[j].vz) * t) >> 12;
                    param[i].angle[j].vx = g_LightParam[i].angle[j].vx + d.vx;
                    param[i].angle[j].vy = g_LightParam[i].angle[j].vy + d.vy;
                    param[i].angle[j].vz = g_LightParam[i].angle[j].vz + d.vz;
                }
            }
        }

        RotMatrixZYX(&param[i].angle[0], &dir[i]);
        dir[i].m[1][0] = -dir[i].m[0][0];
        dir[i].m[1][1] = -dir[i].m[0][1];
        dir[i].m[1][2] = -dir[i].m[0][2];
        RotMatrixZYX(&param[i].angle[2], &m);
        dir[i].m[2][0] = m.m[0][0];
        dir[i].m[2][1] = m.m[0][1];
        dir[i].m[2][2] = m.m[0][2];
    }

    g_StageObject->back = colour[0];
    Copy32Bytes(&g_StageObject->color, &matrix[0]);
    Copy32Bytes(&g_StageObject->light, &dir[0]);

    *(CVECTOR *)g_DancerObjects[0][0]->back_rgb = colour[1];
    Copy32Bytes(&g_DancerObjects[0][0]->color, &matrix[1]);
    Copy32Bytes(&g_DancerObjects[0][0]->light, &dir[1]);
    if (g_DancerObjects[0][1] != 0) {
        *(CVECTOR *)g_DancerObjects[0][1]->back_rgb = colour[1];
        Copy32Bytes(&g_DancerObjects[0][1]->color, &matrix[1]);
        Copy32Bytes(&g_DancerObjects[0][1]->light, &dir[1]);
    }
    *(CVECTOR *)g_DancerObjects[1][0]->back_rgb = colour[2];
    Copy32Bytes(&g_DancerObjects[1][0]->color, &matrix[2]);
    Copy32Bytes(&g_DancerObjects[1][0]->light, &dir[2]);
    if (g_DancerObjects[1][1] != 0) {
        *(CVECTOR *)g_DancerObjects[1][1]->back_rgb = colour[2];
        Copy32Bytes(&g_DancerObjects[1][1]->color, &matrix[2]);
        Copy32Bytes(&g_DancerObjects[1][1]->light, &dir[2]);
    }
}

/* ------------------------------------------------------------------------ */
/* 80023504  Light_SetStageLights                                Confirmed           */
/* Set all three sets at once, without a fade, and apply them.               */
void Light_SetStageLights(CVECTOR *colour, MATRIX *matrix, LightParam *param)
{
    u32 i;

    for (i = 0; i < SETS; i++) {
        g_LightTimeC[i] = 0;
        g_LightTimeB[i] = 0;
        g_LightTimeA[i] = 0;
    }
    for (i = 0; i < SETS; i++)
        g_LightColour[i] = colour[i];
    for (i = 0; i < SETS; i++)
        Copy32Bytes(&g_LightMatrix[i], &matrix[i]);
    for (i = 0; i < SETS * 3; i++)
        g_LightParam[0].angle[i] = param[0].angle[i];
    Light_Update();
}
