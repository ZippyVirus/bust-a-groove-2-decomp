/*
 * scene_load_step.c -- Scene_LoadStep (Main Executable 80033324..80034FC7, 1,833 instructions).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/scene_load_step.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * What it does. A scene (a match's two dancers, their overlays and the stage) loads over several frames; the caller
 * (Match_Prepare and the VERSUS / Practice loaders in Game Flow, the exe attract demo) calls this once per frame
 * until it returns 0.
 *   step(0)   start: in 1P-campaign VERSUS (game types 0, 2) read and upload both VERSUS portraits synchronously;
 *             reset the frame counters and the load state (13 when a side is missing: the practice / demo path).
 *   step(!0)  game types 0 / 2, first two frames: draw the VERSUS screen (both portraits, Robo-Z Gold's and Sushi Boy's
 *             extra parts, the P2 portrait unmirrored for Bi-O / Capoeira / Robo-Z Gold, the frame and backdrops),
 *             return -1. Afterwards one state of the loader per frame: 0..3 the two character overlays (CD read,
 *             wait, check "DFS_", install), 4..5 the stage, 6..9 the two model packages, 11 build the dancers and
 *             the stage INIT, 12 wait for the name calls; 13..14 the shared entry of a one-sided scene. While a
 *             load is in flight (states 4..12) the 1P campaign draws its map card (names, route, STAGE n) and the
 *             VERSUS name calls play one after the other. Returns 1 while loading, 0 when done.
 */
typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;

#define ROWS 18

/* ---- PsyQ primitives (libgpu; run as they are in both images) ------------------------------------------------- */
typedef struct { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; u16 w, h; } SPRT;
typedef struct { u32 tag; u32 code; } DR_TPAGE;
typedef struct {
    u32 tag; u8 r0, g0, b0, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad1;
    s16 x3, y3; u8 u3, v3; u16 pad2;
} POLY_FT4;
typedef struct { unsigned addr : 24, len : 8; } P_TAG;
#define ADD_PRIM(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))
void SetPolyFT4(void *p);                                    /* 8004AE6C */
void SetSprt(SPRT *p);                                       /* 8004AECC */
void SetSemiTrans(void *p, int abe);                         /* 8004AD9C */
void SetDrawTPage(DR_TPAGE *p, int dfe, int dtd, int tpage); /* 8004AF6C */

/* A sprite record in the executable's data: +0xE u, +0xF v, +0x10 w, +0x12 h, +0x14 clut, +0x16 tpage. */
typedef struct { u8 pad[0xE]; u8 u, v; u16 w, h, clut, tpage; u8 rest[0x18]; } SprDesc;

/* ---- globals ------------------------------------------------------------------------------------------------ */
extern s16 g_GameType;                    /* 8005E6A4: 0 1P VERSUS screen, 1 1P campaign card, 2 VERSUS, 3..5 */
extern u8  g_SceneCharP1;                 /* 8008A318: costume << 5 | id, 0xFF = no dancer */
extern u8  g_SceneCharP2;                 /* 8008A319 */
extern u8  g_SceneStage;                  /* 8008A308 */
extern u8 *g_SceneParam310;               /* 8008A310: staging buffer / P1 package */
extern u8 *g_SceneParam314;               /* 8008A314: P2 package */
extern u32 g_SceneFrames;                 /* 8008A2D8: frames spent loading (+= g_FrameStep) */
extern u8  g_SceneDrawFrame;              /* 8008A2DC: VERSUS screen frames drawn */
extern u8  g_SceneLoadState;              /* 8008A2DD */
extern u8 *g_SceneBuffer;                 /* 8008A2E0: where the current read goes */
extern u32 g_P1PackageSize;               /* 8008A2E4 */
extern u32 g_P2PackageSize;               /* 8008A2E8 */
extern u16 g_NameCallSlot;                /* 8008A2EC: the SFX slot of the playing name call */
extern u8  g_NameCallState;               /* 8008A2FC: 0 P1 call, 1 VS call, 2 P2 call, 3 wait, 4 done */
extern u8  g_SceneBankBase;               /* 8008A2FD: Sound_CloseBanksFrom's argument */
extern u8 *g_PrimNext;                    /* 80052E10 */
extern u32 *g_OrderingTable;              /* 8006EE88 */
extern u32 g_FrameStep;                   /* 8006EE8C */
extern u32 g_FrameCounter;                /* 8006EE78 */
extern u8  g_PlayerCommandMode[2];        /* 8005FBBC: per side, picks the portrait's palette row */
extern u32 g_UnknownE6B4;                 /* 8005E6B4 */
extern u16 g_SfxSlots[][4];               /* 8006EEE8: +0 vab | 0x8000, 0xFFFF free */
extern s16 g_SfxSide;                     /* 80080676 */
extern u8  g_TextSetIndex;                /* 8005E6A6 */
extern const char **g_MessageGroups[];    /* 80052B38: [text set] -> {name card title, NOW LOADING, ...} */
extern const char *g_VsNames[];           /* 800527F4: per character id */
extern const char g_StageWord[];          /* 80010D94 "STAGE" */
extern const char *g_StageNumber[];       /* 800569D8 */
/* the 1P campaign map card */
extern s8  g_RouteNodeState[];            /* 8005FB78: 0 not reached, 1 current, 2+ cleared; [16] the 17th node */
extern s8  g_RouteIndex;                  /* 8005FB50 */
extern s8  g_RouteTable[][17];            /* 800526AC: the opponent at each node of each route */
extern u8  g_RouteCurrent;                /* 8005FC7C */
extern s8  g_RouteBranch[2];              /* 8005FB4E */
extern s8  g_StagesCleared;               /* 8005FB61 */
extern u16 g_RouteNodePos[][2];     /* 80056A48 */
extern u16 g_ClearedPos[][4];       /* 80056A8C */
extern SprDesc g_MapSheet[];        /* 8005623C */
extern const u8 g_TileA[];               /* 80056B14: the card's two tile rectangles and colours */
extern const u8 g_TileB[];               /* 80056B1C */
extern const u8 g_TileC[];               /* 80056B20 */
extern const u8 g_TileD[];               /* 80056B28 */
/* the VERSUS screen's sprite records: entries of the portrait TIM tables, whose u / v / w / h / clut / tpage
 * TimTable_DecompressUpload fills in when it uploads them. Player 1's table: [0] and [1] backdrop, [2] VS mark,
 * [3] backdrop behind the portrait, [4] portrait; player 2's: [0] second sheet, [1] portrait. */
extern const SprDesc g_TimsP1[];          /* 800562CC */
extern const SprDesc g_TimsP1Extra[];     /* 800563EC: Robo-Z Gold / Sushi Boy's extra part */
extern const SprDesc g_TimsP2[];          /* 8005644C */
extern const SprDesc g_TimsP2Extra[];     /* 800564DC */
/* archive rows (u16) */
typedef struct { u16 row[2][ROWS]; } PortraitRows;
extern PortraitRows g_LoadPortraits;      /* 80056990: VERSUS portrait row [side][id] */
extern const u16 g_EndingHostRow[2][18];  /* 80056808: [costume][id] (game type 5, P2 = the host) */
extern const u16 g_EndingModelRow[][18];  /* 80056910: [costume][id] */
extern const u16 g_EndingModelP2[][12];   /* 800568E0: the host's model, [P1 costume][P1 id] */
extern const u16 g_StageRows[];           /* 80056958 */
extern const u16 g_Stage6Rows[3];         /* 80056974: stage 6 picks one of three */
extern const u16 g_LoadNameVoice[];       /* 80056B2C: [id * 2] P1 call, [id * 2 + 1] P2 call */
extern u16 g_CharOverlayRowsRetail[][2][18];   /* 80056778 */
extern u16 g_CharModelRowsRetail[][2][18];     /* 80056850 */
extern u8 g_RouteIconsRetail[][4];       /* 800569FC: u, v, w, h */
#define CHAR_OVERLAY_ROWS g_CharOverlayRowsRetail
#define CHAR_MODEL_ROWS   g_CharModelRowsRetail
#define ROUTE_ICONS       g_RouteIconsRetail

/* ---- callees ------------------------------------------------------------------------------------------------- */
int  Archive_StartRead(int row, void *dest);             /* 8001F5E8 */
int  Archive_PollRead(void);                             /* 8001F69C */
int  Archive_LoadEntry(int row, void *dest);             /* 8001F6C0 */
int  IsDfsMagic(const void *p);                          /* 8001F86C */
int  Font_DrawText(u8 r, u8 g, u8 b, s16 x, s16 y, u16 palette, int semi, s16 font, const char *text);   /* 8001F970 */
int  Font_TextWidth(const char *text, s16 font);         /* 8001FD40 */
void Sound_CloseBanksFrom(int bank);                     /* 8002CE88 */
void Sound_UpdateVoiceSlots(void);                       /* 8002CFCC */
int  Sfx_Play(int id, int l, int r, int pitch);          /* 8002D230 */
void Tile_AddRect(const void *rect, const void *color, u32 *ot);   /* 8002E96C */
int  TimTable_DecompressUpload(const void *table, void *archive, int start);   /* 800302CC */
void Scene_InstallP1Overlay(u8 *dbi);                    /* 8003235C (Speculative: installs at g_CharOverlayP1) */
void Scene_InstallP2Overlay(u8 *dbi);                    /* 80032508 (Speculative) */
void Stage_Install(u8 *dfs);                             /* 800326F8 (Likely) */
void Scene_BuildP1(u8 *package, u32 size);               /* 80032AC0 (Speculative: P1 dancer from its package) */
void Scene_BuildP2(u8 *package, u32 size);               /* 80032D34 (Speculative) */
void Scene_ClearMissingSide(void);                       /* 800330B4 (Likely) */
void Scene_AllocStageWork(void);                         /* 800329B4 (Likely) */
void Scene_InstallShared(u8 *entry);                     /* 80032FBC (Speculative: the one-sided scene's entry) */
int  rand(void);                                         /* 8004B5DC */

/* ---- the sprite packet ---------------------------------------------------------------------------------------------
 * DR_TPAGE + SPRT, both linked at OT[slot], the texture-page packet in front. Retail repeats the whole sequence at each
 * of the eleven sprites, so it is a macro. semi != 0: semi-transparent with blend mode semi - 1. */
#define SPRITE(semi, rgb, px, py, pu, pv, pclut, pw, ph, ptpage, slot) \
    {                                                                  \
        SPRT *s = (SPRT *)g_PrimNext;                                  \
        DR_TPAGE *mode = (DR_TPAGE *)s;                                \
        u16 tpage;                                                     \
        s = (SPRT *)((u8 *)s + sizeof(DR_TPAGE));                      \
        g_PrimNext = (u8 *)(s + 1);                                    \
        SetSprt(s);                                                    \
        tpage = (ptpage);                                              \
        if (semi) {                                                    \
            SetSemiTrans(s, 1);                                        \
            tpage |= ((semi) - 1) << 5;                                \
        }                                                              \
        s->r = (rgb);                                                  \
        s->g = (rgb);                                                  \
        s->b = (rgb);                                                  \
        s->x = (px);                                                   \
        s->y = (py);                                                   \
        s->u = (pu);                                                   \
        s->v = (pv);                                                   \
        s->clut = (pclut);                                             \
        s->w = (pw);                                                   \
        s->h = (ph);                                                   \
        SetDrawTPage(mode, 1, 1, tpage);                               \
        ADD_PRIM(&g_OrderingTable[slot], s);                           \
        ADD_PRIM(&g_OrderingTable[slot], mode);                        \
    }
#define SPR(d, semi, px, py, slot) \
    SPRITE(semi, 0x80, px, py, (d)->u, (d)->v, (d)->clut, (d)->w, (d)->h, (d)->tpage, slot)
#define SPR_MIRRORED(d, px, py, semi, slot) \
    Sprite_DrawMirrored(0x80, 0x80, 0x80, px, py, (d)->u, (d)->v, (d)->clut, (d)->w, (d)->h, (d)->tpage, semi, \
                        &g_OrderingTable[slot])

/* ==== Scene_LoadStep ============================================================================================ */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1832 of 1833 words, same size;
 * the + 2 into player 2's name call is addiu in retail and ori here (same value: bit 1 is always clear). */
int Scene_LoadStep(int step)
{
    const SprDesc *d;
    int r, i, n, c;

    /* 80033188  Sprite_DrawMirrored                     Confirmed
     * A horizontally flipped textured sprite: one POLY_FT4 covering w x h pixels at (x, y), inclusive corners, whose
     * texture runs right to left (the left edge samples u + w - 1, the right edge u), which flips the image without
     * a second copy in VRAM. semi != 0: semi-transparent with blend mode semi - 1. Compare Prim_DrawTexturedQuad
     * (yesno_box.c), which stretches without flipping. Nested in Scene_LoadStep: retail saves the static chain
     * (v0) that only a nested function receives, and never uses it. */
    void Sprite_DrawMirrored(u8 r, u8 g, u8 b, s16 x, s16 y, u8 u, u8 v, u16 clut, s16 w, s16 h, u16 tpage,
                             int semi, u32 *ot)
    {
        POLY_FT4 *p = (POLY_FT4 *)g_PrimNext;
        int x1, y1, u1, v1;

        g_PrimNext = (u8 *)(p + 1);
        SetPolyFT4(p);
        if (semi) {
            SetSemiTrans(p, 1);
            tpage |= (semi - 1) << 5;
        }
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
        p->x0 = x;
        p->y0 = y;
        p->u0 = p->u2 = u + w - 1;
        p->v0 = p->v1 = v;
        p->clut = clut;
        p->x1 = x + w - 1;
        p->y1 = y;
        p->u1 = p->u3 = u;
        p->tpage = tpage;
        p->x2 = x;
        p->y2 = y + h - 1;
        p->v2 = p->v3 = v + h - 1;
        p->x3 = x + w - 1;
        p->y3 = y + h - 1;
        ADD_PRIM(ot, p);
    }

    if (step == 0) {
        if (g_GameType == 2 || g_GameType == 0) {
            PortraitRows *rows1, *rows2;
            int n;

            g_SceneBuffer = g_SceneParam310;
            rows1 = &g_LoadPortraits;
            Archive_LoadEntry(rows1->row[0][g_SceneCharP1 & 0x1F], g_SceneBuffer);
            n = TimTable_DecompressUpload(g_TimsP1, g_SceneBuffer, 0);
            if ((g_SceneCharP1 & 0x1F) == 11 || (g_SceneCharP1 & 0x1F) == 13)
                TimTable_DecompressUpload(g_TimsP1Extra, g_SceneBuffer, n);
            rows2 = &g_LoadPortraits;
            Archive_LoadEntry(rows2->row[1][g_SceneCharP2 & 0x1F], g_SceneBuffer);
            n = TimTable_DecompressUpload(g_TimsP2, g_SceneBuffer, 0);
            if ((g_SceneCharP2 & 0x1F) == 11 || (g_SceneCharP2 & 0x1F) == 13)
                TimTable_DecompressUpload(g_TimsP2Extra, g_SceneBuffer, n);
        }
        g_SceneFrames = 0;
        g_SceneDrawFrame = 0;
        g_SceneLoadState = 0;
        if (g_SceneCharP1 == 0xFF || g_SceneCharP2 == 0xFF)
            g_SceneLoadState = 13;
        g_SceneBuffer = g_SceneParam310;
        return -1;
    }

    if ((g_GameType == 2 || g_GameType == 0) && g_SceneDrawFrame < 2) {
        /* player 1's portrait, then its extra part */
        d = &g_TimsP1[4];
        SPRITE(0, 0x80, 0x70 - (d->w >> 1), 0xCC - (d->h >> 1), d->u, d->v, d->clut + g_PlayerCommandMode[0] * 0x40,
               d->w, d->h, d->tpage, 0xFFE);
        if ((g_SceneCharP1 & 0x1F) == 11) {                 /* Robo-Z Gold */
            d = g_TimsP1Extra;
            SPR(d, 2, 0x62, 0x2C, 0xFFE);
        }
        if ((g_SceneCharP1 & 0x1F) == 13) {                 /* Sushi Boy */
            d = g_TimsP1Extra;
            SPR(d, 2, 6, 0, 0xFFE);
        }
        d = &g_TimsP1[3];
        SPR(d, 0, 0, 0, 0xFFF);
        /* player 2 */
        d = &g_TimsP2[1];
        SPRITE(0, 0x80, 0x190 - (d->w >> 1), 0xCC - (d->h >> 1), d->u, d->v, d->clut + g_PlayerCommandMode[1] * 0x40,
               d->w, d->h, d->tpage, 0xFFE);
        if ((g_SceneCharP2 & 0x1F) == 11) {
            d = g_TimsP2Extra;
            SPR_MIRRORED(d, 300, 0x2C, 2, 0xFFE);
        }
        if ((g_SceneCharP2 & 0x1F) == 13) {
            d = g_TimsP2Extra;
            SPR_MIRRORED(d, 0x130, 0, 2, 0xFFE);
        }
        d = &g_TimsP2[0];
        /* Bi-O, Capoeira and Robo-Z Gold have art of their own for player 2; the others are mirrored */
        if ((g_SceneCharP2 & 0x1F) == 9 || (g_SceneCharP2 & 0x1F) == 10 || (g_SceneCharP2 & 0x1F) == 11) {
            SPR(d, 0, 0x100, 0, 0xFFF);
        } else {
            SPR_MIRRORED(d, 0x100, 0, 0, 0xFFF);
        }
        d = &g_TimsP1[2];
        SPR(d, 0, 0x100 - (d->w >> 1), 0xCC - (d->h >> 1), 0xFFE);
        d = &g_TimsP1[0];
        SPR(d, 0, 0, 0, 0xFFF);
        d = &g_TimsP1[1];
        SPR(d, 0, 0x100, 0, 0xFFF);
        if (g_SceneDrawFrame == 1)
            g_UnknownE6B4 = 0;
        g_SceneDrawFrame++;
        return -1;
    }

    switch (g_SceneLoadState) {
    case 0:                                            /* P1 character overlay */
        if (g_SceneCharP1 == 0xFF) {
            g_SceneLoadState = 2;
        } else {
            Archive_StartRead(CHAR_OVERLAY_ROWS[g_SceneCharP1 >> 5][0][g_SceneCharP1 & 0x1F], g_SceneBuffer);
            g_SceneLoadState = 1;
        }
        break;
    case 1:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 0;
        } else if (r == 0) {
            if (!IsDfsMagic(g_SceneBuffer)) {
                g_SceneLoadState = 0;
            } else {
                Scene_InstallP1Overlay(g_SceneBuffer);
                g_SceneLoadState = 2;
            }
        }
        break;
    case 2:                                            /* P2 character overlay (game type 5: the ending's host) */
        if (g_SceneCharP2 == 0xFF) {
            g_SceneLoadState = 4;
        } else {
            if (g_GameType == 5 && (g_SceneCharP2 & 0x1F) == 0x12)
                Archive_StartRead(g_EndingHostRow[g_SceneCharP1 >> 5][g_SceneCharP1 & 0x1F], g_SceneBuffer);
            else
                Archive_StartRead(CHAR_OVERLAY_ROWS[g_SceneCharP2 >> 5][1][g_SceneCharP2 & 0x1F], g_SceneBuffer);
            g_SceneLoadState = 3;
        }
        break;
    case 3:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 2;
        } else if (r == 0) {
            if (!IsDfsMagic(g_SceneBuffer)) {
                g_SceneLoadState = 2;
            } else {
                Scene_InstallP2Overlay(g_SceneBuffer);
                g_SceneLoadState = 4;
            }
        }
        break;
    case 4:                                            /* the stage; stage 6 has three versions */
        if (g_SceneStage == 6)
            Archive_StartRead(g_Stage6Rows[rand() % 3], g_SceneBuffer);
        else
            Archive_StartRead(g_StageRows[g_SceneStage], g_SceneBuffer);
        g_SceneLoadState = 5;
        break;
    case 5:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 4;
        } else if (r == 0) {
            if (!IsDfsMagic(g_SceneBuffer)) {
                g_SceneLoadState = 4;
            } else {
                Stage_Install(g_SceneBuffer);
                g_SceneLoadState = 6;
            }
        }
        break;
    case 6:                                            /* P1 model package */
        if (g_SceneCharP1 == 0xFF) {
            g_SceneLoadState = 8;
        } else {
            g_SceneBuffer = g_SceneParam310;
            if (g_GameType == 5)
                g_P1PackageSize = Archive_StartRead(g_EndingModelRow[g_SceneCharP1 >> 5][g_SceneCharP1 & 0x1F],
                                                    g_SceneBuffer);
            else
                g_P1PackageSize = Archive_StartRead(CHAR_MODEL_ROWS[g_SceneCharP1 >> 5][0][g_SceneCharP1 & 0x1F],
                                                    g_SceneBuffer);
            g_SceneLoadState = 7;
        }
        break;
    case 7:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 6;
        } else if (r == 0) {
            if (!IsDfsMagic(g_SceneBuffer)) {
                g_SceneLoadState = 6;
            } else {
                Scene_BuildP1(g_SceneBuffer, g_P1PackageSize);
                g_SceneLoadState = 8;
            }
        }
        break;
    case 8:                                            /* P2 model package */
        if (g_SceneCharP2 == 0xFF) {
            g_SceneLoadState = 11;
        } else {
            g_SceneBuffer = g_SceneParam314;
            if (g_GameType == 5 && (g_SceneCharP2 & 0x1F) == 0x12) {
                r = g_SceneCharP1 & 0x1F;
                if (r >= 12)
                    r = 0;
                g_P2PackageSize = Archive_StartRead(g_EndingModelP2[g_SceneCharP1 >> 5][r], g_SceneBuffer);
            } else {
                g_P2PackageSize = Archive_StartRead(CHAR_MODEL_ROWS[g_SceneCharP2 >> 5][1][g_SceneCharP2 & 0x1F],
                                                    g_SceneBuffer);
            }
            g_SceneLoadState = 9;
        }
        break;
    case 9:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 8;
        } else if (r == 0) {
            if (!IsDfsMagic(g_SceneBuffer))
                g_SceneLoadState = 8;
            else
                g_SceneLoadState = 10;
        }
        break;
    case 11:                                           /* build the dancers, then the stage INIT */
        if (g_SceneCharP2 != 0xFF)
            Scene_BuildP2(g_SceneBuffer, g_P2PackageSize);
        if (g_SceneCharP1 == 0xFF || g_SceneCharP2 == 0xFF)
            Scene_ClearMissingSide();
        Scene_AllocStageWork();
        g_SceneLoadState = 12;
        /* fall through */
    case 12:
        if (g_SceneCharP1 == 0xFF || g_SceneCharP2 == 0xFF || g_NameCallState >= 4)
            return 0;
        break;
    case 13:                                           /* a one-sided scene's shared entry */
        if (g_GameType == 3)
            Archive_LoadEntry(12, g_SceneBuffer);
        else
            Archive_LoadEntry(7, g_SceneBuffer);
        g_SceneLoadState = 14;
        break;
    case 14:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 13;
        } else if (r == 0) {
            if (!IsDfsMagic(g_SceneBuffer)) {
                g_SceneLoadState = 13;
            } else {
                Scene_InstallShared(g_SceneBuffer);
                g_SceneLoadState = 0;
            }
        }
        break;
    }

    if (g_SceneLoadState >= 4 && g_SceneLoadState <= 12) {
        if (g_GameType == 1) {                         /* the 1P campaign card */
            if (g_GameType == 0 || g_GameType == 1 || g_GameType == 2) {
                Font_DrawText(0x80, 0x80, 0x80, 0x44, 0x22, 7, 0, 1, g_VsNames[g_SceneCharP1 & 0x1F]);
                Font_DrawText(0x80, 0x80, 0x80, 0x44, 0x2F, 7, 0, 1, g_MessageGroups[g_TextSetIndex][0]);
                Font_DrawText(0x80, 0x80, 0x80, 0x44, 0x3C, 7, 0, 1, g_VsNames[g_SceneCharP2 & 0x1F]);
            }
            if (g_GameType == 1) {
                SprDesc *sheet = g_MapSheet;

                n = 16;
                if (g_RouteNodeState[16] != 0)
                    n = 17;
                for (i = 0; i < n; i++) {
                    if (g_RouteNodeState[i] != 0) {
                        r = g_RouteTable[g_RouteIndex][i];
                        if (g_RouteNodeState[i] >= 2)
                            r = 12;                    /* cleared */
                        c = 0x80;
                        if (g_RouteCurrent == i && (g_FrameCounter / 15 & 1))
                            c = 0x60;                  /* the current node blinks */
                        SPRITE(2, c, g_RouteNodePos[i][0], g_RouteNodePos[i][1], sheet->u + ROUTE_ICONS[r][0],
                               sheet->v + ROUTE_ICONS[r][1], sheet->clut, ROUTE_ICONS[r][2],
                               ROUTE_ICONS[r][3], sheet->tpage, 0);
                    } else {                           /* not reached: the blank node */
                        SPRITE(2, 0x80, g_RouteNodePos[i][0] + 9, g_RouteNodePos[i][1] + 4,
                               sheet->u + ROUTE_ICONS[14][0], sheet->v + ROUTE_ICONS[14][1],
                               sheet->clut + 0x40, ROUTE_ICONS[14][2], ROUTE_ICONS[14][3],
                               sheet->tpage, 0);
                    }
                }
                for (r = 0, i = 0; i < g_StagesCleared; r++, i++) {     /* the cleared-stage marks */
                    n = 17;
                    c = r;
                    switch (r) {
                    case 2:
                        if (g_RouteBranch[0] != 0) {
                            r = 6;
                            n = 15;
                            c = 13;
                        }
                        break;
                    case 4:
                        if (g_RouteBranch[1] != 0) {
                            r = 8;
                            n = 15;
                            c = 14;
                        }
                        break;
                    case 8:
                        if (g_RouteBranch[1] >= 2) {
                            r = 10;
                            n = 15;
                            c = 15;
                        }
                        break;
                    case 13:
                        n = 18;
                        c = 16;
                        break;
                    }
                    SPRITE(2, 0x80, g_ClearedPos[c][0], g_ClearedPos[c][1], sheet->u + ROUTE_ICONS[n][0],
                           sheet->v + ROUTE_ICONS[n][1], sheet->clut + 0x80, ROUTE_ICONS[n][2],
                           ROUTE_ICONS[n][3], sheet->tpage, 0);
                }
                Font_DrawText(0x80, 0x80, 0x80, 0x130, 0x10, 7, 0, 1, g_StageWord);
                Font_DrawText(0x80, 0x80, 0x80, 0x188, 0x10, 7, 0, 1, g_StageNumber[g_StagesCleared]);
            }
            Font_DrawText(0x80, 0x80, 0x80, 0x1BC - Font_TextWidth(g_MessageGroups[g_TextSetIndex][1], 1), 0xD3, 7, 0, 1,
                          g_MessageGroups[g_TextSetIndex][1]);
            Tile_AddRect(g_TileA, g_TileB, &g_OrderingTable[0xFFF]);
            Tile_AddRect(g_TileC, g_TileD, &g_OrderingTable[0xFFE]);
        }
        Sound_UpdateVoiceSlots();
        if (g_GameType != 3 && g_GameType != 4 && g_GameType != 5) {
            switch (g_NameCallState) {
            case 0:
                g_SfxSide = 0;
                g_NameCallSlot = Sfx_Play(g_LoadNameVoice[(g_SceneCharP1 & 0x1F) * 2], -1, -1, -1);
                g_NameCallState = 1;
                break;
            case 1:
                if (g_SfxSlots[g_NameCallSlot][0] == 0xFFFF) {
                    g_NameCallSlot = Sfx_Play(0x3130, -1, -1, -1);     /* "VERSUS" */
                    g_NameCallState = 2;
                }
                break;
            case 2:
                if (g_SfxSlots[g_NameCallSlot][0] == 0xFFFF) {
                    g_NameCallSlot = Sfx_Play(g_LoadNameVoice[(g_SceneCharP2 & 0x1F) * 2 + 1], -1, -1, -1);
                    g_NameCallState = 3;
                }
                break;
            case 3:
                if (g_SfxSlots[g_NameCallSlot][0] == 0xFFFF && g_SceneLoadState == 10) {
                    Sound_CloseBanksFrom(g_SceneBankBase);
                    g_SceneLoadState = 11;
                    g_NameCallState = 4;
                }
                break;
            }
        } else if (g_SceneLoadState == 10) {           /* no name calls: done when the P2 package is in */
            g_SceneLoadState = 11;
            g_NameCallState = 4;
        }
    }
    g_SceneFrames += g_FrameStep;
    return 1;
}
