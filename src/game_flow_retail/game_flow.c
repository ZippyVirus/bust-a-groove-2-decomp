#include "common.h"
#include "game_flow.h"

extern HudTimSprite g_HudSprites[];     /* 80055FCC: the HUD TIM records (game_flow_types.h) */
extern LampMeter g_LampMeter __attribute__((aligned(4)));   /* 8009EE80: the centre lamp meter (0xEE bytes) */
/* Lamps and glyphs picked by a run-time index are addressed as pointer + index (col->lit + j), not lit[j]: retail
 * checks none of shown / pending / flyoff_active / the glyph count against the 3- or 8-entry arrays, and with a
 * subscript GCC 12 may assume the index stays in bounds and shorten those loops (the batch A path-forcing run
 * found exactly that for shown/pending > 3). */
extern u8 g_LampMatchPlayers;
extern u8 g_LampMatchLatched;
void *memset(void *p, s32 c, u32 n);
s32 rand(void);

/* 8008F864 (472 B) Retail: reset the lamp meter (0xEE bytes). Practice: only matched/finale = 1, finale_state 0.
 * Otherwise each of the three columns gets 1..3 lamps (rand() % 3 + 1, count and shown); when columns 1 and 2
 * match, column 1 or 2 (rand) moves to its count % 3 + 1. Every shown lamp starts steady (state 6). */
void LampMeter_Init(void)
{
    s32 i, j;
    memset(&g_LampMeter, 0, sizeof(LampMeter));
    g_LampMatchPlayers = 0;
    g_LampMatchLatched = 0;
    if (g_GameType == 3) {
        g_LampMeter.matched = 1;
        g_LampMeter.finale = 1;
        g_LampMeter.finale_state = 0;
        return;
    }
    for (i = 0; i < 3; i++)
        g_LampMeter.col[i].count = g_LampMeter.col[i].shown = rand() % 3 + 1;
    g_LampMeter.finale_state = 1;
    g_LampMeter.event[0] = g_LampMeter.event[1] = 0;
    g_LampMeter.match_by[0] = g_LampMeter.match_by[1] = 0;
    g_LampMeter.matched = 0;
    g_LampMeter.finale = 0;
    g_LampMeter.pulse_count = 0;
    g_LampMeter.pulse_limit = 5;
    if (g_LampMeter.col[1].count == g_LampMeter.col[2].count) {
        i = rand() % 2 + 1;
        g_LampMeter.col[i].count = g_LampMeter.col[i].shown = g_LampMeter.col[i].count % 3 + 1;
    }
    for (i = 0; i < 3; i++) {
        MeterColumn *col = &g_LampMeter.col[i];
        col->pending = 0;
        col->flyoff_active = 0;
        for (j = 0; j < col->shown; j++)
            col->lit[j].state = 6;
    }
}

/* 8008F6C0: the overlay id word. Every mode overlay starts with its id (Title 8, Stage Play 7, Select 6, Dance View 5,
 * Game Flow 4); it must stay the first word of the image (first object in this file's .rodata). */
const s32 GameFlow_OverlayId __attribute__((section(".overlay_id"))) = 4;

extern u8 LampFinaleDelay[6][3]; /* 8009E928: fly-out delays, [table * 3 + column][lamp], two tables */
extern s16 g_SinTable[];             /* 4096 entries, 4096 = 1.0 */
void PolyFT4_DrawRotScaledCentered(s32 r, s32 g, s32 b, s32 x, s32 y, s32 u, s32 v, s32 clut, s32 w, s32 h,
                                   s32 tpage, s32 scale, s32 angle, u32 *ot);

extern u8 LampFlyoffDir[];          /* 8009E920: [2][3] spin directions (1 / 0xFF; 2 pad bytes follow), read as
                                     * [r * 3 + j] with j unchecked (flyoff_active may exceed 1) */

/* 8008FA3C (2940 B) Retail: the per-frame lamp-meter handler. A column chosen by a side's event (event[side] =
 * 6 + column) rotates its count (1..3) and lights one more lamp (shown + 1, the new lamp's state 3); a column
 * already showing three lamps instead queues a relight (pending) and launches its three fly-off lamps
 * (flyoff_active, flyoff[] state 1). The second side's event on the same column as the first lights its lamp
 * in state 1 and launches nothing. After any event: when all three counts match, the match is on (matched) with
 * the sides whose event it was (match_by = event / 6); both events clear. Then per column: the fly-off lamps spin
 * out (states 1-3; the first one also empties the lit lamps, refilling as many as were pending with states
 * 3, 1, -1...) and stop after three finish (state 4); the lit lamps flash in (1-2), pulse (3-4: scale 2 - 2 cos,
 * 5: 2 - sin), the third lamp ending its pulse with a relight pending relaunches the fly-offs, and steady lamps
 * (6) are counted. With the match on, the finale handler is selected (finale) once every column's steady count
 * equals its count. Retail quirks kept: state 1 of a fly-off clears field_0x00 (not its timer), and fly-off
 * state 3 spins by dir * frame step^2 * 32. */
/* NONMATCHING: 24 bytes too short. Expression order in fly-off states 2 and 3. */
void LampMeter_Update(void)
{
    u8 u0 = g_HudSprites[0].u + 0xF0, v0 = g_HudSprites[0].v + 0xF8;
    u8 steady[3];
    MeterColumn *col;
    MeterLamp *lamp;
    s32 l, j, r;
    if (g_LampMeter.event[0] >= 6) {
        l = g_LampMeter.event[0] - 6;
        col = &g_LampMeter.col[l];
        col->count = col->count % 3 + 1;
        if (col->shown == 3) {
            col->pending++;
            col->flyoff_active = 1;
            col->flyoff[0].state = col->flyoff[1].state = col->flyoff[2].state = 1;
        } else {
            col->shown++;
            lamp = &col->lit[col->shown - 1];
            lamp->state = 3;                              /* the lamp just shown */
        }
    }
    if (g_LampMeter.event[1] >= 6) {
        l = g_LampMeter.event[1] - 6;
        col = &g_LampMeter.col[l];
        col->count = col->count % 3 + 1;
        if (col->shown == 3) {
            col->pending++;
            if (g_LampMeter.event[0] != g_LampMeter.event[1]) {
                col->flyoff_active = 1;
                col->flyoff[0].state = col->flyoff[1].state = col->flyoff[2].state = 1;
            }
        } else {
            col->shown++;
            lamp = &col->lit[col->shown - 1];
            lamp->state = 3;
            if (g_LampMeter.event[0] == g_LampMeter.event[1])
                lamp->state = 1;
        }
    }
    if ((g_LampMeter.event[0] | g_LampMeter.event[1]) != 0) {
        if (g_LampMeter.col[0].count == g_LampMeter.col[1].count && g_LampMeter.col[0].count == g_LampMeter.col[2].count) {
            g_LampMeter.matched = 1;
            g_LampMeter.match_by[0] = g_LampMeter.event[0] / 6;
            g_LampMeter.match_by[1] = g_LampMeter.event[1] / 6;
        }
        g_LampMeter.event[0] = 0;
        g_LampMeter.event[1] = 0;
    }
    for (l = 0; l < 3; l++) {
        u8 finished = 0;
        col = &g_LampMeter.col[l];
        for (j = 0, r = rand() & 1; j < col->flyoff_active * 3; j++) {
            s16 x = l * 16 + 0xEF;
            s16 y = 219 - j * 7;
            u16 clut;
            s16 m1;
            lamp = &col->flyoff[j];
            clut = g_HudSprites[1].clut + ((l + 1) << 6);
            switch (lamp->state) {
            case 0:
                break;
            case 1:
                lamp->field_0x00 = 0;
                lamp->angle = 0;
                lamp->duration = 8;
                lamp->dir = LampFlyoffDir[j + r * 3];
                lamp->state++;
                if (col->pending != 0) {
                    col->shown = 0;
                    col->lit[0].state = col->lit[1].state = col->lit[2].state = 0;
                    do {
                        col->lit[col->shown].state = 3 - col->shown * 2;
                        col->pending--;
                        col->shown++;
                    } while (col->pending != 0);
                }
                /* fall through */
            case 2:
                m1 = (j + 1) * (s16)(lamp->dir * 8);
                lamp->angle = (lamp->angle + lamp->dir * (g_FrameStep * 32)) & 0xFFF;
                x += (m1 * lamp->timer) / lamp->duration;
                y -= (lamp->timer * 16) / lamp->duration;
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                              0x1000, lamp->angle, g_OrderingTableTop);
                lamp->timer += g_FrameStep;
                if (lamp->timer >= lamp->duration) {
                    lamp->timer = 0;
                    lamp->duration = 0x18;
                    lamp->state++;
                }
                break;
            case 3:
                lamp->angle = (lamp->angle + lamp->dir * (g_FrameStep * 32) * g_FrameStep) & 0xFFF;
                m1 = (j + 1) * (s16)(lamp->dir * 8);
                x += m1;
                y += (lamp->timer * 83) / lamp->duration;
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x + (m1 * lamp->timer) / lamp->duration, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                              0x1000, lamp->angle, g_OrderingTableTop);
                lamp->timer += g_FrameStep;
                if (lamp->timer >= lamp->duration) {
                    lamp->timer = 0;
                    lamp->duration = 0;
                    lamp->state++;
                }
                break;
            case 4:
                finished++;
                if (finished >= 3)
                    col->flyoff_active = 0;
                break;
            }
        }
        steady[l] = 0;
        for (j = 0; j < col->shown; j++) {
            s16 x, y;
            u16 clut;
            lamp = &col->lit[j];
            x = l * 16 + 0xEF;
            y = 219 - j * 7;
            clut = g_HudSprites[1].clut + ((l + 1) << 6);
            switch (lamp->state) {
            case 0:
                break;
            case 1:
                lamp->timer = 0;
                lamp->duration = 6;
                lamp->state++;
                /* fall through */
            case 2:
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                              0x1000, 0, g_OrderingTableTop);
                lamp->timer += g_FrameStep;
                if (lamp->timer >= lamp->duration)
                    lamp->state++;
                break;
            case 3:
                lamp->timer = 0;
                lamp->duration = 0x10;
                lamp->scale = 0;
                lamp->angle = 0;
                lamp->state++;
                /* fall through */
            case 4:
                lamp->scale = 0x2000 - g_SinTable[(((lamp->timer << 10) / lamp->duration) & 0xFFF) + 0x400] * 2;
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                              lamp->scale, 0, g_OrderingTableTop);
                lamp->timer += g_FrameStep;
                if (lamp->timer >= lamp->duration) {
                    lamp->scale = 0x2000;
                    lamp->timer = 0;
                    lamp->duration = 0x10;
                    lamp->state++;
                }
                break;
            case 5:
                lamp->scale = 0x2000 - g_SinTable[((lamp->timer << 10) / lamp->duration) & 0xFFF];
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                              lamp->scale, 0, g_OrderingTableTop);
                lamp->timer += g_FrameStep;
                if (lamp->timer >= lamp->duration) {
                    lamp->scale = 0x1000;
                    lamp->state++;
                    if (j == 2 && col->pending != 0) {
                        col->shown = 0;
                        col->flyoff_active = 1;
                        col->flyoff[0].state = col->flyoff[1].state = col->flyoff[2].state = 1;
                    }
                }
                break;
            case 6:
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                              0x1000, 0, g_OrderingTableTop);
                steady[l]++;
                break;
            }
        }
    }
    if (g_LampMeter.matched == 1) {
        l = g_LampMeter.col[0].count + g_LampMeter.col[1].count + g_LampMeter.col[2].count;
        j = steady[0] + steady[1] + steady[2];
        if (l == j)
            g_LampMeter.finale = 1;
    }
}

/* 800905B8 (2288 B) Retail: lamp-meter handler of the 1P lamp-match finale (finale_state). 1: the top lamp of
 * column 0 starts a 32-tick pulse, the match players (match_by[0] + 2 * match_by[1]) are latched. 2: all three
 * columns draw their lamps (column i at x 0xEF + 16 i, lamp j at y 219 - 7 j; the top one pulses with 1 + sin)
 * until the pulse has run pulse_limit times (then once per round); with no players (-1) on to 3. 3: every lamp of
 * every column gets a fly-out delay (LampFinaleDelay, a random one of two tables), a random spin direction and
 * state 1. 4: lamps wait their delay x 8, fly up and out (2), drop away (3), then count as done (4); a column with
 * all its lamps done stops (flyoff_active), and when all three have stopped the finale ends (state 0). Retail
 * quirks kept: every column uses column 0's lamp count, and the spin step is (dir as unsigned) * frame step * 32. */
/* NONMATCHING: 16 bytes too short. State 1 keeps the column pointer in s3 (retail s7), and x and
 * clut swap s3/s4; the two flying states follow from that. */
void LampMeter_UpdateMatchFinale(void)
{
    u8 u0 = g_HudSprites[0].u + 0xF0, v0 = g_HudSprites[0].v + 0xF8;
    s32 i, j, n;
    MeterLamp *lamp;
    MeterColumn *col;
    switch (g_LampMeter.finale_state) {
    case 0:
        break;
    case 1: {
        u8 k;
        k = g_LampMeter.col[0].count - 1;
        col = &g_LampMeter.col[0];
        lamp = &col->lit[k];
        lamp->timer = 0;
        lamp->duration = 0x20;
        g_LampMeter.pulse_count = 0;
        g_LampMatchLatched = g_LampMatchPlayers = g_LampMeter.match_by[0] + g_LampMeter.match_by[1] * 2;
        g_LampMeter.finale_state++;
    }
        /* fall through */
    case 2: {
        s16 scale;
        u8 k;
        MeterColumn *c = &g_LampMeter.col[0];
        k = c->count - 1;
        lamp = &c->lit[k];
        scale = g_SinTable[((lamp->timer << 11) / lamp->duration) & 0xFFF] + 0x1000;
        for (i = 0; i < 3; i++) {
            s16 x = i * 16 + 0xEF;
            u16 clut = g_HudSprites[1].clut + ((i + 1) << 6);
            s16 y = 219 - k * 7;
            PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6, g_HudSprites[0].tpage,
                                          scale, 0, g_OrderingTableTop);
            for (j = 0; j < k; j++) {
                y = 219 - j * 7;
                PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6,
                                              g_HudSprites[0].tpage, 0x1000, 0, g_OrderingTableTop);
            }
            lamp->timer += g_FrameStep;
            if (lamp->timer >= lamp->duration) {
                lamp->timer = 0;
                lamp->duration = 0x20;
                g_LampMeter.pulse_count++;
                if (g_LampMeter.pulse_count >= g_LampMeter.pulse_limit) {
                    g_LampMeter.pulse_count = 0;
                    g_LampMeter.pulse_limit = 1;
                    if ((s8)g_LampMatchPlayers == -1)
                        g_LampMeter.finale_state++;
                }
            }
        }
        break;
    }
    case 3: {
        s32 r = rand() & 1;
        for (i = 0; i < 3; i++) {
            col = &g_LampMeter.col[i];
            col->flyoff_active = 1;
            n = 0;
            for (j = g_LampMeter.col[0].count - 1; j >= 0; j--) {
                lamp = &col->lit[j];
                lamp->duration = LampFinaleDelay[r * 3 + i][n++];
                lamp->timer = 0;
                lamp->dir = 1 - (rand() & 1) * 2;
                lamp->scale = 0x1000;
                lamp->state = 1;
            }
        }
        g_LampMeter.finale_state++;
    }
        /* fall through */
    case 4:
        for (i = 0; i < 3; i++) {
            u8 done = 0;
            col = &g_LampMeter.col[i];
            for (j = 0; j < g_LampMeter.col[0].count; j++) {
                s16 x = i * 16 + 0xEF;
                s16 y = 219 - j * 7;
                u16 clut;
                s16 m;
                lamp = &col->lit[j];
                clut = g_HudSprites[1].clut + ((i + 1) << 6);
                switch (lamp->state) {
                case 0:
                    break;
                case 1:
                    PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6,
                                                  g_HudSprites[0].tpage, 0x1000, 0, g_OrderingTableTop);
                    lamp->timer += g_FrameStep;
                    if (lamp->timer >= lamp->duration * 8) {
                        lamp->timer = 0;
                        lamp->duration = 0x18;
                        lamp->state++;
                    }
                    break;
                case 2:
                    m = (j + 1) * (s16)(lamp->dir << 4);
                    lamp->angle = (lamp->angle + lamp->dir * (g_FrameStep << 5)) & 0xFFF;
                    x += (m * lamp->timer) / lamp->duration;
                    y -= (lamp->timer << 5) / lamp->duration;
                    PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6,
                                                  g_HudSprites[0].tpage, 0x1000, lamp->angle, g_OrderingTableTop);
                    lamp->timer += g_FrameStep;
                    if (lamp->timer >= lamp->duration) {
                        lamp->timer = 0;
                        lamp->duration = 0x24;
                        lamp->state++;
                    }
                    break;
                case 3:
                    m = (j + 1) * (s16)(lamp->dir << 4);
                    lamp->angle = (lamp->angle + lamp->dir * (g_FrameStep << 5)) & 0xFFF;
                    x += m;
                    x += (m * lamp->timer) / lamp->duration;
                    y += (lamp->timer * 83) / lamp->duration;
                    PolyFT4_DrawRotScaledCentered(0x80, 0x80, 0x80, x, y, u0, v0, clut, 0xF, 6,
                                                  g_HudSprites[0].tpage, 0x1000, lamp->angle, g_OrderingTableTop);
                    lamp->timer += g_FrameStep;
                    if (lamp->timer >= lamp->duration) {
                        lamp->timer = 0;
                        lamp->duration = 0;
                        lamp->state++;
                    }
                    break;
                case 4:
                    done++;
                    if (done >= g_LampMeter.col[0].count)
                        col->flyoff_active = 0;
                    break;
                }
            }
        }
        if ((g_LampMeter.col[0].flyoff_active | g_LampMeter.col[1].flyoff_active | g_LampMeter.col[2].flyoff_active) == 0)
            g_LampMeter.finale_state = 0;
        break;
    }
}

/* 80090EA8 (640 B) Retail: a POLY_FT4 of w x h texels centred on (cx, cy), rotated by angle (4096 = full
 * turn, g_SinTable) and scaled by scale/2^24 per corner offset (32-bit products, sra 24); UV extent w / h
 * (no -1), linked at *ot. The half sizes are (s16)w >> 1 and (s16)h >> 1. Retail fills the packet after
 * SetPolyFT4, which only writes the length and code bytes (+3, +7); the fields are stored first here. */
extern s16 g_SinTable[];
void SetPolyFT4(POLY_FT4 *p);
void PolyFT4_DrawRotScaledCentered(s32 r_arg, s32 g_arg, s32 b_arg, s32 cx_arg, s32 cy_arg, s32 u_arg, s32 v_arg,
                                   s32 clut_arg, s32 w_arg, s32 h_arg, s32 tpage_arg, s32 scale, s32 angle_arg,
                                   u32 *ot)
{
    /* stack arguments are words; the routine reads them at the retail widths (lh / lbu / lhu) */
    u8 r = r_arg, g = g_arg, b = b_arg;
    s16 cx = cx_arg, cy = cy_arg;
    u8 u = u_arg, v = v_arg;
    s16 w = w_arg, h = h_arg;
    u16 clut = clut_arg, tpage = tpage_arg;
    s16 angle = angle_arg;
    POLY_FT4 *p;
    u8 *next;
    s32 hw = w >> 1, hh = h >> 1;
    s32 c = g_SinTable[(angle & 0xFFF) + 0x400];
    s32 s = g_SinTable[angle & 0xFFF];
    s32 ax = ((c * hw - s * hh) * scale) >> 24;
    s32 ay = ((s * hw + c * hh) * scale) >> 24;
    s32 bx = ((c * -hw - s * hh) * scale) >> 24;
    s32 by = ((s * -hw + c * hh) * scale) >> 24;
    next = g_PrimNext;
    p = (POLY_FT4 *)next;
    next += sizeof(POLY_FT4);
    g_PrimNext = next;
    SetPolyFT4(p);
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + w;
    p->v2 = p->v3 = v + h;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = cx - ax;
    p->y0 = cy - ay;
    p->x1 = cx - bx;
    p->y1 = cy - by;
    p->x2 = cx + bx;
    p->y2 = cy + by;
    p->x3 = cx + ax;
    p->y3 = cy + ay;
    GF_ADD_PRIM(ot, p);
}

/* 80091128 (196 B) Retail: clear both pop-up slots of a side and their eight glyphs; each glyph's spin becomes
 * a copy of its rotation (vx/vy/vz just zeroed, pad kept). */
void HudPopup_ResetSide(HudPopupSide *side)
{
    s32 s, k;
    side->last_streak = 0;
    side->last_miss = 0;
    for (s = 0; s < 2; s++) {
        HudPopup *p = &side->popup[s];
        p->timer = 0;
        p->duration = 0;
        p->state = 0;
        p->type = 0;
        p->miss = 0;
        p->text_timer = 0;
        p->text_duration = 0;
        p->text_x = 0;
        p->text_y = 0;
        p->jitter_tick = 0;
        for (k = 0; k < 8; k++) {
            PopupGlyph *g = &p->glyph[k];
            g->x = 0;
            g->y = 0;
            g->home_x = 0;
            g->home_y = 0;
            g->timer = 0;
            g->duration = 0;
            g->state = 0;
            g->rot.vx = 0;
            g->rot.vy = 0;
            g->rot.vz = 0;
            g->spin = g->rot;
        }
    }
}

/* 800911EC (844 B) Retail: per-frame pop-ups of one side. On a judged beat a pop-up spawns for a streak
 * level >= 3, or for a miss (+0x29) without the +0x2E flag, when the level changed or a miss is new; then
 * each of the side's two slots runs its state (jump table 8008F72C): 1 lays the word out centred in the
 * side's half (StartMissText first for a miss; a miss without a word, type < 0, skips the layout),
 * 2 draws the miss text and the word while their timers run, 3 starts the fly-out to the lamp meter,
 * 4 updates it (the done code goes to g_LampMeter.event[side]). */
extern HudPopupSide g_HudPopups[2];  /* 8009EF70 */
extern s16 PopupWordWidth[];
extern PopupGlyphDef *PopupGlyphTables[];
extern u8 PopupGlyphCount[];
void HudPopup_Spawn(HudPopup *popup, s32 kind_arg, s32 side_arg);
void HudPopup_StartMissText(HudPopup *popup, s16 x, s16 y);
/* No type-based alias analysis for LayoutGlyphs: retail re-reads the word type after each glyph's stores, and a
 * count above 8 makes glyph[8] overwrite the header (rot.vz = state/type). With strict aliasing GCC 12 proves a
 * PopupGlyph store cannot reach HudPopup.type and hoists the read out of the loop (path forcing, count > 8). */
void HudPopup_LayoutGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p, s32 x_arg, s16 y)
    __attribute__((optimize("no-strict-aliasing")));
void HudPopup_DrawMissText(HudPopup *p);
void HudPopup_DrawGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p);
void HudPopup_InitGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p);
/* -O1 for this routine only: at -O2 GCC 12 hoists constants and spills into a 0x50-byte frame (and the
 * home slot of a0), which moves the stack addresses HudPopup_DrawSpinningGlyph passes to the executable's
 * GTE calls; -O1 gives the retail 0x48-byte frame with only the a3 home slot written, as retail does. */
void HudPopup_UpdateGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p, u8 *done) __attribute__((optimize("O1")));
/* Loop-invariant motion and GCSE off for this routine: at plain -O2 GCC 12 keeps the table addresses in
 * callee-saved registers, which grows the frame (and moves the stack addresses the fly-out passes down to the
 * executable's GTE calls). Measured 2026-11-26: retail 0x30; the byte-offset C before the typing pass 0x40; this
 * typed C 0x38 (one callee-saved register more than retail: the side byte is kept twice). */
void HudPopup_UpdateSide(s32 side_arg, s32 level_arg) __attribute__((optimize("no-move-loop-invariants", "no-gcse")));
void HudPopup_UpdateSide(s32 side_arg, s32 level_arg)
{
    u8 side = side_arg, level = level_arg;
    HudPopupSide *s = g_HudPopups + side;
    u8 miss;
    s32 k;
    if (g_JudgeTick != 0 && (level >= 3 || ((g_MatchSide + side)->miss != 0 && (g_MatchSide + side)->hit_flag_b == 0)) &&
        (s->last_streak != level || (s->last_miss == 0 && (g_MatchSide + side)->miss != 0)))
        HudPopup_Spawn(s->popup, level, side);
    miss = (g_MatchSide + side)->miss;
    s->last_streak = level;
    s->last_miss = miss;
    for (k = 0; k < 2; k++) {
        HudPopup *p = &s->popup[k];
        switch (p->state) {
        case 0:
            break;
        case 1: {
            s32 x = (side << 8) + (0x100 - PopupWordWidth[p->type]) / 2;
            if (p->miss != 0) {
                HudPopup_StartMissText(p, side * 0x112 + 0x64, 0xB4);
                if (p->miss != 0 && p->type < 0)
                    goto started;
            }
            HudPopup_LayoutGlyphs(PopupGlyphTables[p->type], PopupGlyphCount[p->type], p, (s16)x, 0xA6);
        started:
            p->state++;
        }
            /* fall through */
        case 2:
            if (p->text_duration > 0)
                HudPopup_DrawMissText(p);
            if (p->duration > 0)
                HudPopup_DrawGlyphs(PopupGlyphTables[p->type], PopupGlyphCount[p->type], p);
            break;
        case 3:
            HudPopup_InitGlyphs(PopupGlyphTables[p->type], PopupGlyphCount[p->type], p);
            p->state++;
            /* fall through */
        case 4:
            HudPopup_UpdateGlyphs(PopupGlyphTables[p->type], PopupGlyphCount[p->type], p,
                                  &g_LampMeter.event[side]);
            break;
        }
    }
}

/* 80091538 (112 B) Retail: take the first free of the side's two pop-up slots. The kind and side registers are
 * narrowed here (andi 0xFF), as the retail entry does. */
void HudPopup_Spawn(HudPopup *popup, s32 kind_arg, s32 side_arg)
{
    u8 kind = kind_arg, side = side_arg;
    s32 i;
    for (i = 0; i < 2; i++, popup++) {
        if (popup->state == 0) {
            popup->state = 1;
            popup->type = kind - 3;
            popup->miss = g_MatchSide[side].miss;
            popup->jitter_tick = 0;
            return;
        }
    }
}

/* 800915A8 (52 B) Retail: start a pop-up's miss text at (x, y); its lifetime is 3/4 of a bar
 * (signed division, rounds toward zero as the retail bgez/+3/sra does). */
void HudPopup_StartMissText(HudPopup *popup, s16 x, s16 y)
{
    s32 bar = g_BarFrames;
    popup->text_x = x;
    popup->text_y = y;
    popup->duration = 0;
    popup->text_timer = 0;
    popup->text_duration = (bar * 3) / 4;
}

/* 800915DC (284 B) Retail: lay out the pop-up word's glyphs around x: glyph i's home x = x + advance + w/2 +
 * spacing[type][i] - spacingSum[type]/2 (floor), home y = y; rotation, timer and duration cleared, scale 1.0;
 * the word then shows for one bar (timer 0, duration = bar). The type, the spacing and the width are read again
 * after the position stores, as retail does. Register arguments are taken as words and narrowed here, as the
 * retail entry does (andi / sll+sra). */
extern u8 *PopupSpacing[];           /* per word type: extra spacing per glyph, signed (cast where read) */
extern s8 PopupSpacingSum[];
void HudPopup_LayoutGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p, s32 x_arg, s16 y)
{
    u8 count = count_arg;
    s16 x = x_arg;
    s16 advance = 0;
    s32 i;
    for (i = 0; i < count; i++) {
        PopupGlyph *g = &p->glyph[i];
        g->x = g->home_x = (def[i].w >> 1) + (x + advance) + ((-PopupSpacingSum[p->type]) >> 1) + (s8)PopupSpacing[p->type][i];
        g->y = g->home_y = y;
        advance += def[i].w + (s8)PopupSpacing[p->type][i];
        g->rot.vx = 0;
        g->rot.vy = 0;
        g->rot.vz = 0;
        g->scale = 0x1000;
        g->timer = 0;
        g->duration = 0;
    }
    p->timer = 0;
    p->duration = g_BarFrames;
}

/* 800916F8 (184 B) Retail: draw the miss text of the current text set at the pop-up's position, age it
 * by the frame step; at its lifetime the timer resets, and a negative type frees the slot. */
void HudPopup_DrawMissText(HudPopup *p)
{
    Font_DrawText(0x80, 0x80, 0x80, p->text_x, p->text_y, 0xD, 0, 2,
                  (const char *)g_ChallengerTextSets[g_TextSetIndex][0]);
    p->text_timer += g_FrameStep;
    if (p->text_timer >= p->text_duration) {
        s8 kind = p->type;
        p->text_timer = 0;
        p->text_duration = 0;
        if (kind < 0)
            p->state = 0;
    }
}

void SetSprt(SPRT *p);

/* 800917B0 (292 B) Retail: draw the word's glyphs (jitter tick advanced by the frame step, reset past 2);
 * after its display time (timer reaches duration) the timers clear and the state becomes
 * PopupNextState[type] (3 = fly to the lamp meter) unless the meter already matched (g_LampMeter.matched). */
extern u8 PopupNextState[];
void HudPopup_DrawGlyph(PopupGlyphDef *def, s32 type_arg, PopupGlyph *g, s32 miss_arg, s16 jitter, u8 index);
void HudPopup_DrawGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p)
{
    u8 count = count_arg;
    s32 i;
    p->jitter_tick = (u16)p->jitter_tick + (u16)g_FrameStep;
    for (i = 0; i < count; i++)
        HudPopup_DrawGlyph(def + i, (u8)p->type, p->glyph + i, p->miss, p->jitter_tick, i);
    if (p->jitter_tick >= 3)
        p->jitter_tick = 0;
    p->timer = (u16)p->timer + (u16)g_FrameStep;
    if (p->timer >= p->duration) {
        u8 next = PopupNextState[p->type];
        u8 open = g_LampMeter.matched ^ 1;
        p->timer = 0;
        p->duration = 0;
        p->state = next * open;
    }
}

/* 800918D4 (292 B) Retail: one pop-up glyph. When the jitter tick passed 2 the glyph is re-jittered through
 * PopupJitterFns[g_PauseFlag] (8009EA9C: HudPopup_JitterGlyph, or HudPopup_JitterNone while paused); then
 * drawn from HUD sheet 2 at its position and scale, in its CLUT row or row 5 for a missed word. */
extern void (*PopupJitterFns[])(PopupGlyph *g, s32 type, s32 index);
extern u8 g_PauseFlag;
void PolyFT4_DrawScaledCenteredY85(s32 r, s32 g, s32 b, s32 cx, s32 cy, s32 u, s32 v, s32 clut, s32 w, s32 h,
                                   s32 tpage, s32 scale, s32 semi, u32 *ot);
void HudPopup_DrawGlyph(PopupGlyphDef *def, s32 type_arg, PopupGlyph *g, s32 miss_arg, s16 jitter, u8 index)
{
    u8 type = type_arg, miss = miss_arg;
    u8 u, v;
    u16 tpage, clut;
    s16 scale;
    if (jitter >= 3)
        PopupJitterFns[g_PauseFlag](g, type, index);
    u = g_HudSprites[2].u + def->u;
    v = g_HudSprites[2].v + def->v;
    tpage = g_HudSprites[2].tpage;
    if (miss == 0) {
        scale = g->scale;
clut = g_HudSprites[2].clut + ((u16)def->clut_row << 6);
        
    } else {
        scale = g->scale;
clut = g_HudSprites[2].clut + 0x140;
        
    }
    PolyFT4_DrawScaledCenteredY85(0x80, 0x80, 0x80, g->x, g->y, u, v, clut, def->w, def->h, tpage, scale, 0, g_OrderingTableTop);
}

/* 800919F8 (520 B) Retail: a POLY_FT4 of w x h texels centred on (cx, cy), scaled by scale/4096 (the height
 * additionally by 85/100, signed division), UV extent w-1 / h-1, linked at *ot. semi != 0 makes it
 * semi-transparent with blend mode semi-1 in the tpage. Retail fills the packet after SetPolyFT4 /
 * SetSemiTrans; those only write the length and code bytes (+3, +7), so the fields are stored first here
 * (fewer values live across the calls), with the same final packet. */
void SetPolyFT4(POLY_FT4 *p);
void SetSemiTrans(void *p, s32 abe);
/* NONMATCHING: 12 bytes too long. Retail reads ot from the stack at the end; this build keeps it in
 * a saved register and spills g and b instead. */
void PolyFT4_DrawScaledCenteredY85(s32 r_arg, s32 g_arg, s32 b_arg, s32 cx_arg, s32 cy_arg, s32 u_arg, s32 v_arg,
                                   s32 clut_arg, s32 w_arg, s32 h_arg, s32 tpage_arg, s32 scale, s32 semi, u32 *ot)
{
    /* stack arguments are words; the routine reads them at the retail widths (lh / lbu / lhu) */
    u8 r = r_arg, g = g_arg, b = b_arg;
    s16 cx = cx_arg, cy = cy_arg;
    u8 u = u_arg, v = v_arg;
    u16 clut = clut_arg;
    s16 w = w_arg, h = h_arg;
    u16 tpage = tpage_arg;
    POLY_FT4 *p;
    s32 x0, x1, y0, y1;
    s32 sw, sh;
    p = (POLY_FT4 *)g_PrimNext;
    g_PrimNext = (u8 *)(p + 1);
    sw = (scale * w) >> 12;
    sh = ((scale * h) * 85 / 100) >> 12;
    x0 = cx - sw / 2;
    y0 = cy - sh / 2;
    x1 = x0 + sw;
    y1 = y0 + sh;
    SetPolyFT4(p);
    if (semi != 0) {
        SetSemiTrans(p, 1);
        tpage |= (semi - 1) << 5;
    }
    p->r0 = r;
    p->g0 = g;
    p->b0 = b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + w - 1;
    p->v2 = p->v3 = v + h - 1;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y0;
    p->x2 = x0;
    p->y2 = y1;
    p->x3 = x1;
    p->y3 = y1;
    GF_ADD_PRIM(ot, p);
}

/* 80091C00 (824 B) Retail: entry 0 of PopupJitterFns: re-randomise a still glyph by word type (rand order as
 * below; signed remainders): 0-2 bob y by -1..0, 3 shakes x/y by -1..1 with scale 0.875..1.11 * 115/100,
 * 4-5 shake x/y by -2..2; the first glyph (index 0) of types 0-2 and 5 gets its own larger scale range, the
 * others (and type 4) 0.875..1.11. Types >= 6 are left alone. Pinned: its address is a data word. */
s32 rand(void);
void HudPopup_JitterGlyph(PopupGlyph *g, s32 type_arg, s32 index_arg)
{
    u8 type = type_arg, index = index_arg;
    switch (type) {
    case 0:
    case 1:
        g->y = g->home_y + (rand() % 2 - 1);
        if (index == 0)
            g->scale = (rand() % 16) * 0x70 + 0xE80;
        else
            g->scale = (rand() % 16) * 64 + 0xE00;
        break;
    case 2:
        g->y = g->home_y + (rand() % 2 - 1);
        if (index == 0)
            g->scale = (rand() % 16) * 0x60 + 0xE00;
        else
            g->scale = (rand() % 16) * 64 + 0xE00;
        break;
    case 3:
        g->x = g->home_x + (rand() % 3 - 1);
        g->y = g->home_y + (rand() % 3 - 1);
        g->scale = ((rand() % 16) * 64 + 0xE00) * 115 / 100;
        break;
    case 4:
        g->x = g->home_x + (rand() % 5 - 2);
        g->y = g->home_y + (rand() % 5 - 2);
        g->scale = (rand() % 16) * 64 + 0xE00;
        break;
    case 5:
        g->x = g->home_x + (rand() % 5 - 2);
        g->y = g->home_y + (rand() % 5 - 2);
        if (index == 0)
            g->scale = (rand() % 16) * 0x60 + 0xF00;
        else
            g->scale = (rand() % 16) * 64 + 0xE00;
        break;
    }
}

void HudPopup_JitterNone(void) {
}

/* 80091F40 (344 B) Retail: start the fly-out of words 3..5: step time 16; each glyph back at home, rotation
 * cleared, random spins 64..127 (x, y, z in rand order), scale 1.0, timer 0, and its delay from
 * HudWord_LetterDelays[type][i]; a zero delay starts at state 1 at once with the word's display timer as
 * duration. The defs argument is not read. */
extern u8 *HudWord_LetterDelays[];
s32 rand(void);
void HudPopup_InitGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p)
{
    u8 count = count_arg;
    s32 i;
    p->duration = 0x10;
    for (i = 0; i < count; i++) {
        PopupGlyph *g = &p->glyph[i];
        u16 hx = g->home_x, hy = g->home_y;
        u8 delay;
        g->rot.vx = 0;
        g->rot.vy = 0;
        g->rot.vz = 0;
        g->x = hx;
        g->y = hy;
        g->spin.vx = rand() % 64 + 64;
        g->spin.vy = rand() % 64 + 64;
        g->spin.vz = rand() % 64 + 64;
        g->scale = 0x1000;
        g->timer = 0;
        delay = HudWord_LetterDelays[p->type][i];
        g->duration = delay;
        if (delay != 0) {
            g->state = 0;
        } else {
            u16 hold = p->timer;
            g->timer = 0;
            g->state = 1;
            g->duration = hold;
        }
    }
}

/* 80092098 (1164 B) Retail: the fly-out of words 3..5 to the lamp meter. Target per glyph: column x
 * ((type-3)*16 | 7) + 0xE8, y 3 px above the column's next lamp (count % 3 + 1 rows of 7 from
 * g_LampMeter.col[type-3].count; retail addresses it as 8009ED9C + type*0x4C + 0x48); d = half the distance
 * (16-bit). State 0 waits drawn still (with jitter); 1 swings to home + d over a quarter sine while growing to
 * 2.5x; 2 flies on to home + 2d while shrinking to 0; 3 counts finished glyphs: when all are, the done code
 * (*done = g_LampMeter.event[side]) becomes (type + 3) * (meter not matched), i.e. event 6..8 = column type-3,
 * and the word slot is freed. Spins advance by spin * frame step. */
void HudPopup_DrawSpinningGlyph(PopupGlyph *glyph, PopupGlyphDef *def, u32 *ot, s32 alt_arg);
/* NONMATCHING: 4 bytes too short. Register choice in the glyph loop. */
void HudPopup_UpdateGlyphs(PopupGlyphDef *def, s32 count_arg, HudPopup *p, u8 *done)
{
    u8 count = count_arg;
    s16 finished = 0;
    s32 i;
    p->jitter_tick += g_FrameStep;
    for (i = 0; i < count; i++) {
        PopupGlyph *g = &p->glyph[i];
        s16 a;
        s8 type = p->type;
        u8 row = g_LampMeter.col[type - 3].count % 3;
        s16 hx = g->home_x, hy = g->home_y;
        u32 tx = ((type - 3) << 4) | 7;
        u32 ty = (row + 1) * 7 + 3;
        
        s32 cy = 0xDB - hy;
        s16 dx = (tx - (hx - 0xE8)) >> 1;
        s16 dy = (cy - ty) >> 1;
        switch (g->state) {
        case 0:
            HudPopup_DrawGlyph(&def[i], (u8)p->type, g, p->miss, p->jitter_tick, i);
            g->timer += g_FrameStep;
            if (g->timer >= g->duration) {
                g->duration = p->duration;
                g->timer = 0;
                g->state++;
            }
            break;
        case 1:
            g->x = (hx * 0x1000 + g_SinTable[(g->timer << 6) & 0xFC0] * dx) >> 12;
            g->y = (hy * 0x1000 + g_SinTable[(g->timer << 6) & 0xFC0] * dy) >> 12;
            g->scale = ((g_SinTable[(g->timer << 6) & 0xFC0] * 3) >> 1) + 0x1000;
            g->rot.vx += g->spin.vx * g_FrameStep;
            g->rot.vy += g->spin.vy * g_FrameStep;
            g->rot.vz += g->spin.vz * g_FrameStep;
            HudPopup_DrawSpinningGlyph(g, &def[i], g_OrderingTableTop, p->miss);
            g->timer += g_FrameStep;
            if (g->timer >= g->duration) {
                g->duration = p->duration;
                g->timer = 0;
                g->state++;
            }
            break;
        case 2:
            a = g->timer << 6;
            g->x = ((hx + dx) * 0x1000 + (dx * 0x1000 - g_SinTable[(a & 0xFC0) + 0x400] * dx)) >> 12;
            g->y = ((hy + dy) * 0x1000 + (dy * 0x1000 - g_SinTable[(a & 0xFC0) + 0x400] * dy)) >> 12;
            g->scale = (g_SinTable[(a + 0x400) & 0xFFF] * 5) >> 1;
            g->rot.vx += g->spin.vx * g_FrameStep;
            g->rot.vy += g->spin.vy * g_FrameStep;
            g->rot.vz += g->spin.vz * g_FrameStep;
            HudPopup_DrawSpinningGlyph(g, &def[i], g_OrderingTableTop, p->miss);
            g->timer += g_FrameStep;
            if (g->timer >= g->duration) {
                g->timer = 0;
                g->state++;
            }
            break;
        case 3:
            finished++;
            if (finished >= count) {
                *done = (type + 3) * (g_LampMeter.matched ^ 1);
                p->state = 0;
            }
            break;
        }
    }
    if (p->jitter_tick >= 3)
        p->jitter_tick = 0;
}

/* 80092524 (756 B) Retail: a flying pop-up glyph as a POLY_FT4: the glyph's rotation (+0, an SVECTOR) as
 * the GTE rotation matrix (from a copy of g_IdentityMatrix), its four corners (half size = w|h * scale >> 13,
 * negated after the shift) rotated in place by ApplyRotMatrixLV, offset from the glyph position (16-bit
 * sums); UVs absolute (u, u + w), CLUT row from the def or row 5 when alt is set; linked at *ot, then
 * g_PrimNext advances. The matrix and corner vectors keep the retail frame layout (sp+0x10 / +0x30..+0x60)
 * because their addresses are arguments of the executable calls. */
extern u32 g_IdentityMatrix[8];
void RotMatrix(void *r, void *m);
void SetRotMatrix(void *m);
void ApplyRotMatrixLV(void *v0, void *v1);
void HudPopup_DrawSpinningGlyph(PopupGlyph *glyph, PopupGlyphDef *def, u32 *ot, s32 alt_arg)
{
    u8 alt = alt_arg;
    struct { u32 w[8]; } m;
    struct { s32 vx, vy, vz, pad; } c0, c1, c2, c3;
    POLY_FT4 *p;
    m.w[0] = g_IdentityMatrix[0];
    m.w[1] = g_IdentityMatrix[1];
    m.w[2] = g_IdentityMatrix[2];
    m.w[3] = g_IdentityMatrix[3];
    m.w[4] = g_IdentityMatrix[4];
    m.w[5] = g_IdentityMatrix[5];
    m.w[6] = g_IdentityMatrix[6];
    m.w[7] = g_IdentityMatrix[7];
    RotMatrix(&glyph->rot, &m);
    SetRotMatrix(&m);
    c0.vx = c2.vx = -((def->w * glyph->scale) >> 13);
    c1.vx = c3.vx = (def->w * glyph->scale) >> 13;
    c0.vy = c1.vy = -((def->h * glyph->scale) >> 13);
    c2.vy = c3.vy = (def->h * glyph->scale) >> 13;
    c0.vz = c1.vz = c2.vz = c3.vz = 0;
    ApplyRotMatrixLV(&c0, &c0);
    ApplyRotMatrixLV(&c1, &c1);
    ApplyRotMatrixLV(&c2, &c2);
    ApplyRotMatrixLV(&c3, &c3);
    p = (POLY_FT4 *)g_PrimNext;
    SetPolyFT4(p);
    p->r0 = p->g0 = p->b0 = 0x80;
    if (alt == 0)
        p->clut = g_HudSprites[2].clut + ((u16)def->clut_row << 6);
    else
        p->clut = g_HudSprites[2].clut + 0x140;
    p->tpage = g_HudSprites[2].tpage;
    p->u0 = p->u2 = def->u;
    p->v0 = p->v1 = def->v;
    p->u1 = p->u3 = def->u + def->w;
    p->v2 = p->v3 = def->v + def->h;
    p->x0 = glyph->x + c0.vx;
    p->x1 = glyph->x + c1.vx;
    p->x2 = glyph->x + c2.vx;
    p->x3 = glyph->x + c3.vx;
    p->y0 = glyph->y + c0.vy;
    p->y1 = glyph->y + c1.vy;
    p->y2 = glyph->y + c2.vy;
    p->y3 = glyph->y + c3.vy;
    GF_ADD_PRIM(ot, p);
    g_PrimNext = g_PrimNext + sizeof(POLY_FT4);
}

/* 80092818 (504 B) Retail: the nine-glyph jitter word (JitterWord_Glyphs, Fever time) from HUD sheet 2:
 * each glyph at pen + XAdjust[i] + 134 + rand()%5, y 102 + rand()%5, scale (rand()%16)*64 + 0xE00 (rand in
 * that order), drawn by the executable's scaled-centred POLY_FT4 into slot 1 of the top ordering table; the
 * pen advances by width + XAdjust[i]. */
extern PopupGlyphDef JitterWord_Glyphs[];   /* nine glyph defs */
extern s8 JitterWord_XAdjust[];
void PolyFT4_DrawScaledCentered_Exe(s32 r, s32 g, s32 b, s32 cx, s32 cy, s32 u, s32 v, s32 clut, s32 w,
                                    s32 h, s32 tpage, s32 scale, s32 semi, u32 *ot);
/* NONMATCHING: 118 of 126 words. Operand order and v1 against v0 in one expression. */
void Hud_DrawJitterWord(void)
{
    s32 i;
    s16 pen = 0;
    for (i = 0; i < 9; i++) {
        s16 x, y, scale;
        PopupGlyphDef *g;
        x = (s16)(JitterWord_XAdjust[i] + pen + 0x86) + rand() % 5;
        y = rand() % 5 + 0x66;
        scale = (rand() % 16) * 64 + 0xE00;
        g = JitterWord_Glyphs; g += i;
        PolyFT4_DrawScaledCentered_Exe(0x80, 0x80, 0x80, x, y, (u8)(g_HudSprites[2].u + JitterWord_Glyphs[i].u), (u8)(g_HudSprites[2].v + JitterWord_Glyphs[i].v),
                                       (u16)(g_HudSprites[2].clut + (g->clut_row << 6)), JitterWord_Glyphs[i].w, JitterWord_Glyphs[i].h, g_HudSprites[2].tpage, scale,
                                       0, g_OrderingTableTop + 1);
        pen += JitterWord_Glyphs[i].w + JitterWord_XAdjust[i];
    }
}

/* Not a routine in retail: every banner below carries its own copy of this sequence, so it is a macro (an inline
 * function would compute the record's address at run time; retail folds the index into each load). A 7-word packet
 * from g_PrimNext: DR_TPAGE (dfe 1, dtd 1, the record's tpage) then a grey 0x80 SPRT of g_HudSprites[n] at
 * (u + du, v + dv) with CLUT clut + dclut; the SPRT is linked into slot 1 of the top ordering table first and the
 * mode packet after it, so the mode packet runs first. A plain block, not do { } while (0): GCC 2.95 weighs
 * registers inside any loop higher, even one that runs once, and then allocates them differently. */
#define HUD_SPRITE_ADD(n, px, py, du, dv, dclut, pw, ph)     \
    {                                                        \
        SPRT *s = (SPRT *)g_PrimNext;                        \
        DR_TPAGE *mode = (DR_TPAGE *)s;                      \
        u16 tpage;                                           \
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));            \
        g_PrimNext = (u8 *)(s + 1);                          \
        SetSprt(s);                                          \
        tpage = g_HudSprites[n].tpage;                       \
        s->r0 = 0x80;                                        \
        s->g0 = 0x80;                                        \
        s->b0 = 0x80;                                        \
        s->x0 = (px);                                        \
        s->y0 = (py);                                        \
        s->u0 = g_HudSprites[n].u + (du);                    \
        s->v0 = g_HudSprites[n].v + (dv);                    \
        s->clut = g_HudSprites[n].clut + (dclut);            \
        s->w = (pw);                                         \
        s->h = (ph);                                         \
        SetDrawTPage(mode, 1, 1, tpage);                     \
        GF_ADD_PRIM(g_OrderingTableTop + 1, s);              \
        GF_ADD_PRIM(g_OrderingTableTop + 1, mode);           \
    }

/* 80092A10 (280 B) Retail: the "Ready" banner (HUD sheet 2, CLUT row 13) at (157, 103). */
void Hud_DrawBanner_80092A10(void)
{
    HUD_SPRITE_ADD(2, 0x9D, 0x67, 0, -0x43, 0x340, 0xC5, 0x22);
}

/* 80092B28 (284 B) Retail: the "Go!" banner (HUD sheet 2, CLUT row 13) at (203, 104). */
void Hud_DrawBanner_80092B28(void)
{
    HUD_SPRITE_ADD(2, 0xCB, 0x68, 0x5C, -0x68, 0x340, 0x69, 0x20);
}

/* 80092C44 (324 B) Retail: "STAGE " then the stage number, centred in the width of "10". Font_DrawText's
 * return value (the drawn width) is used here; the shared prototype is void, hence the cast. */
extern const char Str_10[];          /* 8008F764 "10" */
s32 Font_TextWidth(const char *text, s32 font);
s32 Font_DrawNumber(s32 r, s32 g, s32 b, s32 x, s32 y, s32 font, s32 a6, s32 a7, s32 value);
typedef s32 (*FontDrawTextWidthFn)(s32 r, s32 g, s32 b, s32 x, s32 y, s32 font, s32 a6, s32 a7,
                                   const char *text);
const char Str_STAGE[] = "STAGE ";   /* 8008F75C */
void Hud_DrawStageNumber(s32 stage_arg)
{
    u8 stage = stage_arg;
    char num[3];
    s16 x;
    s32 w;
    x = (s16)(((FontDrawTextWidthFn)Font_DrawText)(0x80, 0x80, 0x80, 0x38, 0x18, 8, 0, 1, Str_STAGE) + 0x38);
    if (stage < 10) {
        num[0] = stage + '0';
        num[1] = 0;
        x += (Font_TextWidth(Str_10, 1) - Font_TextWidth(num, 1)) / 2;
    } else {
        num[2] = 0;
        num[0] = stage / 10 + '0';
        num[1] = stage % 10 + '0';
        x += (Font_TextWidth(Str_10, 1) - Font_TextWidth(num, 1)) / 2;
    }
    Font_DrawNumber(0x80, 0x80, 0x80, x, 0x18, 8, 0, 1, stage);
}

const char Str_10[] = "10";

/* 80092D88 (240 B) Retail: "CONTINUE?" and the countdown digit, both centred on the 512-wide screen. */
const char Str_CONTINUE[] = "CONTINUE?";   /* 8008F768 */
void Continue_DrawCountdown(s32 count_arg)
{
    u8 count = count_arg;
    char digit[2];
    s32 w = Font_TextWidth(Str_CONTINUE, 1);
    Font_DrawText(0x80, 0x80, 0x80, (s16)((0x200 - w) / 2), 0x6C, 9, 0, 1, Str_CONTINUE);
    digit[0] = count + '0';
    digit[1] = 0;
    w = Font_TextWidth(digit, 1);
    Font_DrawNumber(0x80, 0x80, 0x80, (s16)((0x200 - w) / 2), 0x7A, 9, 0, 1, count);
}

/* 80092E78 (320 B) Retail: the whole GAME OVER image (HUD record 7) centred on the 512x240 screen. */
void Continue_DrawGameOver(void)
{
    HUD_SPRITE_ADD(7, (0x200 - g_HudSprites[7].w) / 2, (0xF0 - g_HudSprites[7].h) / 2, 0, 0, 0, g_HudSprites[7].w, g_HudSprites[7].h);
}

/* 80092FB8 (552 B) Retail: 1P lose banner: two words of HUD sheet 2 in CLUT row 11. */
void Result_DrawLose1P(void)
{
    HUD_SPRITE_ADD(2, 0x83, 0x67, 0, -0x21, 0x2C0, 0x6B, 0x21);
    HUD_SPRITE_ADD(2, 0xF5, 0x6B, 0x74, -0x1C, 0x2C0, 0x87, 0x1A);
}

/* 800931E0 (548 B) Retail: 1P win banner: two words of HUD sheet 2 in CLUT row 10. */
void Result_DrawWin1P(void)
{
    HUD_SPRITE_ADD(2, 0x99, 0x67, 0, -0x21, 0x280, 0x6B, 0x21);
    HUD_SPRITE_ADD(2, 0x10B, 0x6A, 0, -0x68, 0x280, 0x5C, 0x1B);
}

/* 80093404 (540 B) Retail: "1P" (HUD record 8, top half) and the win word of sheet 2 (CLUT row 10). */
void Result_DrawP1Wins(void)
{
    HUD_SPRITE_ADD(8, 0x59, 0x66, 0, 0, 0, 0xEB, 0x24);
    HUD_SPRITE_ADD(2, 0x14B, 0x6A, 0, -0x68, 0x280, 0x5C, 0x1B);
}

/* 80093620 (544 B) Retail: "2P" (HUD record 8, 36 rows lower) and the win word of sheet 2 (CLUT row 10). */
void Result_DrawP2Wins(void)
{
    HUD_SPRITE_ADD(8, 0x5C, 0x67, 0, 0x24, 0, 0xE5, 0x21);
    HUD_SPRITE_ADD(2, 0x148, 0x6A, 0, -0x68, 0x280, 0x5C, 0x1B);
}

/* 80093840 (276 B) Retail: the draw banner (HUD sheet 2, CLUT row 0). */
void Result_DrawDraw(void)
{
    HUD_SPRITE_ADD(2, 0xAE, 0x68, 0, 0x70, 0, 0xA4, 0x1F);
}

extern s16 g_ResultBannerTimer;                /* result banner timer (frames of match step 5) */
extern ScorePanelFx g_ScorePanelFx[] __attribute__((aligned(16)));  /* 8009EE10 */
extern AttackStockAnim g_AttackStockAnim[];    /* 8009EE40 (side 1 at 8009EE47) */
extern ButtonPopup g_ButtonPopup[] __attribute__((aligned(4)));   /* 8009EE70 */
void LampMeter_Init(void);

/* 80093954 (384 B) Retail: reset the match HUD: banner timer, both sides' score panels (current colours
 * blue 0x7F), attack-stock animators (shown 2), score counters, pop-up sides and button pop-ups; then the
 * lamp meter. Bytes +3/+7/+0xB/+0xF of a panel record are left as they are. */
void Hud_ResetMatchState(void)
{
    s32 side;
    g_ResultBannerTimer = 0;
    for (side = 0; side < 2; side++) {
        g_ScorePanelFx[side].out_left.r = 0;
        g_ScorePanelFx[side].out_left.g = 0;
        g_ScorePanelFx[side].out_left.b = 0;
        g_ScorePanelFx[side].out_right.r = 0;
        g_ScorePanelFx[side].out_right.g = 0;
        g_ScorePanelFx[side].out_right.b = 0;
        g_ScorePanelFx[side].cur_right.r = 0;
        g_ScorePanelFx[side].cur_right.g = 0;
        g_ScorePanelFx[side].cur_right.b = 0x7F;
        g_ScorePanelFx[side].cur_left.r = 0;
        g_ScorePanelFx[side].cur_left.g = 0;
        g_ScorePanelFx[side].cur_left.b = 0x7F;
        g_ScorePanelFx[side].effect = 0;
        g_ScorePanelFx[side].timer = 0;
        g_AttackStockAnim[side].shown = 2;
        g_AttackStockAnim[side].frame = 0;
        g_AttackStockAnim[side].lose_step = 0;
        g_AttackStockAnim[side].u = 0;
        g_AttackStockAnim[side].palette = 0;
        g_AttackStockAnim[side].idle_timer = 0;
        g_AttackStockAnim[side].lose_timer = 0;
        g_ScoreCounter[side].shown = 0;
        g_ScoreCounter[side].last_target = 0;
        g_ScoreCounter[side].step = 0;
        g_ScoreCounter[side].unk_0C = 0;
        HudPopup_ResetSide(&g_HudPopups[side]);
        g_ButtonPopup[side].active = 0;
    }
    LampMeter_Init();
}

void Hud_DrawBothSides(void);
void Result_DrawLose1P(void);
void Result_DrawWin1P(void);
void Result_DrawP1Wins(void);
void Result_DrawP2Wins(void);
void Result_DrawDraw(void);

/* 80093AD4 (460 B) Retail: the match overlay. Practice (game type 3): only the active side's pop-ups and
 * button pop-up. Otherwise both sides' HUD before step 6, and in steps 4..5 the result banner (VS: P1 WINS /
 * P2 WINS / DRAW; 1P: WIN or LOSE by the active side, DRAW); in step 5 it hides after 140 frames. */
void Hud_DrawMatchOverlay(void)
{
    if (g_GameType != 3) {
        if (g_FlowStep < MATCH_STEP_FEVER_LOAD)
            Hud_DrawBothSides();
        if (g_FlowStep == MATCH_STEP_SONG_END || g_FlowStep == MATCH_STEP_WAIT_IDLE) {
            if (g_FlowStep == MATCH_STEP_WAIT_IDLE) {
                g_ResultBannerTimer += g_FrameStep;
                if (g_ResultBannerTimer >= 0x8C) {
                    g_ResultBannerTimer = 0x8C;
                    return;
                }
            }
            if (g_GameType == 2) {
                switch (g_MatchWinner) {
                case 1:
                    Result_DrawP1Wins();
                    break;
                case 2:
                    Result_DrawP2Wins();
                    break;
                case 3:
                    Result_DrawDraw();
                    break;
                }
            } else {
                switch (g_MatchWinner) {
                default:
                    break;
                case 1:
                case 2:
                    if (g_MatchWinner == g_ActiveSide + 1)
                        Result_DrawWin1P();
                    else
                        Result_DrawLose1P();
                    break;
                case 3:
                    Result_DrawDraw();
                    break;
                }
            }
        }
    } else {
        HudPopup_UpdateSide((u8)g_ActiveSide, (u8)g_MatchSide[g_ActiveSide].streak);
        Hud_DrawButtonPopup((u8)g_ActiveSide);
    }
}

/* 80093CA0 (232 B) Retail: the per-frame match HUD: name labels, scores, score panels, attack stocks,
 * pop-ups, the lamp meter (handler table 8009EB18 by g_LampMeter.finale) and the button pop-ups. */
void Hud_DrawBothSides(void)
{
    Hud_DrawNameLabel(0);
    Hud_DrawNameLabel(1);
    Hud_DrawScore(0xA2, 0xD5, g_Score[0], &g_ScoreCounter[0], 0);
    Hud_DrawScore(0x1A7, 0xD5, g_Score[1], &g_ScoreCounter[1], 1);
    Hud_DrawScorePanelP1();
    Hud_DrawScorePanelP2();
    Hud_DrawAttackStockP1();
    Hud_DrawAttackStockP2();
    HudPopup_UpdateSide(0, (u8)g_MatchSide[0].streak);
    HudPopup_UpdateSide(1, (u8)g_MatchSide[1].streak);
    LampMeter_Handlers[g_LampMeter.finale]();
    Hud_DrawButtonPopup(0);
    Hud_DrawButtonPopup(1);
}

extern s16 g_SinTable[];              /* 8004F800, 4096 entries, 1.0 = 0x1000 */

/* Retail inline idiom (five HUD routines): the hit-shake offset of a score panel record while its effect
 * is 2: amplitude (0x60 - timer) / 8 horizontally, / 16 vertically, angle timer * 0x200. */
#define HUD_SHAKE(fx, dx, dy)                                                              \
    {                                                                                       \
        dx = (((0x60 - (fx).timer) >> 3) * g_SinTable[((fx).timer << 9) & 0xFFF]) >> 12;    \
        dy = (((0x60 - (fx).timer) >> 4) * g_SinTable[(((fx).timer << 9) & 0xFFF) + 0x400]) >> 12; \
    }

extern Actor *g_Actors[];             /* 80060E30: per side the dancer and its companion (Actor) */
extern HudTimSprite *g_CharTexSlots[]; /* 19 label-sheet record tables per side, indexed by character */
extern NameLabelRecord NameLabel_Records[2][18] __attribute__((aligned(4)));  /* 8009EB20 [costume][character] */
extern u16 NameLabel_AnchorX[2];
extern u8 NameLabel_ClutRowByMode[];
extern u8 g_PlayerCommandMode[];
void SetSprt(SPRT *p);

/* 80093D88 (540 B) Retail: the dancer's name label (DR_TPAGE + SPRT, ordering-table slot 0) at y 198; the
 * right side's label ends at its anchor (x = anchor - width * side), the clut row follows the command mode. */
void Hud_DrawNameLabel(s32 side_arg)
{
    u32 side = side_arg & 0xFF;
    DR_TPAGE *mode;
    SPRT *sp = (SPRT *)g_PrimNext;
    u8 chr = (g_Actors[side * 2])->character;
    u8 costume = (g_Actors[side * 2])->costume;
    HudTimSprite *tex;
    u16 tpage;
    s16 x;
    mode = (DR_TPAGE *)sp;
    sp = (SPRT *)((DR_TPAGE *)sp + 1);
    g_PrimNext = (u8 *)(sp + 1);
    tex = &g_CharTexSlots[side * 19 + chr][NameLabel_Records[costume][chr].sprite];
    x = NameLabel_AnchorX[side] - NameLabel_Records[costume][chr].w * side;
    SetSprt(sp);
    tpage = tex->tpage;
    sp->r0 = 0x80;
    sp->g0 = 0x80;
    sp->b0 = 0x80;
    sp->x0 = x;
    sp->y0 = 0xC6;
    sp->u0 = tex->u + NameLabel_Records[costume][chr].u;
    sp->v0 = tex->v + NameLabel_Records[costume][chr].v;
    sp->clut = g_HudSprites[1].clut + (NameLabel_ClutRowByMode[g_PlayerCommandMode[side]] << 6);
    sp->w = NameLabel_Records[costume][chr].w;
    sp->h = NameLabel_Records[costume][chr].h;
    SetDrawTPage(mode, 1, 1, tpage);
    GF_ADD_PRIM(g_OrderingTableTop, sp);
    GF_ADD_PRIM(g_OrderingTableTop, mode);
}

void Hud_UpdateScorePanelColors(s32 side, Rgb4 *left, Rgb4 *right);
/* Colours are passed by value as Rgb4 (byte aligned: the retail callers copy it with lwl/lwr, the callees home
 * it in the argument area and read its bytes). */
void PolyGT4_DrawGradientRect(Rgb4 c0, Rgb4 c1, Rgb4 c2, Rgb4 c3, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w,
        s16 h, u16 tpage, s32 abr, u32 *ot);
void PolyGT4_DrawGradientRectMirrored(Rgb4 c0, Rgb4 c1, Rgb4 c2, Rgb4 c3, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w,
        s16 h, u16 tpage, s32 abr, u32 *ot);

/* 80093FA4 (344 B) Retail: P1 score panel: update its colours, then a 200x20 gradient (left colour on the
 * left edge) at (18, 202) minus the shake offset, ordering-table slot 1. */
void Hud_DrawScorePanelP1(void)
{
    ScorePanelFx *fx = &g_ScorePanelFx[0];
    s16 dx = 0, dy = 0;
    if (fx->effect == 2)
        HUD_SHAKE(g_ScorePanelFx[0], dx, dy)
    Hud_UpdateScorePanelColors(0, &fx->out_left, &fx->out_right);
    PolyGT4_DrawGradientRect(fx->out_left, fx->out_right, fx->out_left, fx->out_right,
                             (s16)(0x12 - dx), (s16)(0xCA - dy), g_HudSprites[0].u, (u8)(g_HudSprites[0].v + 0x98),
                             (u16)(g_HudSprites[4].clut + 0x40), 0xC8, 0x14,
                             g_HudSprites[0].tpage, 0, g_OrderingTableTop + 1);
}

/* 800940FC (336 B) Retail: P2 score panel, mirrored, at (294, 202) plus the shake offset. */
void Hud_DrawScorePanelP2(void)
{
    ScorePanelFx *fx = g_ScorePanelFx;
    s16 dx = 0, dy = 0;
    if (fx[1].effect == 2)
        HUD_SHAKE(fx[1], dx, dy)
    Hud_UpdateScorePanelColors(1, &fx[1].out_left, &fx[1].out_right);
    PolyGT4_DrawGradientRectMirrored(fx[1].out_left, fx[1].out_right, fx[1].out_left,
                                     fx[1].out_right, (s16)(dx + 0x126), (s16)(dy + 0xCA), g_HudSprites[0].u,
                                     (u8)(g_HudSprites[0].v + 0x98), (u16)(g_HudSprites[4].clut + 0x40),
                                     0xC8, 0x14, g_HudSprites[0].tpage, 0, g_OrderingTableTop + 1);
}

extern u8 g_ScoreFlashRequest[2];    /* 8005FBC6 */
extern u8 g_ScoreShakeRequest[2];    /* 8005FC12 */
extern u8 g_ScorePanelPulse[2];      /* 8005FB42 */
extern s32 g_MatchTimer;             /* 8006EE78 */
void Hud_ScoreColorForScore(s32 score, Rgb4 *left, Rgb4 *right);

/* 8009424C (1164 B) Retail: the score panel colours of a side (left/right = its record's out_left /
 * out_right). Target colours from the score; a flash or shake request restarts the record's effect (1 / 2,
 * timer 0). Effect 1 pulses both edges white-ish with the timer; effect 0 steps each current colour byte
 * (cur_left, cur_right) one unit toward the target and outputs it; effect 2 keeps the target (the drawers shake). The timer adds the
 * frame step and ends the effect past 96 frames. A pulsing panel (g_ScorePanelPulse == 1) cycles colours
 * with the match timer. */
void Hud_UpdateScorePanelColors(s32 side, Rgb4 *left, Rgb4 *right)
{
    ScorePanelFx *fx;
    s32 s, u, r, g, b;
    Hud_ScoreColorForScore(g_Score[side], left, right);
    if (g_ScoreFlashRequest[side] != 0) {
        g_ScorePanelFx[side].effect = 1;
        g_ScorePanelFx[side].timer = 0;
        g_ScoreFlashRequest[side] = 0;
    }
    if (g_ScoreShakeRequest[side] != 0) {
        g_ScorePanelFx[side].effect = 2;
        g_ScorePanelFx[side].timer = 0;
        g_ScoreShakeRequest[side] = 0;
    }
    switch (g_ScorePanelFx[side].effect) {
    case 0:
        fx = &g_ScorePanelFx[side];
        if (left->r != fx->cur_left.r) {
            s32 d = -(((left->r - fx->cur_left.r) >> 6) & 2) + 1;
            fx->cur_left.r += d;
            left->r = fx->cur_left.r;
        }
        if (left->g != fx->cur_left.g) {
            s32 d = -(((left->g - fx->cur_left.g) >> 6) & 2) + 1;
            fx->cur_left.g += d;
            left->g = fx->cur_left.g;
        }
        if (left->b != fx->cur_left.b) {
            s32 d = -(((left->b - fx->cur_left.b) >> 6) & 2) + 1;
            fx->cur_left.b += d;
            left->b = fx->cur_left.b;
        }
        if (right->r != fx->cur_right.r) {
            s32 d = -(((right->r - fx->cur_right.r) >> 6) & 2) + 1;
            fx->cur_right.r += d;
            right->r = fx->cur_right.r;
        }
        if (right->g != fx->cur_right.g) {
            s32 d = -(((right->g - fx->cur_right.g) >> 6) & 2) + 1;
            fx->cur_right.g += d;
            right->g = fx->cur_right.g;
        }
        if (right->b != fx->cur_right.b) {
            s32 d = -(((right->b - fx->cur_right.b) >> 6) & 2) + 1;
            fx->cur_right.b += d;
            right->b = fx->cur_right.b;
        }
        break;
    case 1:
        s = g_SinTable[(g_ScorePanelFx[side].timer * 0xA5) & 0xFFF];
        u = s + 0x1000;
        g = (u * 16) >> 13;
        r = g + (((-s + 0x1000) * 0x7F) >> 13);
        b = (u * 15) >> 11;
        right->r = left->r = r;
        right->g = left->g = g;
        right->b = left->b = b;
        break;
    case 2:
        break;
    }
    g_ScorePanelFx[side].timer += g_FrameStep;
    if (g_ScorePanelFx[side].timer >= 0x61)
        g_ScorePanelFx[side].effect = 0;
    if (g_ScorePanelPulse[side] == 1) {
        right->r = -0x80 - ((g_SinTable[((u32)g_MatchTimer << 6) & 0xFFF] * 0x7F) >> 12);
        right->g = -0x80 - ((g_SinTable[(((u32)g_MatchTimer << 6) & 0xFFF) + 0x400] * -0x7F) >> 12);
        right->b = -0x80 - ((g_SinTable[((u32)g_MatchTimer << 6) & 0xFFF] * -0x7F) >> 12);
        left->r = -0x80 - ((g_SinTable[(((u32)g_MatchTimer << 6) & 0xFFF) + 0x400] * -0x7F) >> 12);
        left->g = -0x80 - ((g_SinTable[((u32)g_MatchTimer << 6) & 0xFFF] * -0x7F) >> 12);
        left->b = -0x80 - ((g_SinTable[(((u32)g_MatchTimer << 6) & 0xFFF) + 0x400] * 0x7F) >> 12);
    }
}

extern Rgb4 ScoreColor_Left[5];      /* 8009EC00: blue, cyan, green, yellow, red */
extern Rgb4 ScoreColor_Right[5];    /* 8009EC14 */

/* 800946D8 (1132 B) Retail: score panel target colours. Thresholds 0, 4500, 9300, 14100, 18900 per 256
 * scoring beats (signed /256, stored as s16); at or past the last the red pair (all four bytes copied).
 * Within band i the colour holds for the first tenth, blends over the next half (signed division by
 * half the band: a zero band traps, as in retail) and then holds the next colour. */
void Hud_ScoreColorForScore(s32 score, Rgb4 *left, Rgb4 *right)
{
    s16 th[5] = { 0, g_ChartScoringBeats * 4500 / 256, g_ChartScoringBeats * 9300 / 256, g_ChartScoringBeats * 14100 / 256, g_ChartScoringBeats * 18900 / 256 };
    u8 idx = 0;
    s32 i;
    s16 span, lead, d;
    s32 blend;
    s32 lr, lg, lb, rr, rg, rb;
    for (i = 5; i > 0; i--) {
        if (score < th[i - 1])
            continue;
        idx = i - 1;
        break;
    }
    if (idx == 4) {
        *left = ScoreColor_Left[4];
        *right = ScoreColor_Right[4];
        return;
    }
    span = th[idx + 1] - th[idx];
    d = score - th[idx];lead = span / 10;blend = span / 2;
    rr = ScoreColor_Right[idx + 1].r - ScoreColor_Right[idx].r;
    rg = ScoreColor_Right[idx + 1].g - ScoreColor_Right[idx].g;
    rb = ScoreColor_Right[idx + 1].b - ScoreColor_Right[idx].b;lr = ScoreColor_Left[idx + 1].r - ScoreColor_Left[idx].r;
    lg = ScoreColor_Left[idx + 1].g - ScoreColor_Left[idx].g;
    lb = ScoreColor_Left[idx + 1].b - ScoreColor_Left[idx].b;
    if (d < lead)
        *left = ScoreColor_Left[idx];
    else if (lead + blend < d)
        *left = ScoreColor_Left[idx + 1];
    else {
        left->r = ScoreColor_Left[idx].r + lr * (d - lead) / blend;
        left->g = ScoreColor_Left[idx].g + lg * (d - lead) / blend;
        left->b = ScoreColor_Left[idx].b + lb * (d - lead) / blend;
    }
    if (d < lead)
        *right = ScoreColor_Right[idx];
    else if (lead + blend < d)
        *right = ScoreColor_Right[idx + 1];
    else {
        right->r = ScoreColor_Right[idx].r + rr * (d - lead) / blend;
        right->g = ScoreColor_Right[idx].g + rg * (d - lead) / blend;
        right->b = ScoreColor_Right[idx].b + rb * (d - lead) / blend;
    }
}

/* 80094B44 (1216 B) Retail: a side's score as 16x5 digit sprites (DR_TPAGE + SPRT, ordering-table slot 0),
 * right to left 15 px apart from (x, y), shaken away from the centre (side * 2 - 1) by the panel effect.
 * The counter {shown, last target, step} rolls toward the target by step * frame step, step = (difference
 * / 10 / 10) * 10 when the target changes; overshoot or a zero step lands on the target. The sheet holds
 * 1..9, 0: digit d is cell (d + 9) % 10 (signed, so a negative counter picks cells left of the sheet). */
void Hud_DrawScore(s32 x_arg, s32 y_arg, u32 score, ScoreCounter *c, s32 side)
{
    s32 x = (s16)x_arg, y = (s16)y_arg;
    s32 target = score;
    s32 n;
    s16 dx = 0, dy = 0;
    s32 value, yy, digit, q;
    if (g_ScorePanelFx[side].effect == 2) {
        HUD_SHAKE(g_ScorePanelFx[side], dx, dy)
        dx = dx * (side * 2 - 1);
        dy = dy * (side * 2 - 1);
    }
    if (c->last_target != target) {
        digit = (s32)(target - c->shown) / 10;
        digit = digit / 10;
        c->step = digit * 10;
    }
    if (c->shown != target) {
        c->shown += c->step * g_FrameStep;
        if ((c->step > 0 && c->shown > target) || (c->step < 0 && c->shown < target) || c->step == 0) {
            c->shown = target;
            c->step = 0;
        }
    }
    value = c->shown;
    yy = y + dy;
    n = 0;
    c->last_target = target;
    while (value >= 10) {
            u16 tpage;
            DR_TPAGE *mode;
            SPRT *sp;
            sp = (SPRT *)g_PrimNext;
            mode = (DR_TPAGE *)sp;
            sp = (SPRT *)((DR_TPAGE *)sp + 1);
            g_PrimNext = (u8 *)(sp + 1);
            digit = value / 10;
            q = digit;
            digit = value - q * 10;
            value = q;
            SetSprt(sp);
            tpage = g_HudSprites[0].tpage;
            sp->r0 = 0x80;
            sp->g0 = 0x80;
            sp->b0 = 0x80;
            sp->x0 = x - n * 15 + dx;
            sp->y0 = yy;
            sp->u0 = g_HudSprites[0].u + ((digit + 9) % 10) * 16;
            sp->v0 = g_HudSprites[0].v + 0x90;
            sp->clut = g_HudSprites[4].clut;
            sp->w = 0x10;
            sp->h = 5;
            SetDrawTPage(mode, 1, 1, tpage);
            GF_ADD_PRIM(g_OrderingTableTop, sp);
            GF_ADD_PRIM(g_OrderingTableTop, mode);
            n++;
    }
    {
            u16 tpage;
            DR_TPAGE *mode;
            SPRT *sp;
            sp = (SPRT *)g_PrimNext;
            mode = (DR_TPAGE *)sp;
            sp = (SPRT *)((DR_TPAGE *)sp + 1);
            g_PrimNext = (u8 *)(sp + 1);
            SetSprt(sp);
            tpage = g_HudSprites[0].tpage;
            sp->r0 = 0x80;
            sp->g0 = 0x80;
            sp->b0 = 0x80;
            sp->x0 = x - n * 15 + dx;
            sp->y0 = yy;
            sp->u0 = g_HudSprites[0].u + ((value + 9) % 10) * 16;
            sp->v0 = g_HudSprites[0].v + 0x90;
            sp->clut = g_HudSprites[4].clut;
            sp->w = 0x10;
            sp->h = 5;
            SetDrawTPage(mode, 1, 1, tpage);
            GF_ADD_PRIM(g_OrderingTableTop, sp);
            GF_ADD_PRIM(g_OrderingTableTop, mode);
    }
}

void Hud_AnimateAttackStock(s32 stock, AttackStockAnim *anim);

/* 80095004 (492 B) Retail: P1 attack-stock icon (DR_TPAGE + SPRT 23x14, ordering-table slot 0) at
 * (24, 205) minus the shake offset; u and clut row from the animator. */
void Hud_DrawAttackStockP1(void)
{
    s16 dx = 0, dy = 0;
    DR_TPAGE *mode;
    u16 tpage;
    SPRT *sp;
    if (g_ScorePanelFx[0].effect == 2)
        HUD_SHAKE(g_ScorePanelFx[0], dx, dy)
    Hud_AnimateAttackStock(g_MatchSide[0].attack_stock, &g_AttackStockAnim[0]);
    sp = (SPRT *)g_PrimNext;
    mode = (DR_TPAGE *)sp;
    sp = (SPRT *)((u8 *)sp + sizeof(DR_TPAGE));
    g_PrimNext = (u8 *)(sp + 1);
    SetSprt(sp);
    tpage = g_HudSprites[0].tpage;
    sp->r0 = 0x80;
    sp->g0 = 0x80;
    sp->b0 = 0x80;
    sp->x0 = 0x18 - dx;
    sp->y0 = 0xCD - dy;
    sp->u0 = g_HudSprites[0].u + 2 + g_AttackStockAnim[0].u;
    sp->v0 = g_HudSprites[0].v + 0xAC;
    sp->clut = g_HudSprites[6].clut + (g_AttackStockAnim[0].palette << 6);
    sp->w = 0x17;
    sp->h = 0xE;
    SetDrawTPage(mode, 1, 1, tpage);
    GF_ADD_PRIM(g_OrderingTableTop, sp);
    GF_ADD_PRIM(g_OrderingTableTop, mode);
}

void SetPolyFT4(POLY_FT4 *p);

/* 800951F0 (484 B) Retail: P2 attack-stock icon, mirrored (POLY_FT4 with u running right to left) at
 * (465, 205) plus the shake offset, ordering-table slot 0. */
void Hud_DrawAttackStockP2(void)
{
    s16 dx = 0, dy = 0;
    POLY_FT4 *p;
    u16 tpage;
    if (g_ScorePanelFx[1].effect == 2)
        HUD_SHAKE(g_ScorePanelFx[1], dx, dy)
    Hud_AnimateAttackStock(g_MatchSide[1].attack_stock, &g_AttackStockAnim[1]);
    {
        u8 *next = g_PrimNext;
        p = (POLY_FT4 *)next;
        next += sizeof(POLY_FT4);
        g_PrimNext = next;
    }
    SetPolyFT4(p);
    tpage = g_HudSprites[0].tpage;
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->u1 = p->u3 = g_HudSprites[0].u + g_AttackStockAnim[1].u + 1;
    p->v0 = p->v1 = g_HudSprites[0].v + 0xAC;
    p->u0 = p->u2 = g_HudSprites[0].u + g_AttackStockAnim[1].u + 0x19;
    p->v2 = p->v3 = g_HudSprites[0].v + 0xBA;
    p->x0 = p->x2 = dx + 0x1D1;
    p->y0 = p->y1 = dy + 0xCD;
    p->x1 = p->x3 = dx + 0x1E9;
    p->y2 = p->y3 = dy + 0xDB;
    p->tpage = tpage;
    p->clut = g_HudSprites[6].clut + (g_AttackStockAnim[1].palette << 6);
    GF_ADD_PRIM(g_OrderingTableTop, p);
}

extern u8 Stock_U[];                  /* 8009EC38 {0x36, 0x1C, 0, 0}: icon u by stock */
extern u8 StockIdle_PaletteBase[];
extern u8 StockIdle_PaletteCycle[];
extern u8 StockIdle_FrameCount[];     /* {1, 6, 6, 0}: a stock of 3 divides by zero (retail) */
extern u8 StockLose_PaletteBase[];    /* read at [shown - 1] */
extern u8 StockLose_Steps[];          /* read at [shown - 1] */

/* 800953D4 (332 B) Retail: animate an attack-stock icon (AttackStockAnim). While the shown stock equals the real one, cycle the idle palette every 12 frames; otherwise
 * play the losing steps, then show one less. Timers add the low byte of the frame step. */
void Hud_AnimateAttackStock(s32 stock, AttackStockAnim *a)
{
    s32 shown = a->shown;
    if ((u8)shown == (u8)stock) {
        a->u = Stock_U[(u8)shown];
        a->palette = StockIdle_PaletteBase[(u8)shown] + StockIdle_PaletteCycle[a->frame];
        a->idle_timer += g_FrameStep;
        if (a->idle_timer >= 12) {
            a->frame = (a->frame + 1) % StockIdle_FrameCount[(u8)shown];
            a->idle_timer = 0;
        }
    } else {
        a->u = Stock_U[1];
        a->palette = StockLose_PaletteBase[a->shown - 1] + a->lose_step;
        a->lose_timer += g_FrameStep;
        if (a->lose_timer >= 12) {
            a->lose_step++;
            if (a->lose_step >= StockLose_Steps[a->shown - 1]) {
                a->lose_step = 0;
                a->frame = 0;
                a->idle_timer = 0;
                a->shown = shown - 1;
            }
            a->lose_timer = 0;
        }
    }
}

void SetPolyGT4(POLY_GT4 *p);
void SetSemiTrans(void *p, s32 abe);

/* 80095520 (484 B) Retail: a Gouraud-shaded textured rectangle (POLY_GT4): colours by value
 * (c0 top-left, c1 top-right, c2 bottom-left, c3 bottom-right); abr 0 opaque, else semi-transparent
 * with blend mode abr - 1 in the texture page. Linked at *ot. */
void PolyGT4_DrawGradientRect(Rgb4 c0, Rgb4 c1, Rgb4 c2, Rgb4 c3, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w,
        s16 h, u16 tpage, s32 abr, u32 *ot)
{
    POLY_GT4 *p = (POLY_GT4 *)g_PrimNext;
    g_PrimNext = (u8 *)(p + 1);
    SetPolyGT4(p);
    if (abr != 0)
        SetSemiTrans(p, 1);
    if (abr != 0)
        tpage = tpage | ((abr - 1) << 5);
    p->r0 = c0.r;
    p->g0 = c0.g;
    p->b0 = c0.b;
    p->r1 = c1.r;
    p->g1 = c1.g;
    p->b1 = c1.b;
    p->r2 = c2.r;
    p->g2 = c2.g;
    p->b2 = c2.b;
    p->r3 = c3.r;
    p->g3 = c3.g;
    p->b3 = c3.b;
    p->u0 = p->u2 = u;
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u + w;
    p->v2 = p->v3 = v + h;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = p->x2 = x;
    p->y0 = p->y1 = y;
    p->x1 = p->x3 = x + w;
    p->y2 = p->y3 = y + h;
    GF_ADD_PRIM(ot, p);
}

/* 80095704 (496 B) Retail: PolyGT4_DrawGradientRect flipped horizontally: c0/c1 and c2/c3 trade
 * sides and u runs from u + w - 1 (left) down to u (right). */
void PolyGT4_DrawGradientRectMirrored(Rgb4 c0, Rgb4 c1, Rgb4 c2, Rgb4 c3, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w,
        s16 h, u16 tpage, s32 abr, u32 *ot)
{
    POLY_GT4 *p = (POLY_GT4 *)g_PrimNext;
    g_PrimNext = (u8 *)(p + 1);
    SetPolyGT4(p);
    if (abr != 0)
        SetSemiTrans(p, 1);
    if (abr != 0)
        tpage = tpage | ((abr - 1) << 5);
    p->r0 = c1.r;
    p->g0 = c1.g;
    p->b0 = c1.b;
    p->r1 = c0.r;
    p->g1 = c0.g;
    p->b1 = c0.b;
    p->r2 = c3.r;
    p->g2 = c3.g;
    p->b2 = c3.b;
    p->r3 = c2.r;
    p->g3 = c2.g;
    p->b3 = c2.b;
    p->u0 = p->u2 = u + (w - 1);
    p->v0 = p->v1 = v;
    p->u1 = p->u3 = u;
    p->v2 = p->v3 = v + h;
    p->tpage = tpage;
    p->clut = clut;
    p->x0 = p->x2 = x;
    p->y0 = p->y1 = y;
    p->x1 = p->x3 = x + w;
    p->y2 = p->y3 = y + h;
    GF_ADD_PRIM(ot, p);
}

extern s16 ButtonPopup_X[2];          /* 8009EC64 {214, 470} */
extern Rgb4 ButtonGlowColor[8];       /* 8009EC44 */
void PolyFT4_DrawScaledCentered_Exe(s32 r, s32 g, s32 b, s32 x, s32 y, s32 u, s32 v, s32 clut, s32 w, s32 h,
                                    s32 tpage, s32 scale, s32 abr, u32 *ot);

/* 800958F4 (1692 B) Retail: the pressed-button pop-up of a side {s16 timer, u16 clut, icon, active}. On a
 * judge frame of a perfect bar (side +0x2B == 1) with a judged command (+0x2A: 1 move, else attack), the
 * command's first button (move: g_SideAnim +0x12, else side +4) picks icon and clut and restarts it. While
 * active it grows over 12 frames (angle 0x200..0x600): the face button (40x24 cells) or d-pad arrow (21x12,
 * double scale) at (ButtonPopup_X, 121), ordering-table slot 1, and in the first half a glow ring (55x32,
 * coloured by ButtonGlowColor * sin, 1.5x scale, blend 2) in slot 2. */
void Hud_DrawButtonPopup(s32 side_arg)
{
    u32 side = side_arg & 0xFF;
    s16 angle;
    s32 scale;
    Rgb4 c;
    if (g_JudgeTick != 0) {
        if (g_MatchSide[side].perfect == 1 && g_MatchSide[side].result_kind != 0) {
            u32 button;
            s32 found;
            if (g_MatchSide[side].result_kind == 1)
                button = g_SideAnim[side].first_mask;
            else
                button = g_MatchSide[side].first_mask;
            found = 0;
            switch (button) {
            case 0x0020: /* circle */
                g_ButtonPopup[side].icon = 0;
                g_ButtonPopup[side].clut = g_HudSprites[3].clut;
                found = 1;
                break;
            case 0x0040: /* cross */
                g_ButtonPopup[side].icon = 1;
                g_ButtonPopup[side].clut = g_HudSprites[3].clut;
                found = 1;
                break;
            case 0x0010: /* triangle */
                g_ButtonPopup[side].icon = 2;
                g_ButtonPopup[side].clut = g_HudSprites[4].clut + 0x380;
                found = 1;
                break;
            case 0x0080: /* square */
                g_ButtonPopup[side].icon = 3;
                g_ButtonPopup[side].clut = g_HudSprites[4].clut + 0x380;
                found = 1;
                break;
            case 0x2000: /* right */
                g_ButtonPopup[side].icon = 4;
                g_ButtonPopup[side].clut = g_HudSprites[9].clut + 0xC0;
                found = 1;
                break;
            case 0x8000: /* left */
                g_ButtonPopup[side].icon = 5;
                g_ButtonPopup[side].clut = g_HudSprites[9].clut + 0x80;
                found = 1;
                break;
            case 0x1000: /* up */
                g_ButtonPopup[side].icon = 6;
                g_ButtonPopup[side].clut = g_HudSprites[9].clut;
                found = 1;
                break;
            case 0x4000: /* down */
                g_ButtonPopup[side].icon = 7;
                g_ButtonPopup[side].clut = g_HudSprites[9].clut + 0x40;
                found = 1;
                break;
            }
            if (found) {
                g_ButtonPopup[side].timer = 0;
                g_ButtonPopup[side].active = 1;
            }
        }
    }
    if (g_ButtonPopup[side].active == 1) {
        g_ButtonPopup[side].timer += g_FrameStep;
        if (g_ButtonPopup[side].timer >= 12) {
            g_ButtonPopup[side].timer = 12;
            g_ButtonPopup[side].active = 0;
        }
        angle = (g_ButtonPopup[side].timer << 10) / 12 + 0x200;
        scale = (g_SinTable[angle & 0xFFF] >> 1) + 0x800;
        if (g_ButtonPopup[side].icon < 4)
            PolyFT4_DrawScaledCentered_Exe(0x80, 0x80, 0x80, ButtonPopup_X[side], 0x79, (u8)(g_HudSprites[0].u + 0xC8),
                                           (u8)(g_HudSprites[0].v + (g_ButtonPopup[side].icon * 24 + 0x60)),
                                           g_ButtonPopup[side].clut, 0x28, 0x18, g_HudSprites[0].tpage, scale, 0,
                                           g_OrderingTableTop + 1);
        else
            PolyFT4_DrawScaledCentered_Exe(0x80, 0x80, 0x80, ButtonPopup_X[side], 0x79,
                                           (u8)(g_HudSprites[0].u + 0x80 + (g_ButtonPopup[side].icon - 4) * 22),
                                           (u8)(g_HudSprites[0].v + 0x40), g_ButtonPopup[side].clut, 0x15, 0xC,
                                           g_HudSprites[0].tpage, scale * 2, 0, g_OrderingTableTop + 1);
        if (angle < 0x401) {
            c.r = (ButtonGlowColor[g_ButtonPopup[side].icon].r * g_SinTable[angle & 0xFFF]) >> 12;
            c.g = (ButtonGlowColor[g_ButtonPopup[side].icon].g * g_SinTable[angle & 0xFFF]) >> 12;
            c.b = (ButtonGlowColor[g_ButtonPopup[side].icon].b * g_SinTable[angle & 0xFFF]) >> 12;
            PolyFT4_DrawScaledCentered_Exe(c.r, c.g, c.b, ButtonPopup_X[side], 0x79, (u8)(g_HudSprites[0].u + 0xC8),
                                           (u8)(g_HudSprites[0].v + 0xC0), (u16)(g_HudSprites[1].clut + 0x100), 0x37,
                                           0x20, g_HudSprites[0].tpage, (scale * 15) / 10, 2, g_OrderingTableTop + 2);
        }
    }
}

/* The retry menu's strings (retail rodata 8008F774..8008F7A3, in this order). */
const char Str_RETRY[] = "RETRY";
const char Str_QUIT[] = "QUIT";
const char Str_CONTOROLLER[] = "CONTOROLLER";
const char Str_CONTROLLER[] = "CONTROLLER";
const char Str_REMOVED[] = "REMOVED";
extern u8 RetryMenu_Palette[2];
void SetSprt(SPRT *p);
void SetSemiTrans(void *p, s32 abe);
s32 Font_TextWidth(const char *text, s32 font);
void PolyFT4_DrawScaledCentered_Exe(s32 a0, s32 a1, s32 a2, s32 a3, s32 h, s32 u, s32 v, s32 clut, s32 tw,
                                    s32 th, s32 tpage, s32 scale, s32 flag, u32 *ot);

/* 80095F90 (860 B) Retail: the pause menu: RETRY and QUIT centred on x 256 (lines 0x6B, 0x7B), the chosen
 * one in palette RetryMenu_Palette[0], the other in [1]. With a pad reported connected, a translucent 88x32
 * panel (colour 0,A8,AF) behind them; without one, "CONTROLLER" / "REMOVED" in font 6 and the pad picture.
 * Retail quirk: the CONTROLLER line is centred with the width of the misspelt "CONTOROLLER" (and on 0x210). */
void RetryMenu_Draw(u8 choice)
{
    u32 pressed;
    s32 ok = Pad_ReadPressedCheckConnected(&pressed);
    s32 w;
    w = Font_TextWidth(Str_RETRY, 1);
    Font_DrawText(0x80, 0x80, 0x80, (s16)((0x200 - w) / 2), 0x6B, RetryMenu_Palette[choice ^ 1], 0, 1, Str_RETRY);
    w = Font_TextWidth(Str_QUIT, 1);
    Font_DrawText(0x80, 0x80, 0x80, (s16)((0x200 - w) / 2), 0x7B, RetryMenu_Palette[choice], 0, 1, Str_QUIT);
    if (ok == 0) {
        w = Font_TextWidth(Str_CONTOROLLER, 1);
        Font_DrawText(0x80, 0x80, 0x80, (s16)((0x210 - w) / 2), 0x8E, 6, 0, 1, Str_CONTROLLER);
        w = Font_TextWidth(Str_REMOVED, 1);
        Font_DrawText(0x80, 0x80, 0x80, (s16)((0x200 - w) / 2), 0x9A, 6, 0, 1, Str_REMOVED);
        PolyFT4_DrawScaledCentered_Exe(0, 0x14, 0x8F, 0x100, 0x87, g_HudSprites[0].u, (u8)(g_HudSprites[0].v + 0xC0),
                                       (u16)(g_HudSprites[4].clut + 0x80), 0x58, 0x20,
                                       g_HudSprites[0].tpage, 0x1F80, 1, g_OrderingTableTop + 1);
    } else {
        SPRT *sprt = (SPRT *)g_PrimNext;
        DR_TPAGE *mode = (DR_TPAGE *)sprt;
        u16 tpage;
        sprt = (SPRT *)((u8 *)sprt + sizeof(DR_TPAGE));
        g_PrimNext = (u8 *)(sprt + 1);
        SetSprt(sprt);
        tpage = g_HudSprites[0].tpage;
        SetSemiTrans(sprt, 1);
        sprt->r0 = 0;
        sprt->g0 = 0xA8;
        sprt->b0 = 0xAF;
        sprt->x0 = 0xD4;
        sprt->y0 = 0x68;
        sprt->u0 = g_HudSprites[0].u;
        sprt->v0 = g_HudSprites[0].v + 0xC0;
        sprt->clut = g_HudSprites[4].clut + 0x80;
        sprt->w = 0x58;
        sprt->h = 0x20;
        SetDrawTPage(mode, 1, 1, tpage);
        GF_ADD_PRIM(g_OrderingTableTop + 1, sprt);
        GF_ADD_PRIM(g_OrderingTableTop + 1, mode);
    }
}

/* 800962EC (8 B) Retail: empty. No caller or address reference in the executable or in any BUST2.BIN entry
 * (jal/j, data words, lui/addiu pairs scanned 2026-11-26), so it keeps its address name. */
void func_800962EC(void) {
}

extern u8 g_RouteTable[];            /* 800526AC: 17 stage bytes per route */
extern s8 g_RouteIndex;              /* 8005FB50 */
extern u8 g_RouteNode;               /* 8005FC7C */
extern s8 g_RouteNodeState[];        /* 8005FB78 */
extern u8 g_RouteBranchFlagB;    /* 8005FBBC */
extern s8 Retail_SecretOf[];         /* 8009EC74: secret rival of a character */
extern u8 g_SideAnimCtrl[];
extern Actor *g_Actors[];
extern s32 g_MatchTimer;
extern s32 g_PlayerCharacter[2];
extern u8 g_PlayerCostume[2];
extern u8 g_PackedPlayerP1;          /* 8008A318: character + 0x20 for costume 1; 0xFF = none. Two separate variables in
                                      * retail: each store loads its own address, which an array would share. */
extern u8 g_PackedPlayerP2;          /* 8008A319 */
extern void *g_SceneParam304, *g_SceneParam310, *g_SceneParam314;
extern u8 g_SharedArchiveBuffer[];   /* 800DDF88: BUST2 entry 8's child 0 (Match_LoadSharedArchive) */
extern u8 g_SceneLoadBuffer[];       /* 800DDF98: the shared archive's load scratch, then scene loader buffer */
extern u8 g_P2ModelArea[];           /* 80155234: side 1's model entry (fixed) */
extern u8 g_StageCameraData[];       /* 8009F3C0: the stage's camera schedule / path list */
extern s16 g_StageId;
extern u8 *g_StageObject;
extern u8 g_StageMixLevel[];
extern s8 g_ContinueCount;
void Hud_ResetMatchState(void);
void Xa_Stop(void);
void Frame_ResetGraphics(void);
void Match_LoadSharedArchive(void *dst, void *work);
s32 Scene_LoadStep(s32 step);
void Camera_InitMatch(void);
void Actor_BindData(void *ctrl, void *actor);
void Chart_Load(s32 chart) __attribute__((noinline));
void Match_ResetState(void) __attribute__((noinline));
void LoopSfx_StartPair(void) __attribute__((noinline));

/* 800962F4 (944 B) Retail: 1P phase 0, prepare the match. Once (sub-step 0): the route node's stage (signed
 * byte) becomes the stage id and the rival's character, the rival takes the player's command mode; a node
 * state of 2+ swaps in the stage character's secret rival. The rival wears the other costume when it is the
 * player's character (12 counts as 5), else costume 0. Steps as VsMatch_LoadScene, except that step 0 stops
 * there (no fall-through to step 1) and step 3 also resets the continue count (-1). */
void Match_Prepare(void)
{
    if (g_FlowSubStep == 0) {
        s32 c;
        g_StageId = (s8)g_RouteTable[g_RouteNode + g_RouteIndex * 17];
        g_PlayerCharacter[(g_ActiveSide + 1) & 1] = g_StageId;
        g_PlayerCommandMode[(g_ActiveSide + 1) & 1] = g_PlayerCommandMode[g_ActiveSide];
        if ((s8)g_RouteNodeState[g_RouteNode] >= 2)
            g_PlayerCharacter[(g_ActiveSide + 1) & 1] = Retail_SecretOf[g_StageId];
        c = g_PlayerCharacter[g_ActiveSide];
        if (c == 12)
            c = 5;
        if (c == g_PlayerCharacter[(g_ActiveSide + 1) & 1])
            g_PlayerCostume[(g_ActiveSide + 1) & 1] = (g_PlayerCostume[g_ActiveSide] + 1) & 1;
        else
            g_PlayerCostume[(g_ActiveSide + 1) & 1] = 0;
        g_FlowSubStep = 1;
    }
    switch (g_FlowStep) {
    case 0:
        Hud_ResetMatchState();
        Xa_Stop();
        g_XaWaitStart = 1;
        if (g_RetryRequested != 0) {
            g_FlowStep = 3;
            break;
        }
        Sfx_StopAll();
        g_FlowStep = 1;
        break;
    case 1: {
        s32 ch;
        Frame_ResetGraphics();
        Match_LoadSharedArchive(g_SharedArchiveBuffer, g_SceneLoadBuffer);
        ch = g_PlayerCharacter[0];
        if (g_PlayerCostume[0] == 1)
            ch += 0x20;
        g_PackedPlayerP1 = ch;
        ch = g_PlayerCharacter[1];
        if (g_PlayerCostume[1] == 1)
            ch += 0x20;
        g_PackedPlayerP2 = ch;
        g_SceneParam310 = g_SceneLoadBuffer;
        g_SceneParam314 = g_P2ModelArea;
        g_SceneParam304 = g_StageCameraData;
        g_SceneStage = *(u8 *)&g_StageId;
        Scene_LoadStep(0);
        g_FlowStep = 2;
    }
        /* fall through */
    case 2:
        if (Scene_LoadStep(1) == 0)
            g_FlowStep = 3;
        break;
    case 3:
        g_MatchTimer = 0;
        g_MatchMusicStarted = 0;
        g_UnknownE6CC = 0;
        Camera_InitMatch();
        Actor_BindData(g_SideAnimCtrl, g_Actors[0]);
        Actor_BindData(g_SideAnimCtrl + 0x98, g_Actors[2]);
        Actor_BindData(g_SideAnimCtrl + 0x4C, g_Actors[1]);
        Actor_BindData(g_SideAnimCtrl + 0xE4, g_Actors[3]);
        Chart_Load(*g_StageObject);
        g_SideAnim[0].next_clip = 0x6A;
        g_SideAnim[0].clip_param = 0xF8000000;
        g_SideAnim[0].pending_event = 0;
        g_SideAnim[1].next_clip = 0x6A;
        g_SideAnim[1].clip_param = 0xF8000000;
        g_SideAnim[1].pending_event = 0;
        Match_ResetState();
        Sound_SetMixLevel(g_StageMixLevel[g_StageId], g_StageMixLevel[g_StageId]);
        LoopSfx_StartPair();
        g_RetryRequested = 0;
        g_ContinueCount = -1;
        g_FlowPhase = 1;
        g_FlowStep = MATCH_STEP_START_MUSIC;
        g_FlowSubStep = 0;
        break;
    }
}

extern s8 g_ContinueCount;           /* 8005FC0C: -1 = countdown not started */
extern s32 g_ContinueTimer;          /* 801CC4D0 */
void Continue_DrawCountdown(s32 count);
void Continue_DrawGameOver(void);
void Hiro_PlayVoice(s32 side);
void Match_UpdateFrame(void);
s32 rand(void);

/* 800966A4 (552 B) Retail: the 1P match every frame; at step 8 (lost) the continue countdown. Sub-step 0:
 * Start retries (phase 2); otherwise each 60 frames, or any of the buttons 0xF0, counts down (sound 14 on a
 * change); at 0 -> sub-step 1 for 120 frames. The countdown draws, and per frame step rand() & 0x3F == 0
 * plays a Hiro voice. Sub-step 1: GAME OVER until the timer runs out or Start -> 2. Other: phase 2. */
void Match_Update(void)
{
    s32 i;
    Match_UpdateFrame();
    if (g_MatchMusicStarted == 0 || g_FlowStep != MATCH_STEP_CONTINUE)
        return;
    if (g_ContinueCount < 0) {
        g_ContinueCount = 9;
        g_FlowSubStep = 0;
        g_ContinueTimer = 0x3C;
    }
    switch (g_FlowSubStep) {
    case 0: {
        u16 pressed = g_Pad[g_ActiveSide].pressed;
        if (pressed & 0x800) {
            g_RetryRequested = 1;
            g_FlowPhase = 2;
        } else {
            s8 before = g_ContinueCount;
            g_ContinueTimer -= g_FrameStep;
            if (g_ContinueTimer <= 0 || (pressed & 0xF0)) {
                g_ContinueCount--;
                g_ContinueTimer = 0x3C;
            }
            if (g_ContinueCount <= 0) {
                g_FlowSubStep = 1;
                g_ContinueTimer = 0x78;
            }
            if (before != g_ContinueCount)
                Sfx_Play(0xE, -1, -1, -1);
        }
        Continue_DrawCountdown((u8)g_ContinueCount);
        for (i = 0; i < g_FrameStep; i++)
            if ((rand() & 0x3F) == 0)
                Hiro_PlayVoice(g_ActiveSide);
        break;
    }
    case 1: {
        s32 t = g_ContinueTimer - g_FrameStep;
        g_ContinueTimer = t;
        if (t <= 0 || (g_Pad[g_ActiveSide].pressed & 0x800))
            g_FlowSubStep = 2;
        Continue_DrawGameOver();
        break;
    }
    default:
        g_FlowPhase = 2;
        break;
    }
}

extern s32 g_PlayerCharacter[];      /* per side */
extern s8 g_RouteIndex;
extern s8 g_RouteNodeState[];        /* 8005FB78: [9] >= 2 = node 9's secret encounter */
extern u8 Route_SecretCharacterByRoute[];

/* 800968CC (396 B) Retail: record a cleared 1P campaign in the save block: the character's clear flag
 * (g_Save.cleared[character], save +0x1F), the route's flag (g_Save.route_cleared[route], +0x31),
 * character 5 -> unlock 2 (+0x19), character 10 -> unlock 4 (+0x1B), a node-9 secret encounter (node state
 * 2 or more) -> the route's secret character (save +0xD + id = g_Save.unlock[id - 10]); six or more of
 * the twelve first clear flags -> unlock 1 (+0x18), eleven or more -> unlock 0 (+0x17). Returns 1 when
 * anything was newly set (the secret character counts as new whenever it is written). */
s32 Campaign_RecordClearUnlocks(void)
{
    s32 changed = 0;
    s32 ch = g_PlayerCharacter[g_ActiveSide];
    s32 i, n;
    if (g_Save.cleared[ch] == 0) {
        g_Save.cleared[ch] = 1;
        changed = 1;
    }
    if (g_Save.route_cleared[g_RouteIndex] == 0) {
        g_Save.route_cleared[g_RouteIndex] = 1;
        changed = 1;
    }
    if (ch == 5) {
        if (g_Save.unlock[2] == 0) {
            g_Save.unlock[2] = 1;
            changed = 1;
        }
    } else if (ch == 10) {
        if (g_Save.unlock[4] == 0) {
            g_Save.unlock[4] = 1;
            changed = 1;
        }
    }
    if (g_RouteNodeState[9] >= 2) {
        g_Save.unlock[Route_SecretCharacterByRoute[g_RouteIndex] - 10] = 1;
        changed = 1;
    }
    n = 0;
    for (i = 0; i < 12; i++)
        if (g_Save.cleared[i] != 0)
            n++;
    if (n >= 6 && g_Save.unlock[1] == 0) {
        g_Save.unlock[1] = 1;
        changed = 1;
    }
    if (n >= 11 && g_Save.unlock[0] == 0) {
        g_Save.unlock[0] = 1;
        changed = 1;
    }
    return changed;
}

/* 80096A58 (60 B) Retail: stop all SFX, mix level 0, close the sound banks from 2, mark the stop. */
void Match_StopAudio(void)
{
    Sfx_StopAll();
    Sound_SetMixLevel(0, 0);
    Sound_CloseBanksFrom(2);
    g_UnknownE6B4 = 1;
}

/* where state 32 (the autosave memory-card screen, exe 80024EA0) goes when it finishes: its exit step (100)
 * sets g_GlobalState = g_AutosaveExitState, g_NextOverlayMode = g_AutosaveExitOverlayMode and
 * g_NextState = g_AutosaveExitNextState (exe 800256F0..80025730) */
extern s32 g_AutosaveExitState;      /* 80060A40 */
extern s32 g_AutosaveExitNextState;  /* 80060A44 */
extern u8 g_AutosaveExitOverlayMode; /* 80060A48 */
extern u8 g_RouteBranchFlagA;
extern u8 g_RouteBranchFlagB;
extern u8 g_FeverMode;
extern u8 g_PlayerCommandMode[];     /* byte +2: set when the stage ended without Fever */
extern u8 g_RouteNode;
extern s8 g_RouteNodeState[];        /* read signed (lb) by GameFlow_Update; stored here */
extern u8 g_RouteBranchTaken[];
extern RouteBranch Route_BranchTable[3];   /* 8009EC80 */
extern u8 g_CpuLevel;
extern u8 g_StagesCleared;
extern u32 g_SaveScoreThreshold;
void Match_ReplayReset(void);

/* 80096A94 (880 B) Retail: end of a 1P match. A challenger match goes back to the VS select (state 33 ->
 * mode 2, state 16, game type VS). A win adds the score, notes a negative lamp-match count (branch flag A)
 * and a stage without Fever (+2 of g_PlayerCommandMode); route nodes 7, 12 and 16 are the final stage:
 * record the clear and go to state 32, the autosave (state 33 -> mode 3, state 26 queued as its exit). Otherwise the
 * CPU level rises by 10, one more stage is cleared and the route advances: a branch row for the node picks
 * its branch target when flag A is set or the no-Fever flag is clear, else its normal target (both flags
 * then clear); without a row the node simply increments. Node 9 with the route cleared but its secret
 * character still locked gets state 2 (the secret stage), else the new node's state is 1. A loss with the
 * retry flag replays; otherwise the score is added and the game ends (state 33 -> mode 4, then state 30
 * when the total passes the save's score threshold, unsigned, else state 6). */
void GameFlow_FinishMatch(void)
{
    Frame_EndCleanup();
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_FlowSubStep = 0;
    if (g_ChallengerFlag != 0) {
        Match_StopAudio();
        g_GlobalState = 0x21;
        g_NextOverlayMode = 2;
        g_NextState = 0x10;
        g_GameType = 2;
        return;
    }
    if (g_MatchWinner == g_ActiveSide + 1) {
        u32 i;
        s32 advanced;
        g_TotalScore += g_Score[g_ActiveSide];
        if ((s8)g_LampMatchPlayers < 0)
            g_RouteBranchFlagA = 1;
        if (g_FeverMode == 0)
            g_RouteBranchFlagB = 1;
        Match_StopAudio();
        if (g_RouteNode == 7 || g_RouteNode == 12 || g_RouteNode == 16) {
            Campaign_RecordClearUnlocks();
            g_GlobalState = 0x20;                /* autosave, then state 33: overlay mode 3, state 26 (ending) */
            g_FlowPhase = 0;
            g_AutosaveExitState = 0x21;
            g_AutosaveExitOverlayMode = 3;
            g_AutosaveExitNextState = 0x1A;
            return;
        }
        advanced = 0;
        g_CpuLevel += 10;
        g_StagesCleared += 1;
        for (i = 0; i < 3; i++) {
            if (g_RouteNode == Route_BranchTable[i].node) {
                if (g_RouteBranchFlagA != 0 || g_RouteBranchFlagB == 0) {
                    g_RouteNode = Route_BranchTable[i].next_b;
                    g_RouteBranchTaken[Route_BranchTable[i].record_index] = Route_BranchTable[i].record_b;
                } else {
                    g_RouteNode = Route_BranchTable[i].next_a;
                    g_RouteBranchTaken[Route_BranchTable[i].record_index] = Route_BranchTable[i].record_a;
                }
                g_RouteBranchFlagA = 0;
                g_RouteBranchFlagB = 0;
                advanced = 1;
                break;
            }
        }
        if (!advanced)
            g_RouteNode++;
        if (g_RouteNode == 9) {
            if (g_Save.route_cleared[g_RouteIndex] != 0 &&
                g_Save.unlock[Route_SecretCharacterByRoute[g_RouteIndex] - 10] == 0) {
                g_RouteNodeState[9] = 2;
                return;
            }
        }
        g_RouteNodeState[g_RouteNode] = 1;
        return;
    }
    if (g_RetryRequested != 0) {
        Sfx_StopAll();
        Match_ReplayReset();
        return;
    }
    Match_StopAudio();
    g_GlobalState = 0x21;
    g_NextOverlayMode = 4;
    g_TotalScore += g_Score[g_ActiveSide];
    if (g_SaveScoreThreshold < (u32)g_TotalScore)
        g_NextState = 0x1E;
    else
        g_NextState = 6;
}

extern u8 *g_StageObject;
extern s16 g_SinTable[];             /* 4096 entries, 4096 = 1.0 */
void Xa_Update(s32 waitStart);
void Sound_UpdateVoiceSlots(void);
void Frame_Begin(void);
void Match_Prepare(void);
void Match_Update(void);
void LoopSfx_UpdateFade(void);
void Pause_CheckOpen(void);
void SetTile(TILE *p);
/* no sibling calls: one shared epilogue keeps the C inside the retail 1208 bytes (pinned) */
void GameFlow_Update(void) __attribute__((optimize("no-optimize-sibling-calls")));

/* 80096E04 (1208 B) Retail: state 15, the 1P match driver. Every frame: XA, voice slots, frame start, the
 * loop-sound envelope; then phase 0 prepares the match, 2 finishes it, 1 runs it. While running: with stage
 * skip unlocked, holding Select (+0 bit 0) and pressing Start on the active pad before step 4 (not paused)
 * wins the stage outright (branch flag A set). A challenger (Start on the other pad before step 4, not
 * paused, not on stage object 11) fades XA and counts g_ChallengerFlag up by the frame step: the screen
 * brightens to white (255 * n / 90, at most 255) under the challenger text, whose brightness follows
 * sin(n * 2048 / 90) (at most 0x80); at 96 the match ends (phase 2). Otherwise Start opens the pause menu
 * before step 4, and on the result steps (6 after two sub-steps, or 7) Start ends the match. */
void GameFlow_Update(void)
{
    Xa_Update(g_XaWaitStart);
    Sound_UpdateVoiceSlots();
    Frame_Begin();
    LoopSfx_UpdateFade();
    switch (g_FlowPhase) {
    case 0:
        Match_Prepare();
        break;
    case 1:
        Match_Update();
        if (g_StageSkipEnabled != 0) {
            if (g_ChallengerFlag != 0)
                goto challenger;
            if (g_PauseActive == 0 && g_FlowStep < MATCH_STEP_SONG_END) {
                if ((g_Pad[g_ActiveSide].held & 1) && (g_Pad[g_ActiveSide].pressed & 0x800)) {
                    g_MatchWinner = g_ActiveSide + 1;
                    g_FlowPhase = 2;
                    g_RouteBranchFlagA = 1;
                    break;
                }
            }
        }
        if (g_ChallengerFlag == 0)
            goto normal;
    challenger: {
            s32 bright = (g_ChallengerFlag * 255) / 90;
            s32 text;
            DR_TPAGE *mode;
            TILE *tile;
            if (bright >= 0x100)
                bright = 0xFF;
            tile = (TILE *)g_PrimNext;
            mode = (DR_TPAGE *)tile;
            tile = (TILE *)((u8 *)tile + sizeof(DR_TPAGE));
            g_PrimNext = (u8 *)(tile + 1);
            SetDrawTPage(mode, 1, 1, 0x40);
            SetTile(tile);
            SetSemiTrans(tile, 1);
            tile->w = 0x200;
            tile->h = 0xF0;
            tile->b0 = bright;
            tile->g0 = bright;
            tile->r0 = bright;
            tile->x0 = 0;
            tile->y0 = 0;
            GF_ADD_PRIM(g_OrderingTableTop + 1, tile);
            GF_ADD_PRIM(g_OrderingTableTop + 1, mode);
            text = (g_SinTable[((g_ChallengerFlag << 11) / 90) & 0xFFF] * 192) / 4096;
            if (text > 0x80)
                text = 0x80;
            Font_DrawText((u8)text, (u8)text, (u8)text, (s16)((0x200 - Font_TextWidth((const char *)g_ChallengerTextSets[g_TextSetIndex][1], 1)) >> 1), 0x64, 0x10, 2, 1,
                          (const char *)g_ChallengerTextSets[g_TextSetIndex][1]);
            g_ChallengerFlag = (u8)g_ChallengerFlag + (u8)g_FrameStep;
            if (g_ChallengerFlag >= 0x60)
                g_FlowPhase = 2;
            goto pause;
        }
    normal:
        if (g_FlowStep >= MATCH_STEP_SONG_END)
            goto result;
        if (g_PauseActive == 0 && g_StageObject[0] != 0xB && (g_Pad[(s8)(g_ActiveSide ^ 1)].pressed & 0x800)) {
            g_ChallengerFlag = 1;
            Xa_RequestFade(0x43);
        }
    pause:
        if (g_FlowStep < MATCH_STEP_SONG_END && g_ChallengerFlag == 0)
            Pause_CheckOpen();
    result:
        if ((g_FlowStep == MATCH_STEP_FEVER_LOAD && g_FlowSubStep >= 2) || g_FlowStep == MATCH_STEP_FEVER_PLAY) {
            if (g_Pad[g_ActiveSide].pressed & 0x800)
                g_FlowPhase = 2;
        }
        break;
    case 2:
        GameFlow_FinishMatch();
        break;
    }
}

/* 800972BC (200 B) Retail: state 14, 1P story init. Stage skip stays enabled only when all eighteen
 * per-character clear flags of the save block (g_Save.cleared, +0x1F..+0x30) are set. */
/* NONMATCHING: 48 of 50 words. Only the order of the step/phase zero stores differs. */
void GameFlow_Init(void)
{
    u32 i;
    g_GameType = 1;
    g_UnknownE6CC = 0;
    Sound_SetReverb(3, 0x7F, 0x7F);
    g_XaWaitStart = 0;
    g_MatchMusicStarted = 0;
    g_ChallengerFlag = 0;
    g_RetryRequested = 0;
    g_StageSkipEnabled = 1;
    for (i = 0; i < 0x12; i++)
        if (g_Save.cleared[i] == 0) {
            g_StageSkipEnabled = 0;
            break;
        }
    g_FlowStep = 0;
    g_FlowPhase = 0;
    g_FlowSubStep = 0;
    g_GlobalState = 0xF;
}

/* 80097384 (248 B) Retail: the pressed buttons of the active side (VS: both sides ORed) into *pressed;
 * returns 1 when the pad(s) report status ok (low byte 0) and a digital/analog type (high nibble 4 or 7). */
s32 Pad_ReadPressedCheckConnected(u32 *pressed)
{
    s32 ok = 0;
    if (g_GameType == 2) {
        u32 st0, st1;
        *pressed = g_Pad[0].pressed | g_Pad[1].pressed;
        st0 = g_PadStatus[0];
        if ((st0 & 0xFF) == 0) {
            st1 = g_PadStatus[1];
            if ((st1 & 0xFF) == 0 && ((st0 >> 12) == 4 || (st0 >> 12) == 7) &&
                ((st1 >> 12) == 4 || (st1 >> 12) == 7))
                ok = 1;
        }
    } else {
        u32 st;
        *pressed = g_Pad[g_ActiveSide].pressed;
        st = g_PadStatus[g_ActiveSide];
        if ((st & 0xFF) == 0 && ((st >> 12) == 4 || (st >> 12) == 7))
            ok = 1;
    }
    return ok;
}

/* 8009747C (176 B) Retail: open the pause menu on Start, or when the pad read does not report a
 * connected pad (return value other than 1): XA fades over 60 frames, all SFX stop, the pause sound plays,
 * the beat tick counters reset. */
void Pause_CheckOpen(void)
{
    u32 pressed;
    if (g_PauseActive == 0) {
        s32 r = Pad_ReadPressedCheckConnected(&pressed);
        if ((pressed & 0x800) || r != 1) {
            Xa_RequestFade(0x3C);
            Sfx_StopAll();
            Sfx_Play(0x10B, -1, -1, -1);
            g_BeatTick = 0;
            g_BeatAheadTick = 0;
            g_JudgeTick = 0;
            g_BarTick = 0;
            g_FlowSubStep = 0;
            g_PauseActive = 1;
            g_PauseChoice = 0;
        }
    }
}


/* 8009752C (384 B) Retail: the pause menu. Up (0x1000) picks RETRY (0), down (0x4000) QUIT (1), both
 * together nothing; a change plays sound 0x18 and restarts the sub-step counter. Circle/Start (0x840):
 * RETRY replays the match (retry flag), QUIT leaves for the title menu (state 33 -> mode 4, state 6). */
void Pause_UpdateMenu(void)
{
    u32 pressed;
    s8 prev;
    g_FlowSubStep += g_FrameStep;
    Pad_ReadPressedCheckConnected(&pressed);
    prev = (s8)g_PauseChoice;
    if ((pressed & 0x5000) != 0x5000) {
        if (pressed & 0x1000)
            g_PauseChoice = 0;
        else if (pressed & 0x4000)
            g_PauseChoice = 1;
    }
    if (prev != (s8)g_PauseChoice) {
        Sfx_Play(0x18, -1, -1, -1);
        g_FlowSubStep = 0;
    }
    RetryMenu_Draw(g_PauseChoice);
    if (pressed & 0x840) {
        Frame_EndCleanup();
        if ((s8)g_PauseChoice == 0) {
            Sfx_StopAll();
            Sfx_Play(0x17, -1, -1, -1);
            g_RetryRequested = 1;
            Match_ReplayReset();
        } else {
            Sound_CloseBanksFrom(2);
            Sfx_Play(0x17, -1, -1, -1);
            g_UnknownE6B4 = 1;
            Sound_SetMixLevel(0, 0);
            g_GlobalState = 0x21;
            g_NextOverlayMode = 4;
            g_NextState = 6;
        }
        g_FlowPhase = 0;
        g_FlowStep = 0;
        g_FlowSubStep = 0;
    }
}

/* 800976AC (40 B) Retail: vibrate the pad of the dancer's port (actor byte +5) for 8 frames. */
void Dancer_StartVibration(Actor *actor)
{
    Pad_SetVibration(1, actor->side, 8);
}

/* 800976D4 / 800976DC (8 B each) Retail: empty. The character overlays (BUST2.BIN entries 87..122 and
 * 159..194) call them, with the actor in a0, from the two animation-event cases next to the one calling
 * Dancer_StartVibration, under the same guard (actor +7 == 0, game type 1 or 2): two more pad vibration
 * events whose retail bodies are empty. Nothing else references them. */
void Dancer_VibrationEventB(Actor *actor) {
}

void Dancer_VibrationEventC(Actor *actor) {
}

/* 800976E4 (148 B) Retail: reset the loop-sound envelope (mode -1) and start the two loop sounds
 * (slot 15 id 12, slot 16 id 13 at the current volume). */
void LoopSfx_StartPair(void)
{
    g_LoopSfxFadeEnd = 0;
    g_LoopSfxFadeTarget = 0;
    g_LoopSfxVolume = 0;
    g_LoopSfxFadeStart = 0;
    g_LoopSfxFadeMode = -1;
    g_LoopSfxFadeDuration = g_LoopSfxFadeElapsed = 0;
    Sfx_PlayInSlot(15, 12, 0, 0, -1);
    Sfx_PlayInSlot(16, 13, 0, g_LoopSfxVolume, -1);
}

/* 80097778 (60 B) Retail: loop-sound envelope mode 0 (swell to target, then to end). */
void LoopSfx_FadeSwell(s16 duration, u8 target, u8 end)
{
    g_LoopSfxFadeMode = 0;
    g_LoopSfxFadeTarget = target;
    g_LoopSfxFadeEnd = end;
    g_LoopSfxFadeElapsed = 0;
    g_LoopSfxFadeDuration = duration;
    g_LoopSfxFadeStart = g_LoopSfxVolume;
}

/* 800977B4 (64 B) Retail: loop-sound envelope mode 1 (fade up to target). */
void LoopSfx_FadeUp(s16 duration, u8 target)
{
    g_LoopSfxFadeMode = 1;
    g_LoopSfxFadeTarget = target;
    g_LoopSfxFadeEnd = 0;
    g_LoopSfxFadeElapsed = 0;
    g_LoopSfxFadeDuration = duration;
    g_LoopSfxFadeStart = g_LoopSfxVolume;
}

/* 800977F4 (64 B) Retail: loop-sound envelope mode 2 (fade down to target). */
void LoopSfx_FadeDown(s16 duration, u8 target)
{
    g_LoopSfxFadeMode = 2;
    g_LoopSfxFadeTarget = target;
    g_LoopSfxFadeEnd = 0;
    g_LoopSfxFadeElapsed = 0;
    g_LoopSfxFadeDuration = duration;
    g_LoopSfxFadeStart = g_LoopSfxVolume;
}

void Sfx_SetSlotVolume(s32 slot, s32 left, s32 right);

/* 80097834 (632 B) Retail: one frame of the loop-sound envelope (mode -1 = idle). Past the duration the
 * envelope ends. Mode 1 rises start -> target while below the target; mode 2 falls start -> end while above
 * the target; mode 0 rises start -> target over the first half (only while below the target), then falls
 * target -> end over the second. Progress is (t << 12) / span, the volume k * delta / 4096 (signed) plus
 * the base, sent to slot 15 (left) and slot 16 (right). Division by a zero span traps as in retail. */
/* NONMATCHING: 156 of 158 words. One temporary is in v0 instead of v1. */
void LoopSfx_UpdateFade(void)
{
    s16 half;
    s32 vol, k;
    if (g_LoopSfxFadeMode == -1)
        return;
    g_LoopSfxFadeElapsed++;
    if (g_LoopSfxFadeElapsed > g_LoopSfxFadeDuration) {
        g_LoopSfxFadeMode = -1;
        return;
    }
    switch (g_LoopSfxFadeMode) {
    case 0:
        half = g_LoopSfxFadeDuration / 2;
        if (g_LoopSfxFadeElapsed < half) {
            if (g_LoopSfxVolume >= g_LoopSfxFadeTarget)
                return;
            vol = g_LoopSfxFadeElapsed << 12;
            k = vol / half;
            vol = k;
            vol *= (g_LoopSfxFadeTarget - g_LoopSfxFadeStart);
            vol = vol / 4096;
            vol += g_LoopSfxFadeStart;
            Sfx_SetSlotVolume(15, (s16)vol, 0);
            Sfx_SetSlotVolume(16, 0, (s16)vol);
            g_LoopSfxVolume = vol;
        } else {
            vol = (g_LoopSfxFadeElapsed - half) << 12;
            k = vol / half;
            vol = 0x1000 - k;
            vol *= (g_LoopSfxFadeTarget - g_LoopSfxFadeEnd);
            vol = vol / 4096;
            vol += g_LoopSfxFadeEnd;
            Sfx_SetSlotVolume(15, (s16)vol, 0);
            Sfx_SetSlotVolume(16, 0, (s16)vol);
            g_LoopSfxVolume = vol;
        }
        break;
    case 1:
        if (g_LoopSfxVolume >= g_LoopSfxFadeTarget) {
            g_LoopSfxFadeMode = -1;
            return;
        }
        vol = g_LoopSfxFadeElapsed << 12;
            k = vol / g_LoopSfxFadeDuration;
            vol = k;
            vol *= (g_LoopSfxFadeTarget - g_LoopSfxFadeStart);
            vol = vol / 4096;
            vol += g_LoopSfxFadeStart;
        Sfx_SetSlotVolume(15, (s16)vol, 0);
            Sfx_SetSlotVolume(16, 0, (s16)vol);
            g_LoopSfxVolume = vol;
        break;
    case 2:
        if (g_LoopSfxVolume <= g_LoopSfxFadeTarget) {
            g_LoopSfxFadeMode = -1;
            return;
        }
        vol = g_LoopSfxFadeElapsed << 12;
            k = vol / g_LoopSfxFadeDuration;
            vol = 0x1000 - k;
            vol *= (g_LoopSfxFadeStart - g_LoopSfxFadeEnd);
            vol = vol / 4096;
            vol += g_LoopSfxFadeEnd;
        Sfx_SetSlotVolume(15, (s16)vol, 0);
            Sfx_SetSlotVolume(16, 0, (s16)vol);
            g_LoopSfxVolume = vol;
        break;
    }
}

/* 80097AAC (104 B) Retail: play the queued sound in slot 14 on a beat with index % 4 == 2. */
void Sfx_PlayQueuedOnBeat(void)
{
    if ((u16)g_QueuedBeatSound != 0xFFFF && ((u16)g_BeatIndex & 3) == 2) {
        Sfx_PlayInSlot(14, (u16)g_QueuedBeatSound, -1, -1, -1);
        g_QueuedBeatSound = -1;
    }
}

extern Actor *g_Actors[];             /* 8-byte record per side: +0 actor pointer */
extern u8 *g_StageObject;
extern u8 g_PanderStageEvent;        /* 801E53C7: Pander's stage (object 6) overlay byte, 1 during its stage event */
extern s8 g_HypeVoiceDone;
extern u8 g_TurnOwner;
s32 rand(void);

/* 80097B14 (300 B) Retail: Hiro's (actor byte +4 == 8) voice line for a side. On Pander's stage (object 6)
 * while its stage event runs and the hype voice is not yet done, and elsewhere: the side's own turn (turn
 * owner = other side + 1) plays 0x180C/0x180D, otherwise one of 0x1806..0x180B; else 0x180E/0x180F. Signed
 * rand() %. */
void Hiro_PlayVoice(s32 side)
{
    s32 id;
    if (g_Actors[side * 2]->character != 8)
        return;
    if (g_StageObject[0] == 6 && (g_PanderStageEvent == 0 || g_HypeVoiceDone != 0))
        id = rand() % 2 + 0x180E;
    else if (g_TurnOwner == (side ^ 1) + 1)
        id = rand() % 2 + 0x180C;
    else
        id = rand() % 6 + 0x1806;
    Sfx_Play(id & 0xFFFF, -1, -1, -1);
}

/* 80097C40 (88 B) Retail: the gauge marks in bar ticks around the judged beat. The offset and the bar
 * length are read as bytes (lbu), as retail does. */
void TimingGauge_BuildTimes(void)
{
    u8 at, good, perfect;
    g_GaugeTime[0] = 0;
    at = *(u8 *)&g_BarJudgeOffset;
    good = g_JudgeWindowGood;
    perfect = g_JudgeWindowPerfect;
    g_GaugeTime[1] = at - good;
    g_GaugeTime[2] = at - perfect;
    g_GaugeTime[3] = at;
    g_GaugeTime[4] = at + perfect;
    g_GaugeTime[5] = at + good;
    g_GaugeTime[6] = *(u8 *)&g_BarFrames;
}

/* 80097C98 (112 B) Retail: mark i in pixels = (width * time[i] + time[3]/2) / time[3] (signed div). */
void TimingGauge_ScaleToPixels(s32 width)
{
    u32 i;
    for (i = 0; i < 7; i++)
        g_GaugeX[i] = (width * g_GaugeTime[i] + (g_GaugeTime[3] >> 1)) / g_GaugeTime[3];
}

/* 80097D08 (152 B) Retail: interpolate a bar tick to a gauge x between the marks; past the last mark,
 * the last mark's x. */
s32 TimingGauge_TimeToX(s32 t)
{
    s32 i;
    for (i = 1; i < 7; i++) {
        s32 hi = g_GaugeTime[i];
        if (t < hi) {
            s32 x0 = g_GaugeX[i - 1], lo = g_GaugeTime[i - 1];
            s32 span = hi - lo;
            return x0 + ((t - lo) * (g_GaugeX[i] - x0) + (span >> 1)) / span;
        }
    }
    return g_GaugeX[6];
}

extern s16 g_FramesSinceAheadBeat;
extern u8 g_CommandsStarted;

/* 80097DA0 (608 B) Retail: the command frame, seven semi-transparent 28x17 sprites from x (a 1-pixel gap
 * before the last). Pieces 1..4 and 5 use other texture cells than 0 and 6. Within 5 frames of a
 * look-ahead beat (once commands run), the cluts shift one row up: the last piece's on beat 0 of 4, the
 * others' on the other beats. Each sprite and its DR_TPAGE go into ordering table slot 3. */
void Hud_DrawCommandFrame(s32 x, s32 y)
{
    u16 tpage = g_HudSprites[0].tpage;
    s32 k;
    s32 shiftOther = 0, shiftLast = 0;
    u32 phase = g_BeatAheadIndex & 3;
    s32 px;
    s32 i;
    if (g_CommandsStarted != 0 && g_FramesSinceAheadBeat < 5) {
        if (phase == 0)
            shiftLast = -1;
        else
            shiftOther = -1;
    }
    px = x;
    i = 0;
    for (; i < 7; i++) {
        u16 clut;
        u8 u, v, u0, v0;
        DR_TPAGE *mode;
        SPRT *sprt;
        if (i == 6) {
            clut = ((shiftLast + 5) << 6) + g_HudSprites[3].clut;
            px++;
        } else {
            clut = g_HudSprites[3].clut + ((shiftOther + 3) << 6);
        }
        u0 = g_HudSprites[0].u;
        v0 = g_HudSprites[0].v;
        u = u0 + 0x96;
        v = v0 + 0x4D;
        if ((u32)(i - 1) < 4) {
            u = u0 + 0x88;
            v = v0 + 0x70;
        } else if (i == 5) {
            u = u0 + 0xA8;
            v = v0 + 0x70;
        }
        sprt = (SPRT *)g_PrimNext;
        mode = (DR_TPAGE *)sprt;
        sprt = (SPRT *)((DR_TPAGE *)sprt + 1);
        g_PrimNext = (u8 *)(sprt + 1);
        SetSprt(sprt);
        SetSemiTrans(sprt, 1);
        sprt->r0 = 0x7F;
        sprt->g0 = 0x7F;
        sprt->b0 = 0x7F;
        sprt->x0 = px;
        sprt->y0 = y;
        sprt->u0 = u;
        sprt->v0 = v;
        sprt->clut = clut;
        sprt->w = 0x1C;
        sprt->h = 0x11;
        SetDrawTPage(mode, 1, 1, tpage);
        px += 0x1C;
        GF_ADD_PRIM(g_OrderingTableTop + 3, sprt);
        GF_ADD_PRIM(g_OrderingTableTop + 3, mode);
    }
}

extern u8 g_SectionTurn;
extern s16 g_FramesSinceBar;
extern u8 TimingGauge_ColorTimeMarker[], TimingGauge_ColorInputMarker[];
extern u8 TimingGauge_ColorWindow[], TimingGauge_ColorWindowFlash[];
void Tile_AddRect(s16 *rect, u8 *color, u32 *ot);

/* 80098000 (468 B) Retail: the practice timing gauge at (x, y). In Practice past beat 0 on a section turn:
 * the time marker (2x3) at the bar tick's x. Once commands run: the side's input marker (2x3); a fresh
 * input tick (>= 0) is converted and cached at +0xA, else the cached x is used (unsigned < 197). Then the
 * judge window from mark 1 to mark 5 (3 high), flashing when flash > 0. All into ordering table slot 3. */
void TimingGauge_Draw(s32 x, s32 y, s32 side, s32 flash)
{
    s16 rect[4];
    if (g_GameType == 3 && g_BeatIndex > 0 && g_SectionTurn != 0) {
        s32 px = TimingGauge_TimeToX(g_FramesSinceBar);
        if (px < 0xC5) {
            rect[0] = x + px;
            rect[1] = y;
            rect[2] = 2;
            rect[3] = 3;
            Tile_AddRect(rect, TimingGauge_ColorTimeMarker, g_OrderingTableTop + 3);
        }
    }
    if (g_CommandsStarted != 0) {
        s32 px;
        if (g_SideAnim[side].input_time >= 0) {
            px = TimingGauge_TimeToX(g_SideAnim[side].input_time);
            g_SideAnim[side].input_gauge_x = px;
        } else {
            px = g_SideAnim[side].input_gauge_x;
        }
        if ((u32)px < 0xC5) {
            rect[0] = x + px;
            rect[1] = y;
            rect[2] = 2;
            rect[3] = 3;
            Tile_AddRect(rect, TimingGauge_ColorInputMarker, g_OrderingTableTop + 3);
        }
    }
    rect[1] = y;
    rect[3] = 3;
    rect[0] = g_GaugeX[1] + x;
    rect[2] = g_GaugeX[5] - g_GaugeX[1] + 1;
    if (flash > 0)
        Tile_AddRect(rect, TimingGauge_ColorWindowFlash, g_OrderingTableTop + 3);
    else
        Tile_AddRect(rect, TimingGauge_ColorWindow, g_OrderingTableTop + 3);
}

extern u8 TimingGauge_ColorBase[];

/* 800981D4 (1084 B) Retail: one side's command row: the zero-terminated button list drawn right to left
 * from x + 0xAD (30 px for the first step, 28 after), 21x13 sprites at y + 2. Shade: 0 when the side's
 * progress (+0x10, signed) is negative, else 0x80 for buttons not yet reached (progress < count - i) and the
 * first, 0x40 for those done. Then the command frame; in Practice the timing gauge below it (flash held 60
 * frames, +0xF, while +0xE is set and commands run) and its 188x3 base. Retail quirks kept: the X and Square
 * (0x80/0x10) glyphs use absolute texture u/v, and an unknown button reuses the previous button's u/v
 * (on the first button the caller's registers: here 0). Retail spills all four arguments to their home slots. */
/* NONMATCHING: 267 of 271 words. The address of g_PrimNext is in a2 instead of v1. */
void Hud_DrawCommandRow(s32 x, s32 y, u16 *buttons, s32 side)
{
    s32 n, i, px;
    s32 u, v;
    n = 0;
    while (buttons[n] != 0)
        n++;
    px = x + 0xAD;
    for (i = 0; i < n; i++) {
        u16 clut = g_HudSprites[3].clut;
        s32 row = 0;
        s32 shade;
        u16 tpage;
        SideAnim *a;
        s32 k;
        DR_TPAGE *mode;
        SPRT *sprt;
        switch ((u32)buttons[i]) {
        case 0x4000:
            row = 1;
            clut = g_HudSprites[9].clut;
            u = g_HudSprites[0].u + 0xC2;
            v = g_HudSprites[0].v + 0x40;
            break;
        case 0x8000:
            row = 2;
            clut = g_HudSprites[9].clut;
            u = g_HudSprites[0].u + 0x96;
            v = g_HudSprites[0].v + 0x40;
            break;
        case 0x2000:
            row = 3;
            clut = g_HudSprites[9].clut;
            u = g_HudSprites[0].u + 0x80;
            v = g_HudSprites[0].v + 0x40;
            break;
        case 0x1000:
            clut = g_HudSprites[9].clut;
            u = g_HudSprites[0].u + 0xAC;
            v = g_HudSprites[0].v + 0x40;
            break;
        case 0x20:
            u = g_HudSprites[0].u + 0xD8;
            v = g_HudSprites[0].v + 0x40;
            break;
        case 0x40:
            u = g_HudSprites[0].u + 0x80;
            v = g_HudSprites[0].v + 0x4D;
            break;
        case 0x10:
            u = 0xB6;
            v = 0x4D;
            clut = g_HudSprites[4].clut;
            row = 0xE;
            break;
        case 0x80:
            u = 0xCC;
            v = 0x4D;
            clut = g_HudSprites[4].clut;
            row = 0xE;
            break;
        }
        shade = 0x80;
        if (g_SideAnim[side].steps_entered < 0)
            shade = 0;
        else if (g_SideAnim[side].steps_entered >= n - i && i > 0)
            shade = 0x40;
        sprt = (SPRT *)g_PrimNext;
        mode = (DR_TPAGE *)sprt;
        sprt = (SPRT *)((DR_TPAGE *)sprt + 1);
        g_PrimNext = (u8 *)(sprt + 1);
        SetSprt(sprt);
        tpage = g_HudSprites[0].tpage;
        sprt->r0 = shade;
        sprt->g0 = shade;
        sprt->b0 = shade;
        sprt->x0 = px;
        sprt->y0 = y + 2;
        sprt->u0 = u;
        sprt->v0 = v;
        sprt->clut = clut + (row << 6);
        sprt->w = 0x15;
        sprt->h = 0xD;
        SetDrawTPage(mode, 1, 1, tpage);
        GF_ADD_PRIM(g_OrderingTableTop + 3, sprt);
        GF_ADD_PRIM(g_OrderingTableTop + 3, mode);
        if (i == 0)
            px -= 0x1E;
        else
            px -= 0x1C;
    }
    Hud_DrawCommandFrame(x, y);
    if (g_GameType == 3) {
        s16 rect[4];
        if (g_SideAnim[side].gauge_flash_req != 0 && g_CommandsStarted != 0)
            g_SideAnim[side].gauge_flash_timer = 0x3C;
        TimingGauge_Draw(x + 2, y + 0x13, side, g_SideAnim[side].gauge_flash_timer);
        rect[0] = x;
        rect[1] = y + 0x13;
        rect[2] = 0xBC;
        rect[3] = 3;
        Tile_AddRect(rect, TimingGauge_ColorBase, g_OrderingTableTop + 3);
    }
}

/* 80098610 (152 B) Retail: a DR_TPAGE (dither, draw on display, texture page 0) linked into ordering
 * table slot 3 of the top table. */
void Hud_AddResetDrawMode(void)
{
    u8 *next = g_PrimNext;
    DR_TPAGE *p = (DR_TPAGE *)next;
    next += sizeof(DR_TPAGE);
    g_PrimNext = next;
    SetDrawTPage(p, 1, 1, GetTPage(0, 0, 0, 0));
    GF_ADD_PRIM(g_OrderingTableTop + 3, p);
}

/* 800986A8 (152 B) Retail: tier = number of thresholds (scaled by the chart's scoring beats / 256,
 * signed) the score reaches, compared unsigned; stored as the side's level. */
void Score_UpdateTier(s32 side)
{
    u32 score = g_Score[side];
    u32 tier = 0;
    while (tier < 4 && !(score < (u32)((g_ScoreTierThresholds[tier] * g_ChartScoringBeats) / 256)))
        tier++;
    g_MatchSide[side].level = tier;
}

/* 80098740 (244 B) Retail: after 120 frames (sub-step counter) the match counts as started; start the
 * stage's XA track, then wait for the stream to pass the start snapshot (unsigned) -> match step 1. */
void Match_StartMusic(void)
{
    s16 playing;
    s32 n = g_FlowSubStep + g_FrameStep;
    g_FlowSubStep = n;
    if (!(n < 0x78) && g_MatchMusicStarted == 0) {
        g_MatchMusicStarted = 1;
        g_UnknownE6CC = 2;
    }
    playing = g_XaTrackPlaying;
    g_XaClock = 0;
    if (playing == -1) {
        u8 stage = g_SceneStage;
        Xa_ApplyTrackVolume(stage);
        Xa_Play(stage, 0);
        g_XaStartSnapshot = g_XaStartPos;
    } else if (g_XaStartSnapshot < g_XaCurPos) {
        g_XaWaitStart = 0;
        g_MatchMusicStarted = 1;
        g_FlowStep = MATCH_STEP_WAIT_FIRST_BEAT;
        g_UnknownE6CC = 2;
    }
}

/* 80098834 (48 B) Retail: match step 1 -> 2 once the XA clock reaches the chart's first beat frame. */
void Match_WaitIntroTime(void)
{
    if (g_ChartFirstBeatFrame <= g_XaClock)
        g_FlowStep = MATCH_STEP_INTRO_BEATS;
}

/* 80098864 (48 B) Retail: match step 2 -> 3 once the look-ahead beat index reaches the intro beats. */
void Match_WaitBeatIndex(void)
{
    if (g_ChartIntroBeats <= g_BeatAheadIndex)
        g_FlowStep = MATCH_STEP_DANCE;
}

/* 80098894 (56 B) Retail: past the chart's last beat: step 4, sub-step 0. */
void Match_WaitBeatPassed(void)
{
    if (g_ChartTotalBeats < g_BeatIndex) {
        g_FlowSubStep = 0;
        g_FlowStep = MATCH_STEP_SONG_END;
    }
}

extern u8 g_MatchEndReady[2];        /* 801CC4D8: per side, its result animation may start */
extern u8 g_WinPoseCount[];          /* 80052B5C: win poses by character kind */
extern s16 g_ResultClip[2];          /* 801CC4F8 */
extern u8 MatchEnd_WinnerPoseFlags[];  /* 8009ED24: [winner - 1][side] */
extern s8 g_Stage11Side;             /* 801EA08C */
extern u16 g_WinnerVoiceId[];        /* 8005279C: by character */
extern SoundSlot g_SoundSlots[];     /* 8006EEE8 */
extern u8 g_SideAnimCtrl[];
extern u8 g_FeverMode;
s32 Actor_GetAnimStatus(void *ctrl);
void LoopSfx_FadeSwell(s16 duration, u8 target, u8 end) __attribute__((noinline));

/* 800988CC (1592 B) Retail: match step 4, decide the winner (sub-steps). 0: ready flags clear (Practice: the
 * idle side is ready) -> 1. 1: once both sides' animations allow it (not Practice, no winner yet): winner by
 * score (signed; equal = 3, draw); per side a result clip: the winner's flagged sides a random win pose
 * (0x8C + rand() % the winner kind's pose count), a draw's second side the first's other pose (0x96..0x98),
 * else 0x96 + rand() % 3. Fever: the high score (1P: the player's, 0 when lost) and the low score must reach
 * 24000/256 x scoring beats, and stage 11 never (a draw there neither sets it; otherwise mode 1 is set and the
 * stage 11 side opposite the winner gets clip 0); mode 2 when the scores are within 1000 -> 2. 2: -> 3, a draw
 * -> 6. 3: VS the winner's voice and the loop sounds swell -> 4; 1P the win (0x101, swell) or lose (0x102)
 * voice -> 5. 4: once slot 14 is free, voice 0x1A08 (characters 10 and 14) or 0x100 -> 5. 5: once slot 14 is
 * free -> 6. */
void MatchEnd_DecideWinner(void)
{
    switch (g_FlowSubStep) {
    case 0:
        g_MatchEndReady[0] = 0;
        g_MatchEndReady[1] = 0;
        if (g_GameType == 3)
            g_MatchEndReady[(s8)(g_ActiveSide ^ 1)] = 1;
        g_FlowSubStep = 1;
        /* fall through */
    case 1: {
        s32 i, hi, lo, thr;
        if (Actor_GetAnimStatus(g_SideAnimCtrl) & 1)
            g_MatchEndReady[0] = 1;
        if (Actor_GetAnimStatus(g_SideAnimCtrl + 0x98) & 1)
            g_MatchEndReady[1] = 1;
        if (g_MatchEndReady[0] == 0 || g_MatchEndReady[1] == 0 || g_GameType == 3 || g_MatchWinner != 0)
            break;
        if (g_Score[0] == g_Score[1])
            g_MatchWinner = 3;
        else if ((s32)g_Score[1] < (s32)g_Score[0])
            g_MatchWinner = 1;
        else
            g_MatchWinner = 2;
        for (i = 0; i < 2; i++) {
            u8 w = g_MatchWinner;
            s32 r;
            if (MatchEnd_WinnerPoseFlags[i + (w - 1) * 2] != 0) {
                r = rand() % g_WinPoseCount[g_Actors[(g_MatchWinner - 1) * 2]->character] + 0x8C;
                g_ResultClip[i] = r;
            } else if (w == 3 && i != 0) {
                r = rand() & 1;
                if (r >= g_ResultClip[0] - 0x96)
                    r++;
                g_ResultClip[1] = r + 0x96;
            } else {
                g_ResultClip[i] = rand() % 3 + 0x96;
            }
        }
        if (g_GameType == 1) {
            s32 side = g_ActiveSide;
            hi = g_Score[side];
            lo = g_Score[(s8)(g_ActiveSide ^ 1)];
            if (g_MatchWinner != side + 1) {
                hi = 0;
                lo = 0;
            }
        } else if ((s32)g_Score[0] < (s32)g_Score[1]) {
            hi = g_Score[1];
            lo = g_Score[0];
        } else {
            hi = g_Score[0];
            lo = g_Score[1];
        }
        thr = (g_ChartScoringBeats * 24000) / 256;
        if (hi >= thr && !(g_StageObject[0] == 11 && g_MatchWinner == 3)) {
            g_FeverMode = 1;
            if (g_StageObject[0] == 11 && g_Stage11Side == ((g_MatchWinner - 1) ^ 1))
                g_ResultClip[g_Stage11Side] = 0;
            if (g_StageObject[0] != 11 && lo >= (g_ChartScoringBeats * 24000) / 256) {
                s32 d = g_Score[0] - g_Score[1];
                if ((d < 0 ? -d : d) < 1000)
                    g_FeverMode = 2;
            }
        }
        g_FlowSubStep = 2;
        break;
    }
    case 2:
        g_FlowSubStep = 3;
        if (g_MatchWinner == 3)
            g_FlowSubStep = 6;
        break;
    case 3:
        if (g_GameType == 2) {
            Sfx_PlayInSlot(0xE, g_WinnerVoiceId[g_PlayerCharacter[g_MatchWinner - 1]], -1, -1, -1);
            LoopSfx_FadeSwell(0x64, 0x55, 0x14);
            g_FlowSubStep = 4;
        } else {
            s32 w1 = g_MatchWinner - 1;
            if (w1 == g_ActiveSide) {
                Sfx_PlayInSlot(0xE, 0x101, -1, -1, -1);
                LoopSfx_FadeSwell(0x64, 0x55, 0x14);
            } else if (w1 == (s8)(g_ActiveSide ^ 1)) {
                Sfx_PlayInSlot(0xE, 0x102, -1, -1, -1);
            }
            g_FlowSubStep = 5;
        }
        break;
    case 4:
        if (g_SoundSlots[14].id == 0xFFFF) {
            s32 c = g_PlayerCharacter[g_MatchWinner - 1];
            if (c == 10 || c == 14)
                Sfx_PlayInSlot(0xE, 0x1A08, -1, -1, -1);
            else
                Sfx_PlayInSlot(0xE, 0x100, -1, -1, -1);
            g_FlowSubStep = 5;
        }
        break;
    case 5:
        if (g_SoundSlots[14].id == 0xFFFF)
            g_FlowSubStep = 6;
        break;
    }
}

extern u8 g_MatchFinished;           /* 8005FC02 */
extern u8 g_SideAnimCtrl[];          /* 80060CC8: two 0x98-byte animation controllers */
extern s32 g_WaitCondE520;          /* 8005E520 */
extern u8 g_FeverMode;               /* 8005FBB0 */
s32 Actor_GetAnimStatus(void *ctrl); /* 80027A80 */
/* calls, as in retail (inlining would not fit the retail code area) */
void LoopSfx_FadeDown(s16 duration, u8 target) __attribute__((noinline));
void LoopSfx_FadeSwell(s16 duration, u8 target, u8 end) __attribute__((noinline));

/* 80098F04 (280 B) Retail: match step 5. Once the XA track has ended the match counts as finished; when
 * both dancers' animations are idle (status bit 0), voice slots 14, 17 and 18 are free and the E520 wait
 * flag is clear: Fever mode -> step 6 (sub-step 0); otherwise the loop sounds fade down and a 1P match the
 * active side lost -> step 8, anything else -> step 9. */
void MatchEnd_WaitIdleAndBranch(void)
{
    if (g_XaTrackPlaying != -1)
        return;
    g_MatchFinished = 1;
    if (!(Actor_GetAnimStatus(g_SideAnimCtrl) & 1))
        return;
    if (!(Actor_GetAnimStatus(g_SideAnimCtrl + 0x98) & 1))
        return;
    if (g_SoundSlots[14].id != 0xFFFF || g_SoundSlots[17].id != 0xFFFF || g_SoundSlots[18].id != 0xFFFF)
        return;
    if (g_WaitCondE520 != 0)
        return;
    if (g_FeverMode != 0) {
        g_FlowSubStep = 0;
        g_FlowStep = MATCH_STEP_FEVER_LOAD;
        return;
    }
    LoopSfx_FadeDown(0x32, 7);
    if (g_GameType == 1 && g_ActiveSide != g_MatchWinner - 1)
        g_FlowStep = MATCH_STEP_CONTINUE;
    else
        g_FlowStep = MATCH_STEP_EXIT;
}

extern Actor *g_Actors[];             /* 80060E30: 8-byte records, +0 the actor */
extern Actor *g_FeverDancer;          /* 8008A31C */
extern s32 g_FeverParam;             /* 8008A30C */
extern u8 g_FeverStarted;            /* 8005FC81 */
s32 Fever_LoadStep(s32 step);        /* 800313EC: 0 when the load step has finished */
void Chart_Load(s32 chart) __attribute__((noinline));

/* 8009901C (372 B) Retail: match step 6, Fever Time load (sub-steps). 0: once the XA track has ended,
 * the winner becomes the Fever dancer, the loser's +0x824 record supplies the Fever parameter (+8), load
 * step 0. 1: load step 1 until done, then XA track 0x1C. 2: XA clock reset; once the stream passes the
 * start snapshot (unsigned), chart 12 loads, Fever starts -> step 7, loop sounds fade down. */
void FeverTime_Begin(void)
{
    switch (g_FlowSubStep) {
    case 0:
        if (g_XaTrackPlaying == -1) {
            g_FeverDancer = g_Actors[((g_MatchWinner - 1) & 1) * 2];
            g_FeverParam = *(s32 *)((u8 *)g_Actors[(g_MatchWinner & 1) * 2]->clip_tables[1] + 8);   /* the clip-table record's layout is not established */
            Fever_LoadStep(0);
            g_FlowSubStep = 1;
        }
        break;
    case 1:
        if (Fever_LoadStep(1) == 0) {
            Xa_ApplyTrackVolume(0x1C);
            Xa_Play(0x1C, 0);
            g_XaWaitStart = 1;
            g_FlowSubStep = 2;
            g_XaStartSnapshot = g_XaStartPos;
        }
        break;
    case 2:
        g_XaClock = 0;
        if (g_XaStartSnapshot < g_XaCurPos) {
            g_XaWaitStart = 0;
            g_QueuedBeatSound = -1;
            Chart_Load(0xC);
            g_FeverStarted = 1;
            g_FlowSubStep = 0;
            g_FlowStep = MATCH_STEP_FEVER_PLAY;
            LoopSfx_FadeDown(0x32, 0x14);
        }
        break;
    }
}

void Hud_DrawJitterWord(void);

/* 80099190 (224 B) Retail: Fever Time sub-steps. 0: the jitter word while the chart's first beat frame is
 * below 181, sub-step 1 once the XA clock reaches it. 4: XA fades over 80 frames, the loop sounds swell
 * (80, 0x55, 7) -> 5. 5: once the XA track has ended -> match step 9. */
void FeverTime_Update(void)
{
    switch (g_FlowSubStep) {
    case 0:
        if (g_ChartFirstBeatFrame < 0xB5)
            Hud_DrawJitterWord();
        if (!(g_XaClock < g_ChartFirstBeatFrame))
            g_FlowSubStep = 1;
        break;
    case 4:
        Xa_RequestFade(0x50);
        LoopSfx_FadeSwell(0x50, 0x55, 7);
        g_FlowSubStep = 5;
        /* fall through */
    case 5:
        if (g_XaTrackPlaying == -1)
            g_FlowStep = MATCH_STEP_EXIT;
        break;
    }
}

/* 80099270 (16 B) Retail. */
void Match_SetExitPhase(void)
{
    g_FlowPhase = 2;
}

extern u8 Cmd_BothTurnPairTable[];   /* both-turn command pairs, 2 per special id */
extern s16 g_SectionBeatsLeft;
extern u8 g_SectionTurn, g_CommandsStarted, g_InputWindowDelay;
extern u8 g_SpecialStartIds[][8];    /* start ids per section length class */
extern u8 g_CmdByLevel[];            /* command id by level */
extern u8 Cmd_OwnTurnNextSpecial[31];   /* 8009ECF0: [last special - 0x32] the special that continues it, 0 none */
extern u8 g_RouteBranchFlagB;
extern u16 **g_CommandTableShort[], **g_CommandTableLong[];   /* [char * 8 + mode * 2 + side][id] button lists */
typedef u16 **CommandTable[4][2];     /* one character: [command mode][side] */
void PadJudge_OpenWindow(s32 delay);

/* the class of a section by its beats left: 6..9 is 1, 14..17 is 2, all others 0 */
static inline s32 Command_LengthClass(s16 left)
{
    if (left < 6)
        return 0;
    if (left < 10)
        return 1;
    if (left < 14)
        return 0;
    return (left < 0x12) * 2;
}

/* 80099280 (1224 B) Retail: choose each side's next command (Practice: the active side only), command_id.
 * 0 while the side sits out, or once commands started (beats left < 4 or no turn); the both-turn section
 * (turn 3) takes a pair-table entry of the side's last result (1..0x2A, column last_perfect ^ 1) or the
 * level's command; the turn owner (turn = side + 1) takes Cmd_OwnTurnNextSpecial[last result - 0x32] (last
 * result 1..0x50; retail quirk: results below 0x32 read back into Cmd_BothTurnPairTable) and when that is 0 a
 * start id by the beats left (<6, 10..13, 18+: class 0; 6..9: class 1; 14..17: class 2) from the class's
 * used-flag row; others 0. Then prev_first_mask = first_mask, first_mask = the command's first button,
 * command_len = its length (ids below 0x32 from the short table, others the long table at id - 0x32),
 * cpu_variant = 0. Last, the pad judge window opens with the input delay. */
/* NONMATCHING: right size. Different saved registers for the hoisted table addresses. */
void Command_SelectNext(void)
{
    s32 s;
    s32 left = g_SectionBeatsLeft;
    for (s = 0; s < 2; s++) {
        MatchSide *m;
        u16 *cmd;
        s32 n, cls, sp;
        if (g_GameType == 3 && s != g_ActiveSide)
            continue;
        m = &g_MatchSide[s];
        if (m->sitout_bars != 0)
            m->command_id = 0;
        else if ((left < 4 || g_SectionTurn == 0) && g_CommandsStarted != 0)
            m->command_id = 0;
        else if (g_SectionTurn == 3) {
            sp = m->last_result;
            if (sp == 0 || sp > 0x2A)
                m->command_id = g_CmdByLevel[(u16)m->level];
            else
                m->command_id = Cmd_BothTurnPairTable[sp * 2 + (m->last_perfect ^ 1)];
        } else if (g_SectionTurn != s + 1)
            m->command_id = 0;
        else {
            sp = m->last_result;
            if (sp == 0 || sp > 0x50) {
            pick:
                cls = Command_LengthClass(left);
                switch (cls) {
                case 0:
                    {
                        s32 k, first = (u16)m->level >> 1;
                        for (k = first; k >= 0; k--)
                            if (m->special_used_a[2 - k] == 0)
                                break;
                        if (k < 0)
                            k = first;
                        m->command_id = g_SpecialStartIds[0][2 - k];
                    }
                    break;
                case 1:
                    {
                        s32 k, first = (u16)m->level * 5 / 4;
                        for (k = first; k >= 0; k--)
                            if (m->special_used_b[5 - k] == 0)
                                break;
                        if (k < 0)
                            k = first;
                        m->command_id = g_SpecialStartIds[1][5 - k];
                    }
                    break;
                default:
                    {
                        s32 k, first = (u16)m->level * 3 / 4;
                        for (k = first; k >= 0; k--)
                            if (m->special_used_c[3 - k] == 0)
                                break;
                        if (k < 0)
                            k = first;
                        m->command_id = g_SpecialStartIds[2][3 - k];
                    }
                    break;
                }
            } else {
                m->command_id = Cmd_OwnTurnNextSpecial[sp - 0x32];
                if (m->command_id == 0)
                    goto pick;
            }
        }
        m->prev_first_mask = m->first_mask;
        if (m->command_id < 0x32)
            cmd = ((CommandTable *)g_CommandTableShort)[g_Actors[s * 2]->character][g_PlayerCommandMode[s]][s][m->command_id];
        else
            cmd = ((CommandTable *)g_CommandTableLong)[g_Actors[s * 2]->character][g_PlayerCommandMode[s]][s][m->command_id - 0x32];
        m->first_mask = cmd[0];
        for (n = 0; cmd[n] != 0; n++)
            ;
        m->command_len = n;
        m->cpu_variant = 0;
    }
    PadJudge_OpenWindow((s8)g_InputWindowDelay);
}

extern s8 g_ReadyGoStep;             /* -1 once the commands started */
extern u8 g_ReadyStarted, g_ResultPosesStarted, g_BonusLatched;
extern u8 g_BonusBars[2], g_ScorePanelPulse[2], g_ScoreFlashRequest[2], g_ScoreShakeRequest[2];
extern s32 g_BigMoveCount[2], g_GoodCount[2], g_DanceRateTotal[2], g_PerfectCount[2], g_JustCommandTotal[2];
void PadJudge_ResetSides(void);      /* 80012084 */
void Command_SelectNext(void) __attribute__((noinline));

/* 80099748 (596 B) Retail: reset the match: Ready/GO, Fever, pause, queued beat sound (-1), result flags;
 * per side the score, bonus/flash/shake bytes, counters and the side record (force_clip = -1, attack_stock = 2,
 * last_attacker = -1, the other fields 0 except perfect and attack_bar_timer, the three special used-flag
 * rows cleared); the winner is cleared inside the side loop as retail does. Then the first commands, the pad
 * judges, and both sides' gauge x = -1. */
void Match_ResetState(void)
{
    s32 s;
    u32 k;
    g_ReadyGoStep = 0;
    g_FeverMode = 0;
    g_PauseActive = 0;
    g_QueuedBeatSound = -1;
    g_ReadyStarted = 0;
    g_ResultPosesStarted = 0;
    g_FeverStarted = 0;
    g_MatchFinished = 0;
    g_BonusLatched = 0;
    for (s = 0; s < 2; s++) {
        MatchSide *m;
        g_Score[s] = 0;
        g_BonusBars[s] = 0;
        g_ScorePanelPulse[s] = 0;
        g_ScoreFlashRequest[s] = 0;
        g_ScoreShakeRequest[s] = 0;
        g_BigMoveCount[s] = 0;
        g_GoodCount[s] = 0;
        g_DanceRateTotal[s] = 0;
        g_PerfectCount[s] = 0;
        g_JustCommandTotal[s] = 0;
        m = g_MatchSide + s;
        g_MatchWinner = 0;
        m->force_clip = -1;
        m->command_id = 0;
        m->first_mask = 0;
        m->prev_first_mask = 0;
        m->streak = 0;
        m->last_result = 0;
        m->last_perfect = 0;
        m->attack_stock = 2;
        m->attack_timer = 0;
        m->level = 0;
        m->sitout_bars = 0;
        m->recover_bars = 0;
        m->big_move = 0;
        m->miss = 0;
        m->result_kind = 0;
        m->attack_state = 0;
        m->hit_flag_a = 0;
        m->hit_flag_b = 0;
        m->last_attacker = -1;
        m->cpu_level = 0;
        m->attack_power = 0;
        m->cpu_variant = 0;
        for (k = 0; k < 3; k++)
            m->special_used_a[k] = 0;
        for (k = 0; k < 6; k++)
            m->special_used_b[k] = 0;
        for (k = 0; k < 4; k++)
            m->special_used_c[k] = 0;
    }
    Command_SelectNext();
    PadJudge_ResetSides();
    g_SideAnim[0].input_gauge_x = -1;
    g_SideAnim[1].input_gauge_x = -1;
}

extern u16 *g_ChartTable[];          /* 8004F280: chart headers */
extern s16 g_BeatTimes[0x1B0];       /* 8005F7E0: frame of each beat (read signed by Match_UpdateFrame) */
extern u16 *g_ChartCursor, *g_ChartSections;
extern s16 g_ChartDuration;
extern u16 g_BarStartFrame;
extern s16 g_BarBeat, g_FramesSinceBar, g_SectionBeatsLeft;
extern s32 g_BeatPosition;
extern u8 g_SoloSectionCount, g_BarJudged, g_SectionTurn, g_NextSectionType, g_NextSectionBeats;
extern u8 g_TurnOwner, g_TurnOwner2, g_InputWindowDelay, g_CommandsStarted;
void TimingGauge_BuildTimes(void) __attribute__((noinline));
void TimingGauge_ScaleToPixels(s32 width) __attribute__((noinline));

/* 8009999C (448 B) Retail: load chart `chart` (header: first beat frame, duration, beats, intro beats;
 * sections follow). Beat i falls at first + (beats/2 + i * duration) / beats (signed, 432 beats); the
 * beat and section state resets, judge windows 1/5, input delay 5, bar = beat 4 - beat 0, judge offset
 * = beat 3 - beat 0, then the timing gauge is rebuilt (182 px). */
/* NONMATCHING: 111 of 112 words. Retail masks a value with 0xFFFF where this build moves it. */
void Chart_Load(s32 chart)
{
    u16 *h = g_ChartTable[chart];
    s32 first;
    u16 base;
    u16 dur, beats, intro;
    s32 step, n, acc;
    u32 i;
    first = h[0];
    dur = h[1];
    beats = h[2];
    intro = h[3];
    g_ChartSections = h + 4;
    g_ChartCursor = h + 4;
    step = (s16)dur;
    base = first;
    n = (s16)beats;
    acc = n / 2;
    g_ChartFirstBeatFrame = first;
    g_ChartDuration = dur;
    g_ChartTotalBeats = beats;
    g_ChartScoringBeats = beats - intro;
    g_ChartIntroBeats = intro;
    for (i = 0; i < 0x1B0; i++, acc += step)
        g_BeatTimes[i] = base + acc / n;
    g_BarStartFrame = 0;
    g_BarBeat = 0;
    g_FramesSinceBar = 0;
    g_BeatIndex = 0;
    g_BeatAheadIndex = 0;
    g_BeatPosition = 0;
    g_SoloSectionCount = 0;
    g_BarJudged = 0;
    g_SectionBeatsLeft = 0;
    g_SectionTurn = 0;
    g_NextSectionType = 0;
    g_NextSectionBeats = 0;
    g_TurnOwner = 0;
    g_TurnOwner2 = 0;
    g_JudgeWindowPerfect = 1;
    g_JudgeWindowGood = 5;
    g_InputWindowDelay = 5;
    g_BarFrames = g_BeatTimes[4] - g_BeatTimes[0];
    g_BarJudgeOffset = g_BeatTimes[3] - g_BeatTimes[0];
    TimingGauge_BuildTimes();
    TimingGauge_ScaleToPixels(0xB6);
    g_BeatTick = 0;
    g_BeatAheadTick = 0;
    g_JudgeTick = 0;
    g_BarTick = 0;
    g_CommandsStarted = 0;
}

extern s32 g_MatchTimer;             /* 8006EE78 */
extern s32 g_PlayerCharacter[2];     /* 8005FB90 */
extern u8 g_PlayerCostume[2];        /* 8005FB58 */
extern void *g_SceneParam304, *g_SceneParam310, *g_SceneParam314;
extern s16 g_StageId;                /* 8005FB56: read as lbu and lh */
extern u8 *g_StageObject;            /* 8008A2C8: +0 chart number */
extern u8 g_StageMixLevel[];         /* 800527C0 */
void Hud_ResetMatchState(void);
void Xa_Stop(void);                  /* 800356F8 */
void Frame_ResetGraphics(void);      /* 8002CA20 */
void Match_LoadSharedArchive(void *dst, void *work);   /* 8001DFAC */
s32 Scene_LoadStep(s32 step);        /* 80033324: 0 when the step has finished */
void Camera_InitMatch(void);         /* 80013E50 */
void Actor_BindData(void *ctrl, void *actor);          /* 80029088 */
void Match_ResetState(void) __attribute__((noinline));
void LoopSfx_StartPair(void) __attribute__((noinline));

/* 80099B5C (612 B) Retail: VS phase 0, load the scene (steps). 0: HUD reset, XA stop; a retry skips to step 3,
 * else all SFX stop -> 1. 1: graphics reset, the shared archive, both sides' packed character (+0x20 for
 * costume 1), the scene parameters and stage, scene load step 0 -> 2. 2: scene load step 1 until done -> 3.
 * 3: match timer and music flags clear, camera, the four animation controllers bound to the actors, the
 * stage's chart, both side animations reset (0x6A, 0xF8000000, 0), match reset, the stage's mix level, the
 * loop sounds -> phase 1, step 0. */
void VsMatch_LoadScene(void)
{
    switch (g_FlowStep) {
    case 0:
        Hud_ResetMatchState();
        Xa_Stop();
        g_XaWaitStart = 1;
        if (g_RetryRequested != 0) {
            g_FlowStep = 3;
            break;
        }
        Sfx_StopAll();
        g_FlowStep = 1;
        /* fall through */
    case 1: {
        s32 c;
        Frame_ResetGraphics();
        Match_LoadSharedArchive(g_SharedArchiveBuffer, g_SceneLoadBuffer);
        c = g_PlayerCharacter[0];
        if (g_PlayerCostume[0] == 1)
            c += 0x20;
        g_PackedPlayerP1 = c;
        c = g_PlayerCharacter[1];
        if (g_PlayerCostume[1] == 1)
            c += 0x20;
        g_PackedPlayerP2 = c;
        g_SceneParam310 = g_SceneLoadBuffer;
        g_SceneParam314 = g_P2ModelArea;
        g_SceneParam304 = g_StageCameraData;
        g_SceneStage = *(u8 *)&g_StageId;
        Scene_LoadStep(0);
        g_FlowStep = 2;
    }
        /* fall through */
    case 2:
        if (Scene_LoadStep(1) == 0)
            g_FlowStep = 3;
        break;
    case 3:
        g_MatchTimer = 0;
        g_MatchMusicStarted = 0;
        g_UnknownE6CC = 0;
        Camera_InitMatch();
        Actor_BindData(g_SideAnimCtrl, g_Actors[0]);
        Actor_BindData(g_SideAnimCtrl + 0x98, g_Actors[2]);
        Actor_BindData(g_SideAnimCtrl + 0x4C, g_Actors[1]);
        Actor_BindData(g_SideAnimCtrl + 0xE4, g_Actors[3]);
        Chart_Load(*g_StageObject);
        g_SideAnim[0].next_clip = 0x6A;
        g_SideAnim[0].clip_param = 0xF8000000;
        g_SideAnim[0].pending_event = 0;
        g_SideAnim[1].next_clip = 0x6A;
        g_SideAnim[1].clip_param = 0xF8000000;
        g_SideAnim[1].pending_event = 0;
        Match_ResetState();
        Sound_SetMixLevel(g_StageMixLevel[g_StageId], g_StageMixLevel[g_StageId]);
        LoopSfx_StartPair();
        g_RetryRequested = 0;
        g_FlowPhase = 1;
        g_FlowStep = MATCH_STEP_START_MUSIC;
        g_FlowSubStep = 0;
        break;
    }
}

extern u8 CpuTiming_VariantsByLen[6];   /* 8009ED90: timing variants per command length 2..7 {3,4,1,3,3,1} */
extern u8 g_CpuLevel;                /* 8005FB51 */
extern u16 CpuTiming_Len2[][1], CpuTiming_Len3[][2], CpuTiming_Len4[][3], CpuTiming_Len5[][4],
    CpuTiming_Len6[][5], CpuTiming_Len7[][6];   /* 8009ED2C..: press beat positions, [variant][press] */

/* 80099DC0 (664 B) Retail: CPU input for a side (its MatchSide and SideAnim). Once per command the CPU picks
 * a timing variant 1..n (cpu_variant = rand() % CpuTiming_VariantsByLen[len - 2] + 1). Per frame step a
 * rand() % ((level + 50) * 8) of 0 makes it fumble (steps_entered = -1). gauge_flash_req clears. While
 * steps_entered is below len - 1 it advances once the beat position (& 0x3FF) reaches the timing table entry
 * [(len - 1) * (variant - 1) + steps_entered].
 * Retail quirk: a length above 7 takes no table entry and compares with the caller's $s2 (kept here). */
void Cpu_AdvanceCommandInput(MatchSide *side, SideAnim *cpu)
{
    s32 at, beat, i;
    if (side->cpu_variant == 0 && side->command_len >= 2)
        side->cpu_variant = rand() % CpuTiming_VariantsByLen[side->command_len - 2] + 1;
    for (i = 0; i < g_FrameStep; i++)
        if (rand() % ((g_CpuLevel + 0x32) * 8) <= 0)
            cpu->steps_entered = -1;
    cpu->gauge_flash_req = 0;
    if (cpu->steps_entered < 0 || cpu->steps_entered >= side->command_len - 1 || side->command_len < 2)
        return;
    beat = g_BeatPosition & 0x3FF;
    switch (side->command_len - 2) {
    case 0: at = CpuTiming_Len2[side->cpu_variant - 1][cpu->steps_entered]; break;
    case 1: at = CpuTiming_Len3[side->cpu_variant - 1][cpu->steps_entered]; break;
    case 2: at = CpuTiming_Len4[side->cpu_variant - 1][cpu->steps_entered]; break;
    case 3: at = CpuTiming_Len5[side->cpu_variant - 1][cpu->steps_entered]; break;
    case 4: at = CpuTiming_Len6[side->cpu_variant - 1][cpu->steps_entered]; break;
    case 5: at = CpuTiming_Len7[side->cpu_variant - 1][cpu->steps_entered]; break;
    }
    if (beat >= at)
        cpu->steps_entered++;
}

/* ---- Match_UpdateFrame: globals (retail access widths); the side records are MatchSide / SideAnim
 * (game_flow_types.h) ---- */
extern Actor *g_Actors[];             /* two words per side: [side * 2] = dancer actor */
extern u8 g_SideAnimCtrl[] __attribute__((aligned(4)));  /* two 0x98-byte animation controllers */
extern u8 *g_StageObject;            /* byte 0 = stage kind */
extern Actor *g_FeverDancer;
extern u16 *g_ChartCursor;
extern u16 *g_ChartSections;         /* [-1] intro beats, [-2] total beats */
extern u8 g_BonusLatched, g_LampMatchLatched, g_BonusBars[2];
extern u8 g_HypeLevelUpTick, g_HypeVoiceTick;
extern s8 g_HypeVoiceDone, g_HypeLevel;
extern u32 Hype_Threshold[2];
extern s16 g_BarBeat, g_FramesSinceBeat, g_FramesSinceAheadBeat, g_FramesSinceBar;
extern u8 g_BarJudged;
extern s32 g_BeatPosition;
extern s16 g_SectionBeatsLeft;
extern u8 g_SectionTurn, g_SectionTypeRaw, g_NextSectionType, g_NextSectionBeats, g_CommandsStarted;
extern u8 g_TurnOwner, g_TurnOwner2, g_StealCount, g_SoloSectionCount, g_MatchFinished;
extern u8 g_MatchEndReady[];         /* [2]: the side that took the solo turn (stolen turn) */
extern u8 g_CpuLevel;
extern s32 g_DanceRateTotal[2], g_JustCommandTotal[2], g_PerfectCount[2], g_GoodCount[2], g_BigMoveCount[2];
extern u8 g_HitReactionClip[];       /* [char * 2] clip, [char * 2 + 1] effect */
extern u8 g_ScoreFlashRequest[2], g_ScoreShakeRequest[2], g_ScorePanelPulse[2];
extern u8 g_EndPoseCount[], g_VoiceGroup[], g_SpecialStartIds[][8], g_BaseCharacter[], g_FeverClipCount[];
extern u16 Voice_BigMoveA_Group1[], Voice_BigMoveA_Other[];
extern u16 Voice_BigMoveB_MF[] __asm__("Voice_BigMoveB");  /* 8009ED98 u16[3]: kept as an alias while
                                     * HudPopup_UpdateGlyphs (batch A) declares it u8[] to read 8009EDE4 from it */
extern s16 g_SfxSide;
extern u16 g_CommandPoints[];
extern SpecialClipEntry SpecialClipMap[];   /* 8009EDB8: bars 0 ends */
extern u8 g_RouteBranchFlagB;
extern u8 g_IntroPose[2], g_ReadyStarted, g_ReadyGoSfxIndex, g_StagesCleared;
extern u32 g_ReadyGoFrames;
extern u16 ReadyGo_SfxTime[], ReadyGo_SfxId[];
extern u8 g_ResultPosesStarted, g_FeverMode;
extern u32 g_FeverWaitFrames;
extern s8 g_Stage11Side;

void Exe_FrameUpdateA(void);
void Exe_FrameUpdateB(void);
void Pause_UpdateMenu(void);
void MatchEnd_DecideWinner(void);
void MatchEnd_WaitIdleAndBranch(void);
void FeverTime_Begin(void);
void FeverTime_Update(void);
void Command_SelectNext(void);
void Cpu_AdvanceCommandInput(MatchSide *side, SideAnim *cpu);
void Hiro_PlayVoice(s32 side);
void PadJudge_ReadBar(s32 side, u32 cmd, s32 judge_time);
void PadJudge_FinishBar(s32 side, u32 cmd);
void Actor_SendEvent(Actor *actor, s32 event);
void Actor_StartEffect(Actor *actor, s32 effect);
s32 Actor_GetAnimStatus(void *ctrl);
void Actor_RequestClip(void *ctrl, s32 mode, s32 clip, s32 speed, s32 param);
void Hud_DrawCommandRow(s32 x, s32 y, u16 *buttons, s32 side);
void Hud_DrawBanner_80092A10(void);
void Hud_DrawBanner_80092B28(void);
void Hud_DrawStageNumber(s32 stage);
void Hud_DrawMatchOverlay(void);
s32 rand(void);

/* the Game Flow routines called here stay calls, as in retail (no inlining into this large body) */
void Match_StartMusic(void) __attribute__((noinline));
void Match_WaitIntroTime(void) __attribute__((noinline));
void Match_WaitBeatIndex(void) __attribute__((noinline));
void Match_WaitBeatPassed(void) __attribute__((noinline));
void Match_SetExitPhase(void) __attribute__((noinline));
void TimingGauge_BuildTimes(void) __attribute__((noinline));
void LoopSfx_FadeUp(s16 duration, u8 target) __attribute__((noinline));
void LoopSfx_FadeDown(s16 duration, u8 target) __attribute__((noinline));
void Score_UpdateTier(s32 side) __attribute__((noinline));
void Dancer_StartVibration(Actor *actor) __attribute__((noinline));
void Hud_AddResetDrawMode(void) __attribute__((noinline));
void Sfx_PlayQueuedOnBeat(void) __attribute__((noinline));

#define MF_ACTOR(s) (g_Actors[(s) * 2])
/* The per-side animation controllers (g_SideAnimCtrl 80060CC8: per side the dancer's and the companion's, 0x4C
 * apart, bound by Actor_BindData). Their layout is not established (decomp/game_flow/annotations.json: Unknown),
 * so the flag +0x0D and the words +0x38 / +0x84 written below stay raw byte offsets. */
#define MF_CTRL(s) (g_SideAnimCtrl + (s) * 0x98)

/* Retail has these sections inside Match_UpdateFrame. The original compiler inlines them again; the newer GCC
 * keeps them apart so that its code fits the retail slot. */
#if __GNUC__ < 3
#define MATCH_FRAME_PART static inline
#else
#define MATCH_FRAME_PART static __attribute__((noinline))
#endif
MATCH_FRAME_PART void MatchFrame_DecayTimers(void);
static inline void MatchFrame_NextSection(void) __attribute__((always_inline));
MATCH_FRAME_PART void MatchFrame_Hype(void);
static inline void MatchFrame_Input(void) __attribute__((always_inline));
MATCH_FRAME_PART void MatchFrame_JudgeBar(s32 human0, s32 human1);
static inline void MatchFrame_CommandRows(void) __attribute__((always_inline));
static inline void MatchFrame_ReadyGo(void) __attribute__((always_inline));
static inline void MatchFrame_SongEnd(void) __attribute__((always_inline));
static inline void MatchFrame_Fever(void) __attribute__((always_inline));
MATCH_FRAME_PART void MatchFrame_Flush(void);

/* (part of 8009A058) the attack timers of both sides run down by the frame step (+0x1E clamps at <= 0,
 * +0x24 only below 0). */
MATCH_FRAME_PART void MatchFrame_DecayTimers(void)
{
    MatchSide *ms = g_MatchSide;
    u16 step = (u16)g_FrameStep;
    s32 s;
    for (s = 0; s < 2; s++) {
        MatchSide *m = &ms[s];
        if (m->attack_timer > 0) {
            m->attack_timer = (u16)m->attack_timer - step;
            if (m->attack_timer <= 0)
                m->attack_timer = 0;
        }
        if (m->attack_bar_timer > 0) {
            m->attack_bar_timer = (u16)m->attack_bar_timer - step;
            if (m->attack_bar_timer < 0)
                m->attack_bar_timer = 0;
        }
    }
}

/* (part of 8009A058) a chart section ended: read the next section word (beats | type << 8), solo turns
 * (a side hit in the last "both" section loses the first solo to the other side), sit-out bars, new
 * commands, character 11's section events and the loop-sound level. */
static inline void MatchFrame_NextSection(void)
{
    MatchSide *ms = g_MatchSide;
    u8 old = g_SectionTurn;
    s32 s;
    if (g_GameType == 3 && g_ChartCursor != g_ChartSections) {
        /* Practice after the first section: the rest of the song is one "both" section */
        if (g_NextSectionType != 0) {
            u16 *sec = g_ChartSections;
            g_SectionTurn = (u8)g_GameType;
            g_NextSectionType = 0;
            g_NextSectionBeats = 0;
            g_CommandsStarted = 1;
            g_SectionBeatsLeft = sec[-2] - sec[-1];
        }
    } else {
        u16 *cur = g_ChartCursor;
        s16 w = cur[0];
        if (w < 0) {                        /* 0xFFFF terminator */
            g_NextSectionType = 0;
            g_SectionTurn = 0;
            g_SectionBeatsLeft = 0;
            g_NextSectionBeats = 0;
        } else {
            u8 turn;
            g_SectionBeatsLeft = w & 0xFF;
            g_SectionTurn = w >> 8;
            g_ChartCursor = cur + 1;
            g_SectionTypeRaw = w >> 8;
            w = cur[1];                     /* peek the following section */
            if (w < 0) {
                g_NextSectionType = 0;
                g_NextSectionBeats = 0;
            } else {
                g_NextSectionType = w >> 8;
                g_NextSectionBeats = w;
            }
            turn = g_SectionTurn;
            if (turn != 0)
                g_CommandsStarted = 1;
            if ((u8)(turn - 1) < 2) {       /* solo section */
                if (old == 0 || old == 3) {
                    /* first solo after a none/both section: when exactly one side was hit, the other
                     * side takes the turn (P2 hit -> 1, P1 hit -> 2) */
                    g_StealCount = 0;
                    g_MatchEndReady[2] = 0;
                    g_SoloSectionCount++;
                    if ((ms[0].hit_flag_b != 0 && ms[1].hit_flag_b == 0) || (ms[1].hit_flag_b != 0 && ms[0].hit_flag_b == 0)) {
                        u8 t = (ms[0].hit_flag_b == 0) ? 1 : 2;
                        g_MatchEndReady[2] = t;
                        g_SectionTurn = t;
                        g_TurnOwner2 = t;
                        g_TurnOwner = t;
                        Hiro_PlayVoice((t - 1) ^ 1);
                        /* merge the following section into this turn (up to 16 beats) */
                        if (g_SectionBeatsLeft + g_NextSectionBeats < 0x11 && g_NextSectionBeats != 0) {
                            u16 *c;
                            g_SectionBeatsLeft = g_SectionBeatsLeft + g_NextSectionBeats;
                            g_StealCount++;
                            c = g_ChartCursor;
                            g_ChartCursor = c + 1;
                            w = c[1];
                            if (w < 0) {
                                g_NextSectionType = 0;
                                g_NextSectionBeats = 0;
                            } else {
                                g_NextSectionType = w >> 8;
                                g_NextSectionBeats = w;
                            }
                        }
                    }
                } else {
                    /* consecutive solo sections: alternate from the stolen turn */
                    u32 n = g_StealCount + 1;
                    u8 st = g_MatchEndReady[2];
                    g_StealCount = n;
                    if (st != 0) {
                        if ((u8)n < 2) {
                            g_SectionTurn = st;
                        } else {
                            g_SectionTurn = ((st - 1) ^ ((n ^ 1) & 1)) + 1;
                            g_TurnOwner = 0;
                        }
                    }
                }
                Hiro_PlayVoice(g_SectionTurn - 1);
            } else {
                g_TurnOwner = 0;
                g_TurnOwner2 = 0;
            }
            /* the side that is not dancing sits out the section's bars */
            turn = g_SectionTurn;
            if (turn == 1) {
                ms[1].sitout_bars = g_SectionBeatsLeft >> 2;
            } else if (turn == 0) {
                s16 sit = g_SectionBeatsLeft >> 2;
                ms[0].sitout_bars = sit;
                ms[1].sitout_bars = sit;
            } else if (turn == 2) {
                ms[0].sitout_bars = g_SectionBeatsLeft >> 2;
            }
        }
    }
    /* new section: forget the last results, choose new commands */
    ms[0].last_result = 0;
    ms[0].last_perfect = 0;
    ms[1].last_result = 0;
    ms[1].last_perfect = 0;
    Command_SelectNext();
    if (g_MatchFinished == 0) {
        for (s = 0; s < 2; s++) {
            Actor *a = MF_ACTOR(s);
            if (a->character == 0x0B) {             /* character 11: section-change events */
                if (g_SectionTurn == 3 && old != 3)
                    Actor_SendEvent(a, 0x848);
                else if ((u32)(g_SectionTurn - 1) < 2 && (old == 3 || old == 0))
                    Actor_SendEvent(MF_ACTOR(s), 0x849);
            }
        }
    }
    if (g_CommandsStarted != 0) {
        u8 t = g_SectionTurn;
        if (t < 3 && t != 0) {
            if ((s32)g_Score[(t - 1) ^ 1] < (s32)g_Score[t - 1])
                LoopSfx_FadeUp(0x14, 0x14);
            else
                LoopSfx_FadeDown(0x14, 7);
        } else {
            LoopSfx_FadeDown(0x14, 7);
        }
    }
}

/* (part of 8009A058) on a look-ahead beat outside Practice: the hype voice (once, lamp match running) and
 * the hype level at bar boundaries of a "both" section with 8+ beats left. */
MATCH_FRAME_PART void MatchFrame_Hype(void)
{
    if (g_GameType == 3)
        return;
    if (g_FlowStep < MATCH_STEP_SONG_END && (s8)g_LampMatchPlayers > 0 && g_SectionTurn == 3 &&
        (g_SectionBeatsLeft & 3) == 0 && g_SectionBeatsLeft >= 8 && g_HypeVoiceDone <= 0) {
        g_HypeVoiceDone = 1;
        g_HypeVoiceTick = 1;
        g_QueuedBeatSound = 0x10F;
    }
    if (g_GameType != 3 && g_FlowStep < MATCH_STEP_SONG_END && g_SectionTurn == 3 &&
        (g_SectionBeatsLeft & 3) == 0 && g_SectionBeatsLeft >= 8) {
        u32 sc, level;
        if (g_GameType == 1) {
            sc = g_Score[g_ActiveSide];
        } else {
            sc = g_Score[0];
            if ((s32)sc < (s32)g_Score[1])
                sc = g_Score[1];
        }
        /* thresholds {10500, 21000} x scoring beats / 256, compared unsigned */
        level = !(sc < (Hype_Threshold[0] * g_ChartScoringBeats) >> 8);
        if (!(sc < (Hype_Threshold[1] * g_ChartScoringBeats) >> 8))
            level = 2;
        if (g_HypeLevel < (s32)level) {
            g_HypeLevel++;
            g_HypeLevelUpTick = 1;
        }
    }
}

/* the per-bar judgement scratch (retail: stack sp+0x18..0x55 of 8009A058) */
typedef struct {
    s32 result[2];      /* judged command / clip per side */
    s32 bars[2];        /* clip length in bars */
    u8 idle[2];         /* no attack in flight */
    u8 incoming[2];     /* 1 = the opponent's attack comes in, 2 = own attack bounced back */
    u8 launch[2];       /* entered an attack with nothing incoming */
    u8 counter[2];      /* perfect attack against the incoming one */
    u8 dodge[2];        /* 1 = imperfect dodge, 2 = no defence (hit) */
    u8 autohit[2];      /* 2 = the attacker (6/7/15) allows no defence */
} BarJudge;

MATCH_FRAME_PART void MatchFrame_JudgeSide(s32 s, BarJudge *bj);
MATCH_FRAME_PART void MatchFrame_ResolveAttack(s32 s, BarJudge *bj);
static inline void MatchFrame_ScoreSide(s32 s, BarJudge *bj) __attribute__((always_inline));
MATCH_FRAME_PART void MatchFrame_AddPoints(s32 s, s32 cmd);

/* (part of 8009A058) one side's bar: the CPU's move (Demo: both sides; 1P: the inactive side), the
 * timing (good / perfect / miss chain), the next clip, and the answer to an incoming attack. */
MATCH_FRAME_PART void MatchFrame_JudgeSide(s32 s, BarJudge *bj)
{
    MatchSide *m = g_MatchSide + s;
    SideAnim *j = &g_SideAnim[s];
    Actor *a = MF_ACTOR(s);
    if (m->recover_bars == 0)
        m->hit_flag_b = 0;
    if (m->recover_bars < 2)
        m->last_attacker = -1;
    m->hit_flag_a = 0;
    m->result_kind = 0;
    m->perfect = 0;
    j->next_clip = -1;
    if (m->recover_bars == 0)
        j->next_clip = 0;
    if ((g_GameType == 0 || (g_GameType == 1 && s != g_ActiveSide)) && m->sitout_bars == 0) {
        s32 fail;
        j->input_time = 0;
        fail = j->steps_entered < m->command_len - 1;
        if (a->character == 6 && a->active == 0 && g_BeatAheadIndex >= 0x38)
            fail = 1;                   /* character 6, late in the song: no move */
        if (fail) {
            j->entered_cmd = 0;
            if (a->character == 6 && a->active == 0 && g_BeatAheadIndex >= 0x38)
                Actor_SendEvent(a, 0x640);
        } else {
            j->entered_cmd = m->command_id;
            m->result_kind = 1;
            j->first_mask = m->first_mask;
            if (rand() % ((g_CpuLevel >> 2) + 0x5A) < 0x47) {
                j->timing_offset = (s8)g_JudgeWindowGood;
            } else {
                j->timing_offset = (s8)g_JudgeWindowPerfect;
                m->perfect = 1;
            }
            if (bj->incoming[s] != 0 && rand() % 200 < g_CpuLevel + 0x3C) {
                /* answer the incoming attack: dodge (0xAA) or attack (0x6E) */
                j->entered_cmd = (g_CpuLevel + 0x32 < rand() % 0x118) ? 0xAA : 0x6E;
                m->result_kind = 2;
            } else if (g_SectionTurn == 3 && m->attack_stock != 0 && (rand() & 0x1F) == 0 &&
                       rand() % 0x5A < g_CpuLevel + 0x1E && !(a->character == 6 && a->active == 0)) {
                j->entered_cmd = 0x6E;  /* start an attack in a "both" section */
                m->result_kind = 2;
            }
        }
    }

    bj->bars[s] = 1;
    m->miss = 0;
    j->judged_cmd = 0;
    if (m->sitout_bars == 0) {
        m->big_move = 0;
        g_DanceRateTotal[s]++;
        g_JustCommandTotal[s]++;
        if (j->input_time >= 0) {
            s16 c = j->entered_cmd;
            s32 off;
            if (c == 0) {
                j->judged_cmd = -1;
                m->miss = 1;
            } else {
                off = j->timing_offset;
                if (off < 0)
                    off = -off;
                if ((s8)g_JudgeWindowGood < off) {
                    j->judged_cmd = -1;
                    m->miss = 1;
                } else {
                    j->judged_cmd = c;
                    m->result_kind = 1;
                    if (c == 0x6E || c == 0xAA)
                        m->result_kind = 2;
                    off = j->timing_offset;
                    if (off < 0)
                        off = -off;
                    if (!((s8)g_JudgeWindowPerfect < off)) {
                        m->perfect = 1;
                        g_PerfectCount[s]++;
                    }
                }
            }
            if (j->judged_cmd == -1) {
                /* miss: clip chain 0x7C, 0x7D .. 0x81, then 0x7C again */
                u16 lr = m->last_result;
                j->judged_cmd = ((u32)(lr - 0x7C) < 5) ? lr + 1 : 0x7C;
                if (a->unk_0007 == 0 && (rand() & 7) == 0)
                    g_QueuedBeatSound = 0x108;
            } else {
                g_GoodCount[s]++;
            }
        }
    }
    bj->result[s] = j->judged_cmd;
    if (m->sitout_bars <= 0) {
        j->next_clip = bj->result[s];
    } else {
        if (g_CommandsStarted == 0) {
            j->next_clip = (g_SectionBeatsLeft < 4) ? 0 : -1;
        } else if (g_SectionTurn != 3 && m->recover_bars == 0) {
            j->next_clip = 0;
            if (s == ((g_TurnOwner - 1) ^ 1))
                j->next_clip = 0x7B;
        }
        bj->result[s] = 0;
    }
    /* attack/dodge commands only count in a "both" section */
    if (g_SectionTurn != 3 && (bj->result[s] == 0x6E || bj->result[s] == 0xAA)) {
        bj->result[s] = 0;
        j->judged_cmd = 0;
        j->next_clip = 0x7B;
    }
    /* classify the answer to an incoming attack */
    if (m->big_move == 0) {
        if (bj->incoming[s] == 0) {
            if (bj->result[s] == 0x6E)
                bj->launch[s] = 1;
        } else {
            s8 c = m->last_attacker;
            if (c == 7 || c == 0x0F || c == 6)
                bj->autohit[s] = 2;     /* no defence against these attackers */
            else if (bj->result[s] == 0x6E && m->perfect)
                bj->counter[s] = 1;
            else if (bj->result[s] != 0xAA)
                bj->dodge[s] = 2;       /* no defence: hit */
            else if (!m->perfect)
                bj->dodge[s] = 1;       /* imperfect dodge */
        }
    }
}

/* (part of 8009A058) an incoming attack on side s: counter (sent back one power stronger; cancelled in a
 * section's last bar), hit (3 sit-out bars, 1000 + 200 per power moves from s to the other side),
 * imperfect dodge (200 + 40 per power), perfect dodge (nothing). */
MATCH_FRAME_PART void MatchFrame_ResolveAttack(s32 s, BarJudge *bj)
{
    MatchSide *ms = g_MatchSide;
    MatchSide *m = &ms[s], *t;
    SideAnim *j = &g_SideAnim[s];
    s32 tgt, pts;
    u8 eff;
    tgt = (bj->incoming[s] == 1) ? (s ^ 1) : s;     /* side holding the attack */
    t = &ms[tgt];
    if (bj->counter[s] != 0) {
        if (g_SectionBeatsLeft < 4) {
            t->attack_state = 0;
            t->attack_power = 0;
            bj->result[s] = 0;
            j->judged_cmd = 0;
            j->next_clip = 0x7B;
        } else {
            s16 bb = g_BarBeat;
            u16 b3 = g_BeatTimes[bb + 3];
            t->attack_state = 2;
            t->attack_power++;
            j->next_clip = 0xAC;
            bj->result[s] = 0xAC;
            t->attack_timer = g_BeatTimes[bb + 11] - b3;
            MF_ACTOR(s)->effect_duration = g_BeatTimes[bb + 7] - b3;
            Actor_StartEffect(MF_ACTOR(s), 0x15);
        }
        return;
    }
    t->attack_state = 0;
    if (bj->dodge[s] >= 2) {                /* no defence: hit */
        Actor *ta = MF_ACTOR(tgt);
        m->hit_flag_a = 1;
        m->hit_flag_b = 1;
        bj->result[s] = 0;
        m->last_attacker = ta->character;
        j->next_clip = g_HitReactionClip[ta->character * 2];
        eff = g_HitReactionClip[MF_ACTOR(tgt)->character * 2 + 1];
        if (eff != 0)
            Actor_StartEffect(MF_ACTOR(s), eff);
        bj->bars[s] = 3;
        m->recover_bars = 3;
        goto hit;
    } else if (bj->autohit[s] >= 2) {       /* attacker 6/7/15: hit without a defence test */
        Actor *ta = MF_ACTOR(tgt);
        u8 ch = ta->character;
        if (ch != 7 && ch != 0x0F && ch != 6) {
            m->hit_flag_a = 1;
            m->hit_flag_b = 1;
            eff = g_HitReactionClip[ta->character * 2 + 1];
            if (eff != 0)
                Actor_StartEffect(MF_ACTOR(s), eff);
        }
        if (MF_ACTOR(s)->unk_0007 == 0)
            Dancer_StartVibration(MF_ACTOR(s));
    hit:
        m->sitout_bars = 3;
        g_BonusBars[s] = 0;
        g_ScoreFlashRequest[s ^ 1] = 1;
        pts = ((s16)t->attack_power - 1) * 200 + 1000;
        g_Score[s] -= pts;
        g_ScoreShakeRequest[s] = 1;
        g_Score[s ^ 1] += pts;
        g_QueuedBeatSound = (rand() & 1) ? 0x10A : 0x107;
    } else if (bj->dodge[s] != 0) {         /* imperfect dodge: a smaller loss */
        j->next_clip = 0xAB;
        pts = ((s16)t->attack_power - 1) * 40 + 200;
        g_Score[s] -= pts;
        g_Score[s ^ 1] += pts;
    }
    t->attack_power = 0;
}

/* (part of 8009A058) a side's points for its judged command: the command's table value, + 30 (move) /
 * 60 (special) when perfect, a miss chain's last clip 1, doubled in bonus bars; then the score tier and
 * the last result (kept for moves, specials and the miss chain; an attack/dodge/counter keeps it unless
 * the steps latch is negative). */
MATCH_FRAME_PART void MatchFrame_AddPoints(s32 s, s32 cmd)
{
    MatchSide *m = g_MatchSide + s;
    u32 pts = 0;
    if ((u32)(cmd - 1) < 0x2A || (u32)(cmd - 0x32) < 0x1F) {
        pts = g_CommandPoints[cmd];
        if (m->perfect)
            pts += ((u32)(cmd - 1) < 0x2A) ? 0x1E : 0x3C;
    } else if (cmd == 0x81) {
        pts = 1;
    }
    if (g_BonusBars[s] != 0)
        pts <<= 1;
    g_Score[s] += pts;
    Score_UpdateTier(s);

    if (cmd < 0x2B || (u32)(cmd - 0x32) < 0x1F || (u32)(cmd - 0x7C) < 6) {
        m->last_result = cmd;
        m->last_perfect = m->perfect;
    } else if (g_SideAnim[s].steps_latched < 0 || (cmd != 0xAA && cmd != 0x6E && cmd != 0xAC)) {
        m->last_result = 0;
        m->last_perfect = 0;
    }
}

/* (part of 8009A058) one side's result: big moves (2 bars), end poses, voices, streak reactions, special
 * flags, points (x2 bonus), the last result, special clips and the clip length. */
static inline void MatchFrame_ScoreSide(s32 s, BarJudge *bj)
{
    MatchSide *m = g_MatchSide + s;
    SideAnim *j = &g_SideAnim[s];
    s32 nbars = bj->bars[s];
    Actor *a = MF_ACTOR(s);
    s32 cmd = bj->result[s], k;
    if (cmd == 0x2A || cmd == 0x28 || cmd == 0x24 || cmd == 0x1E || cmd == 0x16 ||
        cmd == 0x10 || cmd == 0x0A || cmd == 0x04 || cmd == 0x81) {
        if (g_SectionBeatsLeft < 4) {
            /* the section ends: an end pose instead */
            j->judged_cmd = 0;
            j->next_clip = rand() % g_EndPoseCount[a->character] + 0x65;
        } else {
            /* two-bar big move */
            nbars = 2;
            m->big_move = 1;
            m->recover_bars = 2;
            m->sitout_bars = 2;
            g_SfxSide = s;
            Sfx_Play(0x0F, -1, -1, -1);
            g_BigMoveCount[s]++;
            if (cmd == 0x2A)
                g_QueuedBeatSound = 0x110;
            else if (cmd == 0x28 || cmd == 0x24 || cmd == 0x1E)
                g_QueuedBeatSound = (g_VoiceGroup[a->character] == 1) ? Voice_BigMoveA_Group1[rand() & 3]
                                                               : Voice_BigMoveA_Other[(u32)rand() % 3];
            else if (cmd == 0x16 || cmd == 0x10 || cmd == 0x0A)
                g_QueuedBeatSound = Voice_BigMoveB_MF[(u32)rand() % 3];
        }
    } else if ((u32)(cmd - 1) < 0x2A && g_SectionBeatsLeft < 4 && m->perfect && g_NextSectionType == 0) {
        /* perfect move in the section's last bar before a type-0 section: end pose (judged_cmd is kept
         * here, unlike above) */
        j->next_clip = rand() % g_EndPoseCount[a->character] + 0x65;
    } else if ((rand() & 7) == 0) {
        /* character voice 0x106 for some moves */
        u8 ch = a->character;
        if ((ch == 4 && (cmd == 0x0C || cmd == 0x1A)) || (ch == 2 && (cmd == 0x14 || cmd == 0x20)) ||
            (ch == 7 && (cmd == 0x0C || cmd == 0x22)))
            g_QueuedBeatSound = 0x106;
    }

    if (m->sitout_bars > 0)
        m->sitout_bars--;
    if (m->recover_bars > 0)
        m->recover_bars--;

    if ((u32)(cmd - 1) < 0x2A) {                 /* normal moves 1..42 */
        s16 st = 1;
        if (cmd == m->command_id && (u32)((u16)m->last_result - 1) < 0x2A)
            st = m->streak + 1;
        m->streak = st;
        if (m->streak >= 4) {
            k = m->streak - 4;
            if (k >= 5)
                k = 4;
            Actor_StartEffect(a, k + 0x0F);     /* streak reaction 0x0F..0x13 */
        }
    } else if ((u32)(cmd - 0x32) < 0x1F) {      /* special moves 50..80 */
        m->streak++;
        for (k = 0; k < 0x18; k++) {                /* all three rows of 8 */
            if (cmd == g_SpecialStartIds[0][k]) {
                m->streak = 1;
                break;
            }
        }
        if (m->streak >= 3) {
            Actor_StartEffect(a, m->streak + 0x0F);
            if (m->streak >= 4) {
                g_SfxSide = s;
                Sfx_Play(0x0F, -1, -1, -1);
            }
        }
        /* mark the special as used (QUIRK, retail: the 53.. and 65.. ranges both mark +0x0C..) */
        if ((u32)(cmd - 0x32) < 3) {
            m->special_used_a[cmd - 0x32] = 1;
        } else if ((u32)(cmd - 0x35) < 0x0C) {
            if ((cmd - 0x35) & 1)
                m->special_used_b[(cmd - 0x35) >> 1] = 1;
        } else if (((cmd - 0x41) & 3) == 3) {
            m->special_used_b[(cmd - 0x41) >> 2] = 1;
        }
        if (m->streak == 4)
            g_QueuedBeatSound = (g_VoiceGroup[a->character] == 1) ? Voice_BigMoveA_Group1[rand() & 3]
                                                           : Voice_BigMoveA_Other[(u32)rand() % 3];
    } else if ((u32)(cmd - 0x7C) < 6) {         /* miss chain 0x7C..0x81 */
        m->streak = cmd - 0x7B;
        if (a->unk_0007 == 0) {
            if ((s16)(cmd - 0x7B) == 2)
                g_QueuedBeatSound = 0x109;
            else if ((s16)(cmd - 0x7B) == 6)
                g_QueuedBeatSound = 0x107;
        }
    } else if (j->steps_latched < 0 || (cmd != 0xAA && cmd != 0x6E && cmd != 0xAC)) {
        m->streak = 0;
    }

    MatchFrame_AddPoints(s, cmd);

    /* special-move clips: SpecialClipMap (ends at bars 0), unknown -> no clip */
    if ((u32)((u16)j->next_clip - 0x32) < 0x1F) {
        SpecialClipEntry *e = SpecialClipMap;
        s32 found = 0;
        if (e->bars != 0) {
            s16 nc = j->next_clip;
            do {
                if (e->cmd == nc) {
                    nbars = e->bars;
                    j->next_clip = e->clip;
                    found = 1;
                    break;
                }
                e++;
            } while (e->bars != 0);
        }
        if (!found)
            j->next_clip = -1;
    }
    /* clip length: nbars bars from the bar's 4th beat */
    {
        s16 bb = g_BarBeat;
        j->clip_param = g_BeatTimes[bb + nbars * 4 + 3] - g_BeatTimes[bb + 3];
    }
}

/* (part of 8009A058) the bar judgement: CPU moves, misses, attack answers (counter, dodge, hit), new
 * attacks, big moves, end poses, voices, streaks, points, the next clip and its length. */
MATCH_FRAME_PART void MatchFrame_JudgeBar(s32 human0, s32 human1)
{
    MatchSide *ms = g_MatchSide;
    BarJudge bj;
    s32 s, short_section;

    if (human0)
        PadJudge_FinishBar(0, ms[0].command_id);
    if (human1)
        PadJudge_FinishBar(1, ms[1].command_id);

    /* attack situation per side */
    for (s = 0; s < 2; s++) {
        MatchSide *m = &ms[s], *o = &ms[s ^ 1];
        bj.idle[s] = (m->attack_state == 0);
        bj.incoming[s] = 0;
        if (o->attack_state != 0 && (o->attack_power & 1))
            bj.incoming[s] = 1;
        else if (m->attack_state != 0 && !(m->attack_power & 1))
            bj.incoming[s] = 2;
        bj.launch[s] = 0;
        bj.counter[s] = 0;
        bj.dodge[s] = 0;
        bj.autohit[s] = 0;
    }
    g_BarJudged = 1;
    g_JudgeTick = 1;

    /* judge each side's bar (Practice: only the active side; the other side's result/bars stay unset and
     * are never read) */
    for (s = 0; s < 2; s++) {
        if (g_GameType == 3 && s != g_ActiveSide)
            continue;
        MatchFrame_JudgeSide(s, &bj);
    }
    for (s = 0; s < 2; s++) {
        if (bj.incoming[s] != 0)
            MatchFrame_ResolveAttack(s, &bj);
    }
    /* scores never go below 0: the excess is taken back from the other side */
    if ((s32)g_Score[0] < 0) {
        u32 v = g_Score[0];
        g_Score[0] = 0;
        g_Score[1] += v;
    }
    if ((s32)g_Score[1] < 0) {
        u32 v = g_Score[1];
        g_Score[1] = 0;
        g_Score[0] += v;
    }
    Score_UpdateTier(0);
    Score_UpdateTier(1);

    /* launch new attacks from the stock, in sections with a bar left */
    short_section = g_SectionBeatsLeft < 4;
    for (s = 0; s < 2; s++) {
        MatchSide *m = &ms[s];
        bj.idle[s] = (m->attack_state == 0);
        if (bj.launch[s] == 0)
            continue;
        if (!short_section && m->attack_stock != 0 && bj.idle[s]) {
            if (g_GameType != 3) {
                s16 bb = g_BarBeat;
                m->attack_stock--;
                m->attack_state = 1;
                m->attack_power = 1;
                m->attack_timer = (u16)g_BeatTimes[bb + 11] - (u16)g_BeatTimes[bb + 3];
            }
            continue;
        }
        bj.result[s] = 0;
        g_SideAnim[s].judged_cmd = 0;
        g_SideAnim[s].next_clip = 0x7B;
    }

    for (s = 0; s < 2; s++) {
        if (g_GameType == 3 && s != g_ActiveSide)
            continue;
        MatchFrame_ScoreSide(s, &bj);
    }

    /* an attack in flight runs for one bar */
    for (s = 0; s < 2; s++) {
        if (ms[s].attack_state != 0) {
            s16 bb = g_BarBeat;
            ms[s].attack_bar_timer = (u16)g_BeatTimes[bb + 7] - (u16)g_BeatTimes[bb + 3];
        }
    }
    if (g_BonusBars[0] != 0)
        g_BonusBars[0]--;
    if (g_BonusBars[1] != 0)
        g_BonusBars[1]--;
    Command_SelectNext();
}

/* (part of 8009A058) input for steps 2/3 (not Fever playback): pad reading (human sides) or the CPU's
 * command input, the timer decay, then the bar judgement once per bar. */
static inline void MatchFrame_Input(void)
{
    MatchSide *ms = g_MatchSide;
    SideAnim *sa = g_SideAnim;
    s32 human0 = 0, human1 = 0, judge_time;
    s16 bb;
    /* 1P: the active side is human (the other is the CPU), VS: both, Demo (0): none */
    if (g_GameType != 0) {
        if (g_GameType == 2 || g_ActiveSide == 0)
            human0 = 1;
        if (g_GameType == 2 || g_ActiveSide != 0)
            human1 = 1;
    }
    /* judgement frame: the bar's 4th beat (the next bar's when input already started past it) minus the
     * good window */
    bb = g_BarBeat;
    if (g_BeatTimes[bb + 3] < sa[0].window_open)
        judge_time = g_BeatTimes[bb + 7] - (s8)g_JudgeWindowGood;
    else
        judge_time = g_BeatTimes[bb + 3] - (s8)g_JudgeWindowGood;
    /* QUIRK (retail): the side index 1 when P2 is human picks whose +0x04 is tested */
    if (sa[human1].last_read_clock < judge_time && !(g_XaClock < judge_time)) {
        sa[0].steps_latched = sa[0].steps_entered;
        sa[1].steps_latched = sa[1].steps_entered;
    }
    if (human0)
        PadJudge_ReadBar(0, ms[0].command_id, judge_time);
    else
        Cpu_AdvanceCommandInput(&ms[0], &sa[0]);
    if (human1)
        PadJudge_ReadBar(1, ms[1].command_id, judge_time);
    else
        Cpu_AdvanceCommandInput(&ms[1], &sa[1]);
    MatchFrame_DecayTimers();

    /* once per bar, at the 4th beat + the good window: judge the bar */
    if (g_FlowStep < MATCH_STEP_SONG_END && g_BarJudged == 0 &&
        !(g_XaClock < g_BeatTimes[g_BarBeat + 3] + (s8)g_JudgeWindowGood))
        MatchFrame_JudgeBar(human0, human1);
}

/* (part of 8009A058) the HUD command rows: a side's row while it dances (before the first section: both),
 * otherwise its gauge x = -1; then the draw-mode reset and the gauge flash timers. */
static inline void MatchFrame_CommandRows(void)
{
    SideAnim *sa = g_SideAnim;
    MatchSide *ms = g_MatchSide;
    s32 s;
    for (s = 0; s < 2; s++) {
        if (g_CommandsStarted == 0 || (g_SectionTurn & (s + 1))) {
            Actor *a = MF_ACTOR(s);
            if (a->character != 0xFF) {
                u16 id = ms[s].command_id;
                u16 *seq;
                if (id < 0x32)
                    seq = g_CommandTableShort[a->character * 8 + g_PlayerCommandMode[s] * 2 + s][id];
                else
                    seq = g_CommandTableLong[a->character * 8 + g_PlayerCommandMode[s] * 2 + s][id - 50];
                Hud_DrawCommandRow(s ? 0x11D : 0x1E, 0x71, seq, s);
            }
        } else {
            sa[s].input_gauge_x = -1;
        }
    }
    Hud_AddResetDrawMode();
    if (sa[0].gauge_flash_timer > 0)
        sa[0].gauge_flash_timer -= (u8)g_FrameStep;
    if (sa[1].gauge_flash_timer > 0)
        sa[1].gauge_flash_timer -= (u8)g_FrameStep;
}

/* (part of 8009A058) the Ready/GO intro until the commands start: intro poses (two dancers of the same
 * base character take different poses), the Ready sounds at 120/180 frames, idle clips, and the
 * STAGE n / Ready / GO banners. */
static inline void MatchFrame_ReadyGo(void)
{
    SideAnim *sa = g_SideAnim;
    s32 s;
    s32 t = g_BeatTimes[(s16)g_ChartSections[-1]] - g_XaClock;     /* frames to the intro's end */
    switch (g_ReadyGoStep) {
    case 0:
        for (s = 0; s < 2; s++)
            g_IntroPose[s] = rand() & 1;
        if ((u16)g_GameType < 3 && g_BaseCharacter[MF_ACTOR(0)->character] == g_BaseCharacter[MF_ACTOR(1)->character] &&
            g_IntroPose[0] == g_IntroPose[1])
            g_IntroPose[1] ^= 1;
        for (s = 0; s < 2; s++) {
            Actor *a = MF_ACTOR(s);
            u8 pose = g_IntroPose[s] + 0x67;        /* clip 0x67 or 0x68 */
            g_IntroPose[s] = pose;
            if ((a->character == 1 && pose == 0x68) || ((a->character == 8 || a->character == 0x11) && pose == 0x67) ||
                ((a->character == 2 || a->character == 0x0D) && g_IntroPose[s] == 0x68)) {
                sa[s].clip_param = -1;
                sa[s].next_clip = g_IntroPose[s];
                if (a->character == 2)
                    sa[s].pending_event = 0x4B0;
                else if (a->character == 0x0D)
                    sa[s].pending_event = 0x8FD;
                MF_CTRL(0)[0x0D] = 1;
                MF_CTRL(1)[0x0D] = 1;
            }
        }
        {
            u8 st = g_StageObject[0];
            if (st != 9 && st != 5 && st != 0x0A && st != 1)
                LoopSfx_FadeUp(6, 0x2D);
        }
        g_ReadyGoStep = 1;
        /* fall through */
    case 1:
        if (t < 0x1E4) {
            for (s = 0; s < 2; s++) {
                sa[s].clip_param = 0xF8000000;
                sa[s].next_clip = g_IntroPose[s];
            }
            g_ReadyStarted = 1;
            g_ReadyGoSfxIndex = 0;
            g_ReadyGoFrames = 0;
            Sfx_Play(0x4000, -1, -1, -1);
            LoopSfx_FadeDown(0x32, 0x0F);
            g_ReadyGoStep = 2;
        }
        break;
    case 2: {
        u32 frames;
        MF_CTRL(0)[0x0D] = 0;
        MF_CTRL(1)[0x0D] = 0;
        frames = g_ReadyGoFrames + g_FrameStep;
        g_ReadyGoFrames = frames;
        if (g_ReadyGoSfxIndex < 2) {
            u8 k = g_ReadyGoSfxIndex;
            if (!(frames < ReadyGo_SfxTime[k])) {   /* {120, 180} frames: sounds 0x4001, 0x4002 */
                g_ReadyGoSfxIndex = k + 1;
                Sfx_Play(ReadyGo_SfxId[k], -1, -1, -1);
            }
        }
        if (g_CommandsStarted != 0)
            g_ReadyGoStep = -1;
        break;
    }
    default:
        break;
    }
    if (g_ReadyGoStep >= 0) {
        /* idle clip 0x6A once a side's clip has ended */
        for (s = 0; s < 2; s++) {
            if ((Actor_GetAnimStatus(MF_CTRL(s)) & 1) && sa[s].next_clip < 0) {
                sa[s].next_clip = 0x6A;
                sa[s].clip_param = 0xF8000000;
            }
        }
    }
    if (t > 0) {
        if (g_BeatIndex > 0 && g_SectionBeatsLeft < 2)
            Hud_DrawBanner_80092B28();              /* GO */
        else if (g_BeatIndex > 0 && g_SectionBeatsLeft < 5)
            Hud_DrawBanner_80092A10();              /* Ready */
        else if (g_GameType == 1 && t >= 0x0F && t < 0x258)
            Hud_DrawStageNumber(g_StagesCleared + 1);
    }
}

/* (part of 8009A058) step 4, the song end: idle clips while the result is decided (Practice: the active
 * side's clip end -> step 5), then from sub-step 6 the result poses (g_ResultClip) -> step 5. */
static inline void MatchFrame_SongEnd(void)
{
    SideAnim *sa = g_SideAnim;
    s32 s;
    if (g_FlowSubStep < 3) {
        s32 ended = 0;
        for (s = 0; s < 2; s++) {
            s32 st = Actor_GetAnimStatus(MF_CTRL(s));
            if (st & 1) {
                ended |= s + 1;
                if (!(st & 2)) {
                    sa[s].next_clip = 0x6A;
                    sa[s].clip_param = 0xF8000000;
                }
            }
        }
        if (g_GameType == 3 && (ended & (g_ActiveSide + 1)))
            g_FlowStep = MATCH_STEP_WAIT_IDLE;
    } else if (g_FlowSubStep >= 6) {
        u8 *stage = g_StageObject;
        for (s = 0; s < 2; s++) {
            u8 st = stage[0];
            if (st != 0 && st != 5 && st != 3 && st != 0x0B) {
                *(s32 *)(MF_CTRL(s) + 0x38) = 0x7FFFFFFF;
                *(s32 *)(MF_CTRL(s) + 0x84) = 0x7FFFFFFF;
            }
            sa[s].clip_param = 0xF8000000;
            sa[s].next_clip = (u16)g_ResultClip[s];
        }
        g_FlowStep = MATCH_STEP_WAIT_IDLE;
        g_ResultPosesStarted = 1;
    }
}

/* (part of 8009A058) step 7: Fever Time (mode 1: the winner dances a routine clip 0xA0+, character 11's
 * events) or the shared dance (both dancers at the dancer's placement, then the loser's reaction 0xBA);
 * sub-step 3 waits for the clip end (Fever Time: random winner voices) -> sub-step 4. */
static inline void MatchFrame_Fever(void)
{
    SideAnim *sa = g_SideAnim;
    s32 sub = g_FlowSubStep, next = -1;
    if (sub == 1) {
        if (g_FeverMode == 1) {
            s32 r = rand();
            s32 w = g_MatchWinner - 1;
            Actor *wa = MF_ACTOR(w), *la;
            sa[w].next_clip = r % g_FeverClipCount[wa->character] + 0xA0;
            sa[g_MatchWinner - 1].clip_param = g_BeatTimes[32] - g_BeatTimes[0];
            wa = MF_ACTOR(g_MatchWinner - 1);
            if (wa->character == 0x0B)
                Actor_SendEvent(wa, 0x848);
            if (g_StageObject[0] == 0x0B) {
                s32 ls = (g_MatchWinner - 1) ^ 1;
                la = MF_ACTOR(ls);
                if (la->character == 0x0B && g_Stage11Side == ls) {
                    sa[ls].next_clip = 0;
                    sa[ls].clip_param = g_BeatTimes[4] - g_BeatTimes[0];
                    la->unk_0003 = 0;
                    Actor_SendEvent(MF_ACTOR(ls), 0x852);
                }
            }
            next = 3;
        } else {
            /* shared dance: both actors of the other side (dancer, companion) take the Fever dancer's clip tables
             * (+0x820..+0x82C) */
            Actor *d = g_FeverDancer;
            s32 i, base, r, len;
            for (i = 0; i < 2; i++) {
                Actor *o = g_Actors[(d->side ^ 1) * 2 + i];
                if (o != 0) {
                    o->clip_tables[1] = d->clip_tables[1];
                    o->clip_tables[2] = d->clip_tables[2];
                    o->clip_tables[3] = d->clip_tables[3];
                    o->clip_tables[0] = d->clip_tables[0];
                }
            }
            base = 0;
            if ((MF_ACTOR(0)->character == 0x0A || MF_ACTOR(0)->character == 0x0E) &&
                (MF_ACTOR(1)->character == 0x0A || MF_ACTOR(1)->character == 0x0E))
                base = 10;
            r = rand();
            g_FeverWaitFrames = 0;
            g_FlowSubStep = 2;
            len = g_BeatTimes[32] - g_BeatTimes[0];
            sa[0].clip_param = len;
            sa[1].clip_param = len;
            sa[0].next_clip = base + (r % 3) * 2 + 0xB4;
            sa[1].next_clip = base + (r % 3) * 2 + 0xB5;
        }
    } else if (sub == 2) {
        /* shared dance: P1's clip ended + 60 frames: the loser reacts (0xBA) */
        if (Actor_GetAnimStatus(MF_CTRL(0)) & 1) {
            u32 n = g_FeverWaitFrames + g_FrameStep;
            g_FeverWaitFrames = n;
            if (!(n < 0x3C)) {
                if (g_MatchWinner == 1) {
                    sa[1].next_clip = 0xBA;
                    sa[1].clip_param = 0xF8000000;
                } else if (g_MatchWinner == 2) {
                    sa[0].next_clip = 0xBA;
                    sa[0].clip_param = 0xF8000000;
                }
                next = 3;
            }
        }
    } else if (sub == 3) {
        u8 *ctrl;
        if (g_FeverMode == 1) {
            s32 i;
            for (i = 0; i < g_FrameStep; i++) {
                if ((rand() & 0x3F) == 0)
                    Hiro_PlayVoice(g_MatchWinner - 1);
            }
        }
        if (g_FeverMode == 1)
            ctrl = MF_CTRL(g_MatchWinner - 1);
        else
            ctrl = MF_CTRL((g_MatchWinner - 1) & 1);
        if (Actor_GetAnimStatus(ctrl) & 1)
            next = 4;
    }
    if (next >= 0)
        g_FlowSubStep = next;
}

/* (part of 8009A058) the clip requests per side (forced clip, next clip with its pending event, or none;
 * Fever Time: only the dancer animates), the queued voice, the score panel pulse and the HUD. */
MATCH_FRAME_PART void MatchFrame_Flush(void)
{
    MatchSide *ms = g_MatchSide;
    SideAnim *sa = g_SideAnim;
    s32 s;
    Exe_FrameUpdateA();
    Exe_FrameUpdateB();
    for (s = 0; s < 2; s++) {
        MatchSide *m = &ms[s];
        SideAnim *j = &sa[s];
        Actor *a = MF_ACTOR(s);
        if (g_GameType == 3 && s != g_ActiveSide)
            continue;
        if (!(g_StageObject[0] == 0x0B || g_FeverMode == 2 || g_FlowStep != MATCH_STEP_FEVER_PLAY || g_FlowSubStep < 2 ||
              s == g_MatchWinner - 1))
            continue;
        if (m->force_clip >= 0) {
            Actor_RequestClip(MF_CTRL(s), 5, m->force_clip, 0x1000, 0xF8000000);
            m->force_clip = -1;
        } else if (j->next_clip >= 0) {
            s16 ev;
            Actor_RequestClip(MF_CTRL(s), 1, j->next_clip, 0x1000, j->clip_param);
            ev = j->pending_event;
            j->cur_clip = j->next_clip;
            j->next_clip = -1;
            if (ev > 0) {
                Actor_SendEvent(a, ev);
                j->pending_event = 0;
            }
        } else {
            Actor_RequestClip(MF_CTRL(s), 0, 0, 0x1000, 0);
        }
    }
    Sfx_PlayQueuedOnBeat();
    g_ScorePanelPulse[0] = 0;
    g_ScorePanelPulse[1] = 0;
    if (g_BonusBars[0] != 0)
        g_ScorePanelPulse[0] = 1;
    if (g_BonusBars[1] != 0)
        g_ScorePanelPulse[1] = 1;
    Hud_DrawMatchOverlay();
}

/* 8009A058 (13628 B) Retail: the per-frame match update. Paused: exe frame updates and the pause menu only.
 * Otherwise: the match step (jump table 8008F7D4), the beat clock (beat/bar ticks, look-ahead beat, chart
 * sections and solo turns, hype voice/level), pad or CPU input, and once per bar the judgement (CPU moves,
 * misses, attacks, counters, dodges, hits, big moves, streaks, points), the command rows, the Ready/GO intro,
 * the song-end and Fever steps, then the clip requests per side and the HUD.
 * Retail is one body; the reconstruction splits its sections into the MatchFrame_* helpers above it, each called
 * once in the retail order. The original compiler inlines them back into one body. */
/* NONMATCHING: 764 bytes too short. Not worked on for byte matching yet, only for behaviour. */
void Match_UpdateFrame(void)
{
    if (g_PauseActive != 0) {
        Exe_FrameUpdateA();
        Exe_FrameUpdateB();
        Pause_UpdateMenu();
        return;
    }

    switch ((u32)g_FlowStep) {
    case MATCH_STEP_START_MUSIC:
        Match_StartMusic();
        if (g_MatchMusicStarted == 0)
            return;
        break;
    case MATCH_STEP_WAIT_FIRST_BEAT: Match_WaitIntroTime(); break;
    case MATCH_STEP_INTRO_BEATS: Match_WaitBeatIndex(); break;
    case MATCH_STEP_DANCE: Match_WaitBeatPassed(); break;
    case MATCH_STEP_SONG_END: MatchEnd_DecideWinner(); break;
    case MATCH_STEP_WAIT_IDLE: MatchEnd_WaitIdleAndBranch(); break;
    case MATCH_STEP_FEVER_LOAD: FeverTime_Begin(); break;
    case MATCH_STEP_FEVER_PLAY: FeverTime_Update(); break;
    case MATCH_STEP_EXIT: Match_SetExitPhase(); break;
    default: break;                       /* MATCH_STEP_CONTINUE (the 1P caller's countdown) and >= 10 */
    }

    g_BeatTick = 0;
    g_BeatAheadTick = 0;
    g_JudgeTick = 0;
    g_BarTick = 0;
    g_HypeLevelUpTick = 0;
    g_HypeVoiceTick = 0;
    g_SideAnim[0].cur_clip = -1;
    g_SideAnim[1].cur_clip = -1;
    /* one-time latch of the x2 bonus bars set by the lamp-meter finale */
    if (g_BonusLatched == 0 && (s8)g_LampMatchPlayers < 0) {
        g_BonusLatched = 1;
        if (g_LampMatchLatched & 1)
            g_BonusBars[0] = 8;
        if (g_LampMatchLatched & 2)
            g_BonusBars[1] = 8;
    }

    if (g_ChartTotalBeats < g_BeatIndex || ((u32)(g_FlowStep - MATCH_STEP_INTRO_BEATS) >= 2 && g_FlowStep != MATCH_STEP_FEVER_PLAY)) {
        /* beat engine inactive: clear the beat/section state, run the side timers down */
        g_FramesSinceBeat = 0;
        g_FramesSinceAheadBeat = 0;
        g_SectionTurn = 0;
        g_TurnOwner = 0;
        g_TurnOwner2 = 0;
        g_NextSectionType = 0;
        g_NextSectionBeats = 0;
        MatchFrame_DecayTimers();
    } else {
        s16 bi = g_BeatIndex, ahead;
        /* beat advance; every 4th beat starts a bar */
        if (!(g_XaClock < g_BeatTimes[bi]) && g_XaWaitStart == 0) {
            s16 nb = bi + 1;
            g_BeatIndex = nb;
            g_BeatTick = 1;
            if (((nb - 1) & 3) == 0) {
                u16 start;
                g_BarTick = 1;
                g_BarBeat = bi;
                g_BarJudged = 0;
                start = g_BeatTimes[nb - 1];
                g_BarStartFrame = start;
                g_BarFrames = g_BeatTimes[nb + 3] - start;
                g_BarJudgeOffset = g_BeatTimes[nb + 2] - start;
                TimingGauge_BuildTimes();
            }
        }
        /* look-ahead beat (4 frames early) and the chart section countdown */
        ahead = g_BeatAheadIndex;
        if (!(g_XaClock + 4 < g_BeatTimes[ahead])) {
            s16 left;
            g_BeatAheadIndex = ahead + 1;
            g_BeatAheadTick = 1;
            left = g_SectionBeatsLeft - 1;
            g_SectionBeatsLeft = left;
            if (left <= 0)
                MatchFrame_NextSection();
            MatchFrame_Hype();
        }

        /* positions inside the beat/bar */
        bi = g_BeatIndex;
        if (bi > 0) {
            g_FramesSinceBeat = g_XaClock - (u16)g_BeatTimes[bi - 1];
            g_FramesSinceBar = g_XaClock - g_BarStartFrame;
            g_FramesSinceAheadBeat = g_XaClock - ((u16)g_BeatTimes[g_BeatAheadIndex - 1] - 4);
        } else {
            g_FramesSinceBeat = g_XaClock;
            g_FramesSinceAheadBeat = g_XaClock + 4;
        }
        ahead = g_BeatAheadIndex;
        g_BeatPosition = (ahead << 8) +
            ((s32)g_FramesSinceAheadBeat << 8) / (g_BeatTimes[ahead] - g_BeatTimes[ahead - 1]);

        if (g_FlowStep != MATCH_STEP_FEVER_PLAY)
            MatchFrame_Input();
    }

    if (g_MatchFinished == 0)
        MatchFrame_CommandRows();
    if (g_ReadyGoStep >= 0)
        MatchFrame_ReadyGo();
    if (g_FlowStep == MATCH_STEP_SONG_END)
        MatchFrame_SongEnd();
    if (g_FlowStep == MATCH_STEP_FEVER_PLAY)
        MatchFrame_Fever();
    MatchFrame_Flush();
}

/* 8009D594 (200 B) Retail: leave a VS match. A challenger match the challenger won hands the 1P game
 * to that side (total score reset) and returns to state 14; otherwise back to the VS select (state 33 ->
 * mode 2, state 16). */
void VsMatch_Exit(void)
{
    Frame_EndCleanup();
    Sfx_StopAll();
    Sound_SetMixLevel(0, 0);
    Sound_CloseBanksFrom(2);
    g_UnknownE6B4 = 1;
    if (g_ChallengerFlag != 0 && g_MatchWinner != 0) {
        u8 other = g_ActiveSide ^ 1;
        if ((s8)other + 1 == g_MatchWinner) {
            g_ActiveSide = other;
            g_TotalScore = 0;
        }
        g_GlobalState = 0xE;
    } else {
        g_GlobalState = 0x21;
        g_NextOverlayMode = 2;
        g_NextState = 0x10;
    }
}

void Xa_Update(s32 wait_start);      /* 80035AA8 */
void Sound_UpdateVoiceSlots(void);   /* 8002CFCC */
void Frame_Begin(void);              /* 8002C7F0 */
void LoopSfx_UpdateFade(void);
void VsMatch_LoadScene(void);
void Match_UpdateFrame(void);
void Pause_CheckOpen(void) __attribute__((noinline));
void VsMatch_Exit(void) __attribute__((noinline));

/* 8009D65C (348 B) Retail: state 19, VS every frame. Phase 0 loads the scene, phase 1 runs the match
 * (pause check before step 4); at the result (step 6 sub-step >= 2, or step 7) Start on a winning side's pad
 * (winner bit 0 = side 0, bit 1 = side 1, so both on a draw) -> phase 2, which leaves the match. */
/* one shared epilogue instead of tail calls: the routine is pinned and must fit its retail size; no-gcse keeps
 * the two pad words as separate lui/lhu pairs (retail form) instead of a shared g_Pad base, which overran */
void VsMatch_Update(void) __attribute__((optimize("no-optimize-sibling-calls", "no-gcse")));
void VsMatch_Update(void)
{
    Xa_Update(g_XaWaitStart);
    Sound_UpdateVoiceSlots();
    Frame_Begin();
    LoopSfx_UpdateFade();
    switch (g_FlowPhase) {
    case 0:
        VsMatch_LoadScene();
        break;
    case 1:
        Match_UpdateFrame();
        if (g_MatchMusicStarted != 0) {
            if (g_FlowStep < MATCH_STEP_SONG_END)
                Pause_CheckOpen();
            if ((g_FlowStep == MATCH_STEP_FEVER_LOAD && g_FlowSubStep >= 2) || g_FlowStep == MATCH_STEP_FEVER_PLAY) {
                u8 w = g_MatchWinner;
                u32 pressed = 0;
                if (w & 1)
                    pressed = g_Pad[0].pressed;
                if (w & 2)
                    pressed |= g_Pad[1].pressed;
                if (pressed & 0x800)
                    g_FlowPhase = 2;
            }
        }
        break;
    case 2:
        VsMatch_Exit();
        break;
    }
}

/* 8009D7B8 (108 B) Retail: state 18. */
void VsMatch_Init(void)
{
    g_GameType = 2;
    g_UnknownE6CC = 0;
    Sound_SetReverb(3, 0x7F, 0x7F);
    g_XaWaitStart = 0;
    g_MatchMusicStarted = 0;
    g_RetryRequested = 0;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_GlobalState = 0x13;
}

extern u8 g_SecretStageOf[6];        /* 80052E14: [id - 12] the stage of secret character id 12..17 {5,2,10,7,4,8} */
extern PracticeRecord *g_SideWorkBuffer[2];   /* per side: the practice record */

/* 8009D824 (736 B) Retail: Practice phase 0, load the scene (steps, as VsMatch_LoadScene). Step 1 packs only
 * the active side's character (+0x20 for costume 1; the other side 0xFF); stage ids from 12 (the secret
 * characters') map through g_SecretStageOf. Step 3 takes the other side's work buffer as the practice record
 * (count = 0). */
void Practice_LoadScene(void)
{
    switch (g_FlowStep) {
    case 0:
        Hud_ResetMatchState();
        Xa_Stop();
        g_XaWaitStart = 1;
        if (g_RetryRequested != 0) {
            g_FlowStep = 3;
            break;
        }
        Sfx_StopAll();
        g_FlowStep = 1;
        /* fall through */
    case 1: {
        s32 c;
        Frame_ResetGraphics();
        Match_LoadSharedArchive(g_SharedArchiveBuffer, g_SceneLoadBuffer);
        if (g_ActiveSide == 0) {
            c = g_PlayerCharacter[0];
            if (g_PlayerCostume[0] == 1)
                c += 0x20;
            g_PackedPlayerP1 = c;
            g_PackedPlayerP2 = 0xFF;
        } else {
            c = g_PlayerCharacter[1];
            if (g_PlayerCostume[1] == 1)
                c += 0x20;
            g_PackedPlayerP2 = c;
            g_PackedPlayerP1 = 0xFF;
        }
        g_SceneStage = *(u8 *)&g_StageId;
        if (g_SceneStage >= 0xC)
            g_SceneStage = g_SecretStageOf[g_SceneStage - 0xC];
        g_SceneParam310 = g_SceneLoadBuffer;
        g_SceneParam314 = g_P2ModelArea;
        g_SceneParam304 = g_StageCameraData;
        Scene_LoadStep(0);
        g_FlowStep = 2;
    }
        /* fall through */
    case 2:
        if (Scene_LoadStep(1) == 0)
            g_FlowStep = 3;
        break;
    case 3: {
        PracticeRecord *rec;
        g_MatchTimer = 0;
        g_MatchMusicStarted = 0;
        g_UnknownE6CC = 0;
        rec = g_SideWorkBuffer[(s8)(g_ActiveSide ^ 1)];
        g_PracticeRecord = rec;
        rec->count = 0;
        Camera_InitMatch();
        Actor_BindData(g_SideAnimCtrl, g_Actors[0]);
        Actor_BindData(g_SideAnimCtrl + 0x98, g_Actors[2]);
        Actor_BindData(g_SideAnimCtrl + 0x4C, g_Actors[1]);
        Actor_BindData(g_SideAnimCtrl + 0xE4, g_Actors[3]);
        Chart_Load(*g_StageObject);
        g_SideAnim[0].next_clip = 0x6A;
        g_SideAnim[0].clip_param = 0xF8000000;
        g_SideAnim[0].pending_event = 0;
        g_SideAnim[1].next_clip = 0x6A;
        g_SideAnim[1].clip_param = 0xF8000000;
        g_SideAnim[1].pending_event = 0;
        Match_ResetState();
        Sound_SetMixLevel(g_StageMixLevel[g_StageId], g_StageMixLevel[g_StageId]);
        LoopSfx_StartPair();
        g_RetryRequested = 0;
        g_FlowPhase = 1;
        g_FlowStep = MATCH_STEP_START_MUSIC;
        g_FlowSubStep = 0;
        break;
    }
    }
}

extern s16 Practice_HudColumnX[2];   /* 8009EDF8: side 1 reads past the image end (retail quirk) */
extern const char Str_POINTS[], Str_REST_TIMES[];
s32 Font_DrawNumber(s32 r, s32 g, s32 b, s32 x, s32 y, s32 font, s32 a6, s32 a7, s32 value);  /* 8001FC48: returns the width */
const char Str_LEVEL[8] = "LEVEL";   /* 8008F7FC */

/* 8009DB04 (516 B) Retail: the Practice side column: LEVEL (score tier + 1), POINTS, and REST TIMES =
 * min(beats - look-ahead beat + 1, beats - the last section's start) in bars, (n + 2) >> 2 (arithmetic). */
void Practice_DrawHud(void)
{
    s32 x = Practice_HudColumnX[g_ActiveSide];
    s32 rest, last;
    Font_DrawText(0x80, 0x80, 0x80, x, 0x3C, 0x11, 0, 1, Str_LEVEL);
    Font_DrawNumber(0x80, 0x80, 0x80, x, 0x50, 0x12, 0, 1,
                    (u16)g_MatchSide[g_ActiveSide].level + 1);
    Font_DrawText(0x80, 0x80, 0x80, x, 0x6E, 0x11, 0, 1, Str_POINTS);
    Font_DrawNumber(0x80, 0x80, 0x80, x, 0x82, 0x12, 0, 1, g_Score[g_ActiveSide]);
    last = g_ChartTotalBeats - ((s16 *)g_ChartSections)[-1];
    rest = g_ChartTotalBeats - g_BeatAheadIndex + 1;
    if (last < rest)
        rest = last;
    Font_DrawText(0x80, 0x80, 0x80, x, 0xA0, 0x11, 0, 1, Str_REST_TIMES);
    Font_DrawNumber(0x80, 0x80, 0x80, x, 0xB4, 0x12, 0, 1, (rest + 2) >> 2);
}

/* 8009DD08 (160 B) Retail: restart the stage's XA track for the replay, then wait until the stream
 * position passes the snapshot taken at the request (unsigned compare) -> result step 1. */
void PracticeResult_StartReplayMusic(void)
{
    s16 playing = g_XaTrackPlaying;
    g_XaClock = 0;
    if (playing == -1) {
        u8 stage;
        g_XaWaitStart = 1;
        stage = g_SceneStage;
        Xa_ApplyTrackVolume(stage);
        Xa_Play(stage, 0);
        g_XaStartSnapshot = g_XaStartPos;
    } else if (g_XaStartSnapshot < g_XaCurPos) {
        g_XaWaitStart = 0;
        g_FlowStep = 1;
    }
}

/* 8009DDA8 (44 B) Retail: when the replay's XA track has ended, rewind the record's replay index and
 * return to result step 0. */
void PracticeResult_WaitReplayEnd(void)
{
    if (g_XaTrackPlaying == -1) {
        g_PracticeRecord->play_index = 0;
        g_FlowStep = 0;
    }
}

/* 8009DDD4 (12 B) Retail. */
void PracticeResult_ResetChoice(void)
{
    g_PauseChoice = 0;
}

const char Str_POINTS[] = "POINTS";

const char Str_REST_TIMES[] = "REST TIMES";

const char Str_RESULT[8] = "RESULT";                       /* 8008F818 */
const char Str_FINISH_COMBO[16] = "FINISH COMBO";           /* 8008F820 */
const char Str_DANCE_RATE[12] = "DANCE RATE";               /* 8008F830 */
const char Str_Percent[4] = "%";                            /* 8008F83C */
const char Str_JUST_COMMAND_RATE[20] = "JUST COMMAND RATE"; /* 8008F840 */
const char Str_RETRY_Result[8] = "RETRY";                   /* 8008F854 */
const char Str_QUIT_Result[8] = "QUIT";                     /* 8008F85C */
extern s32 g_BigMoveCount[2], g_GoodCount[2], g_DanceRateTotal[2], g_PerfectCount[2], g_JustCommandTotal[2];
void Match_ReplayReset(void);        /* 80031E70 */

/* 8009DDE0 (1296 B) Retail: the Practice result screen: RESULT, FINISH COMBO (big moves), DANCE RATE and
 * JUST COMMAND RATE (100 x good / total and 100 x perfect / just-command total, signed; the "%" follows at
 * the number's returned width + 122), POINTS. Left (0x8000) picks RETRY, right (0x2000) QUIT (both: no
 * change; a change sounds 0x18); the choice draws bright. Circle/Start (0x840): phase/step/sub-step 0, frame
 * cleanup, sound 0x17; RETRY replays (retry flag), QUIT leaves for the title menu (state 33 -> mode 4,
 * state 6). */
void PracticeResult_DrawAndInput(void)
{
    s32 rate, w;
    u16 pressed;
    s8 old;
    Font_DrawText(0x80, 0x80, 0x80, 0xC8, 0x18, 0x13, 0, 1, Str_RESULT);
    Font_DrawText(0x80, 0x80, 0x80, 0x78, 0x32, 0x11, 0, 1, Str_FINISH_COMBO);
    Font_DrawNumber(0x80, 0x80, 0x80, 0x78, 0x40, 0x12, 0, 1, g_BigMoveCount[g_ActiveSide]);
    rate = (g_GoodCount[g_ActiveSide] * 100) / g_DanceRateTotal[g_ActiveSide];
    Font_DrawText(0x80, 0x80, 0x80, 0x78, 0x56, 0x11, 0, 1, Str_DANCE_RATE);
    w = Font_DrawNumber(0x80, 0x80, 0x80, 0x78, 0x64, 0x12, 0, 1, rate);
    Font_DrawText(0x80, 0x80, 0x80, (s16)(w + 0x7A), 0x64, 0x12, 0, 1, Str_Percent);
    rate = (g_PerfectCount[g_ActiveSide] * 100) / g_JustCommandTotal[g_ActiveSide];
    Font_DrawText(0x80, 0x80, 0x80, 0x78, 0x7A, 0x11, 0, 1, Str_JUST_COMMAND_RATE);
    w = Font_DrawNumber(0x80, 0x80, 0x80, 0x78, 0x88, 0x12, 0, 1, rate);
    Font_DrawText(0x80, 0x80, 0x80, (s16)(w + 0x7A), 0x88, 0x12, 0, 1, Str_Percent);
    Font_DrawText(0x80, 0x80, 0x80, 0x78, 0x9E, 0x11, 0, 1, Str_POINTS);
    Font_DrawNumber(0x80, 0x80, 0x80, 0x78, 0xAC, 0x12, 0, 1, g_Score[g_ActiveSide]);
    pressed = g_Pad[g_ActiveSide].pressed;
    old = (s8)g_PauseChoice;
    if ((pressed & 0xA000) != 0xA000) {
        if (pressed & 0x8000)
            g_PauseChoice = 0;
        else if (pressed & 0x2000)
            g_PauseChoice = 1;
    }
    if (old != (s8)g_PauseChoice)
        Sfx_Play(0x18, -1, -1, -1);
    rate = 0x40;
    if ((s8)g_PauseChoice == 0)
        rate = 0x80;
    Font_DrawText((u8)rate, (u8)rate, (u8)rate, 0x78, 0xC8, 0x14, 0, 1, Str_RETRY_Result);
    rate = 0x40;
    if ((s8)g_PauseChoice != 0)
        rate = 0x80;
    Font_DrawText((u8)rate, (u8)rate, (u8)rate, 0x12C, 0xC8, 0x14, 0, 1, Str_QUIT_Result);
    if (pressed & 0x840) {
        g_FlowPhase = 0;
        g_FlowStep = 0;
        g_FlowSubStep = 0;
        Frame_EndCleanup();
        if ((s8)g_PauseChoice == 0) {
            Sfx_StopAll();
            Sfx_Play(0x17, -1, -1, -1);
            g_RetryRequested = 1;
            Match_ReplayReset();
        } else {
            Sound_CloseBanksFrom(2);
            Sfx_Play(0x17, -1, -1, -1);
            g_UnknownE6B4 = 1;
            Sound_SetMixLevel(0, 0);
            g_GlobalState = 0x21;
            g_NextOverlayMode = 4;
            g_NextState = 6;
        }
    }
}

extern s32 g_PracticeResultFade;     /* 801CC504 */
void Exe_FrameUpdateA(void);         /* 8001361C */
void Exe_FrameUpdateB(void);         /* 8002F1EC */
void SetTile(TILE *p);
void SetSemiTrans(void *p, s32 abe);
void Actor_RequestClip(void *ctrl, s32 mode, s32 clip, s32 speed, s32 data);   /* 80027B10 */
void PracticeResult_StartReplayMusic(void) __attribute__((noinline));
void PracticeResult_WaitReplayEnd(void) __attribute__((noinline));
void PracticeResult_DrawAndInput(void) __attribute__((noinline));

/* 8009E2F0 (632 B) Retail: Practice result every frame. Step 0 restarts the replay music, step 1 waits for
 * its end; the frame updates and the result screen run, the fade (+4 per frame step, max 64) darkens the
 * screen with a semi-transparent 512x240 tile (+ its DR_TPAGE) on ordering-table slot 0. During the replay
 * (step 1) the record's next entry (play_index below count) plays its clip on the active side once the XA
 * clock reaches its time; otherwise the side gets clip request mode 0. */
void PracticeResult_Update(void)
{
    s32 clip = -1, data;
    DR_TPAGE *p;
    TILE *t;
    u8 fade;
    switch (g_FlowStep) {
    case 0:
        PracticeResult_StartReplayMusic();
        break;
    case 1:
        PracticeResult_WaitReplayEnd();
        break;
    }
    Exe_FrameUpdateA();
    Exe_FrameUpdateB();
    PracticeResult_DrawAndInput();
    g_PracticeResultFade += g_FrameStep * 4;
    if (g_PracticeResultFade > 0x40)
        g_PracticeResultFade = 0x40;
    t = (TILE *)g_PrimNext;
    p = (DR_TPAGE *)t;
    t = (TILE *)((u8 *)t + sizeof(DR_TPAGE));
    g_PrimNext = (u8 *)(t + 1);
    SetDrawTPage(p, 1, 1, 0x40);
    SetTile(t);
    SetSemiTrans(t, 1);
    fade = (u8)g_PracticeResultFade;
    t->b0 = fade;
    t->g0 = fade;
    t->r0 = fade;
    t->x0 = 0;
    t->y0 = 0;
    t->w = 0x200;
    t->h = 0xF0;
    GF_ADD_PRIM(g_OrderingTableTop, t);
    GF_ADD_PRIM(g_OrderingTableTop, p);
    if (g_FlowStep == 1) {
        PracticeRecord *rec = g_PracticeRecord;
        if (rec->play_index < rec->count && rec->entry[rec->play_index].time <= g_XaClock) {
            clip = rec->entry[rec->play_index].clip_id;
            data = rec->entry[rec->play_index].clip_param;
            rec->play_index++;
        }
    }
    if (clip >= 0)
        Actor_RequestClip(g_SideAnimCtrl + g_ActiveSide * 0x98, 1, clip, 0x1000, data);
    else
        Actor_RequestClip(g_SideAnimCtrl + g_ActiveSide * 0x98, 0, 0, 0x1000, 0);
}

/* 8009E568 (104 B) Retail: leave Practice for the title menu (state 33 -> mode 4, state 6). */
void Practice_ExitToMenu(void)
{
    Frame_EndCleanup();
    Sfx_StopAll();
    Sound_SetMixLevel(0, 0);
    Sound_CloseBanksFrom(2);
    g_UnknownE6B4 = 1;
    g_GlobalState = 0x21;
    g_NextOverlayMode = 4;
    g_NextState = 6;
}

void Practice_LoadScene(void) __attribute__((noinline));
void Practice_DrawHud(void) __attribute__((noinline));
void PracticeResult_ResetChoice(void) __attribute__((noinline));
void PracticeResult_Update(void) __attribute__((noinline));
void Practice_ExitToMenu(void) __attribute__((noinline));
/* one shared epilogue instead of tail calls: the routine is pinned and must fit its retail size */
void Practice_Update(void) __attribute__((optimize("no-optimize-sibling-calls")));

/* 8009E5D0 (732 B) Retail: state 23, Practice every frame. Phase 0 loads the scene; phase 1 runs the match:
 * the side column (unpaused), the pause check; while the XA stream runs, each new clip of the active side
 * (SideAnim.cur_clip >= 0) is recorded (XA clock, clip, clip_param) into the practice record (no bounds
 * check). From step 4 the comment plays once (slot 14: 0x4C01 below 15000/256 x scoring beats, 0x4C00 below
 * 21000/256 x, else 0x4C02; signed). Unpaused at the match end -> phase 2 (replay index 0, fade 0). Phase 2
 * is the result, phase 3 leaves for the menu. */
void Practice_Update(void)
{
    Xa_Update(g_XaWaitStart);
    Sound_UpdateVoiceSlots();
    Frame_Begin();
    LoopSfx_UpdateFade();
    switch (g_FlowPhase) {
    case 0:
        Practice_LoadScene();
        break;
    case 1:
        Match_UpdateFrame();
        if (g_MatchMusicStarted == 0)
            break;
        if (g_PauseActive == 0)
            Practice_DrawHud();
        Pause_CheckOpen();
        if (g_XaWaitStart == 0 && g_SideAnim[g_ActiveSide].cur_clip >= 0) {
            PracticeRecord *rec = g_PracticeRecord;
            PracticeRecordEntry *e = &rec->entry[rec->count];
            e->time = g_XaClock;
            e->clip_id = (u16)g_SideAnim[g_ActiveSide].cur_clip;
            e->clip_param = g_SideAnim[g_ActiveSide].clip_param;
            __asm__ volatile("" ::: "memory");   /* retail reloads count: entry[256] would overlay it */
            rec->count += 1;
        }
        if (g_PracticeCommentPlayed == 0 && g_FlowStep >= MATCH_STEP_SONG_END) {
            s32 beats = g_ChartScoringBeats;
            s32 score = (s32)g_Score[g_ActiveSide];
            s32 id = 0x4C01;
            if (score >= (beats * 15000) / 256) {
                id = 0x4C00;
                if (score >= (beats * 21000) / 256)
                    id = 0x4C02;
            }
            Sfx_PlayInSlot(0xE, id, -1, -1, -1);
            g_PracticeCommentPlayed = 1;
        }
        if (g_PauseActive == 0 && g_MatchFinished != 0) {
            g_PracticeRecord->play_index = 0;
            PracticeResult_ResetChoice();
            g_FlowPhase = 2;
            g_FlowStep = 0;
            g_PracticeResultFade = 0;
        }
        break;
    case 2:
        PracticeResult_Update();
        break;
    case 3:
        Practice_ExitToMenu();
        break;
    }
}

/* 8009E8AC (116 B) Retail: state 22. */
void Practice_Init(void)
{
    g_GameType = 3;
    g_UnknownE6CC = 0;
    Sound_SetReverb(3, 0x7F, 0x7F);
    g_XaWaitStart = 0;
    g_MatchMusicStarted = 0;
    g_RetryRequested = 0;
    g_PracticeCommentPlayed = 0;
    g_FlowPhase = 0;
    g_FlowStep = 0;
    g_GlobalState = 0x17;
}
