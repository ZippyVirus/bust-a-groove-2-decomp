/*
 * camera_motion.c -- the live match camera (Main Executable, USA): where the dancers are, and the movements that are
 * not recorded paths: hold, rail tracking, linear blend, shake and random orbit cuts.
 *
 * Easing used everywhere: each frame the camera covers 1/8 of the distance left to its goal (x += (goal - x) >> 3),
 * so it starts fast and settles softly.
 *
 * DECOMPILED from the USA bytes; behaviour checked by tools/main_exe_diff.py (tools/main_exe_units/camera_motion.py),
 * byte match in decomp/main_executable/byte_match.csv.
 */
#include "camera_state.h"

int rand(void);                                                                 /* 8004B5DC libc */

/* 80013FC4 Actor_GetWorldCenter (Confirmed): the dancer's root; for the two pairs (characters 10 and 14) the middle
 * between the dancer and the companion. */
void Actor_GetWorldCenter(Actor *actor, VEC4 *out)
{
    Actor *mate;

    if (actor->character == 10 || actor->character == 14) {
        mate = g_DancerObjects[actor->side][1];
        out->x = (actor->root[0] + mate->root[0]) >> 1;
        out->y = (actor->root[1] + mate->root[1]) >> 1;
        out->z = (actor->root[2] + mate->root[2]) >> 1;
    } else {
        out->x = actor->root[0];
        out->y = actor->root[1];
        out->z = actor->root[2];
    }
}

/* 80014068 Actor_GetCameraTarget (Confirmed): the point a shot of this dancer looks at: its centre, with the height
 * averaged with the standing height and raised by a per-character share of it. */
void Actor_GetCameraTarget(Actor *actor, VEC4 *out)
{
    u8 lift;

    Actor_GetWorldCenter(actor, out);
    out->y = (out->y + actor->height) >> 1;
    lift = g_CharTargetLift[actor->character];
    if (lift != 0)
        out->y += actor->height * lift >> 4;
}

/* 8001452C Camera_StartTrack (Confirmed): tracking mode `sub` at scale 1.0. */
void Camera_StartTrack(s32 sub, s32 unused, s32 side)
{
    g_CamPathScale = 0x100;
    Camera_Track(sub);
    g_CamTrackSide = side;
}

/* 80014564 Camera_BlendTo (Confirmed) */
void Camera_BlendTo(s32 ticks, VEC4 *eye, VEC4 *target)
{
    Camera_Blend(ticks, eye, target);
}

/* 80014584 Camera_Reset (Confirmed): the home view, held. */
void Camera_Reset(void)
{
    g_CamPathScale = 0x100;
    g_CamMode = 0;
    g_CamPath = 0;
    g_CamTrackSub = 0;
    g_CameraPos = g_CamHomeEye;
    g_CamTarget = g_CamHomeTarget;
    Camera_LookAt(&g_CamTarget);
    g_CameraRoll = 0;
}

/* 80014628 Camera_HoldUpdate (Confirmed): mode 0; only a stage event outside the solos can turn the view. */
void Camera_HoldUpdate(void)
{
    if (g_SectionTurn != 1 && g_SectionTurn != 2 && g_StageEventCam.active) {
        Camera_ApplyEventLookTarget();
        Camera_LookAt(&g_CamTarget);
    }
}

/* 80014A6C Camera_Track (Confirmed): mode 2. sub != 0 starts it (1 rail, 2 close-up, 3 stage event), 0 runs a frame.
 * The rail is one of three paths; the camera does not fly along it but stands where the score difference puts it. */
void Camera_Track(s32 sub)
{
    VEC4 centre;
    u8 pick, slot;
    s32 t;

    if (sub != 0) {
        g_CamMode = 2;
        g_CamTrackSub = sub;
        g_CamTrackTimer = 0;
        switch (sub) {
        case 1:
            pick = Camera_NextRailSlot();
            g_CamRailActive = 1;
            slot = pick + g_CamRailBase;
            g_CamRailFlip = 0;
            if (g_StageObject->kind == 11) {
                if (g_Stage11Side == 0)
                    g_CamRailFlip = 1;
            } else if (g_CamIntroState == 3 && g_StageObject->kind != 5 && pick == 2)
                g_CamRailFlip = Random() & 1;
            g_CamRailPath = g_StageObject->paths[slot];
            if (g_CamPrevTurn == 0xFF && g_StageEventCam.keep_view)
                break;
            g_CameraPos = g_CamGoalEye;
            g_CamTarget = g_CamGoalTarget;
            break;
        case 3:
            g_StageEventCam.goal_eye.x = g_CamHomeEye.x;
            g_StageEventCam.goal_eye.y = g_CamHomeEye.y;
            g_StageEventCam.goal_eye.z = g_CamHomeEye.z + g_StageEventCam.orbit * 4;
            break;
        }
        return;
    }
    if (g_CamTrackTimer + g_FrameStep >= 0)
        g_CamTrackTimer += g_FrameStep;
    switch (g_CamTrackSub) {
    case 1:
        if (g_CamAttackOwner == 0) {
            if (g_CamPreSoloBeat != 0 && g_ChartIntroBeats < g_BeatIndex && g_BeatTick
                && g_BeatIndex >= g_CamPreSoloBeat + 2)
                Camera_RandomOrbitCut(g_NextSectionType - 1);
            if (g_ScreenFade.flash_beat != 0 && g_ChartIntroBeats < g_BeatIndex && g_BeatFlash
                && g_BeatIndex >= g_ScreenFade.flash_beat + 1)
                ScreenFlash_Start();
        }
        if (g_CamPreSoloBeat == 0 || g_CamAttackOwner != 0) {
            Camera_UpdateRailGoal(g_Score[1] - g_Score[0], g_CamRailFlip);
            if (g_CamAttackOwner != 0)
                Camera_UpdateAttackTarget();
            Camera_EaseToGoal();
            Camera_UpdateGoalDistance();
            Camera_LookAt(&g_CamTarget);
        }
        break;
    case 2:
        t = g_CamTrackTimer * 16;
        if (t > 0x800)
            t = 0x800;
        if (g_CamTrackSide == 0) {
            g_CameraPos.x = -0x140;
            g_CameraPos.y = 0x2F0;
            g_CameraPos.z = 0xFA0;
        } else {
            g_CameraPos.x = 0x140;
            g_CameraPos.y = 0x2F0;
            g_CameraPos.z = 0xFA0;
        }
        Actor_GetCameraTarget(g_DancerObjects[g_CamTrackSide][0], &centre);
        LoadAverage12(&g_CameraPos, &centre, 0x1000 - t, t, &g_CameraPos);
        Camera_LookAt(&centre);
        break;
    case 3:
        if (g_StageEventCam.active) {
            g_CamTarget.x += (g_StageEventCam.goal_target.x - g_CamTarget.x) >> 3;
            g_CameraPos.x += (g_StageEventCam.goal_eye.x - g_CameraPos.x) >> 3;
            g_CameraPos.y += (g_StageEventCam.goal_eye.y - g_CameraPos.y) >> 3;
            g_CameraPos.z += (g_StageEventCam.goal_eye.z - g_CameraPos.z) >> 3;
            g_CamTarget.y += (g_StageEventCam.goal_target.y - g_CamTarget.y) >> 3;
            g_CamTarget.z += (g_StageEventCam.goal_target.z - g_CamTarget.z) >> 3;
        }
        Camera_LookAt(&g_CamTarget);
        break;
    }
}

/* 80014F54 Camera_Blend (Confirmed): mode 4. ticks != 0 starts a straight move of eye and target to the given points,
 * 0 runs a frame of it; at the end the camera holds. */
void Camera_Blend(s32 ticks, VEC4 *eye, VEC4 *target)
{
    s32 t;

    if (ticks != 0) {
        g_CamBlendFromEye = g_CameraPos;
        g_CamBlendFromTarget = g_CamTarget;
        g_CamMode = 4;
        g_CamBlendTicks = ticks;
        g_CamBlendTimer = 0;
        g_CamBlendToEye.x = eye->x;
        g_CamBlendToEye.y = eye->y;
        g_CamBlendToEye.z = eye->z;
        g_CamBlendToEye.flags = eye->flags;
        g_CamBlendToTarget.x = target->x;
        g_CamBlendToTarget.y = target->y;
        g_CamBlendToTarget.z = target->z;
        g_CamBlendToTarget.flags = target->flags;
        return;
    }
    g_CamBlendTimer += g_FrameStep;
    if (g_CamBlendTimer >= g_CamBlendTicks) {
        g_CamBlendTimer = g_CamBlendTicks;
        g_CamMode = 0;
    }
    t = (g_CamBlendTimer << 12) / g_CamBlendTicks;
    LoadAverage12(&g_CamBlendFromEye, &g_CamBlendToEye, 0x1000 - t, t, &g_CameraPos);
    LoadAverage12(&g_CamBlendFromTarget, &g_CamBlendToTarget, 0x1000 - t, t, &g_CamTarget);
    Camera_LookAt(&g_CamTarget);
}

/* 8001510C Camera_ApplyShake (Confirmed): three sine waves of unrelated speed, all fading with the ticks left, move eye
 * and target together, so the picture shakes without turning. */
void Camera_ApplyShake(void)
{
    s32 t = g_CameraShake;
    s32 d;

    d = g_SinTable[(t * 481) & 0xFFF] * t / 3072;
    g_CameraPos.x += d;
    g_CamTarget.x += d;
    d = g_SinTable[(t * 333) & 0xFFF] * t / 1536;
    g_CameraPos.y += d;
    g_CamTarget.y += d;
    d = g_SinTable[(t * 249) & 0xFFF] * t / 3072;
    g_CameraPos.z += d;
    g_CamTarget.z += d;
    g_CameraShake -= g_FrameStep;
}

/* 800160D4 Camera_RandomOrbitCut (Confirmed): cut to a random place on a sphere around a dancer, looking at the floor
 * line, the head or the chest. */
void Camera_RandomOrbitCut(s32 side)
{
    SVECTOR v;
    MATRIX m;
    Actor *actor = g_DancerObjects[side][0];
    s32 y;

    v.x = (Random() & 0x3FF) - 0x200;
    v.y = Random();
    v.z = 0;
    RotMatrix(&v, &m);
    v.x = 0;
    v.y = 0;
    if (g_StageObject->kind == 11)
        v.z = (Random() & 0x1FF) + 0x1F4;
    else
        v.z = (Random() & 0xFFF) + 0x30E;
    ApplyMatrixSV(&m, &v, &v);
    switch (Random() % 3) {
    case 0:
        y = actor->floor + actor->height;
        break;
    case 1:
        y = actor->nodes[actor->head_node].y;
        break;
    default:
        y = actor->nodes[actor->chest_node].y;
        break;
    }
    Actor_GetCameraTarget(actor, &g_CamTarget);
    g_CamTarget.y = y;
    g_CameraPos.x = g_CamTarget.x + v.x;
    g_CameraPos.y = y + v.y;
    g_CameraPos.z = g_CamTarget.z + v.z;
    if (g_CameraPos.y < 0)
        g_CameraPos.y = actor->height;
    Camera_ScaleEyeTarget(g_StageObject->scale);
    Camera_LookAt(&g_CamTarget);
}

/* 800162A8 Camera_UpdateGoalDistance (Confirmed): how far the eye still is from its goal. */
void Camera_UpdateGoalDistance(void)
{
    s32 x = g_CamGoalEye.x - g_CameraPos.x;
    s32 y = g_CamGoalEye.y - g_CameraPos.y;
    s32 z = g_CamGoalEye.z - g_CameraPos.z;

    g_CamGoalDist = SquareRoot0(x * x + y * y + z * z);
}

/* 80016328 Camera_EaseToGoal (Confirmed) */
void Camera_EaseToGoal(void)
{
    g_CameraPos.x += (g_CamGoalEye.x - g_CameraPos.x) >> 3;
    g_CameraPos.y += (g_CamGoalEye.y - g_CameraPos.y) >> 3;
    g_CameraPos.z += (g_CamGoalEye.z - g_CameraPos.z) >> 3;
    g_CamTarget.x += (g_CamGoalTarget.x - g_CamTarget.x) >> 3;
    g_CamTarget.y += (g_CamGoalTarget.y - g_CamTarget.y) >> 3;
    g_CamTarget.z += (g_CamGoalTarget.z - g_CamTarget.z) >> 3;
}

/* NONMATCHING (CC1PSX 2.95.2 -O2): 216 of 222 words, same size. Only the first easing step (lead > 0) differs: retail keeps
 * the difference in v0 and copies it to v1 for the rounding, as if the lean were added in another order. */
/* 80016830 Camera_UpdateRailGoal (Confirmed): the rail position follows the score. lead / 3, limited to one unit
 * (0x1000) and doubled, selects a step of g_CamLeanSteps; g_CamLean eases towards it by 1/8. Lean 0 is the middle of
 * the rail, +-0x1000 its ends. The key pair there gives the goal; the live view is put back. */
void Camera_UpdateRailGoal(s32 lead, u8 flip)
{
    VEC4 eye, target, eye0, target0;
    u32 t, key, frac;
    s32 want;
    int next, count;
    int i;
    u16 *steps;

    lead /= 3;
    if (lead < -0x1000)
        lead = -0x1000;
    else if (lead > 0x1000)
        lead = 0x1000;
    lead *= 2;
    steps = g_CamLeanSteps;
    for (i = 0; steps[i] != 0xFFFF; i++) {
        if (lead > 0) {
            if (lead < steps[i + 1]) {
                want = steps[i];
                if (want > 0x1000)
                    want = 0x1000;
                g_CamLean = (want - g_CamLean) / 8 + g_CamLean;
                break;
            }
        } else if (lead < 0) {
            if (lead > -steps[i + 1]) {
                want = -steps[i];
                if (want < -0x1000)
                    want = -0x1000;
                g_CamLean += (want - g_CamLean) / 8;
                break;
            }
        } else {
            g_CamLean += -g_CamLean / 8;
            break;
        }
    }
    count = PATH_COUNT(g_CamRailPath);
    if (flip)
        t = (u32)((count - 1) * (0x1000 - g_CamLean)) >> 1;
    else
        t = (u32)((count - 1) * (g_CamLean + 0x1000)) >> 1;
    key = t >> 12;
    next = key + 1;
    eye = g_CameraPos;
    target = g_CamTarget;
    frac = t & 0xFFF;
    CameraPath_SampleKey(g_CamRailPath, key, flip);
    if (frac != 0) {
        eye0 = g_CameraPos;
        target0 = g_CamTarget;
        CameraPath_SampleKey(g_CamRailPath, next, flip);
        LoadAverage12(&eye0, &g_CameraPos, 0x1000 - frac, frac, &g_CameraPos);
        LoadAverage12(&target0, &g_CamTarget, 0x1000 - frac, frac, &g_CamTarget);
    }
    g_CamGoalEye = g_CameraPos;
    g_CamGoalTarget = g_CamTarget;
    g_CameraPos = eye;
    g_CamTarget = target;
}

/* 800177FC Camera_DancersMidpoint (Confirmed): halfway between the two dancers, at their mean standing height. */
void Camera_DancersMidpoint(VEC4 *out)
{
    VEC4 a, b;

    Actor_GetWorldCenter(g_DancerObjects[0][0], &a);
    a.y = g_DancerObjects[0][0]->height;
    Actor_GetWorldCenter(g_DancerObjects[1][0], &b);
    b.y = g_DancerObjects[1][0]->height;
    out->x = (a.x + b.x) >> 1;
    out->y = (a.y + b.y) >> 1;
    out->z = (a.z + b.z) >> 1;
}

/* 80017998 Camera_LookAt (Confirmed): the angles that turn the eye to `target`: pitch from the height over the ground
 * distance, yaw from the ground direction; 4096 = a full turn. */
void Camera_LookAt(VEC4 *target)
{
    s32 dx = target->x - g_CameraPos.x;
    s32 dz = target->z - g_CameraPos.z;
    s32 dy = target->y - g_CameraPos.y;

    g_CameraAngles.x = -ratan2(dy, SquareRoot0(dx * dx + dz * dz));
    g_CameraAngles.y = -ratan2(dz, dx) + 0x400;
    g_CameraAngles.z = 0x800;
}

/* 80017F18 Camera_InitRailDeck (Confirmed): the stage's three rails (slots base .. base + 2) as a shuffled deck, so
 * that all three are seen before one comes back. Fisher-Yates: card i swaps with a random one of i .. 2. */
void Camera_InitRailDeck(void)
{
    s32 *deck;
    s32 size, card;
    int i, j, k;

    switch (g_StageObject->kind) {
    case 11:
        size = 3;
        deck = g_CamRailDeckC;
        g_CamRailBase = 16;
        g_CamRailDeckSize = size;
        g_CamRailDeck = deck;
        break;
    case 5:
        size = 3;
        deck = g_CamRailDeckB;
        g_CamRailBase = 1;
        g_CamRailDeckSize = size;
        g_CamRailDeck = deck;
        break;
    default:
        size = 3;
        deck = g_CamRailDeckA;
        g_CamRailBase = 1;
        g_CamRailDeckSize = size;
        g_CamRailDeck = deck;
        break;
    }
    for (k = 0; k < 3; k++)
        deck[k] = k;
    for (i = 0; i < 3; i++) {
        j = i + Random() % (size - i);
        card = deck[i];
        deck[i] = deck[j];
        deck[j] = card;
    }
}

/* 8001801C Camera_NextRailSlot (Confirmed) */
int Camera_NextRailSlot(void)
{
    g_CamRailCursor++;
    if (g_CamRailCursor >= g_CamRailDeckSize)
        g_CamRailCursor = 0;
    return g_CamRailDeck[g_CamRailCursor];
}

/* 80018060 FUN_80018060 (Unknown): an empty function without a caller in the executable. */
void FUN_80018060(void)
{
}

/* 80018068 Random (Confirmed): the library's rand(). */
u32 Random(void)
{
    return rand();
}
