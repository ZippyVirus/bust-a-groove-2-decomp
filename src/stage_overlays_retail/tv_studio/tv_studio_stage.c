/*
 * tv_studio_stage.c -- the ending TV studio as a stage (stage 12, BUST2.BIN entry 245 item 0, 801DB1B8): what the main
 * program calls (init, update, the two draws), the numbered commands of the scripts, and the state behind them.
 * Retail reconstruction, 2026-12-29.
 *
 *   801DD8E0  Studio_Command       13 commands: camera crane, audience pose, lamps, light cones, light presets
 *   801DDBE8  Studio_SetLight      hand one light preset to the executable's light blend
 *   801DDDD4  Studio_Update        only the light blend
 *   801DDDF4  Studio_PreDraw       nothing
 *   801DDDFC  Studio_PostDraw      changes the light every 8 beats in show mode, then draws lamps, audience and cones
 *   801DDFF0  Studio_Init
 *   801DE1B4  Studio_ResetState
 *   801DE878  Studio_StepCrane     raise one node of the set by 0x10 a frame, 0x400 in all
 *   801DE940  Studio_ResetAudience
 *   801DF470  Studio_DrawAudienceFront  the 50 people around the floor: sway, bob, and one draw call each
 *   801E0860  Studio_SetPalette    copy one of the palette rows under the set's texture
 *   801E0EAC  Stage12_CreditsReset
 *   801E0EC8  Stage12_CreditsUpdate
 *
 * The two credits routines are not called from here: only the ending program (BUST2.BIN entry 3) calls them, at 80092264
 * and 8009415C. The studio on its own has no credits.
 */
#include "tv_studio_stage.h"

/* retail copies the matrix one word at a time */
static inline void Copy32Bytes(void *to, const void *from)
{
    s32 *d = to;
    const s32 *f = from;

    d[0] = f[0]; d[1] = f[1]; d[2] = f[2]; d[3] = f[3];
    d[4] = f[4]; d[5] = f[5]; d[6] = f[6]; d[7] = f[7];
}

void Studio_Command(s32 command)                                        /* 801DD8E0 */
{
    StudioState *st = &g_Studio;

    switch (command) {
    case 0: st->crane = 1; break;
    case 1: st->crane = 3; break;
    case 2: Studio_AudiencePose1(); st->audience = 1; break;
    case 3: Studio_AudiencePose2(); st->audience = 2; break;
    case 4: Studio_AudiencePose3(); st->audience = 3; break;
    case 5: st->lamps = 0; break;
    case 6: st->cones = 1; break;
    case 7: st->cones = 2; break;
    case 8: st->cones = 0; break;
    case 9:                                             /* the bright studio */
        g_StudioShow = -1;
        st->dark = 0;
        g_StageObject->nodeShown[0x17] = 0;
        g_StageObject->nodeShown[0x12] = 0;
        g_StageObject->nodeShown[0x16] = 1;
        g_StageObject->nodeShown[0x15] = 1;
        Studio_SetLight(&g_StudioLightDance, 0, 1, 0, 1, 0, 1);
        Studio_SetPalette(5);
        break;
    case 10:                                            /* fade to the dark one in 60 frames */
        g_StudioShow = -1;
        st->dark = 1;
        g_StageObject->nodeShown[0x17] = 1;
        g_StageObject->nodeShown[0x12] = 1;
        g_StageObject->nodeShown[0x16] = 0;
        g_StageObject->nodeShown[0x15] = 0;
        Studio_SetLight(&g_StudioLightDark, 0, 60, 0, 60, 0, 60);
        st->tint = &g_StudioTintDark;
        Studio_SetPalette(0);
        break;
    case 11:                                            /* the light show: one of three colours */
        g_StudioShow = rand() % 3;
        Studio_SetLight(&g_StudioLightShow[g_StudioShow], 0, 60, 0, 60, 0, 60);
        st->tint = &g_StudioTintShow[g_StudioShow];
        Studio_SetPalette(g_StudioShow + 2);
        break;
    case 12:                                            /* the dark one at once */
        g_StudioShow = -1;
        st->dark = 1;
        g_StageObject->nodeShown[0x17] = 1;
        g_StageObject->nodeShown[0x12] = 1;
        g_StageObject->nodeShown[0x16] = 0;
        g_StageObject->nodeShown[0x15] = 0;
        Studio_SetLight(&g_StudioLightDark, 0, 1, 0, 1, 0, 1);
        st->tint = &g_StudioTintDark;
        Studio_SetPalette(0);
        break;
    }
}

void Studio_SetLight(LightPreset *p, s32 elapsedB, s32 timeB, s32 elapsedA, s32 timeA, s32 elapsedC, s32 timeC) /* 801DDBE8 */
{
    s16 i;

    for (i = 0; i < 3; i++) {
        Copy32Bytes(&g_LightTargetMatrix[i], &p->matrix[i]);
        g_LightElapsedB[i] = elapsedB;
        g_LightTimeB[i] = timeB;
        g_LightTargetParam[i].a = p->param[i].a;
        g_LightTargetParam[i].b = p->param[i].b;
        g_LightTargetParam[i].c = p->param[i].c;
        g_LightElapsedA[i] = elapsedA;
        g_LightTimeA[i] = timeA;
        g_LightTargetColour[i] = p->colour[i];
        g_LightElapsedC[i] = elapsedC;
        g_LightTimeC[i] = timeC;
    }
}

void Studio_Update(void)                                                /* 801DDDD4 */
{
    Light_Update();
}

void Studio_PreDraw(void)                                               /* 801DDDF4 */
{
}

void Studio_PostDraw(void)                                              /* 801DDDFC */
{
    StudioState *st = &g_Studio;
    VECTOR at;
    SVECTOR turn;
    CVECTOR colour;

    if (g_StudioShow >= 0 && g_BeatRunning && g_BeatFirst <= g_BeatNow && ((g_BeatNow - g_BeatFirst) & 7) == 0) {
        g_StudioShow = rand() % 3;
        Studio_SetLight(&g_StudioLightShow[g_StudioShow], 0, 1, 0, 1, 0, 1);
        st->tint = &g_StudioTintShow[g_StudioShow];
        Studio_SetPalette(g_StudioShow + 2);
        Light_Update();
    }
    Studio_StepCrane();
    if (st->lamps) Studio_DrawLamps();
    Studio_DrawBulbs();
    if (st->audience) Studio_DrawAudienceFront();
    if (st->cones) {
        if (st->cones == 2) {
            at.vx = 0; at.vy = 0xC00; at.vz = 0;
            turn.vx = 0; turn.vy = 0; turn.vz = 0;
            colour.r = colour.g = 0xC0; colour.b = 0xC0;
            Studio_DrawCone(&at, &turn, &colour, 0x352);
        } else {
            at.vx = 0; at.vy = 0x1000; at.vz = -0xEC0;
            turn.vx = 0x80; turn.vy = 0; turn.vz = 0;
            colour.r = colour.g = 0xC0; colour.b = 0xC0;
            Studio_DrawCone(&at, &turn, &colour, 0x400);
        }
    }
}

s32 Studio_Init(s32 record)                                             /* 801DDFF0 */
{
    StudioState *st = &g_Studio;
    s32 i;

    Light_SetStageLights(g_StudioLightStart.colour, g_StudioLightStart.matrix, g_StudioLightStart.param);
    for (i = 0; i < g_StageObject->nodeCount; i++) g_StageObject->nodeBias[i] = 0x10;
    g_StageObject->nodeBias[42] = 0x80;
    g_StageObject->nodeBias[0] = 0x30;
    g_StageObject->nodeBias[17] = 0x80;
    g_StageObject->nodeBias[16] = 0x80;
    g_StageObject->nodeBias[10] = 0x80;
    g_StageObject->nodeBias[9] = 0x80;
    g_StageObject->nodeBias[8] = 0x80;
    g_StageObject->nodeBias[7] = 0x80;
    g_StageObject->nodeBias[6] = 0x80;
    g_StageObject->nodeBias[5] = 0x80;
    g_StageObject->nodeBias[4] = 0x80;
    g_StageObject->nodeBias[3] = 0x80;
    g_StageObject->nodeBias[15] = 0x80;
    g_StageObject->nodeBias[14] = 0x80;
    g_StageObject->nodeBias[13] = 0x80;
    g_StageObject->nodeBias[12] = 0x80;
    g_StageObject->nodeBias[11] = 0x80;
    g_StageObject->nodeShown[0x17] = 0;
    g_StageObject->nodeShown[0x12] = 0;
    g_StageObject->nodeShown[0x16] = 1;
    g_StageObject->nodeShown[0x15] = 1;
    Studio_ResetState(st);
    Studio_ResetAudience();
    Studio_AudiencePose1();
    return record;
}

void Studio_ResetState(StudioState *st)                                 /* 801DE1B4 */
{
    u8 i, j;

    st->crane = 0;
    st->pad1[0] = 0;
    st->craneRest = 0;
    st->audience = 0;
    st->dark = 0;
    st->lamps = 0;
    st->cones = 0;
    st->tint = &g_StudioTintStart;
    Studio_SetPalette(1);
    for (i = 0; i < 50; i++) {
        st->bobRest[i] = 0;
        st->bobWait[i] = 0;
        st->person[i] = 0;
        st->bobDown[i] = 0;
        st->bob[i] = 0;
        st->ring[i] = 0;
        for (j = 0; j < 6; j++) {
            st->body[i].v[j] = 0;
            st->head[i].v[j] = 0;
        }
    }
}

#define CRANE_HEIGHT (g_StageObject->object[42].t[1])

void Studio_StepCrane(void)                                             /* 801DE878 */
{
    StudioState *st = &g_Studio;

    if (st->crane == 0) return;
    switch (st->crane) {
    case 1:
        st->craneRest = CRANE_HEIGHT;
        st->crane = 2;
        break;
    case 2:
        if (CRANE_HEIGHT < st->craneRest + 0x400) CRANE_HEIGHT += 0x10;
        else CRANE_HEIGHT = st->craneRest + 0x400;
        break;
    case 3:
        CRANE_HEIGHT = st->craneRest;
        st->crane = 0;
        break;
    }
}

void Studio_ResetAudience(void)                                         /* 801DE940 */
{
    StudioState *st = &g_Studio;

    st->f14 = 0;
    st->f16 = 0x50;
    st->f18 = 0;
    st->audience = 0;
    st->lamps = 1;
    st->dark = 0;
    st->cones = 0;
}

/*
 * The person stands at the angle seat * (4096 / seats) on a ring, faces the middle, and bobs: the height goes from 0xC00 to
 * 0x1000 (1.0) in steps of 0x80 and back in steps of 0xC0, one step every bobRest frames.
 */
void Studio_DrawAudienceFront(void)                                     /* 801DF470 */
{
    StudioState *st = &g_Studio;
    SVECTOR at, body, head;
    VECTOR scale;
    s32 i, turn;

    body.vx = body.vy = 0;
    head.vx = head.vy = 0;
    scale.vz = scale.vx = 0x1000;
    for (i = 0; i < 50; i++) {
        turn = g_StudioSeat[i] * (0x1000 / g_StudioRingSeats[i]);
        at.vy = g_StudioRingHeight[st->ring[i]];
        at.vz = (g_StudioRingRadius[st->ring[i]] * g_SinTable[turn & 0xFFF]) >> 12;
        at.vx = (g_StudioRingRadius[st->ring[i]] * g_SinTable[(turn & 0xFFF) + 0x400]) >> 12;

        switch (st->body[i].swing.mode) {
        case 0:
            break;
        case 1:
            if (st->body[i].swing.back == 0) {
                st->body[i].swing.angle += st->body[i].swing.step;
                if (st->body[i].swing.angle <= st->body[i].swing.end) {
                    st->body[i].swing.angle = st->body[i].swing.end;
                    st->body[i].swing.back = 1;
                }
            } else {
                st->body[i].swing.angle -= st->body[i].swing.step;
                if (st->body[i].swing.angle >= st->body[i].swing.start) {
                    st->body[i].swing.angle = st->body[i].swing.start;
                    st->body[i].swing.back = 0;
                }
            }
            break;
        default:
            body.vz = -(g_FrameCount << 6);             /* overwritten below: this mode does nothing */
            break;
        }
        switch (st->head[i].swing.mode) {
        case 0:
            break;
        case 1:
            if (st->head[i].swing.back == 0) {
                st->head[i].swing.angle += st->head[i].swing.step;
                if (st->head[i].swing.angle >= st->head[i].swing.end) {
                    st->head[i].swing.angle = st->head[i].swing.end;
                    st->head[i].swing.back = 1;
                }
            } else {
                st->head[i].swing.angle -= st->head[i].swing.step;
                if (st->head[i].swing.angle <= st->head[i].swing.start) {
                    st->head[i].swing.angle = st->head[i].swing.start;
                    st->head[i].swing.back = 0;
                }
            }
            break;
        default:
            head.vz = g_FrameCount << 6;
            break;
        }
        body.vz = st->body[i].swing.angle;
        head.vz = st->head[i].swing.angle;

        if (st->bobWait[i] == 0) {
            st->bobWait[i] = st->bobRest[i];
            if (st->bobDown[i] == 0) {
                st->bob[i] += 0x80;
                if (st->bob[i] >= 0x400) {
                    st->bob[i] = 0x400;
                    st->bobDown[i] = 1;
                }
            } else {
                st->bob[i] -= 0xC0;
                if (st->bob[i] <= 0) {
                    st->bob[i] = 0;
                    st->bobDown[i] = 0;
                }
            }
        } else {
            st->bobWait[i]--;
        }
        scale.vy = st->bob[i] + 0xC00;
        Studio_DrawPerson(st->person[i], &at, &scale, -turn - 0x400, &body, &head);
    }
}

void Studio_SetPalette(s16 row)                                         /* 801E0860 */
{
    SpriteRecord *set = g_StageSprites, *rows = &set[2];
    RECT r;

    r.x = rows->clutX;
    r.y = row + rows->clutY;
    r.w = 16;
    r.h = 1;
    MoveImage(&r, set->clutX, set->clutY + 3);
}

void Stage12_CreditsReset(void)                                          /* 801E0EAC */
{
    g_CreditsTime = 0;
    g_CreditsPhase = 0;
    g_CreditsHold = 0;
}

void Stage12_CreditsUpdate(void)                                         /* 801E0EC8 */
{
    switch (g_CreditsPhase) {
    case 0:                                             /* roll up to PRESENTED BY and the logo */
        g_CreditsTime += g_FrameStep;
        if (g_CreditsTime >= 0x24A0) g_CreditsPhase = 1;
        break;
    case 1:                                             /* stand still for 480 vsyncs */
        g_CreditsHold += g_FrameStep;
        if (g_CreditsHold >= 480) g_CreditsPhase = 2;
        break;
    case 2:                                             /* and out at the top */
        g_CreditsTime += g_FrameStep;
        if (g_CreditsTime >= 0x25CC) g_CreditsPhase = 3;
        break;
    }
    Stage12_DrawCredits(g_CreditLines, 0x44, 240 - g_CreditsTime / 2);
}
