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
 * tables) and hands it to Actor_SetClip 8002ABA8:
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
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

#define CLIP_PARAM_OWN_RATE ((s32)0xF8000000)  /* play at the clip's own rate (to its end) */

typedef struct {                       /* PsyQ MATRIX, 0x20 bytes */
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} MATRIX;

typedef struct ModelNode {             /* 0xB0 bytes; an actor's node list is an array of these (23 used here) */
    u8 opaque00[0x2C];
    MATRIX world;                      /* +0x2C world matrix; t[1] (+0x44) = world height (Confirmed by 80028370) */
    MATRIX pose_b;                     /* +0x4C second pose matrix, copied with world (use not traced) */
    MATRIX screen;                     /* +0x6C camera x world, written by Model_ScreenMatrices 80027AB0 */
    u8 opaque8C[8];
    struct ModelNode *child;           /* +0x94 (walked by 80027AB0) */
    struct ModelNode *sibling;         /* +0x98 (walked by 80027AB0) */
    u8 opaque9C[0x14];
} ModelNode;

typedef struct {
    u8 opaque0[2];
    u16 frames;                        /* +2 frame count (lhu) */
} ClipDesc;

typedef struct Actor {
    u8 active;                         /* +0x000 nonzero = drawn / updated (companions start inactive) */
    u8 opaque001[2];
    u8 fall_armed;                     /* +0x003 nonzero lets the landing check run; staged starts clear it */
    u8 kind;                           /* +0x004 raw character id */
    u8 side;                           /* +0x005 0 = P1, 1 = P2 */
    u8 opaque006[2];
    u8 companion_shown;                /* +0x008 id 10: the follow/draw of the companion runs only when set */
    u8 opaque009[0x1F];
    ModelNode *nodes;                  /* +0x028 node list */
    u8 opaque02C[0x3C0];
    MATRIX pose_cache[30];             /* +0x3EC per-track matrices; t[0] == 0x80000000 marks an unused entry */
    MATRIX root_matrix;                /* +0x7AC root matrix (t[0] at +0x7C0) */
    u8 opaque7CC[0x29];
    u8 hand_node_a;                    /* +0x7F5 node index the pair code links under node 14 */
    u8 opaque7F6;
    u8 hand_node_b;                    /* +0x7F7 node index the pair code links under node 17 */
    u8 opaque7F8[0x12];
    u8 node_ref;                       /* +0x80A landing check: reference node */
    u8 opaque80B;
    u8 node_low_a;                     /* +0x80C landing check: the lower of these two ... */
    u8 node_low_b;                     /* +0x80D ... is compared with node_ref */
    u8 opaque80E[2];
    s32 pos[3];                        /* +0x810 world position (x, y, z) */
    u8 opaque81C[0xC];
    u16 *clip_len;                     /* +0x828 clip length table (u16 per physical clip) */
    ClipDesc **clip_desc;              /* +0x82C clip descriptor table */
    u8 opaque830[0xC88];
    s32 root_ofs[3];                   /* +0x14B8 root offset (x, y, z) added to the pose */
    MATRIX draw_matrix;                /* +0x14C4 composed with the camera to draw the actor */
    s32 scale_a[3];                    /* +0x14E4 scale; scale_a[1] also divides the landing height */
    u8 opaque14F0[4];
    s32 scale_b[3];                    /* +0x14F4 */
    u8 opaque1500[4];
    s32 scale_c[3];                    /* +0x1504 (shadow scale = a * b * c, 4.12 fixed point) */
    u8 opaque1510[0x14];
    s32 bind_pos[3];                   /* +0x1524 spawn / bind position */
    u8 opaque1530[0x16];
    u16 pair_blend;                    /* +0x1546 blend weight (0x1000 = 1.0) */
    u8 opaque1548[4];
    u32 cur_clip;                      /* +0x154C physical clip playing */
    u8 opaque1550[0x2C];
    MATRIX color_matrix;               /* +0x157C SetColorMatrix source */
    u8 back_rgb[3];                    /* +0x159C SetBackColor r, g, b */
} Actor;

typedef struct {                       /* clip-request controller, 0x4C bytes; two per side (main, companion) */
    Actor *actor;                      /* +0x00 */
    u8 opaque04[2];
    u16 blend_step;                    /* +0x06 transition blend step (0x400 default, 0x200 slow) */
    u16 blend_limit;                   /* +0x08 transition blend limit (0x100 default, 0x40 slow) */
    u8 opaque0A[6];
    u32 fraction;                      /* +0x10 (animation_status.c) */
    s32 rate;                          /* +0x14 (animation_status.c) */
    u8 opaque18[0x10];
    s32 root_offset[4];                /* +0x28 root offset row (x, y, z, w); swapped with the companion's */
    s32 word_38;                       /* +0x38 swapped with the companion's together with root_offset (Unknown) */
    u8 opaque3C[4];
    u8 queued_clip;                    /* +0x40 clip (or two-part index) to start when wait runs out */
    u8 opaque41[3];
    s32 wait;                          /* +0x44 ticks until the queued clip starts (<= 0: nothing queued) */
    s32 queued_param;                  /* +0x48 clip parameter for the queued clip */
} AnimCtrl;

typedef struct {
    u8 scene_kind;                     /* +0 stage kind (11 = the two-sided Robo stage) */
    u8 opaque1[3];
    s16 scale;                         /* +4 stage scale (0x100 = 1.0) */
} StageObject;

typedef struct { u8 from, to, when_cur, pad; } ClipSubst;

#if __GNUC__ >= 4   /* CC1PSX 2.95 has no _Static_assert */
_Static_assert(sizeof(ModelNode) == 0xB0, "node stride");
_Static_assert(__builtin_offsetof(Actor, nodes) == 0x28, "nodes");
_Static_assert(__builtin_offsetof(Actor, pose_cache) == 0x3EC, "pose_cache");
_Static_assert(__builtin_offsetof(Actor, root_matrix) == 0x7AC, "root_matrix");
_Static_assert(__builtin_offsetof(Actor, hand_node_a) == 0x7F5, "hand_node_a");
_Static_assert(__builtin_offsetof(Actor, hand_node_b) == 0x7F7, "hand_node_b");
_Static_assert(__builtin_offsetof(Actor, node_ref) == 0x80A, "node_ref");
_Static_assert(__builtin_offsetof(Actor, pos) == 0x810, "pos");
_Static_assert(__builtin_offsetof(Actor, clip_len) == 0x828, "clip_len");
_Static_assert(__builtin_offsetof(Actor, root_ofs) == 0x14B8, "root_ofs");
_Static_assert(__builtin_offsetof(Actor, draw_matrix) == 0x14C4, "draw_matrix");
_Static_assert(__builtin_offsetof(Actor, scale_a) == 0x14E4, "scale_a");
_Static_assert(__builtin_offsetof(Actor, scale_b) == 0x14F4, "scale_b");
_Static_assert(__builtin_offsetof(Actor, scale_c) == 0x1504, "scale_c");
_Static_assert(__builtin_offsetof(Actor, bind_pos) == 0x1524, "bind_pos");
_Static_assert(__builtin_offsetof(Actor, pair_blend) == 0x1546, "pair_blend");
_Static_assert(__builtin_offsetof(Actor, cur_clip) == 0x154C, "cur_clip");
_Static_assert(__builtin_offsetof(Actor, color_matrix) == 0x157C, "color_matrix");
_Static_assert(__builtin_offsetof(Actor, back_rgb) == 0x159C, "back_rgb");
_Static_assert(sizeof(AnimCtrl) == 0x4C, "controller stride");
_Static_assert(__builtin_offsetof(AnimCtrl, root_offset) == 0x28, "root_offset");
_Static_assert(__builtin_offsetof(AnimCtrl, queued_clip) == 0x40, "queued_clip");
_Static_assert(__builtin_offsetof(AnimCtrl, wait) == 0x44, "wait");
#endif

/* ---- globals (retail addresses) -------------------------------------------------------------------------------- */
extern AnimCtrl g_SideAnimCtrl[4];        /* 80060CC8 [side*2] main, [side*2+1] companion (80060D14 / 80060DAC) */
extern Actor *g_DancerObjects[2][2];      /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern u8 g_PairFollows[2];               /* 80060CA8 per side: companion copies the main's pose (0: plays own clip) */
extern u8 g_PairSwapped[2];               /* 80060CAA per side: companion stands left of the main (x below) */
extern u8 g_PairRejoin[2];                /* 80060CAC per side: companion has just gone back to following */
extern u8 g_PairCentre[2];                /* 80060CAE per side: re-centre both on their midpoint after the start */
extern u8 g_PairStaged[2];                /* 80060CB0 per side: positions set by a staged start; pair code stops */
extern StageObject *g_StageObject;        /* 8008A2C8 */
extern s8 g_Stage11Side;                  /* 801EA08C stage 11 overlay: the side the stage faces */
extern s16 g_GameType;                    /* 8005E6A4 1 1P, 2 VS, 3 practice, 4 Dance View, 5 ending */
#define BRANCH_OF(a) ((a)->kind)
extern s32 g_FrameStep;                   /* 8006EE8C ticks since the previous update */
extern s32 g_floor_hidden;                /* 8005E53C > 0: the pair code also draws the companion's shadow */
extern MATRIX g_CameraView;               /* 8005E4D0 */
extern s32 g_DanceStartRows[4];           /* 80052020 root offset row installed on dance start (all zero) */
extern const u8 g_ClipMapLogical[];       /* 80052B84 logical 0..42 -> physical */
extern const ClipSubst g_ClipSubst[10];   /* 80052BB0 transition substitutions {from, to, when current} */
extern const u8 g_ClipMapHigh[];          /* 80052BD8 logical 50..99 -> physical, indexed clip - 50 */
extern const u8 g_StateClipMap[];         /* 80052BF8 state 100..199 -> physical, indexed clip - 100 */
extern const u8 g_TwoPartFirst[];         /* 80052C5C two-part reaction: first clip */
extern const u8 g_TwoPartSecond[];        /* 80052C64 two-part reaction: second clip (also mode 0's follow-up) */
extern s32 g_PairTarget[3];               /* 80052C6C id 10: where the companion's root offset is heading */
extern u8 g_P1PairHandA;                  /* 801D03B7 P1 character data: hand node for companion node 14 */
extern u8 g_P1PairHandB;                  /* 801D03B8 P1 character data: hand node for companion node 17 */
extern u8 g_P2PairHandA;                  /* 801D7A0B P2 character data: hand node for companion node 14 */
extern u8 g_P2PairHandB;                  /* 801D7A0C P2 character data: hand node for companion node 17 */

/* ---- callees ------------------------------------------------------------------------------------------------- */
void Pose_CopyValidMatrices(MATRIX *src, MATRIX *dst);  /* 800135AC 30 entries, skips t[0] == 0x80000000 */
void Copy32Bytes(void *dst, const void *src);           /* 8001F0C8 */
void Model_ScreenMatrices(ModelNode *root);             /* 80027AB0 (retail also passes v0 = &mid; unused) */
void Actor_SetClip(AnimCtrl *c, int mode, int clip, int speed, s32 param);  /* 8002ABA8 */
void Model_DrawTreeEntry(ModelNode *root);              /* 80029D4C */
void Actor_DrawShadow(Actor *a, s32 *scale, MATRIX *m); /* 8002BBB8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2); /* 8004572C PsyQ (GTE) */
void SetColorMatrix(MATRIX *m);                         /* 80045FAC PsyQ (GTE) */
void SetBackColor(int r, int g, int b);                 /* 8004603C PsyQ (GTE) */
void LoadAverage12(s32 *v0, s32 *v1, int p0, int p1, s32 *out); /* 800479DC PsyQ (GTE), by signature */

#define IS_PAIR(a) ((a)->kind == 10 || (a)->kind == 14)
#define GAME_TYPE_3_OR_4() ((u32)((u16)g_GameType - 3) < 2)   /* lhu: practice or Dance View */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 1430 words, 4924 bytes longer;
 * open: no exact form found yet. */
void Actor_RequestClip(AnimCtrl *ctrl, int mode, int clip, int speed, s32 clip_param)
{
    Actor *actor = ctrl->actor;
    u32 side = actor->side;
    Actor *partner = g_DancerObjects[side][1];             /* NULL for dancers without a companion */
    AnimCtrl *comp = &g_SideAnimCtrl[side * 2 + 1];        /* the side's companion controller */
    int request = clip;                                    /* t1: the clip as requested */
    int phys = clip;                                       /* s0: mode 0 passes the caller's clip through */
    int pair_clip = 0;                                     /* s3 (see QUIRK at the mode 0 follow-up) */
    s32 pair_param = 0;                                    /* fp */
    s32 pair_offset = 0;                                   /* sp+0xA8: companion x distance (ids 10/14) */
    u32 was_following = 0;                                 /* sp+0xAC */
    s32 mid_x = 0, mid_z = 0;                              /* sp+0x18 / sp+0x20 */
    int i;

    /* 80027B90..80027C34: pair distance, the stage scale applied; stage 11 shrinks it to 1/14 on the far side */
    if (IS_PAIR(actor)) {
        pair_offset = g_PairSwapped[side] ? -0x154 : 0x154;
        pair_offset = pair_offset * g_StageObject->scale >> 8;
        if (g_StageObject->scene_kind == 11 && (int)(side & 1) != g_Stage11Side)
            pair_offset /= 14;                             /* signed; retail takes the sign from the product */
    }

    if (mode == 0)
        goto advance;

    /* 80027C40..80027C68: a new request */
    if (mode == 5)
        mode = 1;                                          /* forced request: keeps the queued wait */
    else
        ctrl->wait = 0;
    ctrl->blend_step = 0x400;
    ctrl->blend_limit = 0x100;

    if (clip < 43) {
        /* 80027C6C..80027D20: logical moves */
        if (clip < 2 && actor->cur_clip >= 2) {
            ctrl->blend_step = 0x200;
            ctrl->blend_limit = 0x40;
        }
        phys = g_ClipMapLogical[clip];
        if (actor->kind == 6 && phys == 0 && actor->cur_clip == 0)
            phys = 1;                                      /* Pander alternates neutral 0 / 1 */
        for (i = 0; i < 10; i++)                           /* chained: a later entry can rewrite an earlier result */
            if (phys == g_ClipSubst[i].from && actor->cur_clip == g_ClipSubst[i].when_cur)
                phys = g_ClipSubst[i].to;
        pair_clip = phys;
    } else if (clip < 100) {
        /* 80027D24..80027D54. QUIRK: clips 43..49 index below the table, into g_ClipSubst's last bytes */
        phys = g_ClipMapHigh[clip - 50];
        if (phys == 0 || phys >= 0x50)
            phys = -1;
        pair_clip = phys;
    } else if (clip < 200) {
        /* 80027D58..8002814C: states */
        if (clip == 106) {                                 /* standing idle: slow blend */
            ctrl->blend_step = 0x200;
            ctrl->blend_limit = 0x40;
        }
        if ((u32)clip - 160 < 5) {
            /* 80027D8C..80027F64: dance start (Fever), outside game types 3/4 */
            s32 r0, r1, r2, r3;
            if (GAME_TYPE_3_OR_4())
                goto state_lookup;
            actor->fall_armed = 0;
            actor->root_ofs[0] = 0;
            actor->root_ofs[2] = 0;
            r0 = g_DanceStartRows[0];
            r1 = g_DanceStartRows[1];
            r2 = g_DanceStartRows[2];
            r3 = g_DanceStartRows[3];
            g_SideAnimCtrl[actor->side * 2].root_offset[0] = r0;
            g_SideAnimCtrl[actor->side * 2].root_offset[1] = r1;
            g_SideAnimCtrl[actor->side * 2].root_offset[2] = r2;
            g_SideAnimCtrl[actor->side * 2].root_offset[3] = r3;
            g_SideAnimCtrl[actor->side * 2 + 1].root_offset[0] = r0;
            g_SideAnimCtrl[actor->side * 2 + 1].root_offset[1] = r1;
            g_SideAnimCtrl[actor->side * 2 + 1].root_offset[2] = r2;
            g_SideAnimCtrl[actor->side * 2 + 1].root_offset[3] = r3;
            if (BRANCH_OF(actor) == 5) {          /* 80027DFC..80027E34 */
                /* 80027E3C..80027EBC: Shorty's companion at her root offset plus the spawn difference */
                s32 x = actor->root_ofs[0] + (partner->bind_pos[0] - actor->bind_pos[0]);
                s32 cz = partner->bind_pos[2];
                partner->root_ofs[0] = x;
                partner->fall_armed = 0;
                partner->root_ofs[2] = actor->root_ofs[2] + (cz - actor->bind_pos[2]);
                g_SideAnimCtrl[actor->side * 2 + 1].root_offset[0] = x;
                g_SideAnimCtrl[actor->side * 2 + 1].root_offset[2] = partner->root_ofs[2];
            } else if (IS_PAIR(actor)) {
                /* 80027ED0..80027F64: the pair splits the spawn distance */
                s32 half = (partner->bind_pos[0] - actor->bind_pos[0]) >> 1;
                actor->root_ofs[0] = -half;
                partner->root_ofs[0] = half;
                g_SideAnimCtrl[actor->side * 2].root_offset[0] = actor->root_ofs[0];
                g_SideAnimCtrl[actor->side * 2 + 1].root_offset[0] = partner->root_ofs[0];
                partner->fall_armed = 0;
                g_PairStaged[actor->side] = 1;
                g_PairSwapped[actor->side] = 0;
            }
        }
        /* 80027F6C..8002808C: staged starts 180..185 / 190..195, outside game types 3/4 */
        if (GAME_TYPE_3_OR_4())
            goto state_lookup;
        if ((u32)clip - 180 < 6) {
            actor->fall_armed = 0;
            actor->root_ofs[0] = 0;
            actor->root_ofs[2] = 0;
            if (IS_PAIR(actor)) {
                partner->fall_armed = 0;
                if (actor->side == 0)
                    partner->root_ofs[0] = -(g_StageObject->scale * 512) >> 8;
                else
                    partner->root_ofs[0] = g_StageObject->scale * 2;
                partner->root_ofs[2] = -(g_StageObject->scale * 512) >> 8;   /* 80028050 */
                g_PairStaged[actor->side] = 1;
                g_PairSwapped[actor->side] = 0;
            }
        } else if ((u32)clip - 190 < 6) {
            actor->fall_armed = 0;
            actor->root_ofs[0] = 0;
            actor->root_ofs[2] = 0;
            if (IS_PAIR(actor)) {
                partner->fall_armed = 0;
                partner->root_ofs[0] = 0;
                partner->root_ofs[2] = -(g_StageObject->scale * 512) >> 8;   /* 80028050 */
                g_PairStaged[actor->side] = 1;
                g_PairSwapped[actor->side] = 0;
            }
        }
    state_lookup:
        /* 80028090..8002814C */
        phys = g_StateClipMap[clip - 100];
        if (phys == 0x84) {                                /* per-side clip pair 0x84/0x85 (0x86/0x87) */
            if (IS_PAIR(actor) || actor->cur_clip - 0x7E < 2 || actor->cur_clip == 0x83) {
                phys = actor->side + 0x86;
            } else {
                ctrl->queued_clip = (u8)(actor->side + 0x86);
                phys = actor->side + 0x84;
                ctrl->wait = actor->clip_len[phys] << 1;
            }
        }
        if (IS_PAIR(actor) && (u32)phys - 0x65 < 5)
            phys += 0x11;                                  /* the pair's Fever block sits 0x11 later */
        pair_clip = phys;
    } else if (clip < 300) {
        /* 80028150..800281B0: two-part reaction; the second part is queued so that it ends with clip_param */
        u32 idx = (u8)(clip + 0x38);
        s32 wait;
        ctrl->queued_clip = (u8)(clip + 0x38);
        phys = g_TwoPartFirst[idx];
        wait = (s32)((u32)clip_param - ((u32)actor->clip_len[g_TwoPartSecond[idx]] << 1));
        ctrl->wait = wait;
        if (wait <= 0)
            ctrl->wait = 1;
        clip_param = CLIP_PARAM_OWN_RATE;
        pair_clip = phys;
    } else {
        phys = -1;                                         /* 800281B4 */
        pair_clip = -1;
    }

    /* 800281BC..800282C8: the pair's companion clip */
    pair_param = clip_param;
    if (IS_PAIR(actor)) {
        was_following = g_PairFollows[actor->side];
        g_PairFollows[actor->side] = 0;
        if ((u32)phys - 0x36 < 13) {
            pair_clip = phys + 0x2F;                       /* companion's own versions 101..113 */
        } else if ((u32)phys - 0x5E < 3) {
            pair_clip = phys + 0x14;                       /* results 114..116 */
        } else if ((u32)phys - 0x76 < 4) {
            pair_clip = phys + 4;
        } else if ((u32)phys - 0x7E < 6) {
            if (request >= 0xBE) {
                pair_clip = (request - 0xBC) % 6 + 0x7E;
            } else if (actor->kind == 14) {
                pair_clip = 0;
                pair_param = -1;
            } else {
                pair_clip = 0x88;
                pair_param = CLIP_PARAM_OWN_RATE;
            }
        } else if ((u32)phys - 0x84 < 4) {
            pair_clip = phys;
        } else {
            g_PairFollows[actor->side] = 1;
        }
    }

    /* 800282CC..80028518: landing check; a move from the air starts with landing clip 69 (high) or 70 (low) */
    if ((u32)actor->kind - 12 >= 3 && phys >= 0 && actor->fall_armed && ctrl->wait <= 0) {
        int check;
        if (phys == 0x47 || phys == 0 || phys == 6 || phys == 5 || phys == 4 || phys == 3 || phys == 2)
            check = 1;
        else if ((u32)phys - 0x36 < 13 && !IS_PAIR(actor))
            check = 1;
        else
            check = phys == 0x4F;
        if (check) {
            ModelNode *n = actor->nodes;
            s32 a = n[actor->node_low_a].world.t[1];
            s32 b = n[actor->node_low_b].world.t[1];
            s32 r = n[actor->node_ref].world.t[1];
            s32 h = (s32)((u32)(b < a ? b : a) - (u32)r);
            h = (s32)((u32)h * 85u) / actor->scale_a[1];
            if (h >= -100) {
                int land;
                u32 frames;
                if (h < 500) {
                    land = 0x46;
                    ctrl->blend_step = 0x200;
                    ctrl->blend_limit = 0x40;
                } else {
                    land = 0x45;
                    ctrl->blend_step = 0x400;
                    ctrl->blend_limit = 0x100;
                }
                frames = actor->clip_desc[phys]->frames;
                if (clip_param < 0 || (s32)frames < 4) {
                    ctrl->queued_param = clip_param;
                    ctrl->wait = actor->clip_len[land] << 1;
                    clip_param = CLIP_PARAM_OWN_RATE;
                } else {
                    s32 later = (s32)((u32)clip_param * (frames - 2)) / (s32)frames;
                    clip_param -= later;                   /* the landing takes the first 2/frames */
                    ctrl->queued_param = later;
                    ctrl->wait = clip_param;
                }
                ctrl->queued_clip = (u8)phys;
                phys = land;                               /* retail: in the delay slot, also when no partner */
                if (partner) {
                    comp->blend_step = ctrl->blend_step;
                    comp->blend_limit = ctrl->blend_limit;
                    comp->queued_param = ctrl->queued_param;
                    comp->queued_clip = (u8)pair_clip;
                    pair_clip = land;
                    comp->wait = ctrl->wait;
                    g_PairFollows[actor->side] = 1;
                }
            }
        }
    }

    /* 8002851C..800285A4: pair midpoint; re-centre when the companion plays its own clip */
    if (IS_PAIR(actor)) {
        mid_x = (s32)((u32)actor->pos[0] + (u32)partner->pos[0]) >> 1;
        mid_z = (s32)((u32)actor->pos[2] + (u32)partner->pos[2]) >> 1;
        g_PairCentre[actor->side] = 0;
        if (g_PairFollows[actor->side] == 0)
            g_PairCentre[actor->side] = 1;
    }
    /* 800285A8..8002865C: id 10 leaving the follow keeps the companion's pose where it was */
    if (actor->kind == 10) {
        if (was_following && g_PairFollows[actor->side] == 0) {
            Pose_CopyValidMatrices(actor->pose_cache, partner->pose_cache);
            Copy32Bytes(&partner->root_matrix, &actor->root_matrix);
            partner->root_matrix.t[0] = actor->root_matrix.t[0] + pair_offset;
        }
        g_PairRejoin[actor->side] = 0;
        if (!was_following && g_PairFollows[actor->side])
            g_PairRejoin[actor->side] = 1;
    }
    /* 80028660..80028794: order of the pair along x; swap the queued clips and root rows when it changes */
    if (IS_PAIR(actor)) {
        u32 s = actor->side;
        if (!g_PairStaged[s]) {
            u8 old = g_PairSwapped[s];
            if (g_DancerObjects[s][1]->pos[0] < actor->pos[0]) {
                g_PairSwapped[s] = 1;
                if (!g_PairFollows[actor->side]) {
                    int t = phys;
                    u8 q;
                    phys = pair_clip;
                    pair_clip = t;
                    q = comp->queued_clip;
                    comp->queued_clip = ctrl->queued_clip;
                    ctrl->queued_clip = q;
                }
            } else {
                g_PairSwapped[s] = 0;
            }
            if (old != g_PairSwapped[actor->side]) {
                s32 r0 = ctrl->root_offset[0], r1 = ctrl->root_offset[1];
                s32 r2 = ctrl->root_offset[2], r3 = ctrl->root_offset[3], w;
                ctrl->root_offset[0] = comp->root_offset[0];
                ctrl->root_offset[1] = comp->root_offset[1];
                ctrl->root_offset[2] = comp->root_offset[2];
                ctrl->root_offset[3] = comp->root_offset[3];
                comp->root_offset[0] = r0;                 /* retail also leaves a copy at sp+0x28..0x34 */
                comp->root_offset[1] = r1;
                comp->root_offset[2] = r2;
                comp->root_offset[3] = r3;
                w = ctrl->word_38;
                pair_offset = -pair_offset;
                ctrl->word_38 = comp->word_38;
                comp->word_38 = w;
            }
        }
    }
    /* 80028798..800287AC: every request gives the companion controller the same blend */
    comp->blend_step = ctrl->blend_step;
    comp->blend_limit = ctrl->blend_limit;
    goto start;

advance:
    /* 800287B0..800288B0: mode 0 counts the queued wait down and starts the queued clip when it runs out */
    if (ctrl->wait > 0) {
        s32 left = (s32)((u32)ctrl->wait - (u32)g_FrameStep);
        ctrl->wait = left;
        if (left <= 0) {
            u32 cur = actor->cur_clip;
            if (cur - 0x45 < 2) {                          /* landing done: the move it delayed */
                mode = 2;
                phys = ctrl->queued_clip;
                clip_param = ctrl->queued_param;
                pair_clip = comp->queued_clip;
                pair_param = clip_param;
            } else if (cur - 0x84 < 2) {                   /* first half of the per-side pair */
                mode = 1;
                phys = ctrl->queued_clip;
                clip_param = CLIP_PARAM_OWN_RATE;
                /* QUIRK: s3 / fp keep the caller's registers here; only ids other than 10/14 play 0x84/0x85,
                 * and only ids 10/14 read them, so play never combines the two. */
            } else {                                       /* second part of a two-part reaction */
                mode = 1;
                clip_param = CLIP_PARAM_OWN_RATE;
                phys = g_TwoPartSecond[ctrl->queued_clip];
                pair_param = CLIP_PARAM_OWN_RATE;
                pair_clip = phys;
                if (phys == 0x5D) {                        /* 93 (getting up): root height back to the bind */
                    actor->root_ofs[1] = actor->bind_pos[1];
                    if (partner)
                        partner->root_ofs[1] = partner->bind_pos[1];
                }
            }
            if (IS_PAIR(actor)) {
                g_PairCentre[actor->side] = 0;
                g_PairRejoin[actor->side] = 0;
                if (phys != pair_clip)
                    g_PairFollows[actor->side] = 0;
            }
        }
    }

start:
    /* 800288B4..800289C0 */
    Actor_SetClip(ctrl, mode, phys, speed, clip_param);
    if (IS_PAIR(actor) && mode != 0 && !g_PairStaged[actor->side]) {
        if (g_PairCentre[actor->side]) {
            actor->root_ofs[0] = mid_x;
            actor->root_ofs[2] = mid_z;
        }
        if (g_PairRejoin[actor->side]) {
            s32 ax = actor->pos[0];
            s32 x = actor->root_ofs[0] + (mid_x - (pair_offset >> 1) - ax);
            actor->root_ofs[0] = x;
            actor->root_ofs[2] = actor->root_ofs[2] + (mid_z - actor->pos[2]);
            partner->root_ofs[0] = partner->pos[0] - (ax - x);
            partner->root_ofs[2] = partner->pos[2] - (actor->pos[2] - actor->root_ofs[2]);
        }
    }

    /* 800289C4..80028B04 (ActorClip_MirrorToCompanion): ids 5 and 6 repeat the request on an active companion;
     * two identical bodies, g_GameType read again before the second (lh) */
    if (g_GameType != 4) {
        if (actor->kind == 5) {
            if (actor->side == 0) {
                if (g_DancerObjects[0][1]->active)
                    Actor_SetClip(&g_SideAnimCtrl[1], mode, phys, speed, clip_param);
            } else if (g_DancerObjects[1][1]->active) {
                Actor_SetClip(&g_SideAnimCtrl[3], mode, phys, speed, clip_param);
            }
        }
        if (g_GameType != 4 && actor->kind == 6) {
            if (actor->side == 0) {
                if (g_DancerObjects[0][1]->active)
                    Actor_SetClip(&g_SideAnimCtrl[1], mode, phys, speed, clip_param);
            } else if (g_DancerObjects[1][1]->active) {
                Actor_SetClip(&g_SideAnimCtrl[3], mode, phys, speed, clip_param);
            }
        }
    }

    /* 80028B08..80028BC0: id 10's companion plays its own clip */
    if (actor->kind == 10 && !g_PairFollows[actor->side] && partner->active) {
        if (mode != 0) {
            Actor_SetClip(comp, mode, pair_clip, speed, pair_param);
            if (g_PairCentre[actor->side] && !g_PairStaged[actor->side]) {
                partner->root_ofs[0] = mid_x;
                partner->root_ofs[2] = mid_z;
            }
        } else {
            Actor_SetClip(comp, 0, phys, speed, clip_param);
        }
    }
    /* 80028BC4..80028C80: id 14's companion always plays its own clip */
    if (actor->kind == 14 && partner->active) {
        if (mode != 0) {
            Actor_SetClip(comp, mode, pair_clip, speed, pair_param);
            if (!g_PairStaged[actor->side]) {
                if (g_PairCentre[actor->side]) {
                    partner->root_ofs[0] = mid_x;
                    partner->root_ofs[2] = mid_z;
                } else {
                    partner->root_ofs[0] = actor->root_ofs[0] + pair_offset;
                    partner->root_ofs[2] = actor->root_ofs[2];
                }
            }
        } else {
            Actor_SetClip(comp, 0, phys, speed, clip_param);
        }
    }

    /* 80028C84..80029054: id 10's following companion copies the main's pose (moved by the pair distance, blended
     * in on a rejoin), takes its hand nodes, and is drawn here with its shadow */
    if (actor->kind == 10 && g_PairFollows[actor->side] && partner->active && actor->companion_shown &&
        !g_PairStaged[actor->side]) {
        s32 dx, dz;
        MATRIX saved_view, view;                           /* sp+0x38, sp+0x58 */
        partner->pair_blend = g_PairRejoin[actor->side] ? actor->pair_blend : 0x1000;
        g_PairTarget[0] = actor->root_ofs[0] + pair_offset;
        g_PairTarget[1] = actor->root_ofs[1];
        g_PairTarget[2] = actor->root_ofs[2];
        if (partner->pair_blend < 0x1000) {
            LoadAverage12(g_PairTarget, partner->root_ofs, partner->pair_blend, 0x1000 - partner->pair_blend,
                          partner->root_ofs);
        } else {
            partner->root_ofs[0] = g_PairTarget[0];
            partner->root_ofs[1] = g_PairTarget[1];
            partner->root_ofs[2] = g_PairTarget[2];
        }
        dx = partner->root_ofs[0] - actor->root_ofs[0];
        dz = partner->root_ofs[2] - actor->root_ofs[2];
        partner->pos[0] = actor->pos[0] + dx;
        partner->pos[2] = actor->pos[2] + dz;
        for (i = 0; i < 23; i++) {
            Copy32Bytes(&partner->nodes[i].world, &actor->nodes[i].world);
            Copy32Bytes(&partner->nodes[i].pose_b, &actor->nodes[i].pose_b);
            partner->nodes[i].world.t[0] += dx;
            partner->nodes[i].world.t[2] += dz;
        }
        if (actor->side == 0) {
            partner->nodes[14].sibling = &partner->nodes[g_P1PairHandA];
            partner->hand_node_a = g_P1PairHandA;
            partner->nodes[17].sibling = &partner->nodes[g_P1PairHandB];
            partner->hand_node_b = g_P1PairHandB;
        } else {
            partner->nodes[14].sibling = &partner->nodes[g_P2PairHandA];
            partner->hand_node_a = g_P2PairHandA;
            partner->nodes[17].sibling = &partner->nodes[g_P2PairHandB];
            partner->hand_node_b = g_P2PairHandB;
        }
        Copy32Bytes(&saved_view, &g_CameraView);
        CompMatrix(&g_CameraView, &partner->draw_matrix, &view);
        Copy32Bytes(&g_CameraView, &view);
        Model_ScreenMatrices(partner->nodes);
        Copy32Bytes(&g_CameraView, &saved_view);
        SetColorMatrix(&partner->color_matrix);
        SetBackColor(partner->back_rgb[0], partner->back_rgb[1], partner->back_rgb[2]);
        Model_DrawTreeEntry(partner->nodes);
        if (g_floor_hidden > 0) {
            s32 scale[3];                                  /* sp+0x78 */
            MATRIX shadow;                                 /* sp+0x88 */
            scale[0] = (s32)((u32)((s32)((u32)partner->scale_a[0] * (u32)partner->scale_b[0]) >> 12) *
                             (u32)partner->scale_c[0]) >> 12;
            scale[1] = (s32)((u32)((s32)((u32)partner->scale_a[1] * (u32)partner->scale_b[1]) >> 12) *
                             (u32)partner->scale_c[1]) >> 12;
            scale[2] = (s32)((u32)((s32)((u32)partner->scale_a[2] * (u32)partner->scale_b[2]) >> 12) *
                             (u32)partner->scale_c[2]) >> 12;
            CompMatrix(&g_CameraView, &partner->draw_matrix, &shadow);
            Actor_DrawShadow(partner, scale, &shadow);
        }
    }
}
