/*
 * tsutomu_dragon.c -- cue 2 of BAG2 Tsutomu's stage: a dragon of seven objects rises and circles. Its head leads. Every
 * link hangs at the one before and takes its angles from an older entry of one list, so a bend runs down the body.
 * Retail reconstruction.
 *
 *   801DD0C0  TsutomuDragon_Step
 *   801DD100  TsutomuDragon_Rise         801E1FBC, the steps
 *   801DD348  TsutomuDragon_Circle
 *   801DD500  TsutomuDragon_End
 *   801DFB08  TsutomuChain_Init
 *   801DFC50  TsutomuChain_Turn
 *   801DFCE0  TsutomuChain_Place
 *   801DFFF8  TsutomuChain_Blink
 */
#include "tsutomu_stage.h"

typedef s32 (*DragonStep)(StageRecordHead *stage);
extern DragonStep g_TsutomuDragonSteps[3];  /* 801E1FBC */
extern ShortyRect g_TsutomuEyeRects[4];     /* 801E20CC the eyes' pictures in sheet 4 */

s32 TsutomuChain_Turn(s16 x, s16 y, s16 z);                       /* 801DFC50 */
s32 TsutomuChain_Place(void);                                     /* 801DFCE0 */
s32 TsutomuChain_Blink(s32 picture);                              /* 801DFFF8 */

s32 TsutomuDragon_Step(StageRecordHead *stage)                          /* 801DD0C0 */
{
    g_TsutomuDragonSteps[g_TsutomuDragon.state](stage);
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 139 of 146 words, same size; the time is read again before the subtraction, not after it. Same behaviour: tools/stage_near_miss_diff.py. */
s32 TsutomuDragon_Rise(StageRecordHead *stage)                          /* 801DD100 */
{
    SVECTOR head;
    s32 flag;
    s32 i;

    for (i = 0; i < (s32)g_FrameStep; i++) {
        head.vx = g_TsutomuDragon.time * 10 - 0x1400;
        head.vy = 0x1400 - g_TsutomuDragon.time * 10;
        head.vz = -0x1000;
        g_TsutomuDragon.time++;
        TsutomuChain_Turn(0, 0, g_TsutomuDragon.time + ((SIN(g_TsutomuDragon.time * 16) >> 4) - g_TsutomuChain.angle[0].vz - 0x200));
        if (g_TsutomuDragon.time > 0x200) {
            g_TsutomuDragon.time = 0;
            g_TsutomuDragon.state++;
            break;
        }
        if (g_TsutomuDragon.time == 1) Sfx_Play(0x5303, -1, -1, -1);
        if (g_TsutomuDragon.time == 0x40) Sfx_Play(0x5304, -1, -1, -1);
        if (g_TsutomuDragon.time == 0x80) Sfx_Play(0x5305, -1, -1, -1);
        TsutomuChain_Place();
    }
    g_TsutomuChain.head = head;
    SetRotMatrix(&g_StageObject->rig);
    SetTransMatrix(&g_StageObject->rig);
    RotTransSV(&head, &head, &flag);
    g_StageObject->object[6].t[0] = head.vx;
    g_StageObject->object[6].t[1] = head.vy;
    g_StageObject->object[6].t[2] = head.vz;
    if ((g_MatchFrameCount & 0x1FF) < 31) TsutomuChain_Blink((g_MatchFrameCount >> 3) & 3);
    return 1;
}

s32 TsutomuDragon_Circle(StageRecordHead *stage)                        /* 801DD348 */
{
    SVECTOR head, place;
    s32 flag;
    s32 i;

    for (i = 0; i < (s32)g_FrameStep; i++) {
        s32 x = SIN(g_TsutomuDragon.time * 4);
        s32 z = COS(g_TsutomuDragon.time * 4);

        head.vx = x;
        head.vy = g_TsutomuChain.head.vy;
        head.vz = -z;
        if (g_TsutomuDragon.time > 0x200) g_TsutomuChain.head.vy -= g_TsutomuChain.head.vy >> 8;
        TsutomuChain_Turn(0, -4, (SIN(g_TsutomuDragon.time * 16) >> 4) - g_TsutomuChain.angle[0].vz);
        TsutomuChain_Place();
        g_TsutomuDragon.time++;
    }
    SetRotMatrix(&g_StageObject->rig);
    SetTransMatrix(&g_StageObject->rig);
    RotTransSV(&head, &place, &flag);
    g_StageObject->object[6].t[0] = place.vx;
    g_StageObject->object[6].t[1] = place.vy;
    g_StageObject->object[6].t[2] = place.vz;
    if ((g_MatchFrameCount & 0x1FF) < 31) TsutomuChain_Blink((g_MatchFrameCount >> 3) & 3);
    return 1;
}

s32 TsutomuDragon_End(StageRecordHead *stage)                           /* 801DD500 */
{
    g_TsutomuFlags ^= TS_DRAGON;
    return 1;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 77 of 82 words, same size; a copy of the chain's address in its own register before the second loop. Same behaviour: tools/stage_near_miss_diff.py. */
s32 TsutomuChain_Init(void)                                             /* 801DFB08 */
{
    TsutomuLink *link = g_TsutomuChain.link;
    StageNode *node;
    s32 i;

    for (i = 0, node = NODE(28); i < 7; i++, link++, node = NODE(i + 28)) {
        link->object = i + 6;
        link->node = node;
        link->angle = &g_TsutomuChain.angle[i * 73];
        link->behind = link + 1;
        link->before = link - 1;
        link->gap = g_StageObject->object[(link - 1)->object].t[0] - g_StageObject->object[link->object].t[0];
    }
    g_TsutomuChain.link[0].before = 0;
    g_TsutomuChain.link[6].behind = 0;
    TsutomuChain_Turn(0, 0, -0x200);
    for (i = 0; i < 512; i++)
        TsutomuChain_Turn(0, 0, (SIN(i * 16) >> 4) - g_TsutomuChain.angle->vz - 0x200);
    return 1;
}

/* Every entry of the list becomes one frame older; the newest turns on. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 34 of 36 words, same size; one address half is loaded before the loop counter, not after it. Same behaviour: tools/stage_near_miss_diff.py. */
s32 TsutomuChain_Turn(s16 x, s16 y, s16 z)                              /* 801DFC50 */
{
    SVECTOR *to = &g_TsutomuChain.angle[511];
    SVECTOR *from = &g_TsutomuChain.angle[510];
    s32 i;

    for (i = 510; i >= 0; i--, to--, from--) *to = *from;
    VEC_ADD(SVECTOR, *g_TsutomuChain.angle, x, y, z)
    return 1;
}

s32 TsutomuChain_Place(void)                                            /* 801DFCE0 */
{
    SVECTOR gap, turn;
    TsutomuLink *link;
    MATRIX *before, *own;

    memset(&gap, 0, sizeof gap);
    *g_TsutomuChain.link[0].node->local = g_IdentityMatrix;
    turn.vx = g_TsutomuChain.angle[0].vx & 0xFFF;
    turn.vy = g_TsutomuChain.angle[0].vy & 0xFFF;
    turn.vz = g_TsutomuChain.angle[0].vz & 0xFFF;
    RotMatrix(&turn, g_TsutomuChain.link[0].node->local);
    CompMatrix(&g_StageObject->rig, g_TsutomuChain.link[0].node->local, g_TsutomuChain.link[0].node->local);
    g_TsutomuChain.link[0].node->local->t[0] = 0;
    g_TsutomuChain.link[0].node->local->t[1] = 0;
    g_TsutomuChain.link[0].node->local->t[2] = 0;
    before = &g_StageObject->object[g_TsutomuChain.link[0].object];
    for (link = &g_TsutomuChain.link[1]; link; link = link->behind) {
        gap.vx = -link->gap;
        gap.vy = 0;
        gap.vz = 0;
        own = &g_StageObject->object[link->object];
        *link->node->local = g_IdentityMatrix;
        turn.vx = link->angle->vx & 0xFFF;
        turn.vy = link->angle->vy & 0xFFF;
        turn.vz = link->angle->vz & 0xFFF;
        RotMatrix(&turn, link->node->local);
        CompMatrix(&g_StageObject->rig, link->node->local, link->node->local);
        link->node->local->t[0] = 0;
        link->node->local->t[1] = 0;
        link->node->local->t[2] = 0;
        ApplyMatrixSV(link->node->local, &gap, &gap);
        own->t[0] = before->t[0] + gap.vx;
        own->t[1] = before->t[1] + gap.vy;
        own->t[2] = before->t[2] + gap.vz;
        before = own;
    }
    return 1;
}

/* Copy one of four pictures of the eyes to the place the model shows. */
s32 TsutomuChain_Blink(s32 picture)                                     /* 801DFFF8 */
{
    RECT r;

    r.x = g_TsutomuSheets[4].pixel_rect.x + (g_TsutomuEyeRects[picture].u >> 2);
    r.y = g_TsutomuSheets[4].pixel_rect.y + g_TsutomuEyeRects[picture].v;
    r.w = g_TsutomuEyeRects[picture].w >> 2;
    r.h = g_TsutomuEyeRects[picture].h;
    MoveImage(&r, g_TsutomuSheets[4].pixel_rect.x, g_TsutomuSheets[4].pixel_rect.y + 128);
    return 1;
}
