/* camera_state.h -- types, globals and entry points shared by the match camera's source files (camera_paths.c,
 * camera_motion.c, camera_events.c, camera_director.c). Every address is read from the USA executable; the names are
 * ours (confidence and evidence: decomp/main_executable/annotations.json). Coordinates are world units, rates are per
 * vsync ("tick"): g_FrameStep is the number of vsyncs the last frame took, 2 at 30 fps. */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct { s32 x, y, z, flags; } VEC4;            /* libgte VECTOR; .flags only in a shot's offset (SHOT_*) */
typedef struct { s16 x, y, z, pad; } SVECTOR;
typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;

/* a shot's offset flags: which coordinates of a sampled key get the offset added */
#define SHOT_EYE_X     0x02
#define SHOT_EYE_Y     0x04
#define SHOT_EYE_Z     0x08
#define SHOT_TARGET_X  0x10
#define SHOT_TARGET_Y  0x20
#define SHOT_TARGET_Z  0x40
#define SHOT_LIFT      0x80                             /* target y += g_CamTargetLift */
#define SHOT_MIRROR    0x100                            /* path mirrored in x (player 2's shots) */
#define SHOT_FOLLOW    0x7E                             /* eye and target, all three axes */

/* One camera path: a header word and the keys (s16). Header: bits 0..15 how many keys; 16..27 the GTE screen distance H
 * for this path, 0 = leave it; 30 = every key has its own target (else one target stands before the first key);
 * 31 = every key has a roll. */
typedef struct { u32 header; s16 data[1]; } CamPath;
#define PATH_COUNT(path)   (*(u16 *)(path))
#define PATH_LENS(path)    (((u16 *)(path))[1] & 0xFFF)
#define PATH_FORMAT(path)  (*(u32 *)(path) >> 30)

typedef struct { u8 kind, pad1[3]; s16 scale; u8 pad6[0x34 - 6]; MATRIX rig; u8 pad54[0xA4 - 0x54]; CamPath **paths; } StageObject;
typedef struct { u8 pad0[0x44]; s32 y; u8 pad48[0xB0 - 0x48]; } Node;
typedef struct { u8 pad0[4], character, side, pad6[0x28 - 6]; Node *nodes; u8 pad2C[0x80A - 0x2C], head_node, chest_node;
                 u8 pad80C[4]; s32 root[3]; u8 pad81C[0x1528 - 0x81C]; s32 floor; u8 pad152C[0xC]; s32 height; } Actor;
typedef struct { s8 active, keep_view; s16 no_rig; s32 end_beat, orbit; VEC4 goal_eye, goal_target; } StageEventCam;
typedef struct { s16 pad, flash_beat, mode, level, speed, blend; } ScreenFade;
typedef struct { u32 count; CamPath **paths; } PathList;

/* ---- camera state ------------------------------------------------------------------------------------------- */
extern VEC4 g_CameraPos;                /* 8005E538 the eye */
extern VEC4 g_CamTarget;                /* 8005E4A8 the point looked at */
extern SVECTOR g_CameraAngles;          /* 8005E530 */
extern s32 g_CameraRoll;                /* 8005E560 */
extern s32 g_CamMode;                   /* 8005E520 0 hold, 1 path, 2 track, 4 blend */
extern CamPath *g_CamPath;              /* 8005E4A0 */
extern u32 g_CamPathTime;               /* 8005E428 key number, 20.12 */
extern s32 g_CamPathStep;               /* 8005E42C keys per tick, 20.12 */
extern VEC4 g_CamPathOffset;            /* 8005E438 */
extern s16 g_CamPathScale;              /* 8005E49C 0x100 = 1.0 */
extern s32 g_CamTargetLift;             /* 8005E528 */
extern u32 g_CamTrackSub;               /* 8005E4B8 1 rail, 2 close-up, 3 stage event */
extern s32 g_CamTrackTimer;             /* 8005E448 */
extern s8 g_CamTrackSide;               /* 8005E427 */
extern CamPath *g_CamRailPath;          /* 8005E414 */
extern s32 g_CamLean;                   /* 8005E3C0 -0x1000..0x1000 */
extern VEC4 g_CamGoalEye;               /* 8005E3C8 */
extern VEC4 g_CamGoalTarget;            /* 8005E3D8 */
extern s32 g_CamGoalDist;               /* 8005E4BC */
extern s32 g_CamIntroState;             /* 8005E4CC */
extern VEC4 g_CamHomeEye;               /* 8005E4F0 */
extern VEC4 g_CamHomeTarget;            /* 8005E550 */
extern VEC4 g_CamBlendToEye;            /* 8005E358 */
extern VEC4 g_CamBlendToTarget;         /* 8005E368 */
extern VEC4 g_CamBlendFromEye;          /* 8005E378 */
extern VEC4 g_CamBlendFromTarget;       /* 8005E388 */
extern s32 g_CamBlendTimer;             /* 8005E398 */
extern s32 g_CamBlendTicks;             /* 8005E39C */
extern u8 g_CamAttackOwner;             /* 8005E525 */
extern s16 g_CamPreSoloBeat;            /* 8005E424 */
extern u8 g_CamP1SoloCount;             /* 8005E426 */
extern u8 g_CamPrevFever;               /* 8005E418 */
extern s32 g_CamPrevTurn;               /* 8005E41C */
extern s32 g_CamPrevSectionBeats;       /* 8005E420 */
extern u8 g_CamRailActive;              /* 8005E44C (Speculative: set at each rail start, cleared per match) */
extern u8 g_CamRailBase;                /* 8005E44D */
extern s32 g_CamRailDeckA[4];           /* 8005E468 */
extern s32 g_CamRailDeckB[4];           /* 8005E478 */
extern s32 g_CamRailDeckC[3];           /* 8005E488 */
extern s32 g_CamRailDeckSize;           /* 8005E494 */
extern s32 *g_CamRailDeck;              /* 8005E498 */
extern s32 g_CamRailCursor;             /* 8004F64C */
extern u8 g_CamRailFlip;                /* 8004F41A */
extern u16 g_CamLeanSteps[6];           /* 8004F5AC 0, 1000, 2000, 3000, 4000, 0xFFFF */
extern StageEventCam g_StageEventCam;   /* 8005E3E8 */
extern u8 g_StageEventCamBusy;          /* 8005E524 */
extern ScreenFade g_ScreenFade;         /* 8005E458 */
extern s32 g_CameraShake;               /* 8005E4C8 ticks left */
extern MATRIX g_CameraRot;              /* 8005E500 */
extern VEC4 g_ZeroVector;               /* 80052020 */
extern s16 g_SinTable[4096];            /* 8004F800 4096 = 1.0 (Speculative name) */
extern u8 g_CharTargetLift[18];         /* 8004F310 per character, sixteenths of its height */

/* ---- owned elsewhere ---------------------------------------------------------------------------------------- */
extern StageObject *g_StageObject;      /* 8008A2C8 */
extern PathList *g_SharedPathList;      /* 8005E668 */
extern Actor *g_DancerObjects[2][2];    /* 80060E30 {dancer, companion} per side */
extern s32 g_FrameStep;                 /* 8006EE8C */
extern s32 g_GeomScreenH;               /* 8006EE84 */
extern s32 g_FrameCounter;              /* 8006EE78 (Likely) */
extern s16 g_GameType;                  /* 8005E6A4 */
extern s16 g_BeatIndex;                 /* 8005F7C0 */
extern s16 g_BeatTimes[];               /* 8005F7E0 ticks */
extern u8 g_BeatTick;                   /* 8005FB40 */
extern s8 g_StageEventCue;              /* 8005FB46 */
extern s16 g_SectionBeatsLeft;          /* 8005FB48 */
extern u8 g_SectionTurn;                /* 8005FB4A 0 none, 1 player 1's solo, 2 player 2's solo, 3 both */
extern u8 g_SectionFollowup;            /* 8005FB5C (Speculative) */
extern s8 g_SectionNoRow;               /* 8005FB72 (Speculative) */
extern u8 g_MatchWinner;                /* 8005FB89 */
extern u8 g_SectionRow;                 /* 8005FBA0 (Speculative) 1..3 */
extern u8 g_StageEventSlot;             /* 8005FBA1 */
extern u8 g_StageEventShotType;         /* 8005FBA8 */
extern s16 g_StageEventLen;             /* 8005FBAA high byte = beats */
extern u8 g_FeverMode;                  /* 8005FBB0 */
extern s8 g_ActiveSide;                 /* 8005FBB8 */
extern s16 g_ChartIntroBeats;           /* 8005FBCC */
extern SVECTOR g_StageLookTarget;       /* 8005FBE0 .pad = use it */
extern s32 g_Score[2];                  /* 8005FBE8 */
extern u8 g_BeatFlash;                  /* 8005FBF6 (Speculative) */
extern u8 g_SectionFollowupTurn;        /* 8005FC09 (Speculative) */
extern u8 g_NextSectionType;            /* 8005FC0D */
extern u8 g_StageEventNoRig;            /* 8005FC14 */
extern u8 g_SectionRandomSlot;          /* 8005FC15 (Speculative) */
extern s8 g_Stage11Side;                /* 801EA08C stage 11 overlay: the giant's side */

/* ---- entry points ------------------------------------------------------------------------------------------- */
void Actor_GetWorldCenter(Actor *actor, VEC4 *out);                             /* 80013FC4 */
void Actor_GetCameraTarget(Actor *actor, VEC4 *out);                            /* 80014068 */
void CameraPath_ReadKey(s16 *k, int key, VEC4 *eye, VEC4 *target, s32 *roll, u8 mirror);   /* 80014124 */
void Camera_PlaySlot(u32 slot, s32 speed, VEC4 *offset);                        /* 80014328 */
void Camera_StartTrack(s32 sub, s32 unused, s32 side);                          /* 8001452C */
void Camera_BlendTo(s32 ticks, VEC4 *eye, VEC4 *target);                        /* 80014564 */
void Camera_Reset(void);                                                        /* 80014584 */
void Camera_PlayPath(CamPath *path, s32 speed, VEC4 *offset);                   /* 8001467C */
void Camera_Track(s32 sub);                                                     /* 80014A6C */
void Camera_Blend(s32 ticks, VEC4 *eye, VEC4 *target);                          /* 80014F54 */
void Camera_RandomOrbitCut(s32 side);                                           /* 800160D4 */
void Camera_UpdateGoalDistance(void);                                           /* 800162A8 */
void Camera_EaseToGoal(void);                                                   /* 80016328 */
void Camera_UpdateAttackTarget(void);                                           /* 800163DC */
void Camera_PlayPathWindow(CamPath *path, s32 parts, s32 ticks, s32 start, s32 len, VEC4 *offset);   /* 800166EC */
void CameraOffset_SetDefaultFlags(VEC4 *offset);                                /* 80016808 */
void Camera_UpdateRailGoal(s32 lead, u8 flip);                                  /* 80016830 */
void Camera_FeverFinaleCuts(s16 side, s16 *beat);                               /* 800176C0 */
void Camera_DancersMidpoint(VEC4 *out);                                         /* 800177FC */
void CameraPath_SampleKey(CamPath *path, int key, u8 mirror);                   /* 8001789C */
void Camera_ScaleEyeTarget(s16 scale);                                          /* 800178F0 */
void Camera_LookAt(VEC4 *target);                                               /* 80017998 */
void Stage_GetRigInverse(MATRIX *out);                                          /* 80017E8C */
void Stage_ToRigLocal(MATRIX *inverse, VEC4 *in, VEC4 *out);                    /* 80017EB8 */
int Camera_NextRailSlot(void);                                                  /* 8001801C */
u32 Random(void);                                                               /* 80018068 */
void Camera_ApplyEventLookTarget(void);                                         /* 8001834C */
void Camera_SetEventLookGoal(void);                                             /* 8001838C */
void Camera_EndStageEvent(void);                                                /* 80018434 */
void ScreenFlash_Start(void);                                                   /* 80018584 */
void ScreenFade_Draw(s16 level);                                                /* 80018680 */
void RotMatrix(SVECTOR *angles, MATRIX *out);                                   /* 8001EEF8 the executable's own */
void Copy32Bytes(void *out, void *in);                                          /* 8001F0C8 */
s32 SquareRoot0(s32 value);                                                     /* 800452DC libgte */
void CompMatrix(MATRIX *a, MATRIX *b, MATRIX *out);                             /* 8004572C libgte */
void ApplyMatrixLV(MATRIX *m, VEC4 *in, VEC4 *out);                             /* 8004588C libgte */
void ApplyMatrixSV(MATRIX *m, SVECTOR *in, SVECTOR *out);                       /* 80045D7C libgte */
void TransposeMatrix(MATRIX *in, MATRIX *out);                                  /* 800462FC libgte */
s32 ratan2(s32 y, s32 x);                                                       /* 8004765C libgte: 4096 = a turn */
void LoadAverage12(VEC4 *a, VEC4 *b, s32 wa, s32 wb, VEC4 *out);                /* 800479DC libgte: (a*wa + b*wb) >> 12 */
