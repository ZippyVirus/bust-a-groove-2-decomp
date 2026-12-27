/*
 * camera_view.c -- Camera_BuildView 80017A50 (main executable).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/camera_view.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Called once per 3D frame by Exe_FrameUpdateA (80013E18). Builds g_CameraView: the
 * rotation from the camera angles (RotMatrix) rolled about z (RotMatrixZ), the translation = that rotation applied to
 * -(position) with the height folded into z, then, unless a stage cut owns the camera, the inverse of a target's
 * matrix concatenated (Camera_ConcatTargetInverse 80017DE8: the stage object's +0x34, or on stage 11 the giant's
 * dancer object +0x14C4 when the section, result or Fever shot is about him). Last, the x row and x translation are
 * scaled for the 512-dot pixel aspect: IR0 = 1F800000 (0x199A = 1.6) on row 0, 0x1000 on rows 1 and 2, three GTE GPF
 * sf=1; t.x = t.x * 1.6 rounded toward zero. So the GTE projects with H = 384 vertically and ~614 horizontally.
 */
#include "gte_asm.h"

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

extern s32 g_CamPos[3];                 /* 8005E538: x, y (g_floor_hidden's word), z */
extern u8 g_CamHeightQuarter;           /* 8005E4C4: the height term is / 4 when set */
extern s16 g_CamHeight;                 /* 8005E548 */
extern SVECTOR g_CamAngles;             /* 8005E530 */
extern MATRIX g_CameraRot;              /* 8005E500 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern s32 g_CamRoll;                   /* 8005E560 */
extern s32 g_CamRollExtra;              /* 8005E4C0: added while either side's +0x1E / +0x50 halfword is set */
extern s16 g_MatchSideA_1E;             /* 8005FC36 (g_MatchSide 8005FC18 +0x1E) */
extern s16 g_MatchSideB_1E;             /* 8005FC68 (g_MatchSide +0x50, the second side's +0x1E) */
extern u8 *g_StageObject;               /* 8008A2C8 */
extern u8 g_Stage11Side;                /* 801EA08C (stage 11 overlay: the giant's side; -1 both) */
extern u8 g_SectionTurn;                /* 8005FB4A */
extern u8 g_ResultPosesStarted;         /* 8005FBCA */
extern u8 g_MatchWinner;                /* 8005FB89 */
extern s16 g_GameType;                  /* 8005E6A4 */
extern u8 g_FeverStarted;               /* 8005FC81 */
extern u8 g_FeverMode;                  /* 8005FBB0 */
extern u8 *g_DancerObjects[];           /* 80060E30: two words per side, the first is the object */
extern s8 g_CameraCut;                  /* 8005E3E8 */
extern s16 g_CameraCutHold;             /* 8005E3EA */
extern s32 g_CameraMode;                /* 8005E4CC */

void RotMatrix(const SVECTOR *angles, MATRIX *m);           /* 8004633C PsyQ */
void RotMatrixZ(s32 angle, MATRIX *m);                      /* 80046E2C PsyQ (Likely) */
void ApplyMatrixLV(const MATRIX *m, const s32 *v, s32 *out);   /* 8004588C PsyQ (Likely; MVMVA on 15-bit halves) */
void TransMatrix(MATRIX *m, const s32 *v);                  /* 80045DDC PsyQ (Likely): m->t = v */
void Camera_ConcatTargetInverse(void *target);              /* 80017DE8 (Likely) */
void Copy32Bytes(void *dst, const void *src);               /* 8001F0C8 */

#define SCRATCH_S32 ((s32 *)0x1F800000)


/* NONMATCHING (CC1PSX 2.95.2 -O2): 55 of 254 words, 96 bytes longer;
 * open: no exact form found yet. */
void Camera_BuildView(void)
{
    s32 *k = SCRATCH_S32;
    s32 z, h, roll;

    k[4] = -g_CamPos[0];                                    /* 1F800010: -(position) */
    k[5] = -g_CamPos[1];
    z = -g_CamPos[2];
    k[6] = z;
    if (g_CamHeightQuarter)
        h = g_CamHeight >> 2;
    else
        h = g_CamHeight;
    k[6] = z - h;
    RotMatrix(&g_CamAngles, &g_CameraRot);
    roll = g_CamRoll;
    if (g_MatchSideA_1E != 0 || g_MatchSideB_1E != 0)
        roll += g_CamRollExtra;
    RotMatrixZ(roll, &g_CameraRot);
    ApplyMatrixLV(&g_CameraRot, &k[4], &k[0]);
    TransMatrix(&g_CameraRot, &k[0]);

    if (g_StageObject[0] == 11) {                           /* BAG2's stage 11: the giant's shots */
        s32 other = (s8)(g_Stage11Side ^ 1) + 1;            /* 1-based number of the side opposite g_Stage11Side */
        u32 posed = g_ResultPosesStarted;

        if (g_SectionTurn == other)
            goto target;
        if (posed != 0 && g_MatchWinner == other)
            goto target;
        if (g_GameType == 1 && posed != 0 && g_MatchWinner == (s8)g_Stage11Side + 1)
            goto target;
        if (g_FeverStarted == 0)
            goto general;
        if (g_FeverMode == 1 && g_MatchWinner == (s8)(g_Stage11Side ^ 1) + 1) {
target:
            Camera_ConcatTargetInverse(g_DancerObjects[2 * (s8)(g_Stage11Side ^ 1)] + 0x14C4);
            goto copy;
        }
    }
general:
    if (g_CameraCut != 0) {
        if (g_CameraCutHold != 0)
            goto copy;
    } else if (g_CameraMode == 0 && g_StageObject[0] == 5) {
        goto copy;
    }
    Camera_ConcatTargetInverse(g_StageObject + 0x34);
copy:
    Copy32Bytes(&g_CameraView, &g_CameraRot);

    /* the pixel-aspect scale (80017CDC) */
    k[0] = 0x199A;
    k[1] = 0x1000;
    k[2] = 0x1000;
    {
        s32 a0, a1, a2, b0, b1, b2;

        gte_lwc2(8, &k[0]);
        a0 = g_CameraView.m[0][0];
        a1 = g_CameraView.m[0][1];
        a2 = g_CameraView.m[0][2];
        gte_mtc2(a0, 9);
        gte_mtc2(a1, 10);
        gte_mtc2(a2, 11);
        gte_cmd(GTE_GPF12);
        gte_lwc2(8, &k[1]);
        a0 = g_CameraView.m[1][0];
        a1 = g_CameraView.m[1][1];
        a2 = g_CameraView.m[1][2];
        gte_mtc2(a0, 9);
        gte_mtc2(a1, 10);
        gte_mtc2(a2, 11);
        b0 = gte_mfc2(25);
        b1 = gte_mfc2(26);
        b2 = gte_mfc2(27);
        gte_cmd(GTE_GPF12);
        gte_lwc2(8, &k[2]);
        a0 = g_CameraView.m[2][0];
        a1 = g_CameraView.m[2][1];
        a2 = g_CameraView.m[2][2];
        gte_mtc2(a0, 9);
        gte_mtc2(a1, 10);
        gte_mtc2(a2, 11);
        g_CameraView.m[0][0] = b0;
        g_CameraView.m[0][1] = b1;
        g_CameraView.m[0][2] = b2;
        b0 = gte_mfc2(25);
        b1 = gte_mfc2(26);
        b2 = gte_mfc2(27);
        gte_cmd(GTE_GPF12);
        g_CameraView.m[1][0] = b0;
        g_CameraView.m[1][1] = b1;
        g_CameraView.m[1][2] = b2;
        a0 = gte_mfc2(25);
        a1 = gte_mfc2(26);
        a2 = gte_mfc2(27);
        g_CameraView.m[2][0] = a0;
        g_CameraView.m[2][1] = a1;
        g_CameraView.m[2][2] = a2;
    }
    g_CameraView.t[0] = (s32)((u32)g_CameraView.t[0] * (u32)k[0]) / 4096;   /* rounded toward zero */
}
