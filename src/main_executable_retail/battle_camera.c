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

typedef struct { s32 vx, vy, vz, pad; } VECTOR;

typedef struct {
    u8 unk_00[0x44];
    s32 y;
    u8 unk_48[0x68];
} Node;                                 /* 0xB0 */

typedef struct {
    u8 unk_00[4];
    u8 kind, side, costume;
    u8 cpu;                             /* +7 */
    u8 unk_08[0x20];
    Node *nodes;                        /* +28 */
    u8 unk_2C[0x80A - 0x2C];
    u8 anchor_node;                     /* +80A */
    u8 unk_80B[0x824 - 0x80B];
    void **clip_data;                   /* +824 */
    u16 *clip_len;                      /* +828 */
    u8 unk_82C[0x14D8 - 0x82C];
    s32 root[3];                        /* +14D8 */
    u8 unk_14E4[0x1538 - 0x14E4];
    s32 floor_y;                        /* +1538 */
    u8 unk_153C[0x154C - 0x153C];
    s32 clip;                           /* +154C */
} Actor;

typedef struct { u8 unk_00[0x1E]; s16 attack; u8 unk_20[0x12]; } MatchSide;     /* 0x32 */

extern u8 *g_StageObject;              /* 8008A2C8 stage object: +0 kind */
extern s8 g_Stage11Side;               /* 801EA08C BAG2 Robo-Z Gold's stage: the giant side */
extern Actor *g_DancerObjects[2][2];   /* 80060E30 {dancer, companion} per side */
extern u8 g_MatchWinner;               /* 8005FB89 1 = P1, 2 = P2 */
extern s32 g_ResultShotLift;           /* 8005E528 (Likely: the result shot's height offset; Camera_PlayPath reads it) */
extern s16 g_OverlayResultClip[2];     /* 801CC4F8 per side, just below the P1 overlay (Speculative: the dancer's
                                          result clip number, 0x8C..; used - 0x8C and - 0x2E) */
extern s8 CharDanceBytes[][16];        /* 8004F41C per character: 4 result clips x 4 shot flags (bit 0 lift, bit 1
                                          follow the pose's root) */
extern MatchSide g_MatchSideAttack[2]; /* 8005FC18 g_MatchSide */
extern u8 g_AttackShotOwner;           /* 8005E525 1 = P1, 2 = P2, 3 = both, 0 none */
extern s8 g_AttackShotHold;            /* 8005E44E frames left */
extern s32 g_CameraShakeA;             /* 8005E560 (Likely; cleared when no attack runs) */
extern VECTOR g_CameraEye;             /* 8005E3C8 */
extern VECTOR g_CameraAt;              /* 8005E3D8 */
extern VECTOR g_StageCamEye;           /* 8005E4F0 the stage's default eye (Likely) */
extern VECTOR g_StageCamAt;            /* 8005E550 the stage's default target (Likely) */

void Actor_GetCameraTarget(Actor *actor, VECTOR *out);    /* 80014068 */
u32 Random(void);                                         /* 80018068 */
void Clip_RootOffset(Actor *actor, u16 clip, void *data, VECTOR *out, int frame);  /* 800128CC a clip's root
                                                             position at a frame */
void Camera_PlaySlot(int slot, int angle, VECTOR *shot);  /* 80014328 */
void Camera_Reset(void);                                  /* 80014584 (here: no winner) */
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);              /* 8001EEF8 the executable's own */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *out);  /* 80045D7C */

/* the side opposite the giant's on stage 11 */
#define RIDER_SIDE ((s8)(g_Stage11Side ^ 1))

/* 8001525C Camera_StartResultShot (Confirmed name): *winner = 0 / 1 (-1: no winner, the default shot 80014584).
 * When exactly the winner shows (actor +7) the loser is framed (slots 11.. on kind 5, 4.. on kind 11, 21.. else),
 * otherwise the winner (13.. kind 5, 7.. kind 11, 24.. else; kind 11 with the giant winning: slot 11 at its
 * target). On ordinary stages the winner's CharDanceBytes flags lift the shot to the result pose and move it
 * with the pose's root. Shot: +0..+8 target, +0xC flags (0x100 = P2 side). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 262 of 291 words, same size; the 29 words where the clip's shot flags are read
 * stand in another order (retail masks both flags before it works out the clip number). */
void Camera_StartResultShot(s32 *winner, VECTOR *shot)
{
    VECTOR root, pose;
    Actor *a;
    u32 span;
    int first, base, r;
    int clip;
    int lift, follow, flags, f2;
    int n;

    if (g_MatchWinner == 1)
        *winner = 0;
    else if (g_MatchWinner == 2)
        *winner = 1;
    else
        *winner = -1;
    if (*winner >= 0) {
        if (g_DancerObjects[*winner][0]->cpu != 0 && g_DancerObjects[*winner ^ 1][0]->cpu == 0) {
            switch (g_StageObject[0]) {
            case 5:
                Actor_GetCameraTarget(g_DancerObjects[*winner ^ 1][0], shot);
                first = 11;
                span = 2;
                shot->vy = g_DancerObjects[*winner ^ 1][0]->floor_y;
                shot->pad = 0xFE;
                break;
            case 11:
                first = 4;
                span = 3;
                shot->pad = 0;
                break;
            default:
                Actor_GetCameraTarget(g_DancerObjects[*winner ^ 1][0], shot);
                first = 21;
                span = 3;
                shot->vy = g_DancerObjects[*winner ^ 1][0]->floor_y;
                shot->pad = 0xFE;
                break;
            }
            if ((*winner ^ 1) != 0)
                shot->pad |= 0x100;
            Camera_PlaySlot(first + Random() % span, -0x400, shot);
        } else {
            switch (g_StageObject[0]) {
            case 5:
                Actor_GetCameraTarget(g_DancerObjects[*winner][0], shot);
                base = 13;
                span = 2;
                shot->vy = g_DancerObjects[*winner][0]->floor_y;
                shot->pad = 0xF0;
                g_ResultShotLift = 0;
                break;
            case 11:
                base = 7;
                span = 3;
                shot->pad = 0;
                break;
            default:
                base = 24;
                span = 3;
                Actor_GetCameraTarget(g_DancerObjects[*winner][0], shot);
                shot->pad = 0xFE;
                g_ResultShotLift = 0;
                break;
            }
            if (*winner != 0)
                shot->pad |= 0x100;
            if (g_StageObject[0] != 11 && g_StageObject[0] != 5) {
                g_ResultShotLift = 0;
                a = g_DancerObjects[*winner][0];
                r = Random() % span;
                flags = CharDanceBytes[a->kind][r + (g_OverlayResultClip[a->side] - 0x8C) * 4];
                lift = flags & 1;
                follow = (flags & 2) > 0;
                n = g_OverlayResultClip[a->side] - 0x2E;
                Clip_RootOffset(a, n, a->clip_data[n], &pose, a->clip_len[n] - 1);
                if (lift)
                    g_ResultShotLift = pose.vy - a->floor_y;
                if (follow) {
                    Clip_RootOffset(a, a->clip, a->clip_data[a->clip], &root, 0);
                    shot->vx += pose.vx - root.vx;
                    shot->vz += pose.vz - root.vz;
                }
            } else if (g_StageObject[0] == 11 && *winner == g_Stage11Side) {
                r = 11;
                Actor_GetCameraTarget(g_DancerObjects[*winner][0], shot);
                shot->pad |= 0x7E;
                base = 0;
            } else {
                r = Random() % span;
            }
            Camera_PlaySlot(base + r, -0x400, shot);
        }
    } else {
        Camera_Reset();
    }
}

/* 800163DC Camera_UpdateAttackTarget (Confirmed): with neither side attacking, clears the owner, sets the hold to
 * -1 and clears 8005E560. While an attack shot holds (owner 1 or 2, hold > 0): the eye sits 1800 in front of the
 * owner's camera target (y at least 500); on kind 11 the rider's shot targets the rider's root (+0x14D8) instead,
 * and the giant's shot looks up from below its anchor node (+3000 z, y node - 1000 / - 500); the hold counts down.
 * Otherwise the stage's default eye / target (kind 11) or the fixed eye (0, 501, 2666) on target (0, 501, 0). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 180 of 196 words, same size and instructions; two pairs of registers are
 * swapped (s2 and s3; a0 and a1 where the rider is looked up). */
void Camera_UpdateAttackTarget(void)
{
    SVECTOR v;
    MATRIX m;
    Actor *a;
    int y;

    if (g_MatchSideAttack[0].attack == 0 && g_MatchSideAttack[1].attack == 0) {
        g_AttackShotOwner = 0;
        g_AttackShotHold = -1;
        g_CameraShakeA = 0;
    } else if (g_AttackShotOwner != 3 && g_AttackShotHold > 0) {
        if (g_AttackShotOwner == 1)
            a = g_DancerObjects[0][0];
        else
            a = g_DancerObjects[1][0];
        v.x = 0;
        v.y = 0;
        v.z = 0;
        RotMatrixZYX(&v, &m);
        v.x = 0;
        v.y = 0;
        v.z = 1800;
        ApplyMatrixSV(&m, &v, &v);
        if (g_StageObject[0] != 11 || g_AttackShotOwner != RIDER_SIDE + 1) {
            Actor_GetCameraTarget(a, &g_CameraAt);
        } else {
            Actor *o = g_DancerObjects[RIDER_SIDE][0];

            g_CameraAt.vx = o->root[0];
            g_CameraAt.vy = o->root[1];
            g_CameraAt.vz = o->root[2];
        }
        g_CameraEye.vx = g_CameraAt.vx + v.x;
        g_CameraEye.vy = g_CameraAt.vy + v.y;
        g_CameraEye.vz = g_CameraAt.vz + v.z;
        if (g_CameraEye.vy < 500)
            g_CameraEye.vy = 500;
        if (g_StageObject[0] == 11 && a->side == g_Stage11Side) {
            y = a->nodes[a->anchor_node].y;
            g_CameraEye.vz = g_CameraAt.vz + 3000;
            g_CameraAt.vy = y - 500;
            g_CameraEye.vy = y - 1000;
        }
        g_AttackShotHold--;
    } else {
        g_CameraAt.vx = 0;
        g_CameraAt.vy = 501;
        g_CameraAt.vz = 0;
        if (g_StageObject[0] == 11) {
            g_CameraEye.vx = g_StageCamEye.vx;
            g_CameraEye.vy = g_StageCamEye.vy;
            g_CameraEye.pad = g_StageCamEye.pad;
            g_CameraEye.vz = g_StageCamEye.vz + 1000;
            g_CameraAt = g_StageCamAt;
        } else {
            g_CameraEye.vx = 0;
            g_CameraEye.vy = 501;
            g_CameraEye.vz = 2666;
        }
    }
}
