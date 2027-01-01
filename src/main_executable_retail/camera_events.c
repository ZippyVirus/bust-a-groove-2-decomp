/*
 * camera_events.c -- shots for stage events, the moving stage rig, and the full-screen fade (Main Executable, USA).
 *
 * A stage event (a prop that does something) may ask for the camera: a path, a slow move towards a point, or a fixed
 * eye. Some stages move as a whole (the "rig", a matrix in the stage object); world points are then turned into the
 * rig's frame with its inverse: p' = R^T (p - t).
 *
 * DECOMPILED from the USA bytes; behaviour checked by tools/main_exe_diff.py (tools/main_exe_units/camera_events.py),
 * byte match in decomp/main_executable/byte_match.csv.
 */
#include "camera_state.h"

typedef struct { unsigned addr : 24, len : 8; } P_TAG;
typedef struct { u32 tag; u8 r, g, b, code; s16 x, y, w, h; } TILE;
typedef struct { u32 tag, code; } DR_TPAGE;
#define addPrim(ot, p) (((P_TAG *)(p))->addr = ((P_TAG *)(ot))->addr, ((P_TAG *)(ot))->addr = (u32)(p))

extern u8 *g_PrimNext;                  /* 80052E10 */
extern u32 *g_OrderingTable;            /* 8006EE88 */

void SetTile(TILE *p);                                                          /* 8004AEEC libgpu */
void SetSemiTrans(void *p, int on);                                             /* 8004AD9C libgpu */
int GetTPage(int tp, int abr, int x, int y);                                    /* 8004ACFC libgpu */
void SetDrawTPage(DR_TPAGE *p, int dfe, int dtd, int tpage);                    /* 8004AF6C libgpu */

/* 80017DE8 Camera_ConcatTargetInverse (Confirmed): the camera matrix times the inverse of `target`. Only m[0][2] and
 * m[2][0] change sign, which transposes a turn about the y axis. */
void Camera_ConcatTargetInverse(MATRIX *target)
{
    VEC4 t;
    MATRIX m;

    Copy32Bytes(&m, target);
    t.x = -m.t[0];
    t.y = -m.t[1];
    t.z = -m.t[2];
    m.m[0][2] = -m.m[0][2];
    m.m[2][0] = -m.m[2][0];
    ApplyMatrixLV(&m, &t, &t);
    m.t[0] = t.x;
    m.t[1] = t.y;
    m.t[2] = t.z;
    CompMatrix(&g_CameraRot, &m, &g_CameraRot);
}

/* 80017E8C Stage_GetRigInverse (Confirmed): the rig's rotation, transposed. */
void Stage_GetRigInverse(MATRIX *out)
{
    TransposeMatrix(&g_StageObject->rig, out);
}

/* 80017EB8 Stage_ToRigLocal (Confirmed): a world point in the rig's frame. */
void Stage_ToRigLocal(MATRIX *inverse, VEC4 *in, VEC4 *out)
{
    VEC4 v;

    v.x = in->x - g_StageObject->rig.t[0];
    v.y = in->y - g_StageObject->rig.t[1];
    v.z = in->z - g_StageObject->rig.t[2];
    ApplyMatrixLV(inverse, &v, out);
}

/* 80018088 Camera_ClearStageEvent (Confirmed) */
void Camera_ClearStageEvent(void)
{
    g_StageEventCam.active = 0;
    g_StageEventCamBusy = 0;
    g_StageEventCam.keep_view = 0;
    g_StageEventCam.end_beat = 0;
    g_StageEventCam.orbit = 0;
    g_StageEventCam.goal_eye = g_ZeroVector;
    g_StageEventCam.goal_target = g_ZeroVector;
}

/* 800180E4 Camera_StartStageEventShot (Confirmed): the shot a stage event asks for. Type 0: a path, over the event's
 * length. 1..4: move towards the event from a distance. 5: stand at the last key of a path. */
void Camera_StartStageEventShot(VEC4 *offset)
{
    VEC4 target;
    s32 roll;
    s32 ticks;

    switch (g_StageEventShotType) {
    case 0:
        offset->flags = 0;
        ticks = g_BeatTimes[g_BeatIndex - 1 + (g_StageEventLen >> 8)] - g_BeatTimes[g_BeatIndex - 1];
        Camera_PlaySlot(g_StageEventSlot, ticks, offset);
        break;
    case 5:
        CameraPath_ReadKey((s16 *)g_StageObject->paths[g_StageEventSlot], PATH_COUNT(g_StageObject->paths[g_StageEventSlot]) - 1,
                           &g_CameraPos, &target, &roll, 0);
        g_CamMode = 0;
        break;
    case 1:
        g_StageEventCam.orbit = 1200;
        Camera_SetEventLookGoal();
        Camera_StartTrack(3, 0, -1);
        break;
    case 2:
        g_StageEventCam.orbit = 300;
        Camera_SetEventLookGoal();
        Camera_StartTrack(3, 0, -1);
        break;
    case 3:
        g_StageEventCam.orbit = 600;
        Camera_SetEventLookGoal();
        Camera_StartTrack(3, 0, -1);
        break;
    case 4:
        g_StageEventCam.orbit = 800;
        Camera_SetEventLookGoal();
        Camera_StartTrack(3, 0, -1);
        break;
    }
    if (g_StageObject->kind == 3 || g_StageObject->kind == 5 || (g_StageObject->kind == 10 && g_StageEventCue == 2)
        || (g_StageObject->kind == 4 && g_StageEventCue == 3))
        g_StageEventCam.keep_view = 0;
    else
        g_StageEventCam.keep_view = 1;
    g_StageEventCam.active = 1;
    g_StageEventCamBusy = 1;
    g_StageEventCam.end_beat = g_BeatIndex + (g_StageEventLen >> 8);
    g_StageEventCam.no_rig = g_StageEventNoRig == 1;
}

/* 8001834C Camera_ApplyEventLookTarget (Confirmed): look at the event's point, if it gave one. */
void Camera_ApplyEventLookTarget(void)
{
    if (g_StageLookTarget.pad != 0) {
        g_CamTarget.x = g_StageLookTarget.x;
        g_CamTarget.y = g_StageLookTarget.y;
        g_CamTarget.z = g_StageLookTarget.z;
    }
}

/* 8001838C Camera_SetEventLookGoal (Confirmed): the event's point, otherwise the middle between the dancers. */
void Camera_SetEventLookGoal(void)
{
    if (g_StageLookTarget.pad != 0) {
        g_StageEventCam.goal_target.x = g_StageLookTarget.x;
        g_StageEventCam.goal_target.y = g_StageLookTarget.y;
        g_StageEventCam.goal_target.z = g_StageLookTarget.z;
    } else
        Camera_DancersMidpoint(&g_StageEventCam.goal_target);
}

/* 800183E8 Camera_UpdateStageEvent (Confirmed): the event's shot ends after its last beat, or when an attack takes
 * the camera. */
void Camera_UpdateStageEvent(void)
{
    if (g_BeatIndex > g_StageEventCam.end_beat || g_CamAttackOwner != 0)
        Camera_EndStageEvent();
}

/* 80018434 Camera_EndStageEvent (Confirmed): hands the camera back; turn 0xFF makes the director choose a new shot. */
void Camera_EndStageEvent(void)
{
    MATRIX m;

    if (g_StageEventCam.no_rig) {
        Stage_GetRigInverse(&m);
        Stage_ToRigLocal(&m, &g_CameraPos, &g_CameraPos);
        Stage_ToRigLocal(&m, &g_CamTarget, &g_CamTarget);
        if (!g_StageEventCam.keep_view) {
            g_CameraRoll = 0;
            g_CameraPos = g_CamGoalEye;
            g_CamTarget = g_CamGoalTarget;
        }
    }
    g_StageEventCam.active = 0;
    g_StageEventCamBusy = 0;
    g_StageEventCam.end_beat = 0;
    g_CamPrevTurn = 0xFF;
    g_CamPrevSectionBeats = g_SectionBeatsLeft;
}

/* 80018560 ScreenFade_Reset (Confirmed) */
void ScreenFade_Reset(void)
{
    g_ScreenFade.flash_beat = 0;
    g_ScreenFade.blend = 0;
    g_ScreenFade.speed = 0;
    g_ScreenFade.level = 0;
    g_ScreenFade.mode = 0;
    g_ScreenFade.pad = 0;
}

/* 80018584 ScreenFlash_Start (Confirmed): a flash: white is added to the picture, brighter for four frames,
 * and gone in the fifth. */
void ScreenFlash_Start(void)
{
    g_ScreenFade.blend = 1;
    g_ScreenFade.speed = 54;
    g_ScreenFade.level = 0;
    g_ScreenFade.mode = 2;
}

/* 800185AC ScreenFade_Update (Confirmed): mode 1 lowers the level to 0, 2 raises it and clears it when it
 * passes 0x100, 3 holds it. */
void ScreenFade_Update(void)
{
    switch (g_ScreenFade.mode) {
    case 1:
        g_ScreenFade.level -= g_ScreenFade.speed;
        if (g_ScreenFade.level <= 0) {
            g_ScreenFade.mode = 0;
            g_ScreenFade.level = 0;
        }
        ScreenFade_Draw(g_ScreenFade.level);
        break;
    case 2:
        g_ScreenFade.level += g_ScreenFade.speed;
        if (g_ScreenFade.level >= 0x100) {
            g_ScreenFade.mode = 0;
            g_ScreenFade.level = 0;
        }
        ScreenFade_Draw(g_ScreenFade.level);
        break;
    case 3:
        ScreenFade_Draw(g_ScreenFade.level);
        break;
    }
}

/* 80018680 ScreenFade_Draw (Confirmed): a grey 512 x 240 tile over the screen, blended by g_ScreenFade.blend
 * (1 = added). The draw-mode packet goes in front of it in the ordering table. */
void ScreenFade_Draw(s16 level)
{
    u8 *p = g_PrimNext;
    DR_TPAGE *page = (DR_TPAGE *)p;

    p += sizeof(DR_TPAGE);
    g_PrimNext = p + sizeof(TILE);
    SetTile((TILE *)p);
    SetSemiTrans(p, 1);
    ((TILE *)p)->r = level;
    ((TILE *)p)->g = level;
    ((TILE *)p)->b = level;
    ((TILE *)p)->x = 0;
    ((TILE *)p)->y = 0;
    ((TILE *)p)->w = 512;
    ((TILE *)p)->h = 240;
    addPrim(g_OrderingTable, p);
    SetDrawTPage(page, 0, 0, GetTPage(0, g_ScreenFade.blend, 0, 0));
    addPrim(g_OrderingTable, page);
}
