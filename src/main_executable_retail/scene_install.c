/*
 * scene_install.c -- what Scene_LoadStep does with a finished read: the installers and builders of a scene
 * (Main Executable 80032508..80033187; P1's overlay installer 8003235C is in campaign_new_run.c).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/scene_install.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * A dancer comes from two archive rows. The first (CharOverlayRows 80056778) holds, in this order, the pictures the
 * side's own table names (P1: one, the campaign map sheet; P2: none), the DBI_ overlay, the dancer's pictures (as many
 * as CharTexSlots[side][id] names, uploaded to fixed positions, so the positions inside the TIMs are not used) and two
 * sound groups. The second (CharModelRows 80056850) is the model package: it stays where it was read, and the dancer's
 * actor is built right behind it.
 *
 * Memory (addresses set by Match_Prepare and the VERSUS / Practice loaders): P1 package 800DDF98, P2 package 80155234,
 * each window 0x7729C bytes; the last bytes of P2's window hold P2's first sound group until Scene_BuildP2 opens it.
 */
typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;

typedef struct { u32 w[8]; } MATRIX32;                  /* a PsyQ MATRIX */

typedef struct {
    u8 active, unk_01[3];
    u8 id, unk_05[2];
    u8 cpu;                 /* +7: played by the CPU */
    u8 unk_08[0x1554];
    MATRIX32 light;         /* +155C */
    MATRIX32 color;         /* +157C */
    u8 r, g, b;             /* +159C */
    u8 unk_159F[0x189];
} Actor;                    /* 0x1728 */

typedef struct {
    u8 kind, unk_01[0x5B];
    MATRIX32 light;         /* +5C */
    MATRIX32 color;         /* +7C */
    u8 r, g, b;             /* +9C */
} StageObject;

typedef struct {
    s8 *name;               /* "" ends a table */
    u16 unk_04;
    s16 clut_x, clut_y, x, y;
    u8 unk_0E[0x22];
} TimSprite;                /* 0x30 */
typedef struct { s16 clut_x, clut_y, x, y; } TimPos;

#define ID_NONE 0xFF

#define COPY_MATRIX(to, m) \
    (to)->w[0] = (m).w[0]; (to)->w[1] = (m).w[1]; (to)->w[2] = (m).w[2]; (to)->w[3] = (m).w[3]; \
    (to)->w[4] = (m).w[4]; (to)->w[5] = (m).w[5]; (to)->w[6] = (m).w[6]; (to)->w[7] = (m).w[7]
/* the starting light of an actor or the stage: its colour and both matrices */
#define SET_LIGHT(type, obj, level, m) \
    obj->r = obj->g = obj->b = level; \
    { type *o_ = obj; COPY_MATRIX(&o_->color, m); } \
    { type *o_ = obj; COPY_MATRIX(&o_->light, g_UnitMatrix); }
#define PLACE(s, p) \
    (s).clut_x = (p).clut_x; (s).clut_y = (p).clut_y; (s).x = (p).x; (s).y = (p).y

int  TimTable_DecompressUpload(void *table, u8 *archive, int start);   /* 800302CC Confirmed (tim_table_load.c) */
u32  Archive_GetChild(u8 *archive, int index, u8 **child);             /* 8001F8CC Confirmed: returns the size */
void Overlay_Install(u8 *dbi, u32 dest);                /* 8001F7E0 Confirmed */
int  Sound_OpenBankGroup(u8 *group, int n);             /* 8002CDF4 Likely: returns the bank it opened */
void *Memcpy_Fast(void *dst, const void *src, u32 n);   /* 8001F038 Confirmed */
u32  Actor_LoadModelPackage(u32 packed, int side, u32 mem, Actor **slots, void *package, int child);   /* 80030A4C Confirmed */
void Actor_ClearEffect(Actor *actor);                      /* 80019D18 Speculative name */
int  Stage_BuildModel(int stage, u8 *arena, StageObject **object, u8 *archive, int child);   /* 80031740 Likely (stage_build_model.c) */
int  Match_ClearStageWork(u8 *mem);                     /* 80031DE0 Speculative name: returns the bytes used */
int  rand(void);                                        /* 8004B5DC BIOS */

extern TimSprite g_TimsP2Shared[];       /* 8005629C TimSprite table of P2's extra pictures: empty in retail */
extern TimSprite g_TimsOneSided[];       /* 800561DC TimSprite table of a one-sided scene's shared row */
extern TimPos g_TimPosP1[];           /* 8005653C {clut x, clut y, pixel x, pixel y} per P1 picture */
extern TimPos g_TimPosP2[];           /* 8005655C the same for P2 */
extern MATRIX32 g_ActorColor;   /* 8005657C */
extern MATRIX32 g_StageColor;   /* 8005659C */
extern MATRIX32 g_UnitMatrix;   /* 800565BC */
extern TimSprite *g_CharTexSlots[2][19];   /* 800548CC Confirmed [side][id] */
extern void *g_StageTims[];           /* 80055F64 TimSprite table per stage */
extern u32 g_CharOverlayP2;           /* 80010E58 = 801D3B64 */
extern u32 g_StageOverlay;            /* 80010E5C = 801DB1B8 */
extern u8  g_PackedPlayer1;           /* 8008A318: character + (costume << 5), 0xFF none */
extern u8  g_PackedPlayer2;           /* 8008A319 */
extern u8  g_SceneStage;              /* 8008A308 */
extern s16 g_GameType;                /* 8005E6A4 */
extern s8  g_ActiveSide;              /* 8005FBB8 */
extern u32 g_UnknownE6B4;             /* 8005E6B4 */
extern u8 *g_SceneP1Package;          /* 8008A310 */
extern u8 *g_SceneP2Package;          /* 8008A314 */
extern u8 *g_StageArena;              /* 8008A304 */
extern u8 *g_ArenaEnd;                /* 8008A2CC */
extern StageObject *g_StageObject;             /* 8008A2C8 */
extern u8 *g_NameSound[2];            /* 8008A2F0: each side's second sound group, one behind the other in the arena */
extern u8 *g_VoiceSoundP2;            /* 8008A2F8: P2's first sound group, at the end of P2's package window */
extern u8  g_NameCallState;           /* 8008A2FC */
extern u8  g_SceneBankBase;           /* 8008A2FD */
extern Actor *g_DancerObjects[2][2];   /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern u32 g_DancerEnd[2];            /* 80060E40: first free byte behind each side's dancer */

#define PACKAGE_WINDOW 0x7729C

/* ==== 80032508 Scene_InstallP2Overlay (Confirmed) =================================================================
 * P2's first row: overlay to 801D3B64, pictures to P2's VRAM positions, the first sound group parked at the end of
 * P2's package window (the SPU banks are opened later, in Scene_BuildP2), the second behind P1's in the arena.
 * The ending's host (id 0x12) keeps the TIMs' own positions from the fourth picture on. */
void Scene_InstallP2Overlay(u8 *archive)
{
    u8 *child;
    TimSprite *tims;
    TimPos *pos;
    int next;
    u32 i;
    u32 size;

    next = TimTable_DecompressUpload(g_TimsP2Shared, archive, 0);
    Archive_GetChild(archive, next, &child);
    Overlay_Install(child, g_CharOverlayP2);
    next++;
    tims = g_CharTexSlots[1][g_PackedPlayer2 & 0x1F];
    for (i = 0; *tims[i].name != 0; i++) {
        if (i >= 3 && g_PackedPlayer2 == 0x12) {
            tims[i].clut_x = -1;
            tims[i].clut_y = -1;
            tims[i].x = -1;
            tims[i].y = -1;
        } else {
            pos = &g_TimPosP2[i];
            PLACE(tims[i], *pos);
        }
    }
    next = TimTable_DecompressUpload(tims, archive, next);
    size = (Archive_GetChild(archive, next++, &child) + 3) & ~3;
    g_VoiceSoundP2 = g_SceneP2Package + PACKAGE_WINDOW - size;
    Memcpy_Fast(g_VoiceSoundP2, child, size);
    if (g_PackedPlayer1 != ID_NONE && g_PackedPlayer2 != ID_NONE) {
        size = Archive_GetChild(archive, next, &child);
        Memcpy_Fast(g_NameSound[1], child, size);
    }
}

/* ==== 800326F8 Stage_Install (Confirmed) ==========================================================================
 * The stage row: overlay to 801DB1B8, sound groups (group 0 always except on stage 6, then one of the others at
 * random), the two dancers' name calls (outside game types 3..5), pictures, and the stage object at the arena base. */
void Stage_Install(u8 *archive)
{
    u8 *child;
    u32 groups;
    int first, next, bit;

    Archive_GetChild(archive, 0, &child);
    Overlay_Install(child, g_StageOverlay);
    Archive_GetChild(archive, 1, &child);
    first = 0;
    groups = *(u32 *)(child + 4) / 3;
    bit = 1 << g_SceneStage;
    if (bit & 0xFBF) {
        Sound_OpenBankGroup(child, 0);
        groups--;
        first = 1;
    }
    Sound_OpenBankGroup(child, first + rand() % groups);
    if (g_GameType != 3 && g_GameType != 4 && g_GameType != 5) {
        g_SceneBankBase = Sound_OpenBankGroup(g_NameSound[0], 0);
        if ((int)(*(u32 *)(g_NameSound[1] + 4) / 3) >= 2 && (g_PackedPlayer1 & 0x1F) == (g_PackedPlayer2 & 0x1F))
            Sound_OpenBankGroup(g_NameSound[1], 1);
        else
            Sound_OpenBankGroup(g_NameSound[1], 0);
        g_NameCallState = 0;
    }
    next = TimTable_DecompressUpload(g_StageTims[g_SceneStage], archive, 2);
    g_ArenaEnd = g_StageArena + Stage_BuildModel(g_SceneStage, g_StageArena, &g_StageObject, archive, next);
    SET_LIGHT(StageObject, g_StageObject, 0x80, g_StageColor);
}

/* ==== 800329B4 Scene_AllocStageWork (Likely) ======================================================================
 * Marks who is played by the CPU (actor +7: both in the attract demo, the side the player is not on in the
 * campaign, practice and dance view, P2 in the ending, nobody in VERSUS) and takes the stage's work memory. */
void Scene_AllocStageWork(void)
{
    int cpu1, cpu2;

    g_UnknownE6B4 = 1;
    if (g_PackedPlayer1 != 0xFF && g_PackedPlayer2 != 0xFF) {
        cpu1 = 0;
        cpu2 = 0;
        switch (g_GameType) {
        case 0:
            cpu1 = 1;
            cpu2 = 1;
            break;
        case 1: case 3: case 4:
            if (g_ActiveSide == 0)
                cpu2 = 1;
            else
                cpu1 = 1;
            break;
        case 5:
            cpu2 = 1;
            break;
        }
        g_DancerObjects[0][0]->cpu = cpu1;
        if (g_DancerObjects[0][1])
            g_DancerObjects[0][1]->cpu = cpu1;
        g_DancerObjects[1][0]->cpu = cpu2;
        if (g_DancerObjects[1][1])
            g_DancerObjects[1][1]->cpu = cpu2;
    }
    g_ArenaEnd += Match_ClearStageWork(g_ArenaEnd);
}

/* ==== 80032AC0 Scene_BuildP1 (Confirmed) ==========================================================================
 * Builds P1's dancer behind its model package (`size` = the row's size) and gives the actor and its companion their
 * starting light. The actor memory grows with the model (nodes and GPU packets), inside the same window. */
void Scene_BuildP1(u8 *package, u32 size)
{
    u32 mem;

    mem = (u32)g_SceneP1Package + size;
    mem = (mem + 3) & ~3;
    g_DancerEnd[0] = mem + Actor_LoadModelPackage(g_PackedPlayer1, 0, mem, g_DancerObjects[0], package, 0);
    SET_LIGHT(Actor, g_DancerObjects[0][0], 0xC0, g_ActorColor);
    Actor_ClearEffect(g_DancerObjects[0][0]);
    if (g_DancerObjects[0][1]) {
        SET_LIGHT(Actor, g_DancerObjects[0][1], 0xC0, g_ActorColor);
        Actor_ClearEffect(g_DancerObjects[0][1]);
    }
}

/* ==== 80032D34 Scene_BuildP2 (Confirmed) ==========================================================================
 * The same for P2, after opening the sound group Scene_InstallP2Overlay parked at the end of the window. */
void Scene_BuildP2(u8 *package, u32 size)
{
    u32 mem;

    Sound_OpenBankGroup(g_VoiceSoundP2, 0);
    mem = (u32)g_SceneP2Package + size;
    mem = (mem + 3) & ~3;
    g_DancerEnd[1] = mem + Actor_LoadModelPackage(g_PackedPlayer2, 1, mem, g_DancerObjects[1], package, 0);
    SET_LIGHT(Actor, g_DancerObjects[1][0], 0xC0, g_ActorColor);
    Actor_ClearEffect(g_DancerObjects[1][0]);
    if (g_DancerObjects[1][1]) {
        SET_LIGHT(Actor, g_DancerObjects[1][1], 0xC0, g_ActorColor);
        Actor_ClearEffect(g_DancerObjects[1][1]);
    }
}

/* ==== 80032FBC Scene_InstallShared (Confirmed) ====================================================================
 * The shared row of a scene with one dancer: practice (game type 3) opens its sound group, any other scene uploads its
 * pictures to the missing side's VRAM positions. */
void Scene_InstallShared(u8 *archive)
{
    u8 *child;
    TimPos *pos;
    TimSprite *p;
    int i;

    if (g_GameType == 3) {
        Archive_GetChild(archive, 0, &child);
        Sound_OpenBankGroup(child, 0);
    } else {
        for (i = 0, p = g_TimsOneSided; *p->name != 0; i++, p++) {
            if (g_PackedPlayer1 == ID_NONE)
                pos = &g_TimPosP1[i];
            else
                pos = &g_TimPosP2[i];
            PLACE(*p, *pos);
        }
        TimTable_DecompressUpload(g_TimsOneSided, archive, 0);
    }
}

/* ==== 800330B4 Scene_ClearMissingSide (Confirmed) =================================================================
 * An empty actor (0x1728 bytes, id 0xFF, inactive) at the start of the missing side's window; nobody is a CPU. */
void Scene_ClearMissingSide(void)
{
    Actor *a;

    if (g_PackedPlayer1 == ID_NONE) {
        g_DancerObjects[0][0] = (Actor *)g_SceneP1Package;
        g_DancerObjects[0][0]->id = ID_NONE;
        a = g_DancerObjects[0][0];
        g_DancerObjects[0][1] = 0;
        g_DancerEnd[0] = (u32)g_SceneP1Package + sizeof(Actor);
    } else {
        g_DancerObjects[1][0] = (Actor *)g_SceneP2Package;
        g_DancerObjects[1][0]->id = ID_NONE;
        a = g_DancerObjects[1][0];
        g_DancerObjects[1][1] = 0;
        g_DancerEnd[1] = (u32)g_SceneP2Package + sizeof(Actor);
    }
    a->active = 0;
    a->id = ID_NONE;
    g_DancerObjects[0][0]->cpu = 0;
    if (g_DancerObjects[0][1])
        g_DancerObjects[0][1]->cpu = 0;
    g_DancerObjects[1][0]->cpu = 0;
    if (g_DancerObjects[1][1])
        g_DancerObjects[1][1]->cpu = 0;
}
