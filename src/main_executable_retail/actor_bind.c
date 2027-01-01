/*
 * actor_bind.c -- Actor_BindData (Main Executable 80029088..80029587).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/actor_bind.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Binds a dancer (or companion) actor to its clip-request controller (80060D14 / 80060DAC ...) at scene start: the
 * spawn offset {x, y, z} on the stage (scaled by the stage's actor scale, stage record +4), the draw parameter (also
 * scaled), then Actor_InitControl; the controller's speed word +0x38 is scaled too, and a dancer's (not a companion's)
 * five pair flags are cleared. Names of the offsets are Likely; the arithmetic is read off the instructions.
 *
 * Actor: +4 id, +5 side (bit 0 the side, bit 1 a companion). Stage kind 11 is Robo-Z's stage, where the dancer on the
 * side g_Stage11Side names stands at full scale and the other one at 1/14 (the giant; the multiply-high sequence
 * 0x92492493 is followed by `sra 3`, so the divisor is 14, not 7).
 */
typedef unsigned char  u8;
typedef signed char    s8;
typedef short          s16;
typedef unsigned short u16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct { s32 vx, vy, vz, pad; } VECTOR;
typedef struct { u8 kind, unk_01[3]; s16 scale; } StageObject;  /* scale: 0x100 = 1 */
typedef struct { u8 unk_00[4]; u8 id, side; } Actor;    /* side: bit 0 the side, bit 1 a companion */
typedef struct {
    Actor *actor;                       /* 0 = not in use */
    u8 unk_04[0x34];
    u32 speed;                          /* +38 */
    u32 unk_3C[2];
    u32 unk_44;
} Control;

extern StageObject *g_StageObject;     /* 8008A2C8 */
extern s16  g_GameType;                /* 8005E6A4: 4 = Dance View */
extern u8   StageSideOffset[];         /* 80052C90 [kind]: half the dancers' x distance / 4 (Likely) */
extern s16  SecretHeightOffset[6];     /* 80052C9C [id - 12]: McLoad -236, H-Kong -144 ... */
extern u8   CharDrawParam[];           /* 80052C7C [id] */
extern s8   g_Stage11Side;             /* 801EA08C: Robo-Z's stage overlay: the side at full scale */
extern u8   g_PairFollow[2];           /* 80060CA8 the pairs' flags per side */
extern u8   g_PairSwapped[2];          /* 80060CAA */
extern u8   g_PairRejoin[2];           /* 80060CAC */
extern u8   g_PairCentre[2];           /* 80060CAE */
extern u8   g_PairStaged[2];           /* 80060CB0 */

void Actor_InitControl(Control *ctrl, Actor *actor, VECTOR *offset, u16 draw);  /* 8002B40C (Likely name) */

/* on stage 11: the dancer who is not at full scale */
#define ON_SMALL_SIDE(a) (g_StageObject->kind == 11 && ((a)->side & 1) != g_Stage11Side)
/* Capoeira, Chichi and Sally: their companion stands beside them */
#define IS_PAIR(a) ((a)->id == 10 || (a)->id == 14)

#define CLEAR_YZ(v) do { (v).vy = 0; (v).vz = 0; } while (0)

void Actor_BindData(Control *ctrl, Actor *actor)
{
    VECTOR offset;
    int scale, gap, draw;

    if (actor == 0 || actor->id == 0xFF) {
        ctrl->actor = 0;
        return;
    }
    scale = g_StageObject->scale;
    gap = StageSideOffset[g_StageObject->kind];
    if (ON_SMALL_SIDE(actor))
        scale /= 14;

    if (g_GameType == 4) {              /* Dance View: only the pairs stand apart */
        if (IS_PAIR(actor))
            if (actor->side >= 2)
                offset.vx = 0xAA;
            else
                offset.vx = -0xAA;
        else
            offset.vx = 0;
    } else if (actor->side == 0) {      /* P1 */
        if (IS_PAIR(actor))
            offset.vx = (-gap * 4 - 0xAA) * scale / 256;
        else
            offset.vx = -gap * (scale << 2) / 256;
    } else if (actor->side == 1) {      /* P2 */
        if (IS_PAIR(actor))
            offset.vx = (gap * 4 - 0xAA) * scale / 256;
        else
            offset.vx = gap * (scale << 2) / 256;
    } else if (actor->side == 2) {      /* P1's companion */
        if (IS_PAIR(actor))
            offset.vx = (-gap * 4 + 0xAA) * scale / 256;
        else if (actor->id == 6)
            offset.vx = -gap * (scale << 2) / 256;
        else
            offset.vx = -(gap + 0x6B) * (scale << 2) / 256;
    } else {                            /* P2's companion */
        if (IS_PAIR(actor))
            offset.vx = (gap * 4 + 0xAA) * scale / 256;
        else if (actor->id == 6)
            offset.vx = gap * (scale << 2) / 256;
        else
            offset.vx = (gap + 0x6B) * (scale << 2) / 256;
    }
    CLEAR_YZ(offset);

    if (g_StageObject->kind == 11) {    /* the pairs and Columbo's companion stand elsewhere */
        offset.vx = 0;
        offset.vy = 0;
        offset.vz = 0;
        if (IS_PAIR(actor)) {
            if ((actor->side & 2) == 0)
                offset.vx = -(scale * 170) / 256;
            else
                offset.vx = scale * 170 / 256;
        } else if (actor->side >= 2 && actor->id == 12) {
            if ((actor->side & 1) == 0)
                offset.vx = -(scale * 428) / 256;
            else
                offset.vx = scale * 428 / 256;
        }
    }

    if (actor->id >= 12)
        offset.vy = SecretHeightOffset[actor->id - 12];
    draw = CharDrawParam[actor->id];
    if (actor->side >= 2) {
        switch (actor->id) {
        case 6:
            draw = 0x2F;
            offset.vy -= 0x48;
            break;
        case 14:
            draw = 0x3C;
            offset.vy -= 0x30;
            break;
        }
    }
    if (ON_SMALL_SIDE(actor)) {
        if (actor->id == 16 || actor->id == 17)         /* Robo-Z, the ending's host */
            offset.vy = offset.vy / 4 + 6;
        else
            offset.vy /= 14;
    }
    Actor_InitControl(ctrl, actor, &offset, draw * scale / 256);
    ctrl->unk_44 = 0;
    ctrl->speed = ctrl->speed * scale >> 8;
    if (actor->side < 2) {
        g_PairFollow[actor->side] = 0;
        g_PairSwapped[actor->side] = 0;
        g_PairRejoin[actor->side] = 0;
        g_PairCentre[actor->side] = 0;
        g_PairStaged[actor->side] = 0;
    }
}
