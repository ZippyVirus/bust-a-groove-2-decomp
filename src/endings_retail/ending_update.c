/*
 * ending_update.c -- one frame of the ending (BUST2.BIN entry 3, 8008F6C0). Retail reconstruction, 2026-12-29.
 *
 *   800927F8  Ending_Update   state 27 of the game: wait for the scene, then play the scripts until the way back to Title
 *
 * The show is a handful of lists sorted by time. Each frame every list hands out the records whose time has come:
 *   director   events for the winner, the host, the studio or the ending itself
 *   music      one record: start a track and hold the clock until the disc really plays it
 *   vibration, camera cuts, pictures and subtitles, sounds
 *   effects    dance records: put into a queue of 16 per dancer, because a clip may have to wait for the one before
 * During the staff roll (track 31) the beat times of the song take over: they start the winner's dance phrases
 * (g_EndingCast: clip, first bar, bars) and the cameras (g_CreditShotPlan, ending_credits_camera.c).
 *
 * The clock is a count of 1/60 s and stands still in the first two frames and while the music starts, so a record at
 * time 600 comes ten seconds after the song began, on a slow disc drive too.
 *
 * Two retail slips are kept: the camera targets 2, 3 and 4 run into each other (every one of them ends as target 4),
 * and the wait test takes the dancer's list number as his side, so for the third dancer it reads behind the four
 * controllers.
 *
 * NONMATCHING: same behaviour, 7,000 bytes against 6,960; 298 of about 1,750 rows differ (register choice and order).
 */
#include "bag2_select_externals.h"

typedef struct { s32 time; u8 kind, unknown05; u16 value; } DirectorRecord;
typedef struct { s32 time, value; } ValueRecord;                    /* music: track; vibration: 1 = on */
typedef struct { s32 time; u8 source, path, target, flags; s32 length; } CameraRecord;
typedef struct { s32 time; s16 x, y; u8 kind, index, blend, unknown0B; s32 length; } DisplayRecord;
typedef struct { s16 x, y, z, mode; } DancerPlace;                  /* mode 1: put him there; 2: hide him there */
typedef struct { s32 time; u8 dancer, wait, phrase, yaw; u16 clip; DancerPlace place; s32 length; } EffectRecord;
typedef struct { u8 wait, phrase, yaw, unknown03; u16 clip; DancerPlace place; s32 length; } QueuedEffect;
typedef struct { s32 end; s16 x, y; u8 kind, index, blend, unknown0B; } DisplaySlot;
typedef struct { s16 clip; s8 bar, bars; } CastPhrase;              /* bar -1 ends the list */
typedef struct { u8 side, companion; } DancerSlot;

typedef struct {                        /* a picture as TimTable_Resolve leaves it */
    u8 unknown00[0xE];
    u8 u, v;
    s16 w, h;
    u16 clut, tpage;
    u8 unknown18[0x18];
} Picture;
typedef struct { Picture *picture; u8 u, v; s16 w, h, x, y; u8 unknown0E[2]; } TextPiece;
typedef struct { TextPiece *pieces; s32 count; } Subtitle;

typedef struct { s32 x, y, z, flags; } CameraTarget;
typedef struct { s32 path; s8 play, bars, follow, wide; } CreditShot;
typedef struct { s16 shot, bar; } ShotCue;

typedef struct {
    u8 shown;
    u8 unknown0001[2];
    u8 unknown0003;
    u8 character;
    u8 unknown0005[0x80B];
    s32 unknown0810, unknown0814, unknown0818;
    u8 unknown081C[0xC88];
    s16 matrix[3][3];                   /* +14A4: a PsyQ MATRIX, the translation at +14B8 */
    s16 matrixPad;
    s32 position[3];
    u8 unknown14C4[0x1C];
    s32 height14E0;
    u8 unknown14E4[0x54];
    s32 height1538;
} EndingActor;

typedef struct {                        /* 0x4C bytes, one per dancer: winner, companion, host, companion */
    EndingActor *actor;
    u8 unknown04[9];
    u8 unknown0D;
    u8 unknown0E[0x1A];
    s32 origin[3];
    u8 unknown34[4];
    s32 value38;
    u8 unknown3C[0x10];
} ActorController;

typedef struct {                        /* the parts of the stage object used here */
    u8 unknown00[0x10];
    u16 *nodeFlags;                     /* the studio's first node: 0x80 during the staff roll */
    u8 unknown14[0x90];
    void **cameras;                     /* +A4 */
} StageObject;
typedef struct { s32 unknown00; void **cameras; } SharedSet;

/* Main executable */
int Scene_LoadStep(int step);                                       /* 80033324 */
void Camera_InitMatch(void);                                        /* 80013E50 */
void Actor_BindData(ActorController *controller, EndingActor *actor); /* 80029088 */
void Actor_SendEvent(EndingActor *actor, s32 event);                /* 80030600 */
void Xa_StopNow(void);                                              /* 800358C8 */
void Pad_SetVibration(s32 kind, s32 side, s32 time);                /* 80022BE4 */
void Actor_GetWorldCenter(EndingActor *actor, CameraTarget *target); /* 80013FC4 */
void Camera_PlayPathUnscaled(void *path, s32 length, CameraTarget *target); /* 80014300 */
void Sfx_PlayInSlot(s32 slot, s32 sound, s32 a, s32 b, s32 c);      /* 8002D050 */
void Exe_FrameUpdateA(void);                                        /* 8001361C */
void Exe_FrameUpdateB(void);                                        /* 8002F1EC */
s32 Actor_GetAnimStatus(ActorController *controller);               /* 80027A80 */
void Copy32Bytes(void *destination, const void *source);            /* 8001F0C8 */
void RotMatrixY(s32 angle, void *matrix);                           /* 80046C8C */
void Anim_StepClip(ActorController *controller, s32 phrase, s32 clip, s32 speed, s32 length); /* 8002ABA8 */

extern s32 g_FlowPhase;                 /* 8005E7B8 */
extern s32 g_XaHold;                    /* 8005F7C4 */
extern u32 g_XaStartSeen;               /* 8005F7D4 */
extern u32 g_XaCurPos;                  /* 8008A34C */
extern volatile s32 g_XaClock;          /* 8008A354 */
extern u32 g_XaStartPos;                /* 8008A358 */
extern s16 g_BeatIndex;                 /* 8005F7C0 */
extern s16 g_BarTimeTo2;                /* 8005F7CA */
extern s16 g_BeatTimes[];               /* 8005F7E0 */
extern u8 g_BeatNow;                    /* 8005FB40: a beat begins in this frame */
extern s16 g_ClockInBar;                /* 8005FB54 */
extern s16 g_ClockInBeat;               /* 8005FB5E */
extern s16 g_BarBeat;                   /* 8005FB74 */
extern u8 g_BarNow;                     /* 8005FBC9 */
extern s16 g_BeatAheadIndex;            /* 8005FBDA: 4 ticks early */
extern u8 g_BeatAheadTick;              /* 8005FBF6 */
extern u8 g_UnknownFC01;                /* 8005FC01 */
extern s16 g_BarLength;                 /* 8005FC04 */
extern s16 g_BarStart;                  /* 8005FC0E */
extern s16 g_ClockInBeatAhead;          /* 8005FC7E */
extern s16 g_BeatCount;                 /* 8005FCA2 */
extern s32 g_CamTargetLift;             /* 8005E528 */
extern SharedSet *g_SharedCameras;      /* 8005E668 */
extern StageObject *g_StageObject;      /* 8008A2C8 */
extern const u8 g_IdentityMatrix[];     /* 80052000 */
extern ActorController g_ActorControllers[2][2];                    /* 80060CC8 */
extern EndingActor *g_EndingActors[2][2]; /* 80060E30: [0] winner, [1] host; each with a companion */

/* The studio */
void Studio_Command(s32 command);                                   /* 801DD8E0 */
void Stage12_CreditsUpdate(void);                                   /* 801E0EC8 */

/* The ending's own overlay */
void Ending_Update(void);                                           /* 800927F8 */
void Ending_PlanCreditShots(void);                                  /* 80094328 */
void Ending_InitBeatTable(void);                                    /* 80092040 */
void Ending_LoadPresentationTims(void);                             /* 8009278C */
void Ending_DirectorCommand(s32 command);                           /* 8009218C */
void Ending_RunOutro(s32 *state);                                   /* 80091980 */
void Ending_ExitToTitle(void);                                      /* 80095258 */
void Ending_Tick(void);                                             /* 80094FC0 */
void Ending_Unknown498C(s32 kind);                                  /* 8009498C */
void Ending_Unknown4BA0(s32 a, s32 b, s32 c, s32 d, s32 x, s32 y, s32 w, s32 h, s32 kind); /* 80094BA0 */

typedef void (*EndingHandler)(s32 event);
extern CreditShot g_CreditShots[];      /* 8009980C */
extern s16 g_EndingFadeMode;            /* 800998FC */
extern EndingHandler g_EndingHandler[]; /* 80099900: by winner */
extern Picture *g_DisplayPictures0;     /* 80099A98 */
extern Picture *g_DisplayPictures4;     /* 80099A9C */
extern Picture *g_DisplayPictures2;     /* 80099AA0 */
extern Picture *g_DisplayPictures3;     /* 80099AA4 */
extern s16 g_WinnerLift[];              /* 8009A17C: by winner */
extern Subtitle *g_Subtitles[];         /* 8009A1A0: by winner */
extern DancerSlot g_DancerSlots[];      /* 8009A1E8: winner, host, the winner's companion */
extern QueuedEffect g_EffectQueue[3][16];                           /* 801C99A8 */
extern s32 g_EffectRead[3];             /* 801C9D68 */
extern s32 g_EffectWrite[3];            /* 801C9D78 */
extern u8 g_EndingFlag0;                /* 801C9D84 */
extern u8 g_EndingFlag1;                /* 801C9D85 */
extern ValueRecord *g_MusicScript;      /* 801C9D88 */
extern s32 g_MusicState;                /* 801C9D8C */
extern ValueRecord *g_VibrationScript;  /* 801C9D90 */
extern CameraRecord *g_CameraScript;    /* 801C9D94 */
extern DisplayRecord *g_DisplayScript;  /* 801C9D98 */
extern DisplaySlot g_DisplaySlots[16];  /* 801C9DA8 */
extern Picture *g_DisplayPictures1;     /* 801C9E68 */
extern EffectRecord *g_EffectScript;    /* 801C9E6C */
extern DirectorRecord *g_DirectorScript; /* 801C9E70 */
extern DirectorRecord *g_SoundScript;   /* 801C9E74 */
extern CastPhrase *g_CastScript;        /* 801C9E84 */
extern ShotCue *g_CreditShotCue;        /* 801C9E88 */
extern s32 g_EndingOutroState;          /* 801C9E8C */
extern u8 g_EndingFlag90;               /* 801C9E90: the staff roll runs */
extern s8 g_EndingXaTrack;              /* 801C9E93 */
extern s32 g_EndingFade;                /* 801C9E94: 0..0xFF000 */
extern s32 g_EndingFadeStep;            /* 801C9E98 */
extern s32 g_ScriptClock;               /* 801C9EA0 */

#define DUE(script)  ((script)->time >= 0 && (script)->time <= g_ScriptClock)

void Ending_Update(void)                                                /* 800927F8 */
{
    CameraTarget target;
    DancerPlace place;
    CameraTarget shotTarget, center;
    s32 hold;
    s32 i;
    s32 box;
    s32 x, y;
    s32 phrase, clip, length;
    s32 pairPhrase, pairClip, pairLength, newPhrase;

    Frame_Begin();
    Sound_UpdateVoiceSlots();
    hold = 0;
    Xa_Update(g_XaHold);

    switch (g_FlowPhase) {
    case 0:
        if (Scene_LoadStep(1)) return;
        g_FlowPhase = 1;
        Ending_PlanCreditShots();
    case 1:
        g_EndingHandler[g_EndingActors[0][0]->character](0);
        Ending_InitBeatTable();
        Camera_InitMatch();
        Actor_BindData(&g_ActorControllers[0][0], g_EndingActors[0][0]);
        Actor_BindData(&g_ActorControllers[1][0], g_EndingActors[1][0]);
        Actor_BindData(&g_ActorControllers[0][1], g_EndingActors[0][1]);
        Actor_BindData(&g_ActorControllers[1][1], g_EndingActors[1][1]);
        g_ActorControllers[0][0].value38 = 0x3C0;
        g_ActorControllers[0][1].value38 = 0x3C0;
        g_ActorControllers[1][0].value38 = 0x3C0;
        g_ActorControllers[1][1].value38 = 0x3C0;
        g_ActorControllers[0][0].unknown0D = 1;
        g_ActorControllers[0][1].unknown0D = 1;
        g_ActorControllers[1][0].unknown0D = 1;
        g_ActorControllers[1][1].unknown0D = 1;
        g_EndingActors[0][0]->shown = 0;
        if (g_EndingActors[0][1]) g_EndingActors[0][1]->shown = 0;
        g_EndingActors[1][0]->shown = 0;
        Ending_LoadPresentationTims();
        g_FlowPhase = 2;
    }

    /* the director */
    while (DUE(g_DirectorScript)) {
        switch (g_DirectorScript->kind) {
        case 0: Actor_SendEvent(g_EndingActors[0][0], g_DirectorScript->value); break;
        case 1: Actor_SendEvent(g_EndingActors[1][0], g_DirectorScript->value); break;
        case 2: Studio_Command(g_DirectorScript->value); break;
        case 3: Ending_DirectorCommand(g_DirectorScript->value); break;
        case 4: g_EndingHandler[g_EndingActors[0][0]->character](g_DirectorScript->value); break;
        }
        g_DirectorScript++;
    }

    /* music: start the track, then hold the clock until the disc's position moves */
    switch (g_MusicState) {
    case 0:
        if (DUE(g_MusicScript)) {
            s32 track;

            Xa_StopNow();
            track = g_MusicScript->value;
            Xa_ApplyTrackVolume((u8)track);
            Xa_Play(track, 0);
            g_XaHold = 1;
            g_MusicState = 1;
            g_EndingXaTrack = track;
            g_XaStartSeen = g_XaStartPos;
    case 1:
            hold = 1;
            g_XaClock = 0;
            if (g_XaStartSeen < g_XaCurPos) {
                g_XaHold = 0;
                g_MusicState = 2;
                g_MusicScript++;
            }
        }
        break;
    default:
        hold = 1;
        g_MusicState++;
        if (g_MusicState >= 4) g_MusicState = 0;
        break;
    }

    /* the beat clock of the staff roll's song */
    g_BeatNow = 0;
    g_BeatAheadTick = 0;
    g_BarNow = 0;
    if (g_EndingXaTrack == 31 && g_XaHold == 0 && g_BeatIndex < g_BeatCount) {
        if (g_BeatTimes[g_BeatIndex] <= g_XaClock) {
            g_BeatIndex++;
            g_BeatNow = 1;
            if (((g_BeatIndex - 1) & 3) == 0) {
                g_BarNow = 1;
                g_BarBeat = g_BeatIndex - 1;
                g_UnknownFC01 = 0;
                g_BarLength = g_BeatTimes[g_BeatIndex + 3] - g_BeatTimes[g_BeatIndex - 1];
                g_BarStart = g_BeatTimes[g_BeatIndex - 1];
                g_BarTimeTo2 = g_BeatTimes[g_BeatIndex + 2] - g_BeatTimes[g_BeatIndex - 1];
            }
        }
        if (g_BeatTimes[g_BeatAheadIndex] <= g_XaClock + 4) {
            g_BeatAheadIndex++;
            g_BeatAheadTick = 1;
        }
        if (g_BeatIndex > 0) {
            g_ClockInBeat = g_XaClock - g_BeatTimes[g_BeatIndex - 1];
            g_ClockInBeatAhead = g_XaClock - (g_BeatTimes[g_BeatAheadIndex - 1] - 4);
            g_ClockInBar = g_XaClock - g_BarStart;
        } else {
            g_ClockInBeat = g_XaClock;
            g_ClockInBeatAhead = g_XaClock + 4;
        }
    }

    while (DUE(g_VibrationScript)) {
        if (g_VibrationScript->value == 1) Pad_SetVibration(1, g_ActiveSide, 8);
        g_VibrationScript++;
    }

    while (DUE(g_CameraScript)) {
        void *path = 0;

        switch (g_CameraScript->source) {
        case 0: path = g_SharedCameras->cameras[g_CameraScript->path]; break;
        case 1: path = g_StageObject->cameras[g_CameraScript->path]; break;
        }
        switch (g_CameraScript->target) {
        case 0:
            target.x = target.y = target.z = 0;
            break;
        case 1:
            Actor_GetWorldCenter(g_EndingActors[0][0], &target);
            break;
        case 2:
            Actor_GetWorldCenter(g_EndingActors[1][0], &target);
        case 3:
            Actor_GetWorldCenter(g_EndingActors[0][0], &target);
            target.y = g_EndingActors[0][0]->height14E0;
        case 4:
            Actor_GetWorldCenter(g_EndingActors[1][0], &target);
            target.y = g_EndingActors[1][0]->height14E0;
        }
        target.flags = g_CameraScript->flags;
        Camera_PlayPathUnscaled(path, g_CameraScript->length, &target);
        g_CameraScript++;
    }

    /* pictures and subtitles go into the first free slot */
    while (DUE(g_DisplayScript)) {
        for (i = 0; i < 16; i++) {
            if (g_DisplaySlots[i].end < 0) {
                g_DisplaySlots[i].end = g_DisplayScript->time + g_DisplayScript->length;
                g_DisplaySlots[i].x = g_DisplayScript->x;
                g_DisplaySlots[i].y = g_DisplayScript->y;
                g_DisplaySlots[i].kind = g_DisplayScript->kind;
                g_DisplaySlots[i].index = g_DisplayScript->index;
                g_DisplaySlots[i].blend = g_DisplayScript->blend;
                break;
            }
        }
        g_DisplayScript++;
    }

    while (DUE(g_SoundScript)) {
        switch (g_SoundScript->kind) {
        case 0: Sfx_PlayInSlot(0x11, g_SoundScript->value, -1, -1, -1); break;
        case 1: Sfx_PlayInSlot(0x13, g_SoundScript->value, -1, -1, -1); break;
        case 2: Sfx_PlayInSlot(0xE, g_SoundScript->value, -1, -1, -1); break;
        case 3: Sfx_Play(g_SoundScript->value, -1, -1, -1); break;
        }
        g_SoundScript++;
    }

    /* dance records: a full queue drops the record; one that does not wait empties the queue first */
    while (DUE(g_EffectScript)) {
        s32 dancer = g_EffectScript->dancer;

        if (g_EffectRead[dancer] != ((g_EffectWrite[dancer] + 1) & 15)) {
            s32 winner;

            if (g_EffectScript->wait == 0) g_EffectRead[dancer] = g_EffectWrite[dancer] = 0;
            g_EffectQueue[dancer][g_EffectWrite[dancer]].wait = g_EffectScript->wait;
            g_EffectQueue[dancer][g_EffectWrite[dancer]].phrase = g_EffectScript->phrase;
            g_EffectQueue[dancer][g_EffectWrite[dancer]].yaw = g_EffectScript->yaw;
            g_EffectQueue[dancer][g_EffectWrite[dancer]].clip = g_EffectScript->clip;
            g_EffectQueue[dancer][g_EffectWrite[dancer]].place = g_EffectScript->place;
            g_EffectQueue[dancer][g_EffectWrite[dancer]].length = g_EffectScript->length;
            winner = g_PlayerCharacter[g_ActiveSide];
            if (dancer == 0 || dancer == 2) g_EffectQueue[dancer][g_EffectWrite[dancer]].place.y += g_WinnerLift[winner];
            g_EffectWrite[dancer] = (g_EffectWrite[dancer] + 1) & 15;
        }
        g_EffectScript++;
    }

    /* the fade: one translucent rectangle over the screen */
    if ((g_EndingFade >> 12) > 0 && (g_EndingFade >> 12) < 0xFF) {
        DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
        TILE *tile = (TILE *)(mode + 1);
        u32 *ot;

        g_PrimNext = (u32 *)(tile + 1);
        SetDrawTPage(mode, 1, 1, 0x40);
        SetTile(tile);
        SetSemiTrans(tile, 1);
        tile->r0 = tile->g0 = tile->b0 = g_EndingFade >> 12;
        tile->x0 = tile->y0 = 0;
        tile->w = 0x200;
        tile->h = 0xF0;
        ot = g_OrderingTableTop - (g_EndingFadeMode - 4);
        OT_LINK(ot, tile);
        OT_LINK(ot, mode);
    }

    box = 0;
    for (i = 0; i < 16; i++) {
        if (g_DisplaySlots[i].end < 0) continue;
        if ((g_EndingFade >> 12) < 0xFF) {
            Picture *picture = 0;

            if (g_DisplaySlots[i].kind == 4) {
                TextPiece *piece = g_Subtitles[g_EndingActors[0][0]->character][g_DisplaySlots[i].index].pieces;
                s32 k, count = g_Subtitles[g_EndingActors[0][0]->character][g_DisplaySlots[i].index].count;

                x = g_DisplaySlots[i].x;
                y = g_DisplaySlots[i].y;
                for (k = 0; k < count; k++, piece++) {
                    DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
                    SPRT *sprite = (SPRT *)(mode + 1);
                    s32 tpage;

                    picture = piece->picture;
                    g_PrimNext = (u32 *)(sprite + 1);
                    SetSprt(sprite);
                    tpage = picture->tpage;
                    if (g_DisplaySlots[i].blend) {
                        SetSemiTrans(sprite, 1);
                        tpage |= (g_DisplaySlots[i].blend - 1) << 5;
                    }
                    sprite->r0 = 0x80;
                    sprite->g0 = 0x80;
                    sprite->b0 = 0x80;
                    sprite->x0 = piece->x + x;
                    sprite->y0 = piece->y + y;
                    sprite->u0 = picture->u + piece->u;
                    sprite->v0 = picture->v + piece->v;
                    sprite->clut = picture->clut;
                    sprite->w = piece->w;
                    sprite->h = piece->h;
                    SetDrawTPage(mode, 1, 1, tpage);
                    OT_LINK(g_OrderingTableTop, sprite);
                    OT_LINK(g_OrderingTableTop, mode);
                }
            } else {
                switch (g_DisplaySlots[i].kind) {
                case 0: picture = g_DisplayPictures0; break;
                case 1: picture = g_DisplayPictures1; break;
                case 2: picture = g_DisplayPictures2; break;
                case 3: picture = g_DisplayPictures3; break;
                case 4: picture = g_DisplayPictures4; break;
                case 6: picture = 0; Ending_Unknown4BA0(0, 0, 0, 0, 0, 0, 0x200, 0xF0, 2); break;
                case 7: picture = 0; Ending_Unknown4BA0(-0x80, 0, 0, 0, 0, 0, 0x200, 0xF0, 2); break;
                case 5: picture = 0; box = 3; break;
                }
                if (picture) {
                    DR_TPAGE *mode = (DR_TPAGE *)g_PrimNext;
                    SPRT *sprite = (SPRT *)(mode + 1);
                    s32 tpage;

                    g_PrimNext = (u32 *)(sprite + 1);
                    SetSprt(sprite);
                    tpage = picture[g_DisplaySlots[i].index].tpage;
                    if (g_DisplaySlots[i].blend) {
                        SetSemiTrans(sprite, 1);
                        tpage |= (g_DisplaySlots[i].blend - 1) << 5;
                    }
                    sprite->r0 = 0x80;
                    sprite->g0 = 0x80;
                    sprite->b0 = 0x80;
                    sprite->x0 = g_DisplaySlots[i].x;
                    sprite->y0 = g_DisplaySlots[i].y;
                    sprite->u0 = picture[g_DisplaySlots[i].index].u;
                    sprite->v0 = picture[g_DisplaySlots[i].index].v;
                    sprite->clut = picture[g_DisplaySlots[i].index].clut;
                    sprite->w = picture[g_DisplaySlots[i].index].w;
                    sprite->h = picture[g_DisplaySlots[i].index].h;
                    SetDrawTPage(mode, 1, 1, tpage);
                    OT_LINK(g_OrderingTableTop + 3, sprite);
                    OT_LINK(g_OrderingTableTop + 3, mode);
                }
            }
        }
        if (g_DisplaySlots[i].end <= g_ScriptClock) g_DisplaySlots[i].end = -1;
    }
    if (box) Ending_Unknown498C(box);

    clip = 0;
    length = 0;
    pairPhrase = 0;
    pairClip = 0;
    pairLength = 0;
    newPhrase = 0;

    /* the staff roll's cameras: on the first beat of a bar */
    if (g_BeatAheadTick && (g_BeatAheadIndex & 3) == 0) {
        g_StageObject->nodeFlags[0] = 0x80;
        while (g_CreditShotCue->bar >= 0 && g_CreditShotCue->bar <= g_BeatAheadIndex >> 2) {
            s32 path = g_CreditShots[g_CreditShotCue->shot].path;
            s32 end = (g_BeatAheadIndex >> 2) + g_CreditShots[g_CreditShotCue->shot].play;

            shotTarget.x = shotTarget.y = shotTarget.z = 0;
            shotTarget.flags = 0;
            if (g_CreditShots[g_CreditShotCue->shot].follow) {
                Actor_GetWorldCenter(g_EndingActors[0][0], &center);
                shotTarget.x = center.x;
                shotTarget.y = center.y + 0x229 - g_EndingActors[0][0]->height1538;
                shotTarget.z = center.z;
                g_CamTargetLift = -(shotTarget.y + (0x229 - g_EndingActors[0][0]->height1538) * 2);
                if (g_CreditShotCue->shot == 19) shotTarget.y += 500;
                shotTarget.flags = 0xFE;
            }
            Camera_PlayPathUnscaled(g_StageObject->cameras[path], g_BeatTimes[end * 4 - 1] - g_BeatTimes[g_BeatAheadIndex - 1],
                                    &shotTarget);
            g_CreditShotCue++;
        }
    }
    Exe_FrameUpdateA();

    /* the dancers: winner, host, the winner's companion */
    for (i = 0; i < 3 && !((g_EndingActors[0][0]->character == 5 || g_EndingActors[0][0]->character == 6) && i == 2); i++) {
        s32 side, companion;
        EndingActor **actor;

        companion = g_DancerSlots[i].companion;
        side = g_DancerSlots[i].side;
        actor = &g_EndingActors[side][companion];
        if (*actor == 0) continue;
        phrase = 0;
        if (g_EffectRead[i] != g_EffectWrite[i]
            && (g_EffectQueue[i][g_EffectRead[i]].wait == 0 || (Actor_GetAnimStatus(g_ActorControllers[i]) & 1))) {
            (*actor)->shown = 1;
            phrase = g_EffectQueue[i][g_EffectRead[i]].phrase;
            clip = g_EffectQueue[i][g_EffectRead[i]].clip;
            place = g_EffectQueue[i][g_EffectRead[i]].place;
            if (place.mode != 0) {
                (*actor)->unknown0003 = 0;
                switch (place.mode) {
                case 2:
                    (*actor)->shown = 0;
                case 1:
                    g_ActorControllers[side][companion].origin[0] = place.x;
                    g_ActorControllers[side][companion].origin[1] = place.y;
                    g_ActorControllers[side][companion].origin[2] = place.z;
                    Copy32Bytes((*actor)->matrix, g_IdentityMatrix);
                    RotMatrixY(g_EffectQueue[i][g_EffectRead[i]].yaw << 4, (*actor)->matrix);
                    (*actor)->position[0] = place.x;
                    (*actor)->position[1] = place.y;
                    (*actor)->position[2] = place.z;
                    (*actor)->unknown0810 = place.x;
                    (*actor)->unknown0818 = place.z;
                    break;
                }
            }
            length = g_EffectQueue[i][g_EffectRead[i]].length;
            g_EffectRead[i] = (g_EffectRead[i] + 1) & 15;
        }

        /* the staff roll: the winner's next phrase, on the first beat of its bar */
        if (i == 0 && g_BeatAheadTick && g_BeatAheadIndex >= 0 && (g_BeatAheadIndex & 3) == 0
            && g_CastScript->bar >= 0 && g_CastScript->bar <= g_BeatAheadIndex >> 2) {
            pairPhrase = phrase = 1;
            clip = pairClip = g_CastScript->clip;
            length = pairLength = g_BeatTimes[g_BeatAheadIndex - 1 + g_CastScript->bars * 4] - g_BeatTimes[g_BeatAheadIndex - 1];
            Actor_SendEvent(g_EndingActors[0][0], 1);
            Actor_SendEvent(g_EndingActors[0][0], 4);
            Actor_SendEvent(g_EndingActors[0][0], 0x12D);
            switch (g_EndingActors[0][0]->character) {
            case 9:
                Actor_SendEvent(g_EndingActors[0][0], 0x779);
                Actor_SendEvent(g_EndingActors[0][0], 0x782);
                break;
            case 16:
                Actor_SendEvent(g_EndingActors[0][0], 0xA29);
                break;
            }
            if (g_EndingActors[0][1] && g_EndingActors[0][1]->character != 12) {
                Actor_SendEvent(g_EndingActors[0][1], 1);
                Actor_SendEvent(g_EndingActors[0][1], 4);
                Actor_SendEvent(g_EndingActors[0][1], 0x12D);
            }
            newPhrase = 1;
            g_CastScript++;
        }

        if ((g_EndingFade >> 12) < 0xFF) {
            /* a pair that shares its clip is stepped together, below */
            if (i == 2 && newPhrase
                && (g_ActorControllers[g_DancerSlots[0].side][g_DancerSlots[0].companion].actor->character == 14
                    || g_ActorControllers[g_DancerSlots[0].side][g_DancerSlots[0].companion].actor->character == 10)) break;
            Anim_StepClip(&g_ActorControllers[side][companion], phrase, clip, 0x1000, length);
        }
    }
    if ((g_EndingFade >> 12) < 0xFF) {
        if (newPhrase
            && (g_ActorControllers[g_DancerSlots[0].side][g_DancerSlots[0].companion].actor->character == 14
                || g_ActorControllers[g_DancerSlots[0].side][g_DancerSlots[0].companion].actor->character == 10)) {
            Anim_StepClip(&g_ActorControllers[g_DancerSlots[2].side][g_DancerSlots[2].companion], pairPhrase, pairClip,
                          0x1000, pairLength);
        }
        if ((g_EndingFade >> 12) < 0xFF) Exe_FrameUpdateB();
    }

    if (g_EndingFlag90) Stage12_CreditsUpdate();
    if (g_EndingOutroState) {
        Ending_RunOutro(&g_EndingOutroState);
        if (g_EndingOutroState == 0) {
            Ending_ExitToTitle();
            return;
        }
    }
    if (PAD_PRESSED(g_ActiveSide) & 0x800) {
        Ending_ExitToTitle();
        return;
    }

    if (g_EndingFlag0 < 2) {
        hold = 1;
        g_EndingFlag0++;
    }
    if (g_EndingFlag1 < 2) {
        hold = 1;
        g_EndingFlag1++;
    }
    if (hold) return;

    if (g_EndingFadeStep > 0) {
        g_EndingFade += g_EndingFadeStep * g_FrameStep;
        if ((g_EndingFade >> 12) >= 0xFF) {
            g_EndingFade = 0xFF000;
            if (g_EndingFadeMode == 3) {
                g_EndingFadeStep = 0;
                g_EndingFade = 0;
            }
        }
    } else {
        g_EndingFade += g_EndingFadeStep * g_FrameStep;
        if (g_EndingFade < 0) g_EndingFade = 0;
    }
    for (i = 0; i < g_FrameStep; i++) {
        g_ScriptClock++;
        Ending_Tick();
    }
}
