/*
 * dance_view_retail.c -- RETAIL RECONSTRUCTION (USA, BUST2.BIN row 6 "Dance View" overlay, loaded at 8008F6C0).
 * Read from the untouched USA bytes (extracted/USA/BUST2.BIN row 6, body after
 * the 12-byte DBI_ header). This file reconstructs the two scene setup routines.
 * See decomp/dance_view/coverage.md for the verification scope.
 *
 * The overlay (12,028 bytes of body, 8008F6C0..800925BC):
 *   8008F6C0..8008F987  motion names FINISH1..FEVER5 and the viewer menu labels (NEUTRAL ROUTE RANDOM SPEED CAMERA MOVE
 *                       DISPLAY ZOOM OUT ZOOM IN BACK)
 *   8008F988, 8008FA08  helpers
 *   8008FAC4            DanceView_UpdateScene (menu, clip requests, camera, zoom, draw; not reconstructed here)
 *   80091C30            DanceView_Init   (below; state 24's init 800354EC calls it)
 *   80091D5C            DanceView_Start  (below; state 25's update 80034FC8 calls it once the scene has loaded)
 *   8009216C..          data: motion-name pointers, menu clip numbers 800922C8 and lengths in beats 80092320, zoom limits
 *                       80092458 / 80092470 (per stage kind), ROUTE clip lists 80092488.. with pointers 8009258C
 * BSS used by these two: 800925C0 (ROUTE list, 8 bytes an entry), 800927C0..8009281F.
 *
 * Interfaces (Main Executable): g_ActiveSide 8005FBB8, g_PlayerCharacter 8005FB90 (word per side), g_PlayerCostume
 * 8005FB58, g_PackedPlayer 8008A318 (costume << 5 | id; FF = no dancer), g_StageObject 8008A2C8 (points at the scene's
 * stage object 8008A308: byte 0 = stage kind), Scene_LoadStep 80033324, Actor_BindData 80029088, Xa_Prepare 80035BE0,
 * Xa_Play 80035760, 80035AA8 (Unknown, 1 here and 0 at the top of UpdateScene).
 */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

#define RAM(t, a) (*(volatile t *)(a))

extern void Unknown_8001DFAC(void *a, void *b);
extern void Scene_LoadStep(int step);
extern void Unknown_80013E50(void);
extern void Actor_BindData(void *actor, u32 data);
extern void Xa_Prepare(int track);
extern int  Xa_Play(int track, int flag);
extern void Unknown_80035AA8(int on);

#define g_ActiveSide        RAM(s8, 0x8005FBB8)
#define g_PlayerCharacter   ((volatile s32 *)0x8005FB90)
#define g_PlayerCostume     ((volatile u8 *)0x8005FB58)
#define g_PackedPlayer      ((volatile u8 *)0x8008A318)
#define g_SceneStageKind    RAM(u8, 0x8008A308)
#define g_StageObject       (*(u8 *volatile *)0x8008A2C8)
#define g_AddedStageHost    ((const u8 *)0x80052E14)   /* [kind - 12] */

/* Viewer state (overlay BSS) */
#define DV_RouteCount       RAM(s32, 0x800927C0)
#define DV_FramesPerBeat    RAM(u16, 0x800927EE)      /* SPEED: the clip's ticks per beat, 4..60 */
typedef struct { u32 clip_data; u16 zero; u8 clip; u8 pad; } RouteEntry;
#define DV_Route            ((RouteEntry *)0x800925C0)
#define DV_RouteLists       ((s8 *const *)0x8009258C) /* per stage kind, positive clip numbers then <= 0 */

/* 80091C30 */
void DanceView_Init(void)
{
    int side = g_ActiveSide, id;

    Unknown_8001DFAC((void *)0x800D13E8, (void *)0x800D13F8);
    id = g_PlayerCharacter[side];
    if (g_PlayerCostume[side] == 1)
        id += 0x20;
    g_PackedPlayer[side] = id;               /* the viewed dancer on its own side ... */
    g_PackedPlayer[side ^ 1] = 0xFF;         /* ... and no opponent */
    g_SceneStageKind = (u8)g_PlayerCharacter[side];   /* the dancer's own stage */
    if (g_SceneStageKind >= 12)
        g_SceneStageKind = g_AddedStageHost[g_SceneStageKind - 12];
    RAM(u32, 0x8008A310) = 0x800D13F8;
    RAM(u32, 0x8008A314) = 0x80148694;
    RAM(u32, 0x8008A304) = 0x80092820;
    Scene_LoadStep(0);
}

/* 80091D5C */
void DanceView_Start(void)
{
    const u8 *stage;
    int i, n, track;

    RAM(u32, 0x8006EE78) = 0;
    Unknown_80013E50();
    for (i = 1; i >= 0; i--) {
        RAM(s16, 0x8005FC18 + i * 0x32) = -1;
        RAM(u32, 0x8005FBE8 + i * 4) = 0;
    }
    RAM(u32, 0x80092800) = 0;
    RAM(u8, 0x8005FB89) = 0;  RAM(s16, 0x8005F7C0) = 0; RAM(s16, 0x8005FBDA) = 0; RAM(u8, 0x8005FC0D) = 0;
    RAM(u8, 0x8005FB4A) = 0;  RAM(s16, 0x8005FBCC) = 1; RAM(u8, 0x8005FBF6) = 0;  RAM(u8, 0x8005FBC8) = 0;
    RAM(u8, 0x8005FBC9) = 0;  RAM(u8, 0x8005FC02) = 0;  RAM(u8, 0x8005FC06) = 0;  RAM(u8, 0x8005FB53) = 0;
    RAM(u8, 0x8005FBCA) = 0;  RAM(u8, 0x8005FC81) = 0;

    /* both sides' two actors (controllers 80060CC8 + 0x4C * k) take their data words 80060E30[0..3] */
    Actor_BindData((void *)0x80060CC8, RAM(u32, 0x80060E30));
    Actor_BindData((void *)(0x80060CC8 + 0x98), RAM(u32, 0x80060E38));
    Actor_BindData((void *)(0x80060CC8 + 0x4C), RAM(u32, 0x80060E34));
    Actor_BindData((void *)(0x80060CC8 + 0xE4), RAM(u32, 0x80060E3C));

    RAM(u8, 0x800927C4) = 1; RAM(u8, 0x800927C5) = 0; RAM(u8, 0x800927F8) = 1; RAM(s16, 0x800927C6) = 0;
    stage = g_StageObject;
    RAM(s16, 0x800927C8) = stage[0] == 3 ? -0x100 : 0;       /* Likely camera height: stage kind 3 differs */
    RAM(s16, 0x800927CA) = stage[0] == 11 ? 4000 : 2000;     /* Likely zoom start, clamped by 80092458 / 80092470 */
    for (i = 0; i < 15; i++)
        RAM(s16, 0x800927D0 + 2 * i) = -1;
    RAM(u32, 0x800927F0) = 0;
    RAM(u32, 0x800927F4) = 0;
    DV_FramesPerBeat = 30;                                    /* 120 BPM at 60 ticks a second, whatever the song */

    /* ROUTE: the stage kind's clip list, each clip with its data word from the stage object's table (+0xA4) */
    for (n = 0; DV_RouteLists[stage[0]][n] > 0; n++) {
        int clip = DV_RouteLists[stage[0]][n];
        DV_Route[n].clip_data = (*(u32 **)(stage + 0xA4))[clip];
        DV_Route[n].zero = 0;
        DV_Route[n].clip = (u8)clip;
    }
    DV_RouteCount = n;
    RAM(s16, 0x800927FA) = 0;
    RAM(s16, 0x800927FC) = -1;
    RAM(u8, 0x800927F9) = 0;
    for (i = 0; i < 24; i++)
        RAM(u8, 0x80092808 + i) = 0;                          /* the menu's 12 byte pairs */

    track = stage[0];
    if (RAM(u8, 0x8005E6C0))
        track += 0x10;
    Xa_Prepare(track & 0xFF);
    Xa_Play(track, 1);
    Unknown_80035AA8(1);
}
