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
typedef struct { u8 pad[0xE]; u8 u, v; u16 w, h, clut, tpage; } SprDesc;

/* ---- globals ------------------------------------------------------------------------------------------------ */
extern s16 g_GameType;                    /* 8005E6A4: 0 1P VERSUS screen, 1 1P campaign card, 2 VERSUS, 3..5 */
extern u8  g_PackedPlayer[2];             /* 8008A318: costume << 5 | id, 0xFF = no dancer */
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
extern s16 g_SfxSlots[][4];               /* 8006EEE8: +0 vab | 0x8000, 0xFFFF free */
extern s16 g_SfxSide;                     /* 80080676 */
extern u8  g_TextSetIndex;                /* 8005E6A6 */
extern u32 *g_MessageGroups[];            /* 80052B38: [text set] -> {name card title, NOW LOADING, ...} */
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
extern const u16 g_RouteNodePos[][2];     /* 80056A48 */
extern const u16 g_ClearedPos[][4];       /* 80056A8C */
extern const SprDesc g_MapSheet;          /* 8005623C */
extern const u8 g_TileA[];               /* 80056B14: the card's two tile rectangles and colours */
extern const u8 g_TileB[];               /* 80056B1C */
extern const u8 g_TileC[];               /* 80056B20 */
extern const u8 g_TileD[];               /* 80056B28 */
/* the VERSUS screen's sprite records: entries of the portrait TIM tables (0x30 bytes each), whose u / v / w / h /
 * clut / tpage TimTable_DecompressUpload fills in when it uploads them */
extern const SprDesc g_SprP1Portrait;     /* 8005638C */
extern const SprDesc g_SprP2Portrait;     /* 8005647C */
extern const SprDesc g_SprP1Extra;        /* 800563EC: Robo-Z Gold / Sushi Boy's extra part */
extern const SprDesc g_SprP2Extra;        /* 800564DC */
extern const SprDesc g_SprP2Mirror;       /* 8005644C: the P2 portrait's second sheet */
extern const SprDesc g_SprVsBack;         /* 8005635C */
extern const SprDesc g_SprVsMark;         /* 8005632C */
extern const SprDesc g_SprBackLeft;       /* 800562CC */
extern const SprDesc g_SprBackRight;      /* 800562FC */
extern const u8 TimTable_PortraitP1[];      /* 800562CC */
extern const u8 TimTable_PortraitP1Extra[]; /* 800563EC */
extern const u8 TimTable_PortraitP2[];      /* 8005644C */
extern const u8 TimTable_PortraitP2Extra[]; /* 800564DC */
/* archive rows (u16) */
extern u16 g_LoadPortraits[2][ROWS];      /* 80056990: VERSUS portrait row [side][id] */
extern const u16 g_EndingHostRow[2][18];  /* 80056808: [costume][id] (game type 5, P2 = the host) */
extern const u16 g_EndingModelRow[][18];  /* 80056910: [costume][id] */
extern const u16 g_EndingModelP2[][12];   /* 800568E0: the host's model, [P1 costume][P1 id] */
extern const u16 g_StageRows[];           /* 80056958 */
extern const u16 g_Stage6Rows[3];         /* 80056974: stage 6 picks one of three */
extern const u16 g_LoadNameVoice[][2];    /* 80056B2C: [id] {P1 call, P2 call} */
extern u16 g_CharOverlayRowsRetail[][2][18];   /* 80056778 */
extern u16 g_CharModelRowsRetail[][2][18];     /* 80056850 */
extern const u8 g_RouteIconsRetail[];          /* 800569FC */
#define CHAR_OVERLAY_ROWS g_CharOverlayRowsRetail
#define CHAR_MODEL_ROWS   g_CharModelRowsRetail
#define ROUTE_ICONS       g_RouteIconsRetail

/* ---- callees ------------------------------------------------------------------------------------------------- */
int  Archive_StartRead(int row, void *dest);             /* 8001F5E8 */
int  Archive_PollRead(void);                             /* 8001F69C */
int  Archive_LoadEntry(int row, void *dest);             /* 8001F6C0 */
int  IsDfsMagic(const void *p);                          /* 8001F86C */
int  Font_DrawText(int r, int g, int b, int x, int y, int font, int a6, int a7, const void *text);   /* 8001F970 */
int  Font_TextWidth(const void *text, int font);         /* 8001FD40 */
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

/* ---- the sprite packet: DR_TPAGE + SPRT, both linked at OT[k] ---------------------------------------------------- */
static void link_prim(u32 *ot, void *p)
{
    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}

static void sprite(int semi, int rgb, int x, int y, int u, int v, int clut, int w, int h, int tpage, int k)
{
    DR_TPAGE *tp = (DR_TPAGE *)g_PrimNext;
    SPRT *s = (SPRT *)(g_PrimNext + 8);
    g_PrimNext = (u8 *)s + 0x14;
    SetSprt(s);
    if (semi)
        SetSemiTrans(s, 1);
    s->r = rgb; s->g = rgb; s->b = rgb;
    s->x = x; s->y = y;
    s->u = u; s->v = v;
    s->clut = clut;
    s->w = w; s->h = h;
    SetDrawTPage(tp, 1, 1, tpage);
    link_prim(&g_OrderingTable[k], s);
    link_prim(&g_OrderingTable[k], tp);
}

#define SPR(d, semi, x, y, clut, tp, k) \
    sprite(semi, 0x80, x, y, (d)->u, (d)->v, clut, (d)->w, (d)->h, tp, k)

/* ==== Scene_LoadStep ============================================================================================ */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 12 of 1833 words, 1948 bytes shorter;
 * open: no exact form found yet. */
int Scene_LoadStep(int step)
{
    int gt, r;
    u32 p;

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
        gt = g_GameType;
        if (gt == 2 || gt == 0) {
            u8 *buf = g_SceneParam310;
            int n, row;
            /* P1 */
            row = g_LoadPortraits[0][g_PackedPlayer[0] & 0x1F];
            g_SceneBuffer = buf;
            Archive_LoadEntry(row, buf);
            n = TimTable_DecompressUpload(TimTable_PortraitP1, g_SceneBuffer, 0);
            if ((g_PackedPlayer[0] & 0x1F) == 11 || (g_PackedPlayer[0] & 0x1F) == 13)
                TimTable_DecompressUpload(TimTable_PortraitP1Extra, g_SceneBuffer, n);
            /* P2 */
            row = g_LoadPortraits[1][g_PackedPlayer[1] & 0x1F];
            Archive_LoadEntry(row, g_SceneBuffer);
            n = TimTable_DecompressUpload(TimTable_PortraitP2, g_SceneBuffer, 0);
            if ((g_PackedPlayer[1] & 0x1F) == 11 || (g_PackedPlayer[1] & 0x1F) == 13)
                TimTable_DecompressUpload(TimTable_PortraitP2Extra, g_SceneBuffer, n);
        }
        g_SceneFrames = 0;
        g_SceneDrawFrame = 0;
        g_SceneLoadState = 0;
        if (g_PackedPlayer[0] == 0xFF || g_PackedPlayer[1] == 0xFF)
            g_SceneLoadState = 13;
        g_SceneBuffer = g_SceneParam310;
        return -1;
    }

    gt = g_GameType;
    if ((gt == 2 || gt == 0) && g_SceneDrawFrame < 2) {
        const SprDesc *d;
        int y;
        /* P1 portrait (OT 0xFFE) */
        d = &g_SprP1Portrait;
        y = 0xCC;
        sprite(0, 0x80, 0x70 - (d->w >> 1), y - (d->h >> 1), d->u, d->v, d->clut + g_PlayerCommandMode[0] * 0x40,
               d->w, d->h, d->tpage, 0xFFE);
        if ((g_PackedPlayer[0] & 0x1F) == 11) {             /* Robo-Z Gold */
            d = &g_SprP1Extra;
            SPR(d, 1, 0x62, 0x2C, d->clut, d->tpage | 0x20, 0xFFE);
        }
        if ((g_PackedPlayer[0] & 0x1F) == 13) {             /* Sushi Boy */
            d = &g_SprP1Extra;
            SPR(d, 1, 6, 0, d->clut, d->tpage | 0x20, 0xFFE);
        }
        d = &g_SprVsBack;
        SPR(d, 0, 0, 0, d->clut, d->tpage, 0xFFF);
        /* P2 portrait */
        d = &g_SprP2Portrait;
        y = 0xCC;
        sprite(0, 0x80, 0x190 - (d->w >> 1), y - (d->h >> 1), d->u, d->v, d->clut + g_PlayerCommandMode[1] * 0x40,
               d->w, d->h, d->tpage, 0xFFE);
        d = &g_SprP2Extra;
        if ((g_PackedPlayer[1] & 0x1F) == 11)
            Sprite_DrawMirrored(0x80, 0x80, 0x80, 300, 0x2C, d->u, d->v, d->clut, (s16)d->w, (s16)d->h, d->tpage, 2,
                                &g_OrderingTable[0xFFE]);
        if ((g_PackedPlayer[1] & 0x1F) == 13)
            Sprite_DrawMirrored(0x80, 0x80, 0x80, 0x130, 0, d->u, d->v, d->clut, (s16)d->w, (s16)d->h, d->tpage, 2,
                                &g_OrderingTable[0xFFE]);
        d = &g_SprP2Mirror;
        if ((u32)((g_PackedPlayer[1] & 0x1F) - 9) < 3)           /* Bi-O, Capoeira, Robo-Z Gold: own P2 art */
            SPR(d, 0, 0x100, 0, d->clut, d->tpage, 0xFFF);
        else
            Sprite_DrawMirrored(0x80, 0x80, 0x80, 0x100, 0, d->u, d->v, d->clut, (s16)d->w, (s16)d->h, d->tpage, 0,
                                &g_OrderingTable[0xFFF]);
        d = &g_SprVsMark;
        SPR(d, 0, 0x100 - (d->w >> 1), 0xCC - (d->h >> 1), d->clut, d->tpage, 0xFFE);
        d = &g_SprBackLeft;
        SPR(d, 0, 0, 0, d->clut, d->tpage, 0xFFF);
        d = &g_SprBackRight;
        SPR(d, 0, 0x100, 0, d->clut, d->tpage, 0xFFF);
        if (g_SceneDrawFrame == 1)
            g_UnknownE6B4 = 0;
        g_SceneDrawFrame = g_SceneDrawFrame + 1;
        return -1;
    }

    switch (g_SceneLoadState) {
    case 0:                                            /* P1 character overlay */
        p = g_PackedPlayer[0];
        if (p == 0xFF) {
            g_SceneLoadState = 2;
            break;
        }
        r = CHAR_OVERLAY_ROWS[p >> 5][0][p & 0x1F];
        Archive_StartRead(r, g_SceneBuffer);
        g_SceneLoadState = 1;
        break;
    case 1:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 0;
            break;
        }
        if (r != 0)
            break;
        if (!IsDfsMagic(g_SceneBuffer)) {
            g_SceneLoadState = 0;
            break;
        }
        Scene_InstallP1Overlay(g_SceneBuffer);
        g_SceneLoadState = 2;
        break;
    case 2:                                            /* P2 character overlay (game type 5: the ending's host) */
        p = g_PackedPlayer[1];
        if (p == 0xFF) {
            g_SceneLoadState = 4;
            break;
        }
        if (g_GameType == 5 && (p & 0x1F) == 0x12) {
            u32 p1 = g_PackedPlayer[0];
            r = g_EndingHostRow[p1 >> 5][p1 & 0x1F];
            Archive_StartRead(r, g_SceneBuffer);
            g_SceneLoadState = 3;
            break;
        }
        r = CHAR_OVERLAY_ROWS[p >> 5][1][p & 0x1F];
        Archive_StartRead(r, g_SceneBuffer);
        g_SceneLoadState = 3;
        break;
    case 3:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 2;
            break;
        }
        if (r != 0)
            break;
        if (!IsDfsMagic(g_SceneBuffer)) {
            g_SceneLoadState = 2;
            break;
        }
        Scene_InstallP2Overlay(g_SceneBuffer);
        g_SceneLoadState = 4;
        break;
    case 4:                                            /* the stage */
        if (g_SceneStage == 6) {
            r = rand();
            Archive_StartRead(g_Stage6Rows[r % 3], g_SceneBuffer);
            g_SceneLoadState = 5;
            break;
        }
        Archive_StartRead(g_StageRows[g_SceneStage], g_SceneBuffer);
        g_SceneLoadState = 5;
        break;
    case 5:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 4;
            break;
        }
        if (r != 0)
            break;
        if (!IsDfsMagic(g_SceneBuffer)) {
            g_SceneLoadState = 4;
            break;
        }
        Stage_Install(g_SceneBuffer);
        g_SceneLoadState = 6;
        break;
    case 6: {                                          /* P1 model package */
        u8 *buf;
        int t;
        p = g_PackedPlayer[0];
        if (p == 0xFF) {
            g_SceneLoadState = 8;
            break;
        }
        buf = g_SceneParam310;
        g_SceneBuffer = buf;
        t = g_GameType;
        if (t == 5)
            r = g_EndingModelRow[p >> 5][p & 0x1F];
        else
            r = CHAR_MODEL_ROWS[p >> 5][0][p & 0x1F];
        g_P1PackageSize = Archive_StartRead(r, buf);
        g_SceneLoadState = 7;
        break;
    }
    case 7:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 6;
            break;
        }
        if (r != 0)
            break;
        if (!IsDfsMagic(g_SceneBuffer)) {
            g_SceneLoadState = 6;
            break;
        }
        Scene_BuildP1(g_SceneBuffer, g_P1PackageSize);
        g_SceneLoadState = 8;
        break;
    case 8: {                                          /* P2 model package */
        u8 *buf;
        p = g_PackedPlayer[1];
        if (p == 0xFF) {
            g_SceneLoadState = 11;
            break;
        }
        buf = g_SceneParam314;
        g_SceneBuffer = buf;
        if (g_GameType == 5 && (p & 0x1F) == 0x12) {
            u32 p1 = g_PackedPlayer[0];
            int id = p1 & 0x1F;
            if (id >= 12)
                id = 0;
            r = g_EndingModelP2[p1 >> 5][id];
        } else
            r = CHAR_MODEL_ROWS[p >> 5][1][p & 0x1F];
        g_P2PackageSize = Archive_StartRead(r, buf);
        g_SceneLoadState = 9;
        break;
    }
    case 9:
        r = Archive_PollRead();
        if (r == -1) {
            g_SceneLoadState = 8;
            break;
        }
        if (r != 0)
            break;
        g_SceneLoadState = IsDfsMagic(g_SceneBuffer) ? 10 : 8;
        break;
    case 11:                                           /* build the dancers, then the stage INIT */
        if (g_PackedPlayer[1] != 0xFF)
            Scene_BuildP2(g_SceneBuffer, g_P2PackageSize);
        if (g_PackedPlayer[0] == 0xFF || g_PackedPlayer[1] == 0xFF)
            Scene_ClearMissingSide();
        Scene_AllocStageWork();
        g_SceneLoadState = 12;
        /* fall through */
    case 12:
        if (g_PackedPlayer[0] == 0xFF || g_PackedPlayer[1] == 0xFF || g_NameCallState >= 4)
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
            break;
        }
        if (r != 0)
            break;
        if (!IsDfsMagic(g_SceneBuffer)) {
            g_SceneLoadState = 13;
            break;
        }
        Scene_InstallShared(g_SceneBuffer);
        g_SceneLoadState = 0;
        break;
    }

    if ((u32)(g_SceneLoadState - 4) < 9) {
        int s2;
        s2 = g_GameType;
        gt = (u16)g_GameType;
        if (s2 == 1) {
            /* the 1P campaign card */
            if ((u32)(u16)gt < 3) {
                Font_DrawText(0x80, 0x80, 0x80, 0x44, 0x22, 7, 0, s2, g_VsNames[g_PackedPlayer[0] & 0x1F]);
                Font_DrawText(0x80, 0x80, 0x80, 0x44, 0x2F, 7, 0, s2, (const void *)*g_MessageGroups[g_TextSetIndex]);
                Font_DrawText(0x80, 0x80, 0x80, 0x44, 0x3C, 7, 0, s2, g_VsNames[g_PackedPlayer[1] & 0x1F]);
            }
            if (g_GameType == s2) {
                int count = 16, i, k, icon, rgb;
                if (g_RouteNodeState[16] != 0)
                    count = 17;
                for (i = 0; i < count; i++) {
                    const u16 *pos = g_RouteNodePos[i];
                    int st = g_RouteNodeState[i];
                    if (st == 0) {                         /* not reached: the blank node */
                        sprite(1, 0x80, pos[0] + 9, pos[1] + 4, g_MapSheet.u + ROUTE_ICONS[0x38],
                               g_MapSheet.v + ROUTE_ICONS[0x39], g_MapSheet.clut + 0x40, ROUTE_ICONS[0x3A],
                               ROUTE_ICONS[0x3B], g_MapSheet.tpage | 0x20, 0);
                        continue;
                    }
                    icon = g_RouteTable[g_RouteIndex][i];
                    if (st >= 2)
                        icon = 12;                         /* cleared */
                    rgb = 0x80;
                    if (g_RouteCurrent == i && (g_FrameCounter / 15 & 1))
                        rgb = 0x60;                        /* the current node blinks */
                    k = icon * 4;
                    sprite(1, rgb, pos[0], pos[1], g_MapSheet.u + ROUTE_ICONS[k], g_MapSheet.v + ROUTE_ICONS[k + 1],
                           g_MapSheet.clut, ROUTE_ICONS[k + 2], ROUTE_ICONS[k + 3], g_MapSheet.tpage | 0x20, 0);
                }
                for (i = 0, k = 0; k < g_StagesCleared; k++, i++) {   /* the cleared-stage marks */
                    int mark = 17, at = i;
                    if (i == 4) {
                        if (g_RouteBranch[1] != 0) {
                            i = 8;
                            mark = 15;
                            at = 14;
                        }
                    } else if (i < 5) {
                        if (i == 2 && g_RouteBranch[0] != 0) {
                            i = 6;
                            mark = 15;
                            at = 13;
                        }
                    } else if (i == 8) {
                        if (g_RouteBranch[1] >= 2) {
                            i = 10;
                            mark = 15;
                            at = 15;
                        }
                    } else if (i == 13) {
                        mark = 18;
                        at = 16;
                    }
                    sprite(1, 0x80, g_ClearedPos[at][0], g_ClearedPos[at][1], g_MapSheet.u + ROUTE_ICONS[mark * 4],
                           g_MapSheet.v + ROUTE_ICONS[mark * 4 + 1], g_MapSheet.clut + 0x80, ROUTE_ICONS[mark * 4 + 2],
                           ROUTE_ICONS[mark * 4 + 3], g_MapSheet.tpage | 0x20, 0);
                }
                Font_DrawText(0x80, 0x80, 0x80, 0x130, 0x10, 7, 0, 1, g_StageWord);
                Font_DrawText(0x80, 0x80, 0x80, 0x188, 0x10, 7, 0, 1, g_StageNumber[g_StagesCleared]);
            }
            r = Font_TextWidth((const void *)g_MessageGroups[g_TextSetIndex][1], 1);
            Font_DrawText(0x80, 0x80, 0x80, (s16)(0x1BC - r), 0xD3, 7, 0, 1,
                          (const void *)g_MessageGroups[g_TextSetIndex][1]);
            Tile_AddRect(g_TileA, g_TileB, &g_OrderingTable[0xFFF]);
            Tile_AddRect(g_TileC, g_TileD, &g_OrderingTable[0xFFE]);
        }
        Sound_UpdateVoiceSlots();
        if ((u32)((u16)g_GameType - 3) < 3) {         /* no name calls: done when the P2 package is in */
            if (g_SceneLoadState == 10) {
                g_SceneLoadState = 11;
                g_NameCallState = 4;
            }
        } else {
            switch (g_NameCallState) {
            case 0:
                g_SfxSide = 0;
                g_NameCallSlot = Sfx_Play(g_LoadNameVoice[g_PackedPlayer[0] & 0x1F][0], -1, -1, -1);
                g_NameCallState = 1;
                break;
            case 1:
                if ((u16)g_SfxSlots[g_NameCallSlot][0] == 0xFFFF) {
                    g_NameCallSlot = Sfx_Play(0x3130, -1, -1, -1);     /* "VERSUS" */
                    g_NameCallState = 2;
                }
                break;
            case 2:
                if ((u16)g_SfxSlots[g_NameCallSlot][0] == 0xFFFF) {
                    g_NameCallSlot = Sfx_Play(g_LoadNameVoice[g_PackedPlayer[1] & 0x1F][1], -1, -1, -1);
                    g_NameCallState = 3;
                }
                break;
            case 3:
                if ((u16)g_SfxSlots[g_NameCallSlot][0] == 0xFFFF && g_SceneLoadState == 10) {
                    Sound_CloseBanksFrom(g_SceneBankBase);
                    g_SceneLoadState = 11;
                    g_NameCallState = 4;
                }
                break;
            }
        }
    }
    g_SceneFrames += g_FrameStep;
    return 1;
}
