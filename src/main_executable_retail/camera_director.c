/*
 * camera_director.c -- which shot comes next in a match (Main Executable, USA): the start of the dance, a new solo or
 * shared section, and Fever Time. Shots are slots of camera_paths.c; most lengths are taken from the song's beat times,
 * so a shot ends exactly on a beat.
 *
 * DECOMPILED from the USA bytes; behaviour checked by tools/main_exe_diff.py (tools/main_exe_units/camera_director.py),
 * byte match in decomp/main_executable/byte_match.csv.
 */
#include "camera_state.h"

typedef struct { s16 who, beats; } FeverStep;           /* who: 0 / 1 a dancer, 2 both, -1 the end */
typedef struct { s8 count; u8 allowed[7]; } ShotRow;

extern u8 g_FeverFirstSlot;             /* 8005E3A0 */
extern u8 g_FeverSlotCount;             /* 8005E3A1 */
extern u8 g_FeverFinaleSlot;            /* 8005E3A2 */
extern s8 g_FeverLastPick;              /* 8005E3A3 */
extern s16 g_FeverFinaleBeat;           /* 8005E3A4 */
extern u8 g_FeverFinaleSide;            /* 8005E3A6 */
extern u8 g_FeverFinaleOn;              /* 8004F53C one Fever in four */
extern u8 g_ShortyFeverWindows[][2];    /* 8004F540 {slot, first sixteenth} */
extern s8 g_Stage11OpeningShot;         /* 801EA093 stage 11 overlay */

extern FeverStep *g_Fever2Script;       /* 8005E3A8 */
extern u8 g_Fever2Step;                 /* 8005E3AC */
extern s16 g_Fever2ShotBeat;            /* 8005E3AE */
extern s16 g_Fever2NextBeat;            /* 8005E3B0 */
extern u8 g_Fever2Sides[3];             /* 8005E3B4 */
extern u8 g_Fever2Draw;                 /* 8005E3B7 */
extern s8 g_Fever2LastShort;            /* 8005E3B8 */
extern s8 g_Fever2LastLong;             /* 8005E3B9 */
extern s16 g_Fever2Unused;              /* 8005E3BA (Unknown: only cleared here) */
extern FeverStep *g_FeverMode2Scripts[3];   /* 8004F59C */
extern u8 g_Fever2FinaleOn;             /* 8004F5A8 (Unknown: set here, one Fever in four) */

extern s16 g_FeverCutCounter;           /* 8005E3BC */
extern s16 g_FeverCutPeriod;            /* 8004F648 */
extern s16 g_FeverCutStart;             /* 8004F64A */

extern VEC4 g_PracticeEye;              /* 8004F5B8 (0, 501, 2666) */
extern VEC4 g_ShortyPracticeEye;        /* 8004F5C8 */
extern VEC4 g_PracticeTarget;           /* 8004F5D8 (0, 501, 0) */
extern ShotRow g_ShortySoloRows[6];     /* 8004F5E8 (row - 1) * 2 + player */
extern ShotRow g_ShortyOtherRows[6];    /* 8004F618 */
extern u8 g_HeatFewerShots;             /* 801E71A0 stage 0 overlay */
extern u8 g_HeatShortList;              /* 801E71A1 stage 0 overlay */
extern s8 g_Stage11RowSlots[3];         /* 801EA090 stage 11 overlay */

/* ticks of the next `n` beats */
#define BEAT_TICKS(n) (g_BeatTimes[g_BeatIndex + (n) - 1] - g_BeatTimes[g_BeatIndex - 1])

/* 800156E8 Camera_FeverShots (Confirmed): Fever mode 1, every frame: a new shot of the winner each 8 beats, never the
 * same twice running; from beat 32 on the closing shot. Shorty's stage plays halves of its own paths. */
void Camera_FeverShots(s32 *winner, VEC4 *offset)
{
    s32 ticks;
    u32 shared, pick, slot;

    if (g_CamPrevFever == 0) {
        g_FeverLastPick = -1;
        g_FeverFinaleSide = *winner;
        g_FeverFinaleBeat = 0;
        g_FeverFinaleOn = (Random() & 3) == 0;
        switch (g_StageObject->kind) {
        case 5:
            g_FeverFirstSlot = 0;
            g_FeverSlotCount = 7;
            g_FeverFinaleSlot = 7;
            break;
        case 11:
            if (g_MatchWinner - 1 == (s8)(g_Stage11Side ^ 1)) {
                s32 length, opening;

                g_FeverFirstSlot = 14;
                g_FeverSlotCount = 2;
                length = BEAT_TICKS(32);
                opening = g_Stage11OpeningShot + 11;
                g_FeverFinaleSlot = 14;
                offset->flags = 0;
                Camera_PlaySlot(opening, length + length * 14 / 32, offset);
                return;
            }
            /* fall through */
        default:
            g_FeverFirstSlot = 1;
            g_FeverSlotCount = 6;
            g_FeverFinaleSlot = 0;
            break;
        }
    }
    if (g_StageObject->kind == 11 && g_MatchWinner - 1 != g_Stage11Side)
        return;
    if (g_StageObject->kind != 5 && g_StageObject->kind != 11 && g_FeverFinaleOn && g_ChartIntroBeats < g_BeatIndex)
        Camera_FeverFinaleCuts(g_FeverFinaleSide, &g_FeverFinaleBeat);
    if (g_BeatTick && (g_BeatIndex & 7) == 1 && g_ChartIntroBeats < g_BeatIndex) {
        shared = (g_StageObject->kind != 5) << 8;
        if (g_FeverLastPick < 0) {
            offset->x = 0;
            offset->y = g_DancerObjects[*winner][0]->height;
            offset->z = 0;
        } else
            Actor_GetCameraTarget(g_DancerObjects[*winner][0], offset);
        if (g_StageObject->kind != 11)
            CameraOffset_SetDefaultFlags(offset);
        else
            offset->flags = SHOT_FOLLOW;
        if (g_StageObject->kind == 5)
            offset->flags |= SHOT_FOLLOW;
        if (g_BeatIndex >= 32) {
            if (g_StageObject->kind == 5)
                Camera_PlaySlot(g_FeverFinaleSlot + (u16)((Random() & 1) + 0x100), -0x400, offset);
            else
                Camera_PlaySlot(shared | g_FeverFinaleSlot, -0x400, offset);
        } else {
            ticks = BEAT_TICKS(8);
            if (g_FeverLastPick < 0)
                pick = Random() % g_FeverSlotCount;
            else {
                pick = Random() % (g_FeverSlotCount - 1);
                if (g_FeverLastPick == pick)
                    pick++;
            }
            slot = g_FeverFirstSlot + pick;
            if (g_StageObject->kind == 5)
                Camera_PlayPathWindow(g_StageObject->paths[g_ShortyFeverWindows[slot][0]], 16, ticks,
                                      g_ShortyFeverWindows[slot][1], 8, offset);
            else
                Camera_PlaySlot(shared + slot, ticks, offset);
            g_FeverLastPick = pick;
        }
    }
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 293 of 325 words, same size, same instructions. Retail keeps offset, the step's address
 * and count in s2, s3, s4; here count comes first. About 4,000 forms were tried; do {} while (0)
 * around the switch and around the last five statements moves offset to s2 (313 words), step and count stay swapped. */
/* 80015BC0 Camera_FeverMode2Shots (Confirmed): the other Fever mode runs one of three scripts: who is in the picture
 * and for how many beats; after the script one closing shot. Player 2's shots are mirrored. */
void Camera_FeverMode2Shots(s32 *winner, VEC4 *offset)
{
    VEC4 middle;
    s32 ticks;
    u8 last_slot;
    int slot, count;
    s8 *last;
    int pick;

    if (g_CamPrevFever == 0) {
        pick = Random() % 3;
        g_Fever2Script = g_FeverMode2Scripts[pick];
        g_Fever2Step = 0;
        g_Fever2LastShort = -1;
        g_Fever2LastLong = -1;
        g_Fever2ShotBeat = 0;
        g_Fever2NextBeat = 0;
        g_Fever2Unused = 0;
        g_Fever2FinaleOn = (Random() & 3) == 0;
        if (*winner == -1) {
            g_Fever2Sides[0] = 0;
            g_Fever2Sides[1] = 1;
            g_Fever2Sides[2] = 2;
            g_Fever2Draw = 1;
        } else {
            g_Fever2Sides[0] = *winner;
            g_Fever2Sides[1] = (*winner + 1) % 2;
            g_Fever2Sides[2] = 2;
            g_Fever2Draw = 0;
        }
    }
    if (g_BeatTick && g_BeatIndex >= g_Fever2NextBeat && g_ChartIntroBeats < g_BeatIndex) {
        if (g_Fever2Script[g_Fever2Step].who == -1) {
            if (g_Fever2Draw) {
                if (g_StageObject->kind == 5)
                    last_slot = 21;
                else
                    last_slot = 10;
                offset->flags = 0;
            } else {
                if (g_StageObject->kind == 5)
                    last_slot = (Random() & 1) + 19;
                else
                    last_slot = (Random() & 1) + 8;
                Actor_GetCameraTarget(g_DancerObjects[g_Fever2Sides[g_Fever2Script[g_Fever2Step - 1].who]][0], offset);
                CameraOffset_SetDefaultFlags(offset);
                if (g_Fever2Script[g_Fever2Step - 1].who != 0)
                    offset->flags |= SHOT_MIRROR;
            }
            Camera_PlaySlot(last_slot | 0x100, -0x400, offset);
        } else {
            ticks = g_BeatTimes[g_BeatIndex - 1 + g_Fever2Script[g_Fever2Step].beats] - g_BeatTimes[g_BeatIndex - 1];
            switch (g_Fever2Script[g_Fever2Step].who) {
            case 0:
            case 1:
                Actor_GetCameraTarget(g_DancerObjects[g_Fever2Sides[g_Fever2Script[g_Fever2Step].who]][0], offset);
                CameraOffset_SetDefaultFlags(offset);
                if (g_Fever2Script[g_Fever2Step].who != 0)
                    offset->flags |= SHOT_MIRROR;
                break;
            case 2:
                *offset = g_ZeroVector;
                Camera_DancersMidpoint(&middle);
                offset->y = middle.y;
                offset->flags = SHOT_TARGET_Y;
                break;
            }
            if (g_Fever2Script[g_Fever2Step].beats == 4) {
                slot = g_StageObject->kind == 5 ? 11 : 0;
                count = 4;
                last = &g_Fever2LastShort;
            } else {
                slot = g_StageObject->kind == 5 ? 15 : 4;
                count = 4;
                last = &g_Fever2LastLong;
            }
            if (*last < 0)
                slot += Random() % count;
            else {
                slot += Random() % (count - 1);
                if (slot == *last)
                    slot++;
            }
            Camera_PlaySlot(slot | 0x100, ticks, offset);
            *last = slot;
            g_Fever2ShotBeat = g_BeatIndex;
            g_Fever2NextBeat = g_BeatIndex + g_Fever2Script[g_Fever2Step].beats;
            g_Fever2Step++;
        }
    }
}

/* 80016BA8 Camera_StartDance (Confirmed): the intro flight is over: half a second of straight move to the first rail
 * view, or, in practice and Dance View, to a fixed view from the front. */
void Camera_StartDance(void)
{
    if (g_GameType == 5)
        return;
    if ((u16)(g_GameType - 3) >= 3) {
        if (g_StageObject->kind == 5) {
            MATRIX m;

            Stage_GetRigInverse(&m);
            Stage_ToRigLocal(&m, &g_CameraPos, &g_CameraPos);
            Stage_ToRigLocal(&m, &g_CamTarget, &g_CamTarget);
        }
        g_CamGoalEye = g_CameraPos;
        g_CamGoalTarget = g_CamTarget;
        Camera_StartTrack(1, 0, -1);
        Camera_UpdateRailGoal(0, 0);
        if (g_StageObject->kind == 11 && g_Stage11Side == 0) {
            g_CamGoalEye.x = -g_CamGoalEye.x;
            g_CamGoalTarget.x = -g_CamGoalTarget.x;
        }
        Camera_BlendTo(30, &g_CamGoalEye, &g_CamGoalTarget);
    } else if (g_StageObject->kind == 11 && (u16)(g_GameType - 3) < 2) {
        VEC4 eye, target;

        eye.x = 0;
        eye.y = 2436;
        eye.z = 6120;
        target.x = 0;
        target.y = 1000;
        target.z = 0;
        if (g_ActiveSide != 0) {
            eye.x = 0;
            target.x = 0;
        }
        Camera_BlendTo(30, &eye, &target);
    } else if (g_StageObject->kind == 5) {
        MATRIX m;

        Stage_GetRigInverse(&m);
        Stage_ToRigLocal(&m, &g_CameraPos, &g_CameraPos);
        Stage_ToRigLocal(&m, &g_CamTarget, &g_CamTarget);
        Camera_BlendTo(30, &g_ShortyPracticeEye, &g_PracticeTarget);
    } else
        Camera_BlendTo(30, &g_PracticeEye, &g_PracticeTarget);
}

/* 80016E0C Camera_StartSectionShot (Confirmed): the song changed from one section to the next. Both dance or nobody:
 * back to the rail. A solo: a random path of the stage around the dancer, stretched over the solo (8, 16 or 20 beats). */
void Camera_StartSectionShot(VEC4 *offset)
{
    int side;
    s32 ticks;
    u8 slot, base;
    s8 count;
    u32 turn;
    int pick;

    turn = g_SectionTurn;
    ticks = g_BeatTimes[0];                             /* every solo sets its own; the early load is in the bytes */
    switch (turn) {
    case 0:
    case 3:
        if (g_StageEventCam.active)
            break;
        if (turn == 0 && (g_StageObject->kind == 7 || g_StageObject->kind == 8))
            break;
        switch (g_CamIntroState) {
        case 3:
            Camera_StartTrack(1, 0, -1);
            break;
        case 2:
            g_CamIntroState = 3;
            g_CamMode = 2;
            break;
        default:
            g_CamIntroState = 3;
            Camera_StartTrack(1, 0, -1);
            g_CamHomeEye = g_CameraPos;
            g_CamHomeTarget = g_CamTarget;
            break;
        }
        break;
    case 1:
    case 2:
        side = turn != 1;
        if (g_StageEventCam.active)
            Camera_EndStageEvent();
        if (side == 0 && g_CamP1SoloCount < 2)
            g_CamP1SoloCount++;
        if (g_StageObject->kind != 11) {
            switch (g_StageObject->kind) {
            case 5:
                if (g_SectionBeatsLeft < 9) {
                    ticks = BEAT_TICKS(8);
                    count = 7;
                    slot = Random() % count + 4;
                } else {
                    count = 7;
                    ticks = BEAT_TICKS(16);
                    if (g_SectionNoRow)
                        slot = Random() % count + 4;
                    else {
                        u8 *allowed;
                        int i, row;

                        if (g_SectionFollowup == 0 || g_SectionFollowup == g_SectionFollowupTurn) {
                            allowed = g_ShortySoloRows[(g_SectionRow - 1) * 2 + g_SectionTurn - 1].allowed;
                        } else {
                            allowed = g_ShortyOtherRows[(g_SectionRow - 1) * 2 + g_SectionFollowup - 1].allowed;
                        }
                        count = ((s8 *)allowed)[-1];
                        slot = Random() % count;
                        for (i = 0; i <= slot; i++)
                            if (allowed[i] == 0)
                                slot++;
                        slot += 4;
                    }
                }
                break;
            case 0:
                if (g_SectionBeatsLeft < 9) {
                    ticks = BEAT_TICKS(8);
                    count = 6;
                    slot = Random() % count + 15;
                } else {
                    count = 10;
                    if (g_HeatShortList)
                        count = 7;
                    if (g_HeatFewerShots)
                        count -= 2;
                    if (g_SectionBeatsLeft < 17)
                        ticks = BEAT_TICKS(16);
                    else
                        ticks = BEAT_TICKS(20);
                    slot = Random() % count;
                    if (g_HeatFewerShots) {
                        if (slot >= 2)
                            slot++;
                        if (slot >= 6)
                            slot++;
                    }
                    if (slot >= 5)
                        slot++;
                    slot += 4;
                }
                break;
            case 3:
                if (g_SectionBeatsLeft < 9) {
                    ticks = BEAT_TICKS(8);
                    count = 5;
                    slot = Random() % count + 15;
                } else {
                    count = 8;
                    if (g_SectionBeatsLeft < 17)
                        ticks = BEAT_TICKS(16);
                    else
                        ticks = BEAT_TICKS(20);
                    slot = Random() % count + 4;
                }
                break;
            default:
                if (g_SectionBeatsLeft < 9) {
                    base = 15;
                    ticks = BEAT_TICKS(8);
                    count = 6;
                } else {
                    base = 4;
                    count = 11;
                    if (g_SectionBeatsLeft < 17)
                        ticks = BEAT_TICKS(16);
                    else
                        ticks = BEAT_TICKS(20);
                }
                slot = base + Random() % count;
                break;
            }
            Actor_GetCameraTarget(g_DancerObjects[side][0], offset);
            CameraOffset_SetDefaultFlags(offset);
            if (side == 1)
                offset->flags |= SHOT_MIRROR;
        } else if (side == g_Stage11Side) {
            if (g_SectionBeatsLeft < 9) {
                ticks = BEAT_TICKS(8);
                count = 4;
            } else {
                ticks = BEAT_TICKS(16);
                count = 4;
            }
            slot = Random() % count + 10;
            if (side == 0)
                offset->flags |= SHOT_MIRROR;
            offset->flags = SHOT_TARGET_Y | SHOT_EYE_Y;
            Actor_GetCameraTarget(g_DancerObjects[side][0], offset);
            offset->z = 0;
            offset->x = 0;
        } else {
            if (g_SectionBeatsLeft < 9) {
                ticks = BEAT_TICKS(8);
                count = 3;
                slot = Random() % count + 1;
            } else {
                ticks = BEAT_TICKS(16);
                if (g_SectionFollowup) {
                    if (g_SectionRandomSlot == 0)
                        pick = 1;
                    else
                        pick = Random() % 3 + 1;
                } else
                    pick = g_Stage11RowSlots[g_SectionRow - 1] + 1;
                slot = pick;
            }
            offset->flags = 0;
            if (side != 0)
                offset->flags = SHOT_MIRROR;
        }
        Camera_PlaySlot(slot, ticks, offset);
        break;
    }
}

/* 800176C0 Camera_FeverFinaleCuts (Confirmed): the strobe of one Fever in four. Beats 29 to 31 cut once each and
 * measure the length of a beat; during beat 32 a cut comes six times. */
void Camera_FeverFinaleCuts(s16 side, s16 *beat)
{
    if (g_BeatIndex == 32) {
        g_FeverCutCounter++;
        if (g_FeverCutCounter % g_FeverCutPeriod == 0) {
            Camera_Reset();
            Camera_RandomOrbitCut(side);
        }
    } else if (g_BeatTick && g_BeatIndex >= 29 && g_BeatIndex < 32) {
        if (*beat == 0) {
            *beat = g_BeatIndex;
            g_FeverCutStart = g_FrameCounter;
        } else if (g_BeatIndex == *beat + 1) {
            g_FeverCutPeriod = (u32)(g_FrameCounter - g_FeverCutStart) / 6 + 1;
            if (g_FeverCutPeriod == 0)
                g_FeverCutPeriod = 1;
            g_FeverCutCounter = 0;
        }
        Camera_Reset();
        Camera_RandomOrbitCut(side);
    }
}
