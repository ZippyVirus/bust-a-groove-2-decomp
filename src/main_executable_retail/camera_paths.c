/*
 * camera_paths.c -- recorded camera flights of a match (Main Executable, USA).
 *
 * A stage brings a list of paths; a path is a list of keys (eye, target, roll). "Playing a slot" means: pick path
 * number `slot`, then every frame sample the two keys around the current time and blend them linearly. The same paths
 * serve differently sized stages: the sampled eye and target are scaled by a table value (0x100 = 1.0) per slot.
 *
 * DECOMPILED from the USA bytes; behaviour checked by tools/main_exe_diff.py (tools/main_exe_units/camera_paths.py),
 * byte match in decomp/main_executable/byte_match.csv.
 */
#include "camera_state.h"

extern u16 g_HeatShotScale[27];         /* 8004F324 stage 0, its own paths */
extern u16 g_Stage3ShotScale[27];       /* 8004F35C */
extern u16 g_Stage7ShotScale[27];       /* 8004F394 */
extern u16 g_HeatFeverScale[7];         /* 8004F3CC stage 0, Fever mode 1 */
extern u16 g_Stage3FeverScale[7];       /* 8004F3DC */
extern u16 g_HeatFever2Scale[11];       /* 8004F3EC stage 0, the other Fever mode */
extern u16 g_Stage3Fever2Scale[11];     /* 8004F404 */

/* 800140EC Records_IndexPointers (Confirmed): a list of blocks {u32 size; data}, ended by size 0, becomes an array of
 * data pointers. Returns how many. */
int Records_IndexPointers(u32 *list, u32 **index)
{
    int n = 0;
    u32 size;

    while ((size = *list++) != 0) {
        *index++ = list;
        list += size >> 2;
        n++;
    }
    return n;
}

/* 80014124 CameraPath_ReadKey (Confirmed): one key of a path. Four key formats: eye / eye + target / eye + roll / all. */
void CameraPath_ReadKey(s16 *k, int key, VEC4 *eye, VEC4 *target, s32 *roll, u8 mirror)
{
    int lens = PATH_LENS(k);
    u32 format;

    if (lens != 0)
        g_GeomScreenH = lens;
    format = PATH_FORMAT(k);
    if (!(format & 1)) {
        target->x = k[2];
        target->y = k[3];
        target->z = k[4];
        k += 5;
    } else
        k += 2;
    switch (format) {
    case 0:
        k += key * 3;
        eye->x = k[0];
        eye->y = k[1];
        eye->z = k[2];
        *roll = 0;
        break;
    case 1:
        k += key * 6;
        eye->x = k[0];
        eye->y = k[1];
        eye->z = k[2];
        target->x = k[3];
        target->y = k[4];
        target->z = k[5];
        *roll = 0;
        break;
    case 2:
        k += key * 4;
        eye->x = k[0];
        eye->y = k[1];
        eye->z = k[2];
        *roll = k[3];
        break;
    default:
        k += key * 7;
        eye->x = k[0];
        eye->y = k[1];
        eye->z = k[2];
        target->x = k[3];
        target->y = k[4];
        target->z = k[5];
        *roll = k[6];
        break;
    }
    if (mirror) {
        eye->x = -eye->x;
        target->x = -target->x;
    }
}

/* 80014300 Camera_PlayPathUnscaled (Confirmed): a path that belongs to no slot table, at scale 1.0. */
void Camera_PlayPathUnscaled(CamPath *path, s32 speed, VEC4 *offset)
{
    g_CamPathScale = 0x100;
    Camera_PlayPath(path, speed, offset);
}

/* 80014328 Camera_PlaySlot (Confirmed): slots below 0x100 are the stage's own paths, from 0x100 on the shared list
 * (the Fever package). Stages 0, 3 and 7 scale their paths per slot, stage 11 its paths of Fever mode 1 by 0x299. */
void Camera_PlaySlot(u32 slot, s32 speed, VEC4 *offset)
{
    u16 scale = 0x100;

    if (slot < 0x100) {
        switch (g_StageObject->kind) {
        case 0:
            if (slot < 27)
                scale = g_HeatShotScale[slot];
            break;
        case 3:
            if (slot < 27)
                scale = g_Stage3ShotScale[slot];
            break;
        case 7:
            if (slot < 27)
                scale = g_Stage7ShotScale[slot];
            break;
        }
    } else if (g_FeverMode == 1) {
        switch (g_StageObject->kind) {
        case 0:
            if (slot - 0x100 < 7)
                scale = g_HeatFeverScale[slot - 0x100];
            break;
        case 3:
            if (slot - 0x100 < 7)
                scale = g_Stage3FeverScale[slot - 0x100];
            break;
        case 11:
            scale = 0x299;
            break;
        }
    } else {
        switch (g_StageObject->kind) {
        case 0:
            if (slot - 0x100 < 11)
                scale = g_HeatFever2Scale[slot - 0x100];
            break;
        case 3:
            if (slot - 0x100 < 11)
                scale = g_Stage3Fever2Scale[slot - 0x100];
            break;
        }
    }
    g_CamPathScale = scale;
    if (slot < 0x100)
        Camera_PlayPath(g_StageObject->paths[slot], speed, offset);
    else
        Camera_PlayPath(g_SharedPathList->paths[slot - 0x100], speed, offset);
}

/* 8001467C Camera_PlayPath (Confirmed): with a path, start it: speed > 0 = play it whole in `speed` ticks, otherwise
 * -speed is the time step per tick (0x400 = a quarter key). Without one, advance the running path by one frame. */
void Camera_PlayPath(CamPath *path, s32 speed, VEC4 *offset)
{
    VEC4 eye, target;
    u32 frac;
    s32 roll;
    u8 mirror = 0;

    if (path != 0) {
        g_CamMode = 1;
        g_CamPath = path;
        g_CamPathTime = 0;
        if (speed > 0)
            g_CamPathStep = (PATH_COUNT(path) << 12) / speed;
        else
            g_CamPathStep = -speed;
        g_CamPathOffset = *offset;
        return;
    }
    if (g_CamPathOffset.flags & SHOT_MIRROR)
        mirror = 1;
    frac = g_CamPathTime & 0xFFF;
    if (frac == 0 || PATH_COUNT(g_CamPath) - 1 <= (g_CamPathTime >> 12)) {
        CameraPath_SampleKey(g_CamPath, g_CamPathTime >> 12, mirror);
    } else {
        CameraPath_SampleKey(g_CamPath, g_CamPathTime >> 12, mirror);
        eye = g_CameraPos;
        target = g_CamTarget;
        roll = g_CameraRoll;
        CameraPath_SampleKey(g_CamPath, (g_CamPathTime >> 12) + 1, mirror);
        LoadAverage12(&eye, &g_CameraPos, 0x1000 - frac, frac, &g_CameraPos);
        LoadAverage12(&target, &g_CamTarget, 0x1000 - frac, frac, &g_CamTarget);
        g_CameraRoll = (s32)(roll * (0x1000 - frac) + g_CameraRoll * frac) >> 12;
    }
    g_CamPathTime += g_CamPathStep * g_FrameStep;
    if ((g_CamPathTime >> 12) >= PATH_COUNT(g_CamPath)) {
        g_CamMode = 0;
        g_CamPath = 0;
    }
    if (g_CamPathOffset.flags != 0) {
        if (g_CamPathOffset.flags & SHOT_EYE_X)
            g_CameraPos.x += g_CamPathOffset.x;
        if (g_CamPathOffset.flags & SHOT_EYE_Y)
            g_CameraPos.y += g_CamPathOffset.y;
        if (g_CamPathOffset.flags & SHOT_EYE_Z)
            g_CameraPos.z += g_CamPathOffset.z;
        if (g_CamPathOffset.flags & SHOT_TARGET_X)
            g_CamTarget.x += g_CamPathOffset.x;
        if (g_CamPathOffset.flags & SHOT_TARGET_Y)
            g_CamTarget.y += g_CamPathOffset.y;
        if (g_CamPathOffset.flags & SHOT_TARGET_Z)
            g_CamTarget.z += g_CamPathOffset.z;
        if (g_CamPathOffset.flags & SHOT_LIFT)
            g_CamTarget.y += g_CamTargetLift;
    }
    if (g_SectionTurn != 1 && g_SectionTurn != 2 && g_StageEventCam.active)
        Camera_ApplyEventLookTarget();
    Camera_LookAt(&g_CamTarget);
}

/* 800166EC Camera_PlayPathWindow (Confirmed): plays only the part [start, start + len) of a path cut into `parts`
 * equal pieces, in `ticks` ticks (0 or less: -ticks is the step). */
void Camera_PlayPathWindow(CamPath *path, s32 parts, s32 ticks, s32 start, s32 len, VEC4 *offset)
{
    int count;

    if (start + len > parts || path == 0)
        return;
    count = PATH_COUNT(path);
    g_CamMode = 1;
    g_CamPathOffset.x = offset->x;
    g_CamPathOffset.y = offset->y;
    g_CamPathOffset.z = offset->z;
    g_CamPathOffset.flags = offset->flags;
    g_CamPath = path;
    if (ticks > 0) {
        g_CamPathStep = (count << 12) * len / parts / ticks;
        g_CamPathTime = (count << 12) * start / parts;
    } else {
        g_CamPathStep = -ticks;
        g_CamPathTime = start * (count << 12) / parts;
    }
}

/* 80016808 CameraOffset_SetDefaultFlags (Confirmed): the offset moves eye and target, except on stage 11. */
void CameraOffset_SetDefaultFlags(VEC4 *offset)
{
    if (g_StageObject->kind != 11)
        offset->flags = SHOT_FOLLOW;
}

/* 8001789C CameraPath_SampleKey (Confirmed): one key into the live eye, target and roll, scaled for the slot. */
void CameraPath_SampleKey(CamPath *path, int key, u8 mirror)
{
    s32 roll;

    CameraPath_ReadKey((s16 *)path, key, &g_CameraPos, &g_CamTarget, &roll, mirror);
    g_CameraRoll = roll;
    Camera_ScaleEyeTarget(g_CamPathScale);
}

/* 800178F0 Camera_ScaleEyeTarget (Confirmed): eye and target times scale / 256. */
void Camera_ScaleEyeTarget(s16 scale)
{
    g_CameraPos.x = g_CameraPos.x * scale >> 8;
    g_CameraPos.y = g_CameraPos.y * scale >> 8;
    g_CameraPos.z = g_CameraPos.z * scale >> 8;
    g_CamTarget.x = g_CamTarget.x * scale >> 8;
    g_CamTarget.y = g_CamTarget.y * scale >> 8;
    g_CamTarget.z = g_CamTarget.z * scale >> 8;
}
