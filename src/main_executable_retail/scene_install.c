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

#define B(a, o) (*(u8 *)((u8 *)(a) + (o)))
/* a MATRIX copied word by word (retail reloads the actor pointer once per matrix, not per word) */
#define COPY_MATRIX(a, o, m) do { \
    u32 *d_ = (u32 *)((u8 *)(a) + (o)); \
    d_[0] = (m).w[0]; d_[1] = (m).w[1]; d_[2] = (m).w[2]; d_[3] = (m).w[3]; \
    d_[4] = (m).w[4]; d_[5] = (m).w[5]; d_[6] = (m).w[6]; d_[7] = (m).w[7]; \
} while (0)
#define LIGHT(a, o, v) (B(a, o) = B(a, (o) + 1) = B(a, (o) + 2) = (v))

int  TimTable_DecompressUpload(void *table, u8 *archive, int start);   /* 800302CC Confirmed (tim_table_load.c) */
u32  Archive_GetChild(u8 *archive, int index, u8 **child);             /* 8001F8CC Confirmed: returns the size */
void Overlay_Install(u8 *dbi, u32 dest);                /* 8001F7E0 Confirmed */
int  Sound_OpenBankGroup(u8 *group, int n);             /* 8002CDF4 Likely: returns the bank it opened */
void *Memcpy_Fast(void *dst, const void *src, u32 n);   /* 8001F038 Confirmed */
u32  Actor_LoadModelPackage(u32 packed, int side, u32 mem, u8 **slots, void *package, int child);   /* 80030A4C Confirmed */
void Actor_ResetMotion(u8 *actor);                      /* 80019D18 Speculative name */
int  Stage_BuildModel(int stage, u8 *arena, u8 **object, u8 *archive, int child);   /* 80031740 Likely (stage_build_model.c) */
int  Match_ClearStageWork(u8 *mem);                     /* 80031DE0 Speculative name: returns the bytes used */
int  rand(void);                                        /* 8004B5DC BIOS */

extern u8  g_TimsP2Shared[];          /* 8005629C TimSprite table of P2's extra pictures: empty in retail */
extern u8  g_TimsOneSided[];          /* 800561DC TimSprite table of a one-sided scene's shared row */
extern u16 g_TimPosP1[][4];           /* 8005653C {clut x, clut y, pixel x, pixel y} per P1 picture */
extern u16 g_TimPosP2[][4];           /* 8005655C the same for P2 */
extern MATRIX32 g_ActorColor;   /* 8005657C */
extern MATRIX32 g_StageColor;   /* 8005659C */
extern MATRIX32 g_UnitMatrix;   /* 800565BC */
extern u8 *g_CharTexSlots[2][19];     /* 800548CC Confirmed [side][id] */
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
extern u8 *g_StageObject;             /* 8008A2C8 */
extern u8 *g_NameSoundP1;             /* 8008A2F0: P1's second sound group, copied to the arena base */
extern u8 *g_NameSoundP2;             /* 8008A2F4: P2's second sound group, behind it */
extern u8 *g_VoiceSoundP2;            /* 8008A2F8: P2's first sound group, at the end of P2's package window */
extern u8  g_NameCallState;           /* 8008A2FC */
extern u8  g_SceneBankBase;           /* 8008A2FD */
extern u8 *g_DancerObjects[2][2];     /* 80060E30 {P1, P1 companion, P2, P2 companion} */
extern u32 g_DancerEnd[2];            /* 80060E40: first free byte behind each side's dancer */

#define PACKAGE_WINDOW 0x7729C

/* ==== 80032508 Scene_InstallP2Overlay (Confirmed) =================================================================
 * P2's first row: overlay to 801D3B64, pictures to P2's VRAM positions, the first sound group parked at the end of
 * P2's package window (the SPU banks are opened later, in Scene_BuildP2), the second behind P1's in the arena.
 * The ending's host (id 0x12) keeps the TIMs' own positions from the fourth picture on. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 81 of 124 words, same size;
 * open: no exact form found yet. */
void Scene_InstallP2Overlay(u8 *archive)
{
    u8 *child, *tims, *p;
    u16 *pos;
    int next;
    u32 i, size;

    next = TimTable_DecompressUpload(g_TimsP2Shared, archive, 0);
    Archive_GetChild(archive, next, &child);
    Overlay_Install(child, g_CharOverlayP2);
    next++;
    tims = g_CharTexSlots[1][g_PackedPlayer2 & 0x1F];
    p = tims;
    for (i = 0; **(s8 **)p != 0; i++) {
        if (i >= 3 && g_PackedPlayer2 == 0x12) {
            *(u16 *)(p + 6) = 0xFFFF;
            *(u16 *)(p + 8) = 0xFFFF;
            *(u16 *)(p + 0xA) = 0xFFFF;
            *(u16 *)(p + 0xC) = 0xFFFF;
        } else {
            pos = g_TimPosP2[i];
            *(u16 *)(p + 6) = pos[0];
            *(u16 *)(p + 8) = pos[1];
            *(u16 *)(p + 0xA) = pos[2];
            *(u16 *)(p + 0xC) = pos[3];
        }
        p += 0x30;
    }
    next = TimTable_DecompressUpload(tims, archive, next);
    size = (Archive_GetChild(archive, next++, &child) + 3) & ~3u;
    g_VoiceSoundP2 = g_SceneP2Package + PACKAGE_WINDOW - size;
    Memcpy_Fast(g_VoiceSoundP2, child, size);
    if (g_PackedPlayer1 == 0xFF || g_PackedPlayer2 == 0xFF)
        return;
    size = Archive_GetChild(archive, next, &child);
    Memcpy_Fast(g_NameSoundP2, child, size);
}

/* ==== 800326F8 Stage_Install (Confirmed) ==========================================================================
 * The stage row: overlay to 801DB1B8, sound groups (group 0 always except on stage 6, then one of the others at
 * random), the two dancers' name calls (outside game types 3..5), pictures, and the stage object at the arena base. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 65 of 177 words, 8 bytes longer;
 * open: no exact form found yet. */
void Stage_Install(u8 *archive)
{
    u8 *child;
    u32 groups;
    int first, next;

    Archive_GetChild(archive, 0, &child);
    Overlay_Install(child, g_StageOverlay);
    Archive_GetChild(archive, 1, &child);
    first = 0;
    groups = *(u32 *)(child + 4) / 3;
    if ((1 << g_SceneStage) & 0xFBF) {
        Sound_OpenBankGroup(child, 0);
        first = 1;
        groups--;
    }
    Sound_OpenBankGroup(child, first + rand() % groups);
    if ((u16)(g_GameType - 3) > 2) {
        g_SceneBankBase = Sound_OpenBankGroup(g_NameSoundP1, 0);
        if (*(u32 *)(g_NameSoundP2 + 4) / 3 >= 2 && (g_PackedPlayer1 & 0x1F) == (g_PackedPlayer2 & 0x1F))
            Sound_OpenBankGroup(g_NameSoundP2, 1);
        else
            Sound_OpenBankGroup(g_NameSoundP2, 0);
        g_NameCallState = 0;
    }
    next = TimTable_DecompressUpload(g_StageTims[g_SceneStage], archive, 2);
    g_ArenaEnd = g_StageArena + Stage_BuildModel(g_SceneStage, g_StageArena, &g_StageObject, archive, next);
    LIGHT(g_StageObject, 0x9C, 0x80);
    COPY_MATRIX(g_StageObject, 0x7C, g_StageColor);
    COPY_MATRIX(g_StageObject, 0x5C, g_UnitMatrix);
}

/* ==== 800329B4 Scene_AllocStageWork (Likely) ======================================================================
 * Marks who is played by the CPU (actor +7: both in the attract demo, the side the player is not on in the
 * campaign, practice and dance view, P2 in the ending, nobody in VERSUS) and takes the stage's work memory. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 65 of 67 words, same size;
 * open: no exact form found yet. */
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
        B(g_DancerObjects[0][0], 7) = cpu1;
        if (g_DancerObjects[0][1])
            B(g_DancerObjects[0][1], 7) = cpu1;
        B(g_DancerObjects[1][0], 7) = cpu2;
        if (g_DancerObjects[1][1])
            B(g_DancerObjects[1][1], 7) = cpu2;
    }
    g_ArenaEnd += Match_ClearStageWork(g_ArenaEnd);
}

/* ==== 80032AC0 Scene_BuildP1 (Confirmed) ==========================================================================
 * Builds P1's dancer behind its model package (`size` = the row's size) and gives the actor and its companion their
 * starting light. The actor memory grows with the model (nodes and GPU packets), inside the same window. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 10 of 158 words, 4 bytes longer;
 * open: no exact form found yet. */
void Scene_BuildP1(u8 *package, u32 size)
{
    u32 mem = ((u32)g_SceneP1Package + size + 3) & ~3u;

    g_DancerEnd[0] = mem + Actor_LoadModelPackage(g_PackedPlayer1, 0, mem, g_DancerObjects[0], package, 0);
    LIGHT(g_DancerObjects[0][0], 0x159C, 0xC0);
    COPY_MATRIX(g_DancerObjects[0][0], 0x157C, g_ActorColor);
    COPY_MATRIX(g_DancerObjects[0][0], 0x155C, g_UnitMatrix);
    Actor_ResetMotion(g_DancerObjects[0][0]);
    if (g_DancerObjects[0][1]) {
        LIGHT(g_DancerObjects[0][1], 0x159C, 0xC0);
        COPY_MATRIX(g_DancerObjects[0][1], 0x157C, g_ActorColor);
        COPY_MATRIX(g_DancerObjects[0][1], 0x155C, g_UnitMatrix);
        Actor_ResetMotion(g_DancerObjects[0][1]);
    }
}

/* ==== 80032D34 Scene_BuildP2 (Confirmed) ==========================================================================
 * The same for P2, after opening the sound group Scene_InstallP2Overlay parked at the end of the window. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 18 of 163 words, 4 bytes longer;
 * open: no exact form found yet. */
void Scene_BuildP2(u8 *package, u32 size)
{
    u32 mem;

    Sound_OpenBankGroup(g_VoiceSoundP2, 0);
    mem = ((u32)g_SceneP2Package + size + 3) & ~3u;
    g_DancerEnd[1] = mem + Actor_LoadModelPackage(g_PackedPlayer2, 1, mem, g_DancerObjects[1], package, 0);
    LIGHT(g_DancerObjects[1][0], 0x159C, 0xC0);
    COPY_MATRIX(g_DancerObjects[1][0], 0x157C, g_ActorColor);
    COPY_MATRIX(g_DancerObjects[1][0], 0x155C, g_UnitMatrix);
    Actor_ResetMotion(g_DancerObjects[1][0]);
    if (g_DancerObjects[1][1]) {
        LIGHT(g_DancerObjects[1][1], 0x159C, 0xC0);
        COPY_MATRIX(g_DancerObjects[1][1], 0x157C, g_ActorColor);
        COPY_MATRIX(g_DancerObjects[1][1], 0x155C, g_UnitMatrix);
        Actor_ResetMotion(g_DancerObjects[1][1]);
    }
}

/* ==== 80032FBC Scene_InstallShared (Confirmed) ====================================================================
 * The shared row of a scene with one dancer: practice (game type 3) opens its sound group, any other scene uploads its
 * pictures to the missing side's VRAM positions. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 62 words, 4 bytes shorter;
 * open: no exact form found yet. */
void Scene_InstallShared(u8 *archive)
{
    u8 *child, *p;
    int i, packed1;

    packed1 = g_PackedPlayer1;
    if (g_GameType == 3) {
        Archive_GetChild(archive, 0, &child);
        Sound_OpenBankGroup(child, 0);
        return;
    }
    p = g_TimsOneSided;
    for (i = 0; **(s8 **)p != 0; i++) {
        u16 *pos = packed1 == 0xFF ? g_TimPosP1[0] : g_TimPosP2[0];

        pos += i * 4;
        *(u16 *)(p + 6) = pos[0];
        *(u16 *)(p + 8) = pos[1];
        *(u16 *)(p + 0xA) = pos[2];
        *(u16 *)(p + 0xC) = pos[3];
        p += 0x30;
    }
    TimTable_DecompressUpload(g_TimsOneSided, archive, 0);
}

/* ==== 800330B4 Scene_ClearMissingSide (Confirmed) =================================================================
 * An empty actor (0x1728 bytes, id 0xFF, inactive) at the start of the missing side's window; nobody is a CPU. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 33 of 53 words, same size;
 * open: no exact form found yet. */
void Scene_ClearMissingSide(void)
{
    u8 *a;

    if (g_PackedPlayer1 == 0xFF) {
        g_DancerObjects[0][0] = a = g_SceneP1Package;
        B(a, 4) = 0xFF;
        g_DancerObjects[0][1] = 0;
        g_DancerEnd[0] = (u32)g_SceneP1Package + 0x1728;
        a = g_DancerObjects[0][0];
    } else {
        a = g_SceneP2Package;
        g_DancerObjects[1][0] = a;
        B(a, 4) = 0xFF;
        g_DancerObjects[1][1] = 0;
        g_DancerEnd[1] = (u32)g_SceneP2Package + 0x1728;
        a = g_DancerObjects[1][0];
    }
    B(a, 0) = 0;
    B(a, 4) = 0xFF;
    B(g_DancerObjects[0][0], 7) = 0;
    if (g_DancerObjects[0][1])
        B(g_DancerObjects[0][1], 7) = 0;
    B(g_DancerObjects[1][0], 7) = 0;
    if (g_DancerObjects[1][1])
        B(g_DancerObjects[1][1], 7) = 0;
}
