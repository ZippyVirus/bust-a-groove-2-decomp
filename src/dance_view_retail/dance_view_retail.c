/*
 * dance_view_retail.c -- RETAIL RECONSTRUCTION (USA, BUST2.BIN row 6 "Dance View" overlay, loaded at 8008F6C0).
 * Read from the untouched USA bytes (extracted/USA/BUST2.BIN row 6, body after
 * the 12-byte DBI_ header). This file reconstructs the two scene setup routines.
 * See decomp/dance_view/coverage.md for the verification scope.
 *
 * The overlay (12,028 bytes of body, 8008F6C0..800925BC):
 *   8008F6C0..8008F987  motion names FINISH1..FEVER5 and the viewer menu labels (NEUTRAL ROUTE RANDOM SPEED CAMERA MOVE
 *                       DISPLAY ZOOM OUT ZOOM IN BACK)
 *   8008F988, 8008FA08  DanceView_ClipAvailable, DanceView_AimCamera (below)
 *   8008FAC4            DanceView_UpdateScene (menu, clip requests, camera, zoom, draw; only its free camera is below)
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

/* ---- Dance View's free camera (USA row 6), 2026-12-24, notes/dance_view_camera_20261224 (BAG2CE repository) ------
 *
 * MOVE CAMERA orbits the dancer. The state is three s16: yaw (800927C6), pitch (800927C8) and distance (800927CA),
 * 4096 units a turn. Every frame DanceView_UpdateScene (8008FAC4) does this, in this order:
 *   1. Exe_FrameUpdateA / Exe_FrameUpdateB draw the frame with the camera pose left by the frame before.
 *   2. DanceView_FreeCameraPad turns the pad into new yaw, pitch and distance.
 *   3. DanceView_FreeCameraPlace writes the look-at point (8005E4A8) and the eye (8005E538) for the next frame, and
 *      DanceView_AimCamera turns the line between them into the view angles (8005E530).
 * So nothing may write that pose between step 3 and the next frame's drawing.
 *
 * DanceView_ClipAvailable and DanceView_AimCamera are whole retail functions. The other two are blocks inside
 * DanceView_UpdateScene, given here as functions; the rest of that function (menu, clips, text) is not here.
 */
typedef struct { s32 vx, vy, vz, pad; } DvVector;
typedef struct { s16 vx, vy, vz, pad; } DvSVector;
typedef struct { s16 m[3][3]; s32 t[3]; } DvMatrix;
typedef struct { u16 held, pressed, unknown4, unknown6; } DvPad;      /* 8005FD60, one per side */

extern s32  SquareRoot0(s32 value);                                    /* 800452DC */
extern s32  ratan2(s32 y, s32 x);                                      /* 8004765C */
extern void Camera_Reset(void);                                        /* 80014584 */
extern void Matrix_FromAngles(DvSVector *angles, DvMatrix *out);       /* 8001EEF8 */
extern void ApplyMatrixSV(DvMatrix *m, DvSVector *in, DvSVector *out); /* 80045D7C */

extern u8 g_EndPoseCount[];                                            /* 80052B48, by character */
extern u8 g_SoloClipCount[];                                           /* 80052B5C, Likely */
extern u8 g_FeverClipCount[];                                          /* 80052B70 */
extern DvVector g_CameraTarget;                                        /* 8005E4A8 */
extern DvSVector g_CameraAngles;                                       /* 8005E530 */
extern DvVector g_CameraPos;                                           /* 8005E538 */

#define g_Pad               ((volatile DvPad *)0x8005FD60)
#define g_FrameStep         RAM(s32, 0x8006EE8C)       /* 60 Hz ticks since the last frame */
#define g_PauseMenuOpen     RAM(u8, 0x8008A322)
#define g_DancerObjects     ((u8 *volatile *)0x80060E30)   /* [side * 2], [side * 2 + 1] a two-body dancer's second */
#define DV_CameraMode       RAM(u8, 0x800927C5)        /* 0 menu, 1 free camera */
#define DV_Yaw              RAM(s16, 0x800927C6)
#define DV_Pitch            RAM(s16, 0x800927C8)
#define DV_Distance         RAM(s16, 0x800927CA)
#define DV_Display          RAM(u8, 0x800927F8)
#define DV_CameraNo         RAM(s32, 0x80092800)       /* 0 the stage's own shot, n a ROUTE camera path, above RANDOM */
#define DV_ZoomMax          ((const s16 *)0x80092458)  /* by stage kind */
#define DV_ZoomMin          ((const s16 *)0x80092470)

/* 8008F988: does this character have the motion clip? Ending poses, solo and Fever clips vary in number.
 * NONMATCHING: 27 of 32 words with CC1PSX 2.95.2 -O2 -G0, same length; n and the clip index swap v0 and v1. */
int DanceView_ClipAvailable(int character, int clip)
{
    int available = 1;
    int n;

    if (clip == 0x39) {
        n = g_EndPoseCount[character];
        available = available < n;
    } else if (clip >= 0x4C && clip <= 0x4E) {
        if ((int)g_SoloClipCount[character] <= clip - 0x4B)
            available = 0;
    } else if (clip >= 0x53 && clip <= 0x56) {
        if ((int)g_FeverClipCount[character] <= clip - 0x52)
            available = 0;
    }
    return available;
}

/* 8008FA08: view angles from the eye to a point. Pitch from the height over the flat distance, yaw from the flat
 * direction, roll half a turn (the picture's y axis points down).
 * NONMATCHING: retail also stores a register nobody has set (v0) at sp+0x10, a local that is never read (8008FA50).
 * With that store imitated (volatile local = the length variable before it is set) 36 of 47 words match, same length;
 * the rest is register choice. It is left out here: it has no effect. */
void DanceView_AimCamera(DvVector *target)
{
    s32 dx = target->vx - g_CameraPos.vx;
    s32 dz = target->vz - g_CameraPos.vz;
    s32 dy = target->vy - g_CameraPos.vy;

    g_CameraAngles.vx = -ratan2(dy, SquareRoot0(dx * dx + dz * dz));
    g_CameraAngles.vy = -ratan2(dz, dx) + 0x400;
    g_CameraAngles.vz = 0x800;
}

/* 8009067C..80090947, a block of DanceView_UpdateScene: the pad in MOVE CAMERA. Opposite directions held together
 * cancel out. Speeds are per 60 Hz tick: 12 of 4096 yaw, 8 of 4096 pitch, 64 units of distance. */
void DanceView_FreeCameraPad(void)
{
    volatile DvPad *pad;
    int held, pressed, limit, kind;

    if (g_PauseMenuOpen)
        return;
    pad = &g_Pad[g_ActiveSide];
    held = pad->held;
    if ((held & 0xA000) == 0xA000)
        held &= ~0xA000;
    if ((held & 0x5000) == 0x5000)
        held &= ~0x5000;
    if ((held & 0xA) == 0xA)
        held &= ~0xA;
    pressed = pad->pressed;
    if (pressed & 0x20)                                 /* Circle: DISPLAY */
        DV_Display ^= 1;
    if (DV_Display && (pressed & 0x40)) {               /* Cross: BACK */
        if (DV_CameraNo == 0)
            Camera_Reset();
        DV_CameraMode = 0;
    }
    if (held & 0x8000)                                  /* Left, Right */
        DV_Yaw -= g_FrameStep * 12;
    if (held & 0x2000)
        DV_Yaw += g_FrameStep * 12;
    if (held & 0x4000) {                                /* Down: lower, to the stage kind's own floor limit */
        DV_Pitch += g_FrameStep * 8;
        kind = g_StageObject[0];
        limit = 0x380;
        if (kind == 0 || kind == 5 || kind == 9 || kind == 11)
            limit = 0;
        else if (kind == 3)
            limit = -0x100;
        if (DV_Pitch > limit)
            DV_Pitch = limit;
    }
    if (held & 0x1000) {                                /* Up */
        DV_Pitch -= g_FrameStep * 8;
        if (DV_Pitch < -0x380)
            DV_Pitch = -0x380;
    }
    if (held & 8) {                                     /* R1: ZOOM OUT */
        DV_Distance += g_FrameStep * 64;
        if (DV_Distance > DV_ZoomMax[g_StageObject[0]])
            DV_Distance = DV_ZoomMax[g_StageObject[0]];
    }
    if (held & 2) {                                     /* R2: ZOOM IN */
        DV_Distance -= g_FrameStep * 64;
        if (DV_Distance < DV_ZoomMin[g_StageObject[0]])
            DV_Distance = DV_ZoomMin[g_StageObject[0]];
    }
}

/* 80091A5C..80091BFF, the last block of DanceView_UpdateScene: the pose for the next frame. The look-at point is the
 * dancer's body (+1524 x, +1538 y, +152C z); characters 10 and 14 are two bodies, seen from the middle of the two;
 * 12, 14 and 16 are aimed off their own height. The eye is that point plus the distance turned by pitch and yaw. */
void DanceView_FreeCameraPlace(u8 *dancer)
{
    DvSVector v;
    DvMatrix m;
    int side;

    if (DV_CameraMode != 1)
        return;
    v.vx = DV_Pitch;
    v.vy = DV_Yaw;
    v.vz = 0;
    Matrix_FromAngles(&v, &m);
    v.vx = 0;
    v.vy = 0;
    v.vz = DV_Distance;
    ApplyMatrixSV(&m, &v, &v);

    g_CameraTarget.vx = *(s32 *)(dancer + 0x1524);
    if (dancer[4] == 10 || dancer[4] == 14) {
        side = g_ActiveSide;
        g_CameraTarget.vx = (*(s32 *)(g_DancerObjects[side * 2] + 0x1524)
                             + *(s32 *)(g_DancerObjects[side * 2 + 1] + 0x1524)) >> 1;
    }
    g_CameraTarget.vy = *(s32 *)(dancer + 0x1538);
    if (dancer[4] == 14)
        g_CameraTarget.vy = *(s32 *)(dancer + 0x1538) + 0x80;
    if (dancer[4] == 12)
        g_CameraTarget.vy = *(s32 *)(dancer + 0x1538) + 0x100;
    if (dancer[4] == 16)
        g_CameraTarget.vy = *(s32 *)(dancer + 0x1538) + 0x80;
    g_CameraTarget.vz = *(s32 *)(dancer + 0x152C);
    g_CameraPos.vx = g_CameraTarget.vx + v.vx;
    g_CameraPos.vy = g_CameraTarget.vy + v.vy;
    g_CameraPos.vz = g_CameraTarget.vz + v.vz;
    DanceView_AimCamera(&g_CameraTarget);
}