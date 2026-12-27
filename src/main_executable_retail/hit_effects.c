/*
 * hit_effects.c -- the hit and burst effects of a dancer (Main Executable): readable C of every instruction.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/hit_effects.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Who calls what (Main 80019AE0 Actor_StartEffect starts an effect by id, 80019BA4 updates and draws it each frame
 * through the jump table 800101F0 over id - 1):
 *   id 1        start Effect_StartHitA 8001A640           update/draw Effect_UpdateHitA 8001A8AC
 *   id 2, 3     start Effect_StartHitB 80019D20 (variant 0 / 7)  update/draw Effect_UpdateHitB 80019E0C
 *   id 10..14   start Effect_StartBurst 8001B320          per-id update 8001C4F4.., then Effect_DrawBurstFan 8001D028
 *   id 15..19   start Effect_StartBurst 8001B320          per-id update 8001CAAC.., each calls Effect_DrawBurstRing
 *                                                         8001D408 (actor, its ring parameters)
 *
 * Effect state lives in the actor at +0x15A0 ("fx"): eight 0x30-byte particles (hit effects) or two 0x20-byte burst
 * records, then +0x140 timer, +0x142 record count, +0x17F keep-alive flag, +0x180 sfx slot (s16), +0x182 variant,
 * +0x183 sfx started, +0x184 effect id (s16). Particle fields (Likely, from the code below):
 *   +0 / +4 / +8 position (s32), +0x20 brightness (u8 of a u16 that fades), +0x22 angle, +0x24 radius,
 *   +0x26 age, +0x28 sprite size, +0x2C frame, +0x2D blend mode, +0x2E phase, +0x2F alive.
 *
 * Quirks kept: Effect_UpdateHitA reads its per-particle mirror flags from an uninitialised stack array when the game
 * is paused or the frame step is 0 (only the update fills it); Effect_DrawBurstRing's 18-quad variant (effect id
 * 0x12 = 18) builds 32 quads from a 16-point ring, reading and writing past both point arrays (only quads 0..7 are
 * drawn, and they are built before any overlap).
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct { s16 x, y, z, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

/* memory views */
#define B(p, o)   (*(u8  *)((u8 *)(p) + (o)))
#define SB8(p, o) (*(s8  *)((u8 *)(p) + (o)))
#define H(p, o)   (*(s16 *)((u8 *)(p) + (o)))
#define UH(p, o)  (*(u16 *)((u8 *)(p) + (o)))
#define W(p, o)   (*(s32 *)((u8 *)(p) + (o)))
#define UW(p, o)  (*(u32 *)((u8 *)(p) + (o)))
#define MUL(a, b) ((s32)((u32)(s32)(a) * (u32)(s32)(b)))     /* mult / mflo: the low word */

extern u8 *g_StageObject;              /* 8008A2C8 stage object: +0 kind, +4 scale (s16) */
extern s8 g_Stage11Side;               /* 801EA08C BAG2 Robo-Z Gold's stage: the giant side */
extern u8 *g_DancerObjects[2][2];      /* 80060E30 {dancer, companion} per side */
extern s16 g_SinTable[];               /* 8004F800 sine, 4096 per turn; [a + 0x400] is the cosine */
extern u8 g_PauseFlag;                 /* 8005E7C4 */
extern s32 g_FrameStep;                /* 8006EE8C vsyncs since the last frame */
extern u32 g_FrameCounter;             /* 8006EE80 (Likely: Frame_Begin's running count; bit 0 = odd frame) */
extern u32 *g_OrderingTable;           /* 8006EE88 */
extern u8 *g_PrimNext;                 /* 80052E10 packet allocator */
extern u8 g_HudSprites[];              /* 80055FCC TimSprite[], 0x30 each: +0xE u, +0xF v, +0x14 clut, +0x16 tpage */
extern s16 g_SfxSlots[][4];            /* 8006EEE8 +0 vab | 0x8000, 0xFFFF = free */
extern s16 g_CameraRot[3];             /* 8005E500 (Likely: the camera's rotation angles) */
extern MATRIX g_CameraView;            /* 8005E4D0 */
extern u8 HitA_Frames[8][8];           /* 8004F738 {u8 du, _, u8 dv, _, s16 w, s16 h} per frame */
extern s32 HitA_SmallClut[];           /* 8004F754 CLUT row per frame of the 16x16 sparks */
extern u8 HitB_Frames[8][8];           /* 8004F6F8 same layout as HitA_Frames */
extern s16 Burst_LevelSize[5];         /* 8004F748 ids 15..19: size x stage scale / 256 */
extern s32 g_BurstFan[16][4];          /* 8005E568 Effect_DrawBurstFan's 16 rim points {x, y, _, _} (screen) */

int Sfx_Play(int id, int volL, int volR, int pitch);                      /* 8002D230 */
void Sprite3D_DrawFT4(int r, int g, int b, SVECTOR *pos, int u, int v, int clut, int w, int h,  /* 8002DDE4 */
                      int tpage, int scale, int mode, void *ot);
void Sprite3D_DrawFT4Mirror(int r, int g, int b, SVECTOR *pos, int u, int v, int clut, int w, int h,  /* 8002E064 */
                            int tpage, int scale, int mode, void *ot);
void Vec_ScaleToShort(s32 *in, s32 *out);   /* 80035CFC libgte-style (GTE SQR + 80035C9C): Speculative name */
int Vec_CrossY(s32 *a, s32 *b);             /* 80035C48 libgte-style (GTE OP): returns one product component, Speculative */
void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);   /* 8004572C */
void SetRotMatrix(MATRIX *m);                         /* 80045F4C */
void SetTransMatrix(MATRIX *m);                       /* 80045FDC */
long RotTransPers(SVECTOR *v, s32 *sxy, s32 *p, s32 *flag);              /* 800460AC */
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3,   /* 8004619C */
                   s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void SetPolyG3(void *p);                                                 /* 8004AE0C */
void SetPolyG4(void *p);                                                 /* 8004AE8C */
void SetSemiTrans(void *p, int abe);                                     /* 8004AD9C */
int GetTPage(int tp, int abr, int x, int y);                             /* 8004ACFC */
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);                 /* 8004AF6C */
void Effect_BurstSpawnA(u8 *actor, int n);  /* 8001BF8C id 11's extra setup (body not decompiled) */
void Effect_BurstSpawnB(u8 *actor, int n);  /* 8001B9C0 ids 12..14's extra setup (body not decompiled) */

/* The stage kind the attack and effect code tests for kind 11 (BAG2 Robo-Z Gold's stage, a 1/14-size rider). */
#define ATTACK_KIND(st) B(st, 0)

#define FX(a)          ((u8 *)(a) + 0x15A0)
#define NODE(a)        ((u8 *)UW(a, 0x28) + B(a, 0x80A) * 0xB0)          /* the effect anchor node */
#define NODE_X(a)      (W(NODE(a), 0x40) + H(NODE(a), 0x2E) * 2)
#define HUD0_U         B(g_HudSprites, 0x0E)
#define HUD0_V         B(g_HudSprites, 0x0F)
#define HUD0_TPAGE     UH(g_HudSprites, 0x16)
#define HUD1_CLUT      UH(g_HudSprites, 0x30 + 0x14)

typedef struct { u8 unk_00[0x2E]; s16 move_x, unk_30[2], move_y, unk_36[2], move_z, unk_3C[2]; s32 pos[3]; u8 unk_4C[0x64]; } EffectNode;  /* 0xB0 */
typedef struct {                       /* 0x30 */
    s32 x, y, z;
    u8 unk_0C[0x14];
    s16 bright, angle, radius, age, size;
    u8 unk_2A[2], frame, blend, unk_2E, on;
} EffectSpark;
typedef struct { EffectSpark spark[8]; s16 state; u8 unk_182, count; } HitEffect;
typedef struct {
    u8 kind, unk_01[3], id, side, unk_06[0x22];
    EffectNode *nodes;                 /* +0x28 */
    u8 unk_2C[0x7DE], anchor_node, unk_80B[0xD95];
    HitEffect hit;                     /* +0x15A0 */
} EffectActor;

/* the effect anchor: the actor's anchor node, x halfway to the companion's when the companion is active. Retail repeats
 * the whole calculation in each effect, so it is a macro. */
#define ANCHOR_NODE(a)   (a)->nodes[(a)->anchor_node]
#define ANCHOR_X(a)      (ANCHOR_NODE(a).pos[0] + ANCHOR_NODE(a).move_x * 2)
#define SIDE_ACTOR(s, n) ((EffectActor *)g_DancerObjects[s][n])
#define EFFECT_ANCHOR(a, c)                                                                         \
    c[0] = ANCHOR_X(a);                                                                             \
    c[1] = ANCHOR_NODE(a).pos[1] + ANCHOR_NODE(a).move_y * 2;                                       \
    c[2] = ANCHOR_NODE(a).pos[2] + ANCHOR_NODE(a).move_z * 2;                                       \
    if (SIDE_ACTOR((a)->side, 1) != 0 && SIDE_ACTOR((a)->side, 1)->kind == 1)                       \
        c[0] = (ANCHOR_X(SIDE_ACTOR((a)->side, 0)) + ANCHOR_X(SIDE_ACTOR((a)->side, 1))) >> 1

/* 8001A640 Effect_StartHitA (Likely; Actor_StartEffect id 1): eight particles on a circle around the anchor,
 * radius 100 (kind 11: 300 for the giant, 64 for the rider; character 10 always 200). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 83 of 156 words, 4 bytes longer;
 * six rows: the compiler moves the constant 11 out of the loop, retail loads it inside. */
void Effect_StartHitA(EffectActor *actor)
{
    s32 c[3];
    HitEffect *fx = &actor->hit;
    EffectSpark *spark = actor->hit.spark;
    int i, v;

    EFFECT_ANCHOR(actor, c);
    for (i = 0; i < 8; i++) {
        v = 100;
        spark[i].radius = v;
        if (ATTACK_KIND(g_StageObject) == 11) {
            if (actor->side != g_Stage11Side)
                spark[i].radius = 64;
            else
                spark[i].radius = 300;
        }
        if (actor->id == 10)
            spark[i].radius = 200;
        v = 0x80;
        spark[i].bright = v;
        spark[i].angle = i << 9;
        spark[i].age = 0;
        spark[i].blend = 0;
        spark[i].frame = 0;
        spark[i].on = 1;
        if (!(i & 1))
            spark[i].size = 16;
        else
            spark[i].size = 6;
        spark[i].x = (g_SinTable[spark[i].angle & 0xFFF] * spark[i].radius >> 12) + c[0];
        spark[i].z = (g_SinTable[(spark[i].angle & 0xFFF) + 0x400] * spark[i].radius >> 12) + c[2];
        spark[i].y = c[1];
    }
    fx->state = 0;
    fx->count = 0;
}

/* 8001A8AC Effect_UpdateHitA (Likely; effect id 1 per frame): spins the particles out (angle +22, radius growing),
 * fades them after 80 frames, then draws each as a billboard (even: big frame from HitA_Frames, mirrored when the
 * particle moves against the camera; odd: a 16x16 spark) plus an additive copy from age 25; starts sound 0x0E once
 * and forgets it when its voice slot is free again. Ends the effect unless fx+0x17F keeps it. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 23 of 669 words, 216 bytes shorter;
 * open: no exact form found yet. */
void Effect_UpdateHitA(u8 *actor)
{
    s32 c[3], old[3], d[3], rot[3];
    s32 facing[8];                     /* retail quirk: read uninitialised when nothing was updated (see top) */
    MATRIX m;
    SVECTOR pos;
    u8 *fx = FX(actor), *p, *st, *fr;
    int i, a, r, f, step;
    u16 step16, scale;
    s32 x, z, prod;

    EFFECT_ANCHOR(((EffectActor *)actor), c);
    if (UH(actor, 0x1544) != 0) {
        if (g_PauseFlag == 0 && g_FrameStep != 0) {
            for (i = 0; i < 8; i++) {
                p = fx + i * 0x30;
                if (B(p, 0x2F) != 1)
                    continue;
                step16 = (u16)g_FrameStep;
                H(p, 0x26) = UH(p, 0x26) + step16;
                old[0] = W(p, 0);
                old[1] = W(p, 4);
                old[2] = W(p, 8);
                step = g_FrameStep;
                H(p, 0x22) = UH(p, 0x22) + step * 22;
                st = g_StageObject;
                if (ATTACK_KIND(st) == 11) {
                    if (B(actor, 5) != g_Stage11Side) {
                        if (g_FrameCounter & 1)
                            H(p, 0x24) = UH(p, 0x24) + step16;
                    } else
                        H(p, 0x24) = UH(p, 0x24) + step * 6;
                } else
                    H(p, 0x24) = UH(p, 0x24) + step * 2;
                if (!(i & 1)) {
                    H(p, 0x28) = UH(p, 0x28) + (u16)g_FrameStep;
                    B(p, 0x2C) = (UH(p, 0x26) >> 3) & 1;
                } else {
                    if (((UH(p, 0x26) >> 5) & 1) == 0)
                        H(p, 0x28) = UH(p, 0x28) + g_FrameStep * 2;
                    else
                        H(p, 0x28) = UH(p, 0x28) - (u16)g_FrameStep;
                    B(p, 0x2C) = (s16)(H(p, 0x26) >> 4) % 6;
                }
                if (H(p, 0x26) >= 81) {
                    B(p, 0x2D) = 2;
                    H(p, 0x20) = UH(p, 0x20) - g_FrameStep * 4;
                    if (H(p, 0x20) <= 0) {
                        H(p, 0x20) = 0;
                        B(p, 0x2F) = 0;
                    }
                }
                a = UH(p, 0x22) & 0xFFF;
                r = H(p, 0x24);
                x = (MUL(g_SinTable[a], r) >> 12) + c[0];
                W(p, 0) = x;
                d[1] = old[1] - c[1];
                W(p, 4) = c[1];
                d[0] = old[0] - x;
                z = (MUL(g_SinTable[a + 0x400], r) >> 12) + c[2];
                W(p, 8) = z;
                rot[0] = g_CameraRot[0];
                rot[1] = g_CameraRot[1];
                rot[2] = g_CameraRot[2];
                d[2] = old[2] - z;
                Vec_ScaleToShort(d, d);
                facing[i] = Vec_CrossY(d, rot);
            }
        }
        CompMatrix(&g_CameraView, (MATRIX *)(actor + 0x14C4), &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        for (i = 0; i < 8; i++) {
            p = fx + i * 0x30;
            if (B(p, 0x2F) != 1)
                continue;
            pos.x = UH(p, 0);
            pos.y = UH(p, 4);
            pos.z = UH(p, 8);
            st = g_StageObject;
            prod = MUL(H(p, 0x28), H(st, 4));
            scale = (u16)(prod >> 8);
            if (ATTACK_KIND(st) == 11 && B(actor, 5) != g_Stage11Side) {
                scale = (u16)((prod >> 8) / 10);
            }
            if (!(i & 1)) {
                f = B(p, 0x2C);
                fr = HitA_Frames[f];
                if (facing[i] >= 0)
                    Sprite3D_DrawFT4(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + fr[0]),
                                     (u8)(HUD0_V + fr[2]), (u16)(HUD1_CLUT + 0x180), H(fr, 4), H(fr, 6),
                                     HUD0_TPAGE, scale, B(p, 0x2D), g_OrderingTable);
                else
                    Sprite3D_DrawFT4Mirror(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + fr[0]),
                                           (u8)(HUD0_V + fr[2]), (u16)(HUD1_CLUT + 0x180), H(fr, 4), H(fr, 6),
                                           HUD0_TPAGE, scale, B(p, 0x2D), g_OrderingTable);
                if (H(p, 0x26) >= 25) {
                    if (facing[i] >= 0)
                        Sprite3D_DrawFT4(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + fr[0]),
                                         (u8)(HUD0_V + fr[2]), (u16)(HUD1_CLUT + 0x340), H(fr, 4), H(fr, 6),
                                         HUD0_TPAGE, scale, 3, g_OrderingTable);
                    else
                        Sprite3D_DrawFT4Mirror(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + fr[0]),
                                               (u8)(HUD0_V + fr[2]), (u16)(HUD1_CLUT + 0x340), H(fr, 4), H(fr, 6),
                                               HUD0_TPAGE, scale, 3, g_OrderingTable);
                }
                if (B(fx, 0x183) == 0) {
                    H(fx, 0x180) = Sfx_Play(0x0E, -1, -1, -1);
                    B(fx, 0x183) = 1;
                }
                if ((u16)g_SfxSlots[H(fx, 0x180)][0] == 0xFFFF)
                    B(fx, 0x183) = 0;
            } else {
                Sprite3D_DrawFT4(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + 0x48), (u8)(HUD0_V + 0x38),
                                 (u16)(HUD1_CLUT + (HitA_SmallClut[B(p, 0x2C)] << 6)), 16, 16, HUD0_TPAGE, scale,
                                 B(p, 0x2D), g_OrderingTable);
                if (H(p, 0x26) >= 25)
                    Sprite3D_DrawFT4(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + 0x48),
                                     (u8)(HUD0_V + 0x38), (u16)(HUD1_CLUT + 0x340), 16, 16, HUD0_TPAGE, scale, 3,
                                     g_OrderingTable);
            }
        }
    }
    if (B(fx, 0x17F) == 0)
        H(fx, 0x184) = 0;
}

/* 80019D20 Effect_StartHitB (Confirmed 2026-12-10; Actor_StartEffect ids 2 and 3,
 * which set the variant fx+0x182 to 0 / 7 first): eight particles at the dancer's root (x +0x810, z +0x818, y the
 * current height +0x14BC minus +0x14DC), radius 0, brightness 0x80, size 4, a random first frame (rand() >> 12, low
 * byte), released one every 6 frames (delay +0x26 = 0, 6 .. 42), phase 0, alive; variant 0 also clears "sound started"
 * (+0x183). Particle 0's +0x2A is 0 when the dancer's clip is 0x5D (Effect_UpdateHitB's cancel test), else 1. Id 2 is
 * the pink hearts (variant 0, one 32 x 24 frame), id 3 the green skulls (variant 7: HitB_Frames, CLUT row 7), the
 * victim effect of Pinky's attack. */
int rand(void);                        /* 8004B5DC */

void Effect_StartHitB(u8 *actor)
{
    u8 *fx = FX(actor), *p;
    int i, r;
    if (B(fx, 0x182) == 0)
        B(fx, 0x183) = 0;
    for (i = 0; i < 8; i++) {
        p = fx + i * 0x30;
        W(p, 4) = W(actor, 0x14BC) - W(actor, 0x14DC);
        W(p, 0) = W(actor, 0x810);
        W(p, 8) = W(actor, 0x818);
                H(p, 0x24) = 0;
        H(p, 0x20) = 0x80;
        H(p, 0x28) = 4;
        B(p, 0x2D) = 0;
        r = rand();
        H(p, 0x26) = i * 6;
        B(p, 0x2C) = r >> 12;
        H(p, 0x22) = 0;
        B(p, 0x2F) = 1;
        B(p, 0x2E) = 0;
        H(p, 0x2A) = 1;
    }
    if (W(actor, 0x154C) != 0x5D)
        H(fx, 0x2A) = 1;
    else
        H(fx, 0x2A) = 0;
}

/* 80019E0C Effect_UpdateHitB (Likely; effect ids 2 and 3 per frame): phase 0 waits out the particle's delay, then
 * lifts it to the root height; phase 1 spins it (+-100 per vsync by parity), grows it, rises, fades after 30 frames
 * and draws it (variant 0: one 32x24 frame; other variants: HitB_Frames animated by age) with an additive copy from
 * age 25. Sound 0x11 starts once. Clip 0x5D (with fx particle 0's +0x2A == 1) cancels it; clip 0x5D before its frame
 * 15 skips the update. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 18 of 525 words, 120 bytes shorter;
 * open: no exact form found yet. */
void Effect_UpdateHitB(u8 *actor)
{
    u8 *fx = FX(actor), *p, *comp, *st, *fr;
    s32 cx = H(actor, 0x810), prod;
    int i, k, side, a, r;
    u16 scale;
    SVECTOR pos;

    if (H(fx, 0x2A) == 1 && W(actor, 0x154C) == 0x5D) {
        for (k = 0; k < 8; k++)
            if (B(fx + k * 0x30, 0x2F) == 1)
                B(fx + k * 0x30, 0x2F) = 0;
        H(fx, 0x184) = 0;
    }
    side = B(actor, 5);
    comp = g_DancerObjects[side][1];
    if (comp != 0 && B(comp, 0) == 1)
        cx = (s32)(((u32)W(g_DancerObjects[side][0], 0x810) + (u32)W(comp, 0x810)) << 15) >> 16;
    if (W(actor, 0x154C) == 0x5D && (u32)W(actor, 0x1554) < 15)
        return;
    if (g_PauseFlag != 0)
        return;
    if (g_FrameStep == 0)
        return;
    for (i = 0; i < 8; i++) {
        p = fx + i * 0x30;
        if (B(p, 0x2F) != 1)
            continue;
        if (B(p, 0x2E) == 0) {
            H(p, 0x26) = UH(p, 0x26) - (u16)g_FrameStep;
            if (H(p, 0x26) <= 0) {
                H(p, 0x26) = 0;
                B(p, 0x2E) = B(p, 0x2E) + 1;
                W(p, 4) = W(actor, 0x14BC) - W(actor, 0x1528);
            }
        } else if (B(p, 0x2E) == 1) {
            H(p, 0x26) = UH(p, 0x26) + (u16)g_FrameStep;
            if (!(i & 1))
                H(p, 0x22) = UH(p, 0x22) - g_FrameStep * 100;
            else
                H(p, 0x22) = UH(p, 0x22) + g_FrameStep * 100;
            if (H(p, 0x26) >= 31) {
                B(p, 0x2D) = 2;
                H(p, 0x20) = UH(p, 0x20) - g_FrameStep * 8;
                if (H(p, 0x20) <= 0) {
                    k = B(p, 0x2E);
                    H(p, 0x20) = 0;
                    B(p, 0x2F) = 0;
                    B(p, 0x2E) = k + 1;
                    if (B(fx, 0x17F) == 0)
                        H(fx, 0x184) = 0;
                }
            }
            a = UH(p, 0x22) & 0xFFF;
            r = H(p, 0x24);
            W(p, 0) = (MUL(g_SinTable[a], r) >> 12) + cx;
            W(p, 8) = (MUL(g_SinTable[a + 0x400], r) >> 12) + W(actor, 0x818);
            if (ATTACK_KIND(g_StageObject) == 11 && B(actor, 5) == g_Stage11Side) {
                if (B(fx, 0x182) == 0)
                    H(p, 0x28) = UH(p, 0x28) + g_FrameStep * 3;
                else {
                    H(p, 0x28) = UH(p, 0x28) + g_FrameStep * 4;
                    B(p, 0x2C) = (UH(p, 0x26) >> 2) & 7;
                }
            } else {
                if (B(fx, 0x182) == 0)
                    H(p, 0x28) = UH(p, 0x28) + g_FrameStep * 2;
                else {
                    H(p, 0x28) = UH(p, 0x28) + g_FrameStep * 3;
                    B(p, 0x2C) = (UH(p, 0x26) >> 2) & 7;
                }
            }
            if (ATTACK_KIND(g_StageObject) == 11) {
                if (B(actor, 5) != g_Stage11Side) {
                    W(p, 4) = W(p, 4) + g_FrameStep * 4;
                    H(p, 0x24) = UH(p, 0x24) + g_FrameStep * 4;
                } else {
                    W(p, 4) = W(p, 4) + g_FrameStep * 64;
                    H(p, 0x24) = UH(p, 0x24) + g_FrameStep * 32;
                }
            } else {
                W(p, 4) = W(p, 4) + g_FrameStep * 16;
                H(p, 0x24) = UH(p, 0x24) + g_FrameStep * 12;
            }
        }
        if (B(p, 0x2E) == 0)
            continue;
        pos.x = UH(p, 0);
        pos.y = UH(p, 4);
        pos.z = UH(p, 8);
        st = g_StageObject;
        prod = MUL(H(p, 0x28), H(st, 4));
        scale = (u16)(prod >> 8);
        if (ATTACK_KIND(st) == 11) {
            if (B(actor, 5) == g_Stage11Side)
                scale = (u16)(prod >> 9);
            else
                scale = (u16)((prod >> 8) / 14);
        }
        if (B(fx, 0x182) == 0) {
            Sprite3D_DrawFT4(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + 0x60), (u8)(HUD0_V + 0x40),
                             (u16)(HUD1_CLUT + (B(fx, 0x182) << 6)), 32, 24, HUD0_TPAGE, scale, B(p, 0x2D),
                             g_OrderingTable);
            if (H(p, 0x26) >= 25) {
                k = (u8)(UH(p, 0x20) >> 1);
                Sprite3D_DrawFT4(k, k, k, &pos, (u8)(HUD0_U + 0x60), (u8)(HUD0_V + 0x40), (u16)(HUD1_CLUT + 0x340),
                                 32, 24, HUD0_TPAGE, scale, 3, g_OrderingTable);
            }
        } else {
            fr = HitB_Frames[B(p, 0x2C)];
            Sprite3D_DrawFT4(B(p, 0x20), B(p, 0x20), B(p, 0x20), &pos, (u8)(HUD0_U + fr[0]), (u8)(HUD0_V + fr[2]),
                             (u16)(HUD1_CLUT + (B(fx, 0x182) << 6)), H(fr, 4), H(fr, 6), HUD0_TPAGE, scale,
                             B(p, 0x2D), g_OrderingTable);
            if (H(p, 0x26) >= 25) {
                k = (u8)(UH(p, 0x20) >> 1);
                Sprite3D_DrawFT4(k, k, k, &pos, (u8)(HUD0_U + fr[0]), (u8)(HUD0_V + fr[2]), (u16)(HUD1_CLUT + 0x340),
                                 H(fr, 4), H(fr, 6), HUD0_TPAGE, scale, 3, g_OrderingTable);
            }
        }
    }
    if ((UW(fx, 0x180) & 0xFFFF0000u) == 0) {       /* variant 0 and the sound not started */
        Sfx_Play(0x11, -1, -1, -1);
        B(fx, 0x183) = 1;
    }
}

/* 8001B320 Effect_StartBurst (Likely; Actor_StartEffect ids 10..19): one record per dancer body (two with an active
 * companion); ids 10..14 set the radius fx+0x14 = 300 / 400 / 500 / 600 / 600 x the actor scale (+0x1518; ids 11..14
 * call their extra setup per record), ids 15..19 the record's radius / height from fixed sizes and Burst_LevelSize x
 * the stage scale (kind 11: the giant 800.., the rider 80.. and a twelfth of the height). Then each record's origin:
 * ids < 15 the actor's root (character 10 shifted -0x80, its side-1 twin +0x80) in record 0, else each body's x / z. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 424 words, 800 bytes shorter;
 * open: no exact form found yet. */
void Effect_StartBurst(u8 *actor)
{
    u8 *fx = FX(actor), *comp, *rec, *st;
    int i, id;
    s32 prod;

    comp = g_DancerObjects[B(actor, 5)][1];
    if (comp == 0)
        B(fx, 0x142) = 1;
    else
        B(fx, 0x142) = B(comp, 0) == 1 ? 2 : 1;
    i = 0;
    H(fx, 0x140) = 0;
    if (B(fx, 0x142) == 0)
        return;
    do {
        rec = fx + i * 0x20;
        id = (s16)(UH(fx, 0x184) - 10);
        switch (id) {
        case 0:
            W(fx, 0x14) = MUL(W(actor, 0x1518), 300);
            break;
        case 1:
            W(fx, 0x14) = MUL(W(actor, 0x1518), 400);
            Effect_BurstSpawnA(actor, 5);
            break;
        case 2:
            W(fx, 0x14) = MUL(W(actor, 0x1518), 500);
            Effect_BurstSpawnB(actor, 4);
            break;
        case 3:
        case 4:
            W(fx, 0x14) = MUL(W(actor, 0x1518), 600);
            Effect_BurstSpawnB(actor, 8);
            break;
        case 5: case 6: case 7: case 8: case 9: {
            /* {radius, height} normal / giant / rider */
            static const s16 sz[5][6] = {
                {0x140, 0x140, 0x320, 0x320, 0x50, 0x50}, {0x140, 0x140, 0x320, 0x320, 0x50, 0x50},
                {0x1E0, 0x140, 0x640, 0x320, 0x80, 0x50}, {0x2EA, 0x140, 0x76C, 0x320, 0xA0, 0x50},
                {0x380, 0x180, 0x700, 0x300, 0xA0, 0x50}};
            const s16 *z = sz[id - 5];
            W(rec, 0x14) = z[0];
            H(rec, 0x1A) = z[1];
            st = g_StageObject;
            H(rec, 0x1E) = MUL(Burst_LevelSize[id - 5], H(st, 4)) >> 8;
            if (ATTACK_KIND(st) == 11) {
                if (B(actor, 5) == g_Stage11Side) {
                    W(rec, 0x14) = z[2];
                    H(rec, 0x1A) = z[3];
                    H(rec, 0x1E) = MUL(Burst_LevelSize[id - 5], H(st, 4)) >> 8;
                } else {
                    W(rec, 0x14) = z[4];
                    H(rec, 0x1A) = z[5];
                    prod = MUL(Burst_LevelSize[id - 5], H(st, 4));
                    H(rec, 0x1E) = (prod >> 8) / 12;
                }
            }
            break;
        }
        default:
            break;
        }
        rec = fx + i * 0x20;
        H(rec, 0x1C) = 0;
        W(rec, 0x8) = 0;
        W(rec, 0xC) = 0;
        W(rec, 0x10) = 0;
        if (H(fx, 0x184) < 15) {
            H(fx, 0) = UH(actor, 0x810);
            H(fx, 2) = UH(actor, 0x814);
            H(fx, 4) = UH(actor, 0x818);
            if (UH(actor, 4) == 10)                         /* character 10 on side 0 */
                H(fx, 0) = UH(actor, 0x810) - 0x80;
            else if (UH(actor, 4) == 0x10A)                 /* character 10 on side 1 */
                H(fx, 0) = UH(actor, 0x810) + 0x80;
        } else {
            H(rec, 0) = UH(g_DancerObjects[B(actor, 5)][i], 0x810);
            H(rec, 4) = UH(g_DancerObjects[B(actor, 5)][i], 0x818);
        }
        i++;
    } while (i < B(fx, 0x142));
}

static void ot_link(u32 *slot, u8 *prim)
{
    UW(prim, 0) = (UW(prim, 0) & 0xFF000000u) | (*slot & 0x00FFFFFFu);
    *slot = (*slot & 0xFF000000u) | ((u32)prim & 0x00FFFFFFu);
}

/* 8001D028 Effect_DrawBurstFan (Likely; ids 10..14 after their own update): projects fx record 0's position
 * (RotTransPers), then 16 rim points at radius fx+0x14 / depth around it (x stretched by 512/320 for the 4:3 screen)
 * and 16 gouraud triangles (centre colour fx+8/+C/+10, rim black, semi-transparent) and one draw-mode packet,
 * all linked 4 slots behind the centre's depth (kind 11 with actor+7 == 0: 84 slots in front). Off screen (depth
 * outside 0x60..0x105F or flag < 0): nothing. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 48 of 248 words, 212 bytes shorter;
 * open: no exact form found yet. */
void Effect_DrawBurstFan(u8 *actor)
{
    u8 *fx = FX(actor), *prim;
    s32 sxy, pz, flag, otz, r, c, s;
    int i, a, n;
    u32 *slot;

    otz = RotTransPers((SVECTOR *)fx, &sxy, &pz, &flag);
    if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
        return;
    r = W(fx, 0x14) / otz;
    for (i = 0; i < 16; i++) {
        a = (i << 8) & 0xFFF;
        c = MUL(g_SinTable[a + 0x400], r) >> 12;
        s = MUL(g_SinTable[a], r) >> 12;
        g_BurstFan[i][1] = s + (s16)(sxy >> 16);
        g_BurstFan[i][0] = (s32)((u32)c << 9) / 320 + (s16)sxy;
    }
    for (i = 0; i < 16; i++) {
        prim = g_PrimNext;
        g_PrimNext = prim + 0x1C;
        UW(prim, 0xC) = 0;
        UW(prim, 0x14) = 0;
        SetPolyG3(prim);
        SetSemiTrans(prim, 1);
        B(prim, 4) = B(fx, 0x8);
        B(prim, 5) = B(fx, 0xC);
        B(prim, 6) = B(fx, 0x10);
        UH(prim, 0x8) = (u16)sxy;
        UH(prim, 0xA) = (u16)(sxy >> 16);
        n = i + 1;
        UH(prim, 0x10) = (u16)g_BurstFan[i][0];
        UH(prim, 0x12) = (u16)g_BurstFan[i][1];
        UH(prim, 0x18) = (u16)g_BurstFan[n & 15][0];       /* n == 16 wraps to point 0 (retail re-reads it) */
        UH(prim, 0x1A) = (u16)g_BurstFan[n & 15][1];
        if (ATTACK_KIND(g_StageObject) == 11 && B(actor, 7) == 0)
            slot = g_OrderingTable + otz - 84;
        else
            slot = g_OrderingTable + otz + 4;
        ot_link(slot, prim);
    }
    prim = g_PrimNext;
    g_PrimNext = prim + 8;
    SetDrawTPage(prim, 1, 1, GetTPage(0, 1, 0, 0));
    if (ATTACK_KIND(g_StageObject) == 11 && B(actor, 7) == 0)
        slot = g_OrderingTable + otz - 84;
    else
        slot = g_OrderingTable + otz + 4;
    ot_link(slot, prim);
}

/* 8001D408 Effect_DrawBurstRing (Likely; ids 15..19 per record, from 8001CAAC / 8001CBC8 / 8001CCE4 / 8001CE00 /
 * 8001CF0C): a ring band of semi-transparent gouraud quads between two circles at the ring's centre (+0 x, +4 z):
 * the outer radius rg+0x14 at height rg+0x18, the inner radius rg+0x1A at height 0 (kind-11 giant: 600); colours
 * rg+8/+C/+10 on the inner edge, black outside. Effect id < 18: 16 points / 16 quads; id 18: 16 points / 8 quads
 * (every other one); id > 18: 32 points / 16 quads (every other one). Each quad with a draw-mode packet, linked 16
 * (giant: 260) slots in front of its depth minus 96. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 745 words, 1764 bytes shorter;
 * open: no exact form found yet. */
void Effect_DrawBurstRing(u8 *actor, s16 *rg)
{
    /* retail frame layout from sp+0x28: quads, then the outer and inner point arrays {x, _, z, _} (s16) */
    union {
        u8 raw[0x500];
        struct { SVECTOR q[16][4]; s16 outer[32][4]; s16 inner[32][4]; } f;
    } k;
    u8 *fx = FX(actor), *prim, *tp;
    s16 y2;
    s32 ofs, pz, flag, otz, r, r2, cx, cz;
    int i, j, n, step, npts, nq, sn, cs;
    u32 *slot;

    if (ATTACK_KIND(g_StageObject) == 11 && B(actor, 5) == g_Stage11Side) {
        y2 = 600;
        ofs = -260;
    } else {
        y2 = 0;
        ofs = -16;
    }
    if (H(fx, 0x184) < 18) {
        npts = 16; step = 0x100;
    } else if (H(fx, 0x184) == 18) {
        npts = 16; step = 0x100;
    } else {
        npts = 32; step = 0x80;
    }
    for (i = 0; i < npts; i++) {
        j = (i * step) & 0xFFF;
        sn = g_SinTable[j];
        r = W(rg, 0x14);
        cx = H(rg, 0) << 12;
        k.f.outer[i][0] = (s32)((u32)MUL(sn, r) + (u32)cx) >> 12;
        cs = g_SinTable[j + 0x400];
        cz = H(rg, 4) << 12;
        k.f.outer[i][2] = (s32)((u32)MUL(cs, r) + (u32)cz) >> 12;
        r2 = H(rg, 0x1A);
        k.f.inner[i][0] = (s32)((u32)MUL(sn, r2) + (u32)cx) >> 12;
        k.f.inner[i][2] = (s32)((u32)MUL(cs, r2) + (u32)cz) >> 12;
    }
    if (H(fx, 0x184) < 18) {
        for (i = 0; i < 15; i++) {
            SVECTOR *q = k.f.q[i];
            q[0].x = k.f.outer[i][0];      q[0].y = UH(rg, 0x18); q[0].z = k.f.outer[i][2];
            q[1].x = k.f.outer[i + 1][0];  q[1].y = UH(rg, 0x18); q[1].z = k.f.outer[i + 1][2];
            q[2].x = k.f.inner[i][0];      q[2].y = y2;           q[2].z = k.f.inner[i][2];
            q[3].x = k.f.inner[i + 1][0];  q[3].y = y2;           q[3].z = k.f.inner[i + 1][2];
        }
        {
            SVECTOR *q = k.f.q[15];
            q[0].x = k.f.outer[15][0];  q[0].y = UH(rg, 0x18); q[0].z = k.f.outer[15][2];
            q[1].x = k.f.outer[0][0];   q[1].y = UH(rg, 0x18); q[1].z = k.f.outer[0][2];
            q[2].x = k.f.inner[15][0];  q[2].y = y2;           q[2].z = k.f.inner[15][2];
            q[3].x = k.f.inner[0][0];   q[3].y = y2;           q[3].z = k.f.inner[0][2];
        }
    } else {
        /* every other point; id 18 runs 32 iterations over a 16-point ring (retail quirk, see top): the quads past 15
         * land on the point arrays themselves (k.raw keeps that in this frame), only quads 0..7 are drawn */
        nq = H(fx, 0x184) == 18 ? 32 : 16;
        for (i = 0; i < nq; i++) {
            SVECTOR *q = (SVECTOR *)(k.raw + i * 32);
            s16 *o = (s16 *)(k.raw + 0x200), *in = (s16 *)(k.raw + 0x300);
            j = (u8)(i * 2);
            q[0].x = o[j * 4];            q[0].y = UH(rg, 0x18); q[0].z = o[j * 4 + 2];
            q[1].x = o[(j + 1) * 4];      q[1].y = UH(rg, 0x18); q[1].z = o[(j + 1) * 4 + 2];
            q[2].x = in[j * 4];           q[2].y = y2;           q[2].z = in[j * 4 + 2];
            q[3].x = in[(j + 1) * 4];     q[3].y = y2;           q[3].z = in[(j + 1) * 4 + 2];
        }
    }
    n = H(fx, 0x184) == 18 ? 8 : 16;
    for (i = 0; i < n; i++) {
        SVECTOR *q = k.f.q[i];
        prim = g_PrimNext;
        otz = RotTransPers4(&q[0], &q[1], &q[2], &q[3], (s32 *)(prim + 8), (s32 *)(prim + 0x10),
                            (s32 *)(prim + 0x18), (s32 *)(prim + 0x20), &pz, &flag);
        if ((u32)(otz - 0x60) >= 0x1000 || flag < 0)
            continue;
        g_PrimNext = g_PrimNext + 0x24;
        UW(prim, 4) = 0;
        UW(prim, 0xC) = 0;
        SetPolyG4(prim);
        SetSemiTrans(prim, 1);
        B(prim, 0x14) = B(rg, 0x8);
        B(prim, 0x15) = B(rg, 0xC);
        B(prim, 0x16) = B(rg, 0x10);
        B(prim, 0x1C) = B(rg, 0x8);
        B(prim, 0x1D) = B(rg, 0xC);
        B(prim, 0x1E) = B(rg, 0x10);
        slot = (u32 *)((u8 *)g_OrderingTable + otz * 4 + ofs * 4 - 0x180);
        ot_link(slot, prim);
        tp = g_PrimNext;
        g_PrimNext = tp + 8;
        SetDrawTPage(tp, 1, 1, GetTPage(0, 1, 0, 0));
        slot = (u32 *)((u8 *)g_OrderingTable + otz * 4 + ofs * 4 - 0x180);
        ot_link(slot, tp);
    }
}
