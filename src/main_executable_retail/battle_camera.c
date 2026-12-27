/*
 * battle_camera.c -- the result shot and the attack-target camera (Main Executable): readable C of every instruction.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/battle_camera.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct { s16 x, y, z, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

#define B(p, o)   (*(u8  *)((u8 *)(p) + (o)))
#define H(p, o)   (*(s16 *)((u8 *)(p) + (o)))
#define UH(p, o)  (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o)   (*(s32 *)((u8 *)(p) + (o)))
#define UW(p, o)  (*(u32 *)((u8 *)(p) + (o)))

extern u8 *g_StageObject;              /* 8008A2C8 stage object: +0 kind */
extern s8 g_Stage11Side;               /* 801EA08C BAG2 Robo-Z Gold's stage: the giant side */
extern u8 *g_DancerObjects[2][2];      /* 80060E30 {dancer, companion} per side */
extern u8 g_MatchWinner;               /* 8005FB89 1 = P1, 2 = P2 */
extern s32 g_ResultShotLift;           /* 8005E528 (Likely: the result shot's height offset; Camera_PlayPath reads it) */
extern s16 g_OverlayResultClip[2];     /* 801CC4F8 per side, just below the P1 overlay (Speculative: the dancer's
                                          result clip number, 0x8C..; used - 0x8C and - 0x2E) */
extern s8 CharDanceBytes[][16];        /* 8004F41C per character: 4 result clips x 4 shot flags (bit 0 lift, bit 1
                                          follow the pose's root) */
extern s16 g_MatchSideAttack[2][25];   /* 8005FC18 g_MatchSide (0x32 each); +0x1E (8005FC36 / 8005FC68) attack state */
extern u8 g_AttackShotOwner;           /* 8005E525 1 = P1, 2 = P2, 3 = both, 0 none */
extern s8 g_AttackShotHold;            /* 8005E44E frames left */
extern s32 g_CameraShakeA;             /* 8005E560 (Likely; cleared when no attack runs) */
extern s32 g_CameraEye[4];             /* 8005E3C8 eye x, y, z, w */
extern s32 g_CameraAt[4];              /* 8005E3D8 target x, y, z, w */
extern s32 g_StageCamEye[4];           /* 8005E4F0 the stage's default eye (Likely) */
extern s32 g_StageCamAt[4];            /* 8005E550 the stage's default target (Likely) */

void Actor_GetCameraTarget(u8 *actor, s32 *out);          /* 80014068 */
u32 Random(void);                                         /* 80018068 */
void Pose_SampleRoot(u8 *actor, int clip, void *data, s32 *out, int frame);  /* 800128CC Speculative: a clip's
                                                             root position at a frame */
void Camera_PlaySlot(int slot, int angle, s32 *shot);     /* 80014328 */
void Camera_DefaultResultShot(void);                      /* 80014584 (Speculative: no winner) */
void RotMatrix(SVECTOR *r, MATRIX *m);                    /* 8001EEF8 the executable's own RotMatrix */
void ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);  /* 80045D7C */

/* the side that takes the giant arm: the giant side of stage 11 (`side` is not used) */
#define GIANT_SIDE(side) ((s32)g_Stage11Side)

/* 8001525C Camera_StartResultShot (Confirmed name): *winner = 0 / 1 (-1: no winner, the default shot 80014584).
 * When exactly the winner shows (actor +7) the loser is framed (slots 11.. on kind 5, 4.. on kind 11, 21.. else),
 * otherwise the winner (13.. kind 5, 7.. kind 11, 24.. else; kind 11 with the giant winning: slot 11 at its
 * target). On ordinary stages the winner's CharDanceBytes flags lift the shot to the result pose and move it
 * with the pose's root. Shot: +0..+8 target, +0xC flags (0x100 = P2 side). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 48 of 291 words, same size;
 * open: no exact form found yet. */
void Camera_StartResultShot(s32 *winner, s32 *shot)
{
    u8 *a;
    s32 pose[3], root[3];
    int first, span, base, r, clip, flags, lift, follow;

    if (g_MatchWinner == 1)
        *winner = 0;
    else if (g_MatchWinner == 2)
        *winner = 1;
    else
        *winner = -1;
    if (*winner < 0) {
        Camera_DefaultResultShot();
        return;
    }
    if (B(g_DancerObjects[*winner][0], 7) != 0 && B(g_DancerObjects[*winner ^ 1][0], 7) == 0) {
        if (B(g_StageObject, 0) == 5) {
            Actor_GetCameraTarget(g_DancerObjects[*winner ^ 1][0], shot);
            first = 11;
            span = 2;
            W(shot, 0xC) = 0xFE;
            W(shot, 4) = W(g_DancerObjects[*winner ^ 1][0], 0x1538);
        } else if (B(g_StageObject, 0) == 11) {
            first = 4;
            span = 3;
            W(shot, 0xC) = 0;
        } else {
            Actor_GetCameraTarget(g_DancerObjects[*winner ^ 1][0], shot);
            first = 21;
            span = 3;
            W(shot, 0xC) = 0xFE;
            W(shot, 4) = W(g_DancerObjects[*winner ^ 1][0], 0x1538);
        }
        if ((*winner ^ 1) != 0)
            W(shot, 0xC) = W(shot, 0xC) | 0x100;
        r = Random();
        Camera_PlaySlot(first + (u32)r % (u32)span, -0x400, shot);
        return;
    }
    if (B(g_StageObject, 0) == 5) {
        Actor_GetCameraTarget(g_DancerObjects[*winner][0], shot);
        base = 13;
        span = 2;
        W(shot, 0xC) = 0xF0;
        W(shot, 4) = W(g_DancerObjects[*winner][0], 0x1538);
        g_ResultShotLift = 0;
    } else if (B(g_StageObject, 0) == 11) {
        base = 7;
        span = 3;
        W(shot, 0xC) = 0;
    } else {
        base = 24;
        span = 3;
        Actor_GetCameraTarget(g_DancerObjects[*winner][0], shot);
        W(shot, 0xC) = 0xFE;
        g_ResultShotLift = 0;
    }
    if (*winner != 0)
        W(shot, 0xC) = W(shot, 0xC) | 0x100;
    if (B(g_StageObject, 0) == 11) {
        if (*winner == GIANT_SIDE(*winner)) {
            Actor_GetCameraTarget(g_DancerObjects[*winner][0], shot);
            W(shot, 0xC) = W(shot, 0xC) | 0x7E;
            Camera_PlaySlot(0 + 11, -0x400, shot);
            return;
        }
        r = (u32)Random() % (u32)span;
    } else if (B(g_StageObject, 0) == 5) {
        r = (u32)Random() % (u32)span;
    } else {
        g_ResultShotLift = 0;
        a = g_DancerObjects[*winner][0];
        r = (u32)Random() % (u32)span;
        clip = g_OverlayResultClip[B(a, 5)];
        flags = *((s8 *)CharDanceBytes + B(a, 4) * 16 + r + (clip - 0x8C) * 4);
        lift = flags & 1;
        follow = (flags & 2) != 0;
        Pose_SampleRoot(a, (u16)(clip - 0x2E), (void *)UW(UW(a, 0x824) + (clip - 0x2E) * 4, 0), pose,
                        UH(UW(a, 0x828) + (clip - 0x2E) * 2, 0) - 1);
        if (lift)
            g_ResultShotLift = pose[1] - W(a, 0x1538);
        if (follow) {
            Pose_SampleRoot(a, UH(a, 0x154C), (void *)UW(UW(a, 0x824) + W(a, 0x154C) * 4, 0), root, 0);
            W(shot, 0) = W(shot, 0) + (pose[0] - root[0]);
            W(shot, 8) = W(shot, 8) + (pose[2] - root[2]);
        }
    }
    Camera_PlaySlot(base + r, -0x400, shot);
}

/* 800163DC Camera_UpdateAttackTarget (Confirmed): with neither side attacking, clears the owner, sets the hold to
 * -1 and clears 8005E560. While an attack shot holds (owner 1 or 2, hold > 0): the eye sits 1800 in front of the
 * owner's camera target (y at least 500); on kind 11 the rider's shot targets the rider's root (+0x14D8) instead,
 * and the giant's shot looks up from below its anchor node (+3000 z, y node - 1000 / - 500); the hold counts down.
 * Otherwise the stage's default eye / target (kind 11) or the fixed eye (0, 501, 2666) on target (0, 501, 0). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 28 of 200 words, 16 bytes longer;
 * open: no exact form found yet. */
void Camera_UpdateAttackTarget(void)
{
    SVECTOR v;
    MATRIX m;
    u8 *a, *other, *node;
    int rider;

    if (H(g_MatchSideAttack, 0x1E) == 0 && H(g_MatchSideAttack, 0x50) == 0) {
        g_AttackShotOwner = 0;
        g_AttackShotHold = -1;
        g_CameraShakeA = 0;
        return;
    }
    if (g_AttackShotOwner != 3 && g_AttackShotHold > 0) {
        a = g_AttackShotOwner == 1 ? g_DancerObjects[0][0] : g_DancerObjects[1][0];
        v.x = 0;
        v.y = 0;
        v.z = 0;
        RotMatrix(&v, &m);
        v.x = 0;
        v.y = 0;
        v.z = 1800;
        ApplyMatrixSV(&m, &v, &v);
        rider = (s8)(B(&g_Stage11Side, 0) ^ 1);     /* the rider's side (u8 xor, sign-extended; -1 gives -2) */
        if (B(g_StageObject, 0) == 11 && g_AttackShotOwner == rider + 1) {
            other = g_DancerObjects[rider][0];
            g_CameraAt[0] = W(other, 0x14D8);
            g_CameraAt[1] = W(other, 0x14DC);
            g_CameraAt[2] = W(other, 0x14E0);
        } else
            Actor_GetCameraTarget(a, g_CameraAt);
        g_CameraEye[0] = g_CameraAt[0] + v.x;
        g_CameraEye[1] = g_CameraAt[1] + v.y;
        g_CameraEye[2] = g_CameraAt[2] + v.z;
        if (g_CameraEye[1] < 500)
            g_CameraEye[1] = 500;
        if (B(g_StageObject, 0) == 11 && B(a, 5) == GIANT_SIDE(B(a, 5))) {
            node = (u8 *)UW(a, 0x28) + B(a, 0x80A) * 0xB0;
            g_CameraEye[2] = g_CameraAt[2] + 3000;
            g_CameraAt[1] = W(node, 0x44) - 500;
            g_CameraEye[1] = W(node, 0x44) - 1000;
        }
        g_AttackShotHold = g_AttackShotHold - 1;
        return;
    }
    g_CameraAt[0] = 0;
    g_CameraAt[1] = 0x1F5;
    g_CameraAt[2] = 0;
    if (B(g_StageObject, 0) == 11) {
        g_CameraEye[0] = g_StageCamEye[0];
        g_CameraEye[1] = g_StageCamEye[1];
        g_CameraEye[3] = g_StageCamEye[3];
        g_CameraEye[2] = g_StageCamEye[2] + 1000;
        g_CameraAt[0] = g_StageCamAt[0];
        g_CameraAt[1] = g_StageCamAt[1];
        g_CameraAt[2] = g_StageCamAt[2];
        g_CameraAt[3] = g_StageCamAt[3];
    } else {
        g_CameraEye[0] = 0;
        g_CameraEye[1] = 0x1F5;
        g_CameraEye[2] = 0xA6A;
    }
}
