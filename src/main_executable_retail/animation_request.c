/*
 * animation_request.c -- Actor_RequestClip (Main Executable 80027B10..80029087, 1374 instructions). Retail quirks
 * are kept on purpose (marked QUIRK); nothing is "fixed".
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/animation_request.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Callers (Game Flow): Match_UpdateFrame / PracticeResult_Update pass the side's main controller
 * &g_SideAnimCtrl[side * 2], mode 0 (advance), 1 (request) or 5 (forced request), the clip, speed 0x1000 and the
 * clip parameter (length in ticks, or 0xF8000000 = play at the clip's own rate). Void: no caller reads v0.
 *
 * Clip numbers: the request `clip` is logical; the routine resolves a physical clip (index into the actor's clip
 * tables) and hands it to Anim_StepClip 8002ABA8:
 *     0..42     logical dance moves  -> g_ClipMapLogical, Pander's 0/1 alternation, 10 transition substitutions
 *     43..99    further moves        -> g_ClipMapHigh (QUIRK: 43..49 read the substitution table's last bytes)
 *     100..199  states               -> g_StateClipMap; 160..164 dance start, 180..185 / 190..195 staged starts
 *     200..299  two-part reactions   -> g_TwoPartFirst now, g_TwoPartSecond queued so that it ends with the param
 *     >= 300                         -> -1 (no clip)
 * Ids 10 (Capoeira) and 14 (second paired-dancer id) drive a companion dancer of their own (the "pair" code); ids 5
 * (Shorty) and 6 (Pander) mirror every request onto their companion's controller.
 *
 * Confidence: control flow and arithmetic Confirmed (differential proof). Field and global names are Likely unless
 * stated; the names come from what this routine does with them.
 */
#include "dancer.h"

typedef struct {
    u8 scene_kind;                     /* +0 stage kind (11 = the two-sided Robo stage) */
    u8 opaque1[3];
    s16 scale;                         /* +4 stage scale (0x100 = 1.0) */
} StageObject;

typedef struct { u8 from, to, when_cur, pad; } ClipSubst;

/* ---- globals (retail addresses) -------------------------------------------------------------------------------- */
extern AnimCtrl g_SideAnimCtrl[2][2];     /* 80060CC8 [side][0] main, [side][1] companion (80060D14 / 80060DAC) */
extern Actor *g_DancerObjects[2][2];      /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern u8 g_PairFollows[2];               /* 80060CA8 per side: companion copies the main's pose (0: plays own clip) */
extern u8 g_PairSwapped[2];               /* 80060CAA per side: companion stands left of the main (x below) */
extern u8 g_PairRejoin[2];                /* 80060CAC per side: companion has just gone back to following */
extern u8 g_PairCentre[2];                /* 80060CAE per side: re-centre both on their midpoint after the start */
extern u8 g_PairStaged[2];                /* 80060CB0 per side: positions set by a staged start; pair code stops */
extern StageObject *g_StageObject;        /* 8008A2C8 */
extern s8 g_Stage11Side;                  /* 801EA08C stage 11 overlay: the side the stage faces */
extern s16 g_GameType;                    /* 8005E6A4 1 1P, 2 VS, 3 practice, 4 Dance View, 5 ending */
extern s32 g_FrameStep;                   /* 8006EE8C ticks since the previous update */
extern s32 g_StageShadow[];               /* 8005E538 [1] > 0: the floor shows, so the companion's shadow is drawn */
extern MATRIX g_CameraView;               /* 8005E4D0 */
extern VECTOR g_DanceStartRoot;           /* 80052020 root offset installed on dance start (all zero) */
extern u8 g_ClipMapLogical[];             /* 80052B84 logical 0..42 -> physical */
extern ClipSubst g_ClipSubst[10];         /* 80052BB0 transition substitutions {from, to, when current} */
extern u8 g_ClipMapHigh[];                /* 80052BD8 logical 50..99 -> physical, indexed clip - 50 */
extern u8 g_StateClipMap[];               /* 80052BF8 state 100..199 -> physical, indexed clip - 100 */
extern u8 g_TwoPartFirst[];               /* 80052C5C two-part reaction: first clip */
extern u8 g_TwoPartSecond[];              /* 80052C64 two-part reaction: second clip (also mode 0's follow-up) */
extern VECTOR g_PairTarget;               /* 80052C6C id 10: where the companion's root offset is heading */
extern u8 g_P1PairHandA;                  /* 801D03B7 P1 character data: hand node for companion node 14 */
extern u8 g_P1PairHandB;                  /* 801D03B8 P1 character data: hand node for companion node 17 */
extern u8 g_P2PairHandA;                  /* 801D7A0B P2 character data: hand node for companion node 14 */
extern u8 g_P2PairHandB;                  /* 801D7A0C P2 character data: hand node for companion node 17 */

/* ---- callees ------------------------------------------------------------------------------------------------- */
void Pose_CopyValidMatrices(MATRIX *src, MATRIX *dst);  /* 800135AC 30 entries, skips t[0] == 0x80000000 */
void Copy32Bytes(void *dst, const void *src);           /* 8001F0C8 */
void Anim_StepClip(AnimCtrl *c, int mode, int clip, int speed, s32 param);  /* 8002ABA8 */
void Model_DrawTreeEntry(Node *root);                   /* 80029D4C */
void Actor_DrawShadow(Actor *a, VECTOR *scale, MATRIX *m); /* 8002BBB8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2); /* 8004572C PsyQ (GTE) */
void SetColorMatrix(MATRIX *m);                         /* 80045FAC PsyQ (GTE) */
void SetBackColor(int r, int g, int b);                 /* 8004603C PsyQ (GTE) */
void LoadAverage12(void *v0, void *v1, int p0, int p1, void *out); /* 800479DC PsyQ (GTE), by signature */

#define IS_PAIR(a) ((a)->kind == 10 || (a)->kind == 14)
#define PRACTICE_OR_VIEW (g_GameType == 3 || g_GameType == 4)

void Actor_RequestClip(AnimCtrl *ctrl, int mode, int clip, int speed, s32 clip_param)
{
    VECTOR mid, delta;                 /* sp+0x18, sp+0x28 */
    MATRIX saved_view, view;           /* sp+0x38, sp+0x58 */
    VECTOR scale;                      /* sp+0x78 */
    MATRIX shadow;                     /* sp+0x88 */
    Actor *actor = ctrl->actor;
    u32 side = actor->side;
    Actor *partner = g_DancerObjects[side][1];   /* NULL for dancers without a companion */
    AnimCtrl *comp = &g_SideAnimCtrl[side][1];   /* the side's companion controller */
    int request = clip;                /* the clip as requested */
    int pair_clip;                     /* QUIRK: unset in one case of mode 0, see below */
    s32 pair_param;
    s32 pair_offset;                   /* companion x distance (ids 10/14) */
    u32 was_following;
    u32 i;
    int n;                             /* scratch: landing height, landing clip, swaps */

    /* screen = camera x world for every node of the subtree */
    void Model_ScreenMatrices(Node *node)   /* 80027AB0 */
    {
        if (node != 0) {
            CompMatrix(&g_CameraView, &node->world, &node->screen);
            Model_ScreenMatrices(node->sibling);
            Model_ScreenMatrices(node->child);
        }
    }

    /* 80027B90: pair distance, the stage scale applied; stage 11 shrinks it to 1/14 on the far side */
    if (IS_PAIR(actor)) {
        pair_offset = g_PairSwapped[side] == 0 ? 0x154 : -0x154;
        pair_offset = pair_offset * g_StageObject->scale >> 8;
        if (g_StageObject->scene_kind == 11 && (side & 1) != g_Stage11Side)
            pair_offset /= 14;
    }

    if (mode != 0) {
        /* 80027C40: a new request */
        if (mode == 5)
            mode = 1;                  /* forced request: keeps the queued wait */
        else
            ctrl->wait = 0;
        ctrl->blend_start = 0x400;
        ctrl->blend_rate = 0x100;
        if (clip < 43) {
            /* 80027C6C: logical moves */
            if (clip < 2 && actor->clip >= 2) {
                ctrl->blend_start = 0x200;
                ctrl->blend_rate = 0x40;
            }
            clip = g_ClipMapLogical[clip];
            if (actor->kind == 6 && clip == 0 && actor->clip == 0)
                clip = 1;              /* Pander alternates neutral 0 / 1 */
            for (i = 0; i < 10; i++)   /* chained: a later entry can rewrite an earlier result */
                if (clip == g_ClipSubst[i].from && actor->clip == g_ClipSubst[i].when_cur)
                    clip = g_ClipSubst[i].to;
        } else if (clip < 100) {
            /* 80027D24. QUIRK: clips 43..49 index below the table, into g_ClipSubst's last bytes */
            clip = g_ClipMapHigh[clip - 50];
            if (clip == 0 || clip >= 0x50)
                clip = -1;
        } else if (clip < 200) {
            /* 80027D58: states */
            if (clip == 106) {         /* standing idle: slow blend */
                ctrl->blend_start = 0x200;
                ctrl->blend_rate = 0x40;
            }
            if (clip >= 160 && clip < 165 && !PRACTICE_OR_VIEW) {
                /* 80027DA4: dance start (Fever) */
                s32 x, y, z, w;
                AnimCtrl *c;
                AnimCtrl (*ctrls)[2] = g_SideAnimCtrl;

                actor->posed = 0;
                actor->root.t[0] = 0;
                actor->root.t[2] = 0;
                c = ctrls[actor->side];
                x = g_DanceStartRoot.vx;
                y = g_DanceStartRoot.vy;
                z = g_DanceStartRoot.vz;
                w = g_DanceStartRoot.pad;
                c->root_offset.vx = x;
                c->root_offset.vy = y;
                c->root_offset.vz = z;
                c->root_offset.pad = w;
                c = ctrls[actor->side];
                c[1].root_offset.vx = x;
                c[1].root_offset.vy = y;
                c[1].root_offset.vz = z;
                c[1].root_offset.pad = w;
                if (actor->kind == 5) {
                    /* 80027E3C: Shorty's companion at her root offset plus the spawn difference */
                    partner->root.t[0] = actor->root.t[0] + (partner->spawn.vx - actor->spawn.vx);
                    partner->root.t[2] = actor->root.t[2] + (partner->spawn.vz - actor->spawn.vz);
                    partner->posed = 0;
                    g_SideAnimCtrl[actor->side][1].root_offset.vx = partner->root.t[0];
                    g_SideAnimCtrl[actor->side][1].root_offset.vz = partner->root.t[2];
                } else if (IS_PAIR(actor)) {
                    /* 80027ED0: the pair splits the spawn distance */
                    s32 half = (partner->spawn.vx - actor->spawn.vx) >> 1;

                    actor->root.t[0] = -half;
                    partner->root.t[0] = half;
                    g_SideAnimCtrl[actor->side][0].root_offset.vx = actor->root.t[0];
                    g_SideAnimCtrl[actor->side][1].root_offset.vx = partner->root.t[0];
                    partner->posed = 0;
                    g_PairStaged[actor->side] = 1;
                    g_PairSwapped[actor->side] = 0;
                }
            }
            if (!PRACTICE_OR_VIEW) {
                /* 80027F84: staged starts */
                if (clip >= 180 && clip < 186) {
                    actor->posed = 0;
                    actor->root.t[0] = 0;
                    actor->root.t[2] = 0;
                    if (IS_PAIR(actor)) {
                        partner->posed = 0;
                        if (actor->side == 0)
                            partner->root.t[0] = -0x200 * g_StageObject->scale >> 8;
                        else
                            partner->root.t[0] = 0x200 * g_StageObject->scale >> 8;
                        partner->root.t[2] = -0x200 * g_StageObject->scale >> 8;
                        g_PairStaged[actor->side] = 1;
                        g_PairSwapped[actor->side] = 0;
                    }
                } else if (clip >= 190 && clip < 196) {
                    actor->posed = 0;
                    actor->root.t[0] = 0;
                    actor->root.t[2] = 0;
                    if (IS_PAIR(actor)) {
                        partner->posed = 0;
                        partner->root.t[0] = 0;
                        partner->root.t[2] = -0x200 * g_StageObject->scale >> 8;
                        g_PairStaged[actor->side] = 1;
                        g_PairSwapped[actor->side] = 0;
                    }
                }
            }
            /* 8002808C */
            clip = g_StateClipMap[clip - 100];
            if (clip == 0x84) {        /* per-side clip pair 0x84/0x85 (0x86/0x87) */
                if (IS_PAIR(actor) || (actor->clip == 0x7E || actor->clip == 0x7F) || actor->clip == 0x83) {
                    clip = actor->side + 0x86;
                } else {
                    ctrl->queued_clip = actor->side + 0x86;
                    clip = actor->side + 0x84;
                    ctrl->wait = actor->clip_len[clip] * 2;
                }
            }
            if (IS_PAIR(actor) && (clip >= 0x65 && clip < 0x6A))
                clip += 0x11;          /* the pair's Fever block sits 0x11 later */
        } else if (clip < 300) {
            /* 80028150: two-part reaction; the second part is queued so that it ends with clip_param */
            ctrl->queued_clip = clip - 200;
            clip = g_TwoPartFirst[ctrl->queued_clip];
            ctrl->wait = clip_param - actor->clip_len[g_TwoPartSecond[ctrl->queued_clip]] * 2;
            if (ctrl->wait <= 0)
                ctrl->wait = 1;
            clip_param = CLIP_PARAM_OWN_RATE;
        } else {
            clip = -1;
        }
        pair_clip = clip;

        /* 800281BC: the pair's companion clip */
        pair_param = clip_param;
        if (IS_PAIR(actor)) {
            was_following = g_PairFollows[actor->side];
            g_PairFollows[actor->side] = 0;
            if (clip >= 0x36 && clip < 0x43) {
                pair_clip = clip + 0x2F;   /* companion's own versions 101..113 */
            } else if (clip >= 0x5E && clip < 0x61) {
                pair_clip = clip + 0x14;   /* results 114..116 */
            } else if (clip >= 0x76 && clip < 0x7A) {
                pair_clip = clip + 4;
            } else if (clip >= 0x7E && clip < 0x84) {
                if (request >= 190) {
                    pair_clip = (request - 188) % 6 + 0x7E;
                } else if (actor->kind == 14) {
                    pair_clip = 0;
                    pair_param = -1;
                } else {
                    pair_clip = 0x88;
                    pair_param = CLIP_PARAM_OWN_RATE;
                }
            } else if (clip >= 0x84 && clip < 0x88) {
                pair_clip = clip;
            } else {
                g_PairFollows[actor->side] = 1;
            }
        }

        /* 800282CC: landing check; a move from the air starts with landing clip 69 (high) or 70 (low) */
        if (actor->kind != 12 && actor->kind != 13 && actor->kind != 14 && clip >= 0 && actor->posed &&
            ctrl->wait <= 0 &&
            (clip == 0x47 || clip == 0 || clip == 6 || clip == 5 || clip == 4 || clip == 3 || clip == 2 ||
             (clip >= 0x36 && clip < 0x43 && !IS_PAIR(actor)) || clip == 0x4F)) {
            int b, r;

            n = actor->nodes[actor->node_map[0x22]].world.t[1];
            r = actor->nodes[actor->node_map[0x20]].world.t[1];
            b = actor->nodes[actor->node_map[0x23]].world.t[1];
            if (b < n)
                n = b;
            n -= r;
            n = n * 85 / actor->scale_a.vy;
            if (n >= -100) {
                int frames;

                if (n >= 500) {
                    n = 0x45;
                    ctrl->blend_start = 0x400;
                    ctrl->blend_rate = 0x100;
                } else {
                    n = 0x46;
                    ctrl->blend_start = 0x200;
                    ctrl->blend_rate = 0x40;
                }
                frames = actor->clip_desc[clip]->frames;
                if (clip_param >= 0 && frames >= 4) {
                    ctrl->queued_param = clip_param * (frames - 2) / frames;
                    clip_param -= ctrl->queued_param;   /* the landing takes the first 2/frames */
                    ctrl->wait = clip_param;
                } else {
                    ctrl->queued_param = clip_param;
                    ctrl->wait = actor->clip_len[n] * 2;
                    clip_param = CLIP_PARAM_OWN_RATE;
                }
                ctrl->queued_clip = clip;
                clip = n;
                if (partner) {
                    comp->blend_start = ctrl->blend_start;
                    comp->blend_rate = ctrl->blend_rate;
                    comp->queued_param = ctrl->queued_param;
                    comp->wait = ctrl->wait;
                    comp->queued_clip = pair_clip;
                    pair_clip = clip;
                    g_PairFollows[actor->side] = 1;
                }
            }
        }

        /* 8002851C: pair midpoint; re-centre when the companion plays its own clip */
        if (IS_PAIR(actor)) {
            mid.vx = (actor->pos.vx + partner->pos.vx) >> 1;
            mid.vz = (actor->pos.vz + partner->pos.vz) >> 1;
            g_PairCentre[actor->side] = 0;
            if (g_PairFollows[actor->side] == 0)
                g_PairCentre[actor->side] = 1;
        }
        /* 800285A0: id 10 leaving the follow keeps the companion's pose where it was */
        if (actor->kind == 10) {
            if (was_following && g_PairFollows[actor->side] == 0) {
                Pose_CopyValidMatrices(actor->kept, partner->kept);
                Copy32Bytes(&partner->root_matrix, &actor->root_matrix);
                partner->root_matrix.t[0] = actor->root_matrix.t[0] + pair_offset;
            }
            g_PairRejoin[actor->side] = 0;
            if (!was_following && g_PairFollows[actor->side])
                g_PairRejoin[actor->side] = 1;
        }
        /* 80028650: order of the pair along x; swap the queued clips and root rows when it changes */
        if (IS_PAIR(actor) && !g_PairStaged[actor->side]) {
            u8 old = g_PairSwapped[actor->side];
            struct { Actor *a[2][2]; } *dancers = (void *)g_DancerObjects;  /* loads the table before the side */

            if (dancers->a[actor->side][1]->pos.vx < actor->pos.vx) {
                g_PairSwapped[actor->side] = 1;
                if (!g_PairFollows[actor->side]) {
                    n = clip;
                    clip = pair_clip;
                    pair_clip = n;
                    n = ctrl->queued_clip;
                    ctrl->queued_clip = comp->queued_clip;
                    comp->queued_clip = n;
                }
            } else {
                g_PairSwapped[actor->side] = 0;
            }
            if (old != g_PairSwapped[actor->side]) {
                COPY_VECTOR(delta, ctrl->root_offset);
                COPY_VECTOR(ctrl->root_offset, comp->root_offset);
                COPY_VECTOR(comp->root_offset, delta);
                n = ctrl->word_38;
                ctrl->word_38 = comp->word_38;
                comp->word_38 = n;
                pair_offset = -pair_offset;
            }
        }
        /* 80028798: every request gives the companion controller the same blend */
        comp->blend_start = ctrl->blend_start;
        comp->blend_rate = ctrl->blend_rate;
    } else if (ctrl->wait > 0) {
        /* 800287B0: mode 0 counts the queued wait down and starts the queued clip when it runs out */
        ctrl->wait -= g_FrameStep;
        if (ctrl->wait <= 0) {
            if (actor->clip == 0x45 || actor->clip == 0x46) {          /* landing done: the move it delayed */
                mode = 2;
                clip = ctrl->queued_clip;
                clip_param = ctrl->queued_param;
                pair_clip = comp->queued_clip;
                pair_param = clip_param;
            } else if (actor->clip == 0x84 || actor->clip == 0x85) {   /* first half of the per-side pair */
                mode = 1;
                clip = ctrl->queued_clip;
                clip_param = CLIP_PARAM_OWN_RATE;
                /* QUIRK: pair_clip and pair_param stay unset here. Only ids other than 10/14 play 0x84/0x85 and
                 * only ids 10/14 read them, so play never combines the two. */
            } else {                   /* second part of a two-part reaction */
                mode = 1;
                clip_param = CLIP_PARAM_OWN_RATE;
                clip = g_TwoPartSecond[ctrl->queued_clip];
                pair_clip = clip;
                pair_param = CLIP_PARAM_OWN_RATE;
                if (clip == 0x5D) {    /* getting up: root height back to the start */
                    actor->root.t[1] = actor->spawn.vy;
                    if (partner)
                        partner->root.t[1] = partner->spawn.vy;
                }
            }
            if (IS_PAIR(actor)) {
                g_PairCentre[actor->side] = 0;
                g_PairRejoin[actor->side] = 0;
                if (clip != pair_clip)
                    g_PairFollows[actor->side] = 0;
            }
        }
    }

    /* 800288B4 */
    Anim_StepClip(ctrl, mode, clip, speed, clip_param);
    if (IS_PAIR(actor) && mode != 0 && !g_PairStaged[actor->side]) {
        if (g_PairCentre[actor->side]) {
            actor->root.t[0] = mid.vx;
            actor->root.t[2] = mid.vz;
        }
        if (g_PairRejoin[actor->side]) {
            actor->root.t[0] += mid.vx - (pair_offset >> 1) - actor->pos.vx;
            actor->root.t[2] += mid.vz - actor->pos.vz;
            partner->root.t[0] = partner->pos.vx - (actor->pos.vx - actor->root.t[0]);
            partner->root.t[2] = partner->pos.vz - (actor->pos.vz - actor->root.t[2]);
        }
    }

    /* 800289C0: ids 5 and 6 repeat the request on an active companion; two identical bodies */
    if (g_GameType != 4 && actor->kind == 5) {
        if (actor->side == 0) {
            if (g_DancerObjects[0][1]->active)
                Anim_StepClip(&g_SideAnimCtrl[0][1], mode, clip, speed, clip_param);
        } else {
            if (g_DancerObjects[1][1]->active)
                Anim_StepClip(&g_SideAnimCtrl[1][1], mode, clip, speed, clip_param);
        }
    }
    if (g_GameType != 4 && actor->kind == 6) {
        if (actor->side == 0) {
            if (g_DancerObjects[0][1]->active)
                Anim_StepClip(&g_SideAnimCtrl[0][1], mode, clip, speed, clip_param);
        } else {
            if (g_DancerObjects[1][1]->active)
                Anim_StepClip(&g_SideAnimCtrl[1][1], mode, clip, speed, clip_param);
        }
    }

    /* 80028B08: id 10's companion plays its own clip */
    if (actor->kind == 10 && !g_PairFollows[actor->side] && partner->active) {
        if (mode != 0) {
            Anim_StepClip(comp, mode, pair_clip, speed, pair_param);
            if (g_PairCentre[actor->side] && !g_PairStaged[actor->side]) {
                partner->root.t[0] = mid.vx;
                partner->root.t[2] = mid.vz;
            }
        } else {
            Anim_StepClip(comp, 0, clip, speed, clip_param);
        }
    }
    /* 80028BC4: id 14's companion always plays its own clip */
    if (actor->kind == 14 && partner->active) {
        if (mode != 0) {
            Anim_StepClip(comp, mode, pair_clip, speed, pair_param);
            if (!g_PairStaged[actor->side]) {
                if (g_PairCentre[actor->side]) {
                    partner->root.t[0] = mid.vx;
                    partner->root.t[2] = mid.vz;
                } else {
                    partner->root.t[0] = actor->root.t[0] + pair_offset;
                    partner->root.t[2] = actor->root.t[2];
                }
            }
        } else {
            Anim_StepClip(comp, 0, clip, speed, clip_param);
        }
    }

    /* 80028C84: id 10's following companion copies the main's pose (moved by the pair distance, blended
     * in on a rejoin), takes its hand nodes, and is drawn here with its shadow */
    if (actor->kind == 10 && g_PairFollows[actor->side] && partner->active && actor->visible &&
        !g_PairStaged[actor->side]) {
        if (g_PairRejoin[actor->side])
            partner->blend = actor->blend;
        else
            partner->blend = 0x1000;
        g_PairTarget.vx = actor->root.t[0] + pair_offset;
        g_PairTarget.vy = actor->root.t[1];
        g_PairTarget.vz = actor->root.t[2];
        if (partner->blend < 0x1000) {
            LoadAverage12(&g_PairTarget, partner->root.t, partner->blend, 0x1000 - partner->blend, partner->root.t);
        } else {
            partner->root.t[0] = g_PairTarget.vx;
            partner->root.t[1] = g_PairTarget.vy;
            partner->root.t[2] = g_PairTarget.vz;
        }
        delta.vx = partner->root.t[0] - actor->root.t[0];
        delta.vz = partner->root.t[2] - actor->root.t[2];
        partner->pos.vx = actor->pos.vx + delta.vx;
        partner->pos.vz = actor->pos.vz + delta.vz;
        for (i = 0; i < 23; i++) {
            Copy32Bytes(&partner->nodes[i].world, &actor->nodes[i].world);
            Copy32Bytes(&partner->nodes[i].light, &actor->nodes[i].light);
            partner->nodes[i].world.t[0] += delta.vx;
            partner->nodes[i].world.t[2] += delta.vz;
        }
        if (actor->side == 0) {
            partner->nodes[14].child = &partner->nodes[g_P1PairHandA];
            partner->node_map[11] = g_P1PairHandA;
            partner->nodes[17].child = &partner->nodes[g_P1PairHandB];
            partner->node_map[13] = g_P1PairHandB;
        } else {
            partner->nodes[14].child = &partner->nodes[g_P2PairHandA];
            partner->node_map[11] = g_P2PairHandA;
            partner->nodes[17].child = &partner->nodes[g_P2PairHandB];
            partner->node_map[13] = g_P2PairHandB;
        }
        Copy32Bytes(&saved_view, &g_CameraView);
        CompMatrix(&g_CameraView, &partner->draw, &view);
        Copy32Bytes(&g_CameraView, &view);
        Model_ScreenMatrices(partner->nodes);
        Copy32Bytes(&g_CameraView, &saved_view);
        SetColorMatrix(&partner->color);
        SetBackColor(partner->back_rgb[0], partner->back_rgb[1], partner->back_rgb[2]);
        Model_DrawTreeEntry(partner->nodes);
        if (g_StageShadow[1] > 0) {
            scale.vx = (partner->scale_a.vx * partner->scale_b.vx >> 12) * partner->scale_c.vx >> 12;
            scale.vy = (partner->scale_a.vy * partner->scale_b.vy >> 12) * partner->scale_c.vy >> 12;
            scale.vz = (partner->scale_a.vz * partner->scale_b.vz >> 12) * partner->scale_c.vz >> 12;
            CompMatrix(&g_CameraView, &partner->draw, &shadow);
            Actor_DrawShadow(partner, &scale, &shadow);
        }
    }
}
