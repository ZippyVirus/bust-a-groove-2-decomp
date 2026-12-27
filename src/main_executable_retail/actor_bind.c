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

extern u8  *g_StageObject;             /* 8008A2C8: +0 kind, +4 s16 actor scale (0x100 = 1) */
extern short g_GameType;               /* 8005E6A4: 4 = Dance View */
extern u8   StageSideOffset[];         /* 80052C90 [kind]: half the dancers' x distance / 4 (Likely) */
extern s16  SecretHeightOffset[6];     /* 80052C9C [id - 12]: McLoad -236, H-Kong -144 ... */
extern u8   CharDrawParam[];           /* 80052C7C [id] */
extern s8   g_Stage11Side;             /* 801EA08C: Robo-Z's stage overlay: the side at full scale */
extern u8   g_PairFlags[5][2];         /* 80060CA8: follow, swapped, rejoin, centre, staged [side] */

void Actor_InitControl(u32 *ctrl, u8 *actor, s32 *offset, u16 draw);   /* 8002B40C (Likely name) */

#define GIANT_SIDE(a) (((a)[5] & 1) != g_Stage11Side)

static s32 div256(s32 v) { return (v < 0 ? v + 0xFF : v) >> 8; }
#define PAIR(id) ((id) == 10 || (id) == 14)    /* Capoeira, Chichi and Sally: their companion stands beside them */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 14 of 320 words, 108 bytes shorter;
 * open: no exact form found yet. */
void Actor_BindData(u32 *ctrl, u8 *actor)
{
    s32 offset[3];                     /* sp+0x10: x, y, z */
    s32 scale, side_gap, v;
    u32 draw, id;

    if (actor == 0 || actor[4] == 0xFF) {
        ctrl[0] = 0;
        return;
    }
    scale = *(s16 *)(g_StageObject + 4);
    side_gap = StageSideOffset[g_StageObject[0]];
    if (g_StageObject[0] == 11 && GIANT_SIDE(actor))
        scale /= 14;

    if (g_GameType == 4) {             /* Dance View: only the pairs stand apart */
        id = actor[4];
        if (PAIR(id))
            offset[0] = actor[5] < 2 ? -0xAA : 0xAA;
        else
            offset[0] = 0;
    } else {
        id = actor[4];
        switch (actor[5]) {
        case 0:                        /* P1 */
            v = PAIR(id) ? (-side_gap * 4 - 0xAA) * scale : -side_gap * (scale * 4);
            break;
        case 1:                        /* P2 */
            v = PAIR(id) ? (side_gap * 4 - 0xAA) * scale : side_gap * (scale * 4);
            break;
        case 2:                        /* P1's companion */
            if (PAIR(id))
                v = (-side_gap * 4 + 0xAA) * scale;
            else if (id == 6)
                v = -side_gap * (scale * 4);
            else
                v = -(side_gap + 0x6B) * (scale * 4);
            break;
        default:                       /* P2's companion */
            if (PAIR(id))
                v = (side_gap * 4 + 0xAA) * scale;
            else if (id != 6)
                v = (side_gap + 0x6B) * (scale * 4);
            else
                v = side_gap * (scale * 4);
            break;
        }
        offset[0] = div256(v);
    }
    offset[1] = 0;
    offset[2] = 0;

    if (g_StageObject[0] == 11) {      /* Robo-Z's stage: the pairs and Columbo's companion stand elsewhere */
        offset[0] = offset[1] = offset[2] = 0;
        id = actor[4];
        if (PAIR(id))
            offset[0] = div256(actor[5] & 2 ? scale * 170 : -(scale * 170));
        else if (actor[5] >= 2 && id == 12)
            offset[0] = div256(actor[5] & 1 ? scale * 428 : -(scale * 428));
    }

    if (actor[4] >= 12)
        offset[1] = SecretHeightOffset[actor[4] - 12];
    id = actor[4];
    draw = CharDrawParam[id];
    if (actor[5] >= 2) {
        if (id == 6) {
            draw = 0x2F;
            offset[1] -= 0x48;
        } else if (id == 14) {
            draw = 0x3C;
            offset[1] -= 0x30;
        }
    }
    if (g_StageObject[0] == 11 && GIANT_SIDE(actor)) {
        if ((u32)(actor[4] - 16) < 2)  /* Robo-Z, the ending host */
            offset[1] = offset[1] / 4 + 6;
        else
            offset[1] = offset[1] / 14;
    }
    Actor_InitControl(ctrl, actor, offset, (u16)div256(draw * scale));
    ctrl[0x44 / 4] = 0;
    ctrl[0x38 / 4] = (ctrl[0x38 / 4] * scale) >> 8;   /* the low word, shifted unsigned */
    if (actor[5] < 2) {
        g_PairFlags[0][actor[5]] = 0;
        g_PairFlags[1][actor[5]] = 0;
        g_PairFlags[2][actor[5]] = 0;
        g_PairFlags[3][actor[5]] = 0;
        g_PairFlags[4][actor[5]] = 0;
    }
}
