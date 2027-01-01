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
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef struct { s16 vx, vy, vz, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { u8 unk_0000[0x14C4]; MATRIX root; } Actor;
typedef struct { u8 kind, unk_01[0x33]; MATRIX place; } StageObject;
typedef struct { u8 unk_00[0x1E]; s16 attack; u8 unk_20[0x12]; } MatchSide;     /* 0x32 */
typedef struct { s8 on; u8 unk_01; s16 hold; } CameraCut;

extern VECTOR g_CamPos;                 /* 8005E538: x, y (g_floor_hidden's word), z */
extern u8 g_CamHeightQuarter;           /* 8005E4C4: the height term is / 4 when set */
extern s16 g_CamHeight;                 /* 8005E548 */
extern SVECTOR g_CamAngles;             /* 8005E530 */
extern MATRIX g_CameraRot;              /* 8005E500 */
extern MATRIX g_CameraView;             /* 8005E4D0 */
extern s32 g_CamRoll;                   /* 8005E560 */
extern s32 g_CamRollExtra;              /* 8005E4C0: added while either side attacks */
extern MatchSide g_MatchSideAttack[2];  /* 8005FC18 g_MatchSide */
extern StageObject *g_StageObject;           /* 8008A2C8 */
extern s8 g_Stage11Side;                /* 801EA08C (stage 11 overlay: the giant's side; -1 both) */
extern u8 g_SectionTurn;                /* 8005FB4A */
extern u8 g_ResultPosesStarted;         /* 8005FBCA */
extern u8 g_MatchWinner;                /* 8005FB89 */
extern s16 g_GameType;                  /* 8005E6A4 */
extern u8 g_FeverStarted;               /* 8005FC81 */
extern u8 g_FeverMode;                  /* 8005FBB0 */
extern Actor *g_DancerObjects[2][2];    /* 80060E30 {dancer, companion} per side */
extern CameraCut g_CameraCut;           /* 8005E3E8 */
extern s32 g_CameraMode;                /* 8005E4CC */

MATRIX *RotMatrix(const SVECTOR *angles, MATRIX *m);           /* 8004633C PsyQ */
void RotMatrixZ(s32 angle, MATRIX *m);                      /* 80046E2C PsyQ (Likely) */
void ApplyMatrixLV(const MATRIX *m, const VECTOR *v, VECTOR *out);/* 8004588C PsyQ (Likely; MVMVA on 15-bit halves) */
void TransMatrix(MATRIX *m, const VECTOR *v);               /* 80045DDC PsyQ (Likely): m->t = v */
void Camera_ConcatTargetInverse(MATRIX *target);            /* 80017DE8 (Likely) */
void Copy32Bytes(void *dst, const void *src);               /* 8001F0C8 */

typedef struct {
    union {
        VECTOR turned;                  /* +00 the position turned by the camera's rotation */
        s32 scale[3];                   /* +00 later: the scale of each row, 0x1000 = 1 */
    } u;
    VECTOR pos;                         /* +10 minus the camera's position */
} Scratch;
#define SCRATCH ((Scratch *)0x1F800000)

/* the side opposite the giant's on stage 11 */
#define RIDER_SIDE ((s8)(g_Stage11Side ^ 1))

/* row r of m times scale[r] >> 12, r = 0..2: IR0 = the scale, IR1..3 = the row, GPF, the results in MAC1..3. Each
 * row's results are read while the next one is set up. */
#define SCALE_ROWS(m, scale)                                                                                    \
    __asm__ volatile(                                                                                           \
        ".set push\n\t.set noreorder\n\t"                                                                       \
        "lwc2  $8, 0(%1)\n\t"                                                                                   \
        "lh    $8, 0(%0)\n\t"                                                                                   \
        "lh    $9, 2(%0)\n\t"                                                                                   \
        "lh    $10, 4(%0)\n\t"                                                                                  \
        "mtc2  $8, $9\n\t"                                                                                      \
        "mtc2  $9, $10\n\t"                                                                                     \
        "mtc2  $10, $11\n\t"                                                                                    \
        ".word 0x4B98003D\n\t"                          /* GPF sf 1 */                                          \
        "lwc2  $8, 4(%1)\n\t"                                                                                   \
        "lh    $8, 6(%0)\n\t"                                                                                   \
        "lh    $9, 8(%0)\n\t"                                                                                   \
        "lh    $10, 10(%0)\n\t"                                                                                 \
        "mtc2  $8, $9\n\t"                                                                                      \
        "mtc2  $9, $10\n\t"                                                                                     \
        "mtc2  $10, $11\n\t"                                                                                    \
        "mfc2  $11, $25\n\t"                            /* row 0 */                                             \
        "mfc2  $12, $26\n\t"                                                                                    \
        "mfc2  $13, $27\n\t"                                                                                    \
        ".word 0x4B98003D\n\t"                                                                                  \
        "lwc2  $8, 8(%1)\n\t"                                                                                   \
        "lh    $8, 12(%0)\n\t"                                                                                  \
        "lh    $9, 14(%0)\n\t"                                                                                  \
        "lh    $10, 16(%0)\n\t"                                                                                 \
        "mtc2  $8, $9\n\t"                                                                                      \
        "mtc2  $9, $10\n\t"                                                                                     \
        "mtc2  $10, $11\n\t"                                                                                    \
        "mfc2  $14, $25\n\t"                            /* row 1 */                                             \
        "mfc2  $15, $26\n\t"                                                                                    \
        "mfc2  $24, $27\n\t"                                                                                    \
        ".word 0x4B98003D\n\t"                                                                                  \
        "sh    $11, 0(%0)\n\t"                                                                                  \
        "sh    $12, 2(%0)\n\t"                                                                                  \
        "sh    $13, 4(%0)\n\t"                                                                                  \
        "sh    $14, 6(%0)\n\t"                                                                                  \
        "sh    $15, 8(%0)\n\t"                                                                                  \
        "sh    $24, 10(%0)\n\t"                                                                                 \
        "mfc2  $8, $25\n\t"                             /* row 2 */                                             \
        "mfc2  $9, $26\n\t"                                                                                     \
        "mfc2  $10, $27\n\t"                                                                                    \
        "sh    $8, 12(%0)\n\t"                                                                                  \
        "sh    $9, 14(%0)\n\t"                                                                                  \
        "sh    $10, 16(%0)\n\t"                                                                                 \
        ".set pop"                                                                                              \
        :: "r"(m), "r"(scale) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "memory")

void Camera_BuildView(void)
{
    Scratch *s = SCRATCH;
    VECTOR *pos = &s->pos;
    s32 roll;

    pos->vx = -g_CamPos.vx;
    pos->vy = -g_CamPos.vy;
    pos->vz = -g_CamPos.vz;
    if (g_CamHeightQuarter)
        pos->vz -= g_CamHeight >> 2;
    else
        pos->vz -= g_CamHeight;
    RotMatrix(&g_CamAngles, &g_CameraRot);
    roll = g_CamRoll;
    if (g_MatchSideAttack[0].attack != 0 || g_MatchSideAttack[1].attack != 0)
        roll += g_CamRollExtra;
    RotMatrixZ(roll, &g_CameraRot);
    ApplyMatrixLV(&g_CameraRot, pos, &s->u.turned);
    TransMatrix(&g_CameraRot, &s->u.turned);

    if (g_StageObject->kind == 11
        && (g_SectionTurn == RIDER_SIDE + 1
            || (g_ResultPosesStarted != 0 && g_MatchWinner == RIDER_SIDE + 1)
            || (g_GameType == 1 && g_ResultPosesStarted != 0 && g_MatchWinner == g_Stage11Side + 1)
            || (g_FeverStarted != 0 && g_FeverMode == 1 && g_MatchWinner == RIDER_SIDE + 1))) {
        Camera_ConcatTargetInverse(&g_DancerObjects[RIDER_SIDE][0]->root);
    } else if (g_CameraCut.on == 0 ? g_CameraMode != 0 || g_StageObject->kind != 5 : g_CameraCut.hold == 0) {
        Camera_ConcatTargetInverse(&g_StageObject->place);
    }
    Copy32Bytes(&g_CameraView, &g_CameraRot);

    s->u.scale[0] = 0x199A;                                 /* 1.6: the 512-dot picture's narrower pixels */
    s->u.scale[1] = 0x1000;
    s->u.scale[2] = 0x1000;
    SCALE_ROWS(&g_CameraView, s->u.scale);
    g_CameraView.t[0] = g_CameraView.t[0] * s->u.scale[0] / 4096;
}
