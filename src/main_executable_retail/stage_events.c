/*
 * stage_events.c -- the stage's event queue: how a stage reacts to the match, in time with the song (Main Executable
 * 8002F528, 8002F6B0, 8002FC80).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/stage_events.py, randomized states). That is behaviour only; the
 * byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * A stage has up to three kinds of event: the crowd reaches hype level 1 (kind 0), hype level 2 (kind 1), or the hype voice
 * plays (kind 2). An event is a run of *cues*, numbered through over all kinds. With the counts {4, 3, 2} kind 0 owns the cues
 * 0..3, kind 1 the cues 4..6 and kind 2 the cues 7..8.
 *
 * 1. The match asks for an event by setting a request byte (g_HypeShotRequest with its level, or g_HypeVoiceRequest).
 * 2. StageEvent_QueueRequests moves requests into a queue of three slots. Slot 0 is the running event.
 * 3. StageEvent_Update walks slot 0 along two lists of times, one for the camera and stage cues and one for the Fever cues. Times
 *    are measured in beats since the event started. When a time has passed, the cue number is published for one frame, and
 *    the loaded stage overlay acts on it (a camera shot, a lift, confetti).
 * 4. After the last cue and a hold time, and once the camera is back near its goal, the queue moves up by one slot.
 *
 * Worked example: the running event started at beat 100 and its next cue is number 5, due 8 beats in. At beat 109 (8 < 109 - 100)
 * cue 5 is published and the slot's next cue becomes 6. If 6 is past the kind's last cue, the slot's cue becomes -1 (finished).
 */

typedef unsigned char  u8;
typedef signed char    s8;
typedef short          s16;
typedef int            s32;
typedef unsigned int   u32;

typedef struct StageEvent {             /* 4 bytes */
    s8 cue;                             /* +0 next camera / stage cue, -1 = finished */
    s8 fever;                           /* +1 next Fever cue, -1 = finished */
    s8 kind;                            /* +2 0..2 */
    s8 state;                           /* +3 -1 = free slot, 1 = queued */
} StageEvent;

typedef struct StageRecord {
    u8 kind;                            /* +0x00 stage kind 0..12 */
} StageRecord;

extern s8 *g_StageEventCounts[];        /* 80052E50 per stage kind: the number of cues of each event kind */
extern s16 *g_StageFeverTimes[];        /* 80052E80 per stage kind: beats until each Fever cue */
extern s16 *g_StageCueTimes[];          /* 80052EB0 per stage kind: beats until each cue */
extern s16 *g_StageEventHold[];         /* 80052EE0 per stage kind: beats an event of each kind holds after its last cue */

extern StageEvent g_StageEvents[3];     /* 8008A2A8 the queue */
extern s32 g_StageEventEnd;             /* 8008A2B4 beat at which slot 0 published its last cue */
extern s32 g_StageEventStart;           /* 8008A2B8 beat at which slot 0 started */
extern s8 g_StageEventFirst[3];         /* 8008A2BC first cue of each kind */
extern s8 g_StageEventLast[3];          /* 8008A2C0 last cue of each kind */
extern u8 g_StageEventRequest[3];       /* 8008A2C4 waiting request per kind */
extern StageRecord *g_StageObject;      /* 8008A2C8 */

extern s32 g_CamGoalDist;               /* 8005E4BC how far the camera is from its goal, -1 = not measured */
extern u8 g_CamAttackOwner;             /* 8005E525 non-zero while an attack camera runs */
extern s8 g_StageEventCue;              /* 8005FB46 the published cue */
extern u8 g_StageEventCueChanged;       /* 8005FB64 1 in the frame it changes */
extern s32 g_BeatPosition;              /* 8005FBB4 */
extern s8 g_HypeShotLevel;              /* 8005FBBF */
extern u8 g_8005FBC4;                   /* 8005FBC4 Unknown: a stage overlay's flag, cleared here */
extern s8 g_LampMatchPlayers;           /* 8005FBC5 */
extern u8 g_8005FC00;                   /* 8005FC00 Unknown: cleared here */
extern s8 g_StageFeverCueKind;          /* 8005FC03 the published Fever cue */
extern u8 g_StageEventNoRig;            /* 8005FC14 */
extern u8 g_StageFeverCue;              /* 8005FC82 1 in the frame the Fever cue changes */
extern u8 g_HypeShotRequest;            /* 8005FC93 */
extern u8 g_HypeVoiceRequest;           /* 8005FCA0 */

/* ------------------------------------------------------------------------ */
/* 8002F528  StageEvent_Reset                            Confirmed           */
/* Empty queue; the cue numbers of each kind from the stage's three counts.  */
void StageEvent_Reset(void)
{
    s32 i;

    g_HypeShotLevel = 0;
    g_HypeShotRequest = 0;
    g_8005FBC4 = 0;
    g_HypeVoiceRequest = 0;
    g_StageFeverCueKind = -1;
    g_StageEventCue = -1;
    g_StageFeverCue = 0;
    g_StageEventCueChanged = 0;
    g_StageEventNoRig = 0;
    g_8005FC00 = 0;
    g_StageEventEnd = -1;
    g_StageEventStart = -1;
    g_StageEventFirst[0] = 0;
    g_StageEventFirst[1] = g_StageEventCounts[g_StageObject->kind][0];
    g_StageEventFirst[2] = g_StageEventCounts[g_StageObject->kind][0] + g_StageEventCounts[g_StageObject->kind][1];
    g_StageEventLast[0] = g_StageEventCounts[g_StageObject->kind][0] - 1;
    g_StageEventLast[1] = g_StageEventCounts[g_StageObject->kind][0] + g_StageEventCounts[g_StageObject->kind][1] - 1;
    g_StageEventLast[2] = g_StageEventCounts[g_StageObject->kind][0] + g_StageEventCounts[g_StageObject->kind][1]
                          + g_StageEventCounts[g_StageObject->kind][2] - 1;
    for (i = 0; i < 3; i++) {
        g_StageEvents[i].cue = -1;
        g_StageEvents[i].fever = -1;
        g_StageEvents[i].kind = -1;
        g_StageEvents[i].state = -1;
        g_StageEventRequest[i] = 0;
    }
}

/* ------------------------------------------------------------------------ */
/* 8002F6B0  StageEvent_QueueRequests                    Confirmed           */
/* One branch per combination of waiting requests. Each fills free slots in kind order; an event that lands in slot 0 starts
 * at once. Stage kind 6 has no events: there the voice request only sets g_LampMatchPlayers. While an attack camera runs,
 * requests wait, except on stage kind 0. */
void StageEvent_QueueRequests(void)
{
    s32 i;
    s16 n;
    u8 k;

    if (g_StageObject->kind == 6) {
        if (g_HypeVoiceRequest == 1)
            g_LampMatchPlayers = -1;
        return;
    }
    if (g_HypeShotRequest != 0)
        g_StageEventRequest[g_HypeShotLevel - 1] = g_HypeShotRequest;
    if (g_HypeVoiceRequest != 0)
        g_StageEventRequest[2] = g_HypeVoiceRequest;
    if (g_CamAttackOwner != 0 && g_StageObject->kind != 0)
        return;

    if (g_StageEventRequest[0] == 1 && g_StageEventRequest[1] == 1 && g_StageEventRequest[2] == 1) {
        g_StageEventStart = g_BeatPosition;
        for (i = 0; i < 3; i++) {
            g_StageEvents[i].cue = g_StageEventFirst[i];
            g_StageEvents[i].fever = g_StageEventFirst[i];
            g_StageEvents[i].kind = i;
            g_StageEvents[i].state = 1;
            g_StageEventRequest[i] = 0;
        }
    } else if (g_StageEventRequest[0] == 1 && g_StageEventRequest[1] == 1 && g_StageEventRequest[2] == 0) {
        n = 0;
        for (i = 0; i < 3; i++) {
            if (g_StageEvents[i].state == -1) {
                g_StageEvents[i].cue = g_StageEventFirst[n];
                g_StageEvents[i].fever = g_StageEventFirst[n];
                g_StageEvents[i].kind = n;
                g_StageEvents[i].state = 1;
                if (i == 0)
                    g_StageEventStart = g_BeatPosition;
                g_StageEventRequest[n] = 0;
                n++;
                if (n == 2)
                    break;
            }
        }
    } else if (g_StageEventRequest[0] == 1 && g_StageEventRequest[1] == 0 && g_StageEventRequest[2] == 1) {
        n = 0;
        for (i = 0; i < 3; i++) {
            if (g_StageEvents[i].state == -1) {
                if (n == 0) {
                    g_StageEvents[i].cue = g_StageEventFirst[0];
                    g_StageEvents[i].fever = g_StageEventFirst[0];
                    g_StageEvents[i].kind = 0;
                    g_StageEventRequest[0] = 0;
                } else {
                    g_StageEvents[i].cue = g_StageEventFirst[2];
                    g_StageEvents[i].fever = g_StageEventFirst[2];
                    g_StageEvents[i].kind = 2;
                    g_StageEventRequest[2] = 0;
                }
                g_StageEvents[i].state = 1;
                if (i == 0)
                    g_StageEventStart = g_BeatPosition;
                n++;
                if (n == 2)
                    break;
            }
        }
    } else if (g_StageEventRequest[0] == 0 && g_StageEventRequest[1] == 1 && g_StageEventRequest[2] == 1) {
        n = 0;
        for (i = 0; i < 3; i++) {
            k = n + 1;
            if (g_StageEvents[i].state == -1) {
                g_StageEvents[i].cue = g_StageEventFirst[k];
                g_StageEvents[i].fever = g_StageEventFirst[k];
                g_StageEvents[i].kind = k;
                g_StageEvents[i].state = 1;
                if (i == 0)
                    g_StageEventStart = g_BeatPosition;
                g_StageEventRequest[k] = 0;
                n++;
                if (n == 2)
                    break;
            }
        }
    } else if (g_StageEventRequest[0] == 1 && g_StageEventRequest[1] == 0 && g_StageEventRequest[2] == 0) {
        for (i = 0; i < 3; i++) {
            if (g_StageEvents[i].state == -1) {
                g_StageEvents[i].cue = g_StageEventFirst[0];
                g_StageEvents[i].fever = g_StageEventFirst[0];
                g_StageEvents[i].kind = 0;
                g_StageEvents[i].state = 1;
                if (i == 0)
                    g_StageEventStart = g_BeatPosition;
                break;
            }
        }
        g_StageEventRequest[0] = 0;
    } else if (g_StageEventRequest[0] == 0 && g_StageEventRequest[1] == 1 && g_StageEventRequest[2] == 0) {
        for (i = 0; i < 3; i++) {
            if (g_StageEvents[i].state == -1) {
                g_StageEvents[i].cue = g_StageEventFirst[1];
                g_StageEvents[i].fever = g_StageEventFirst[1];
                g_StageEvents[i].kind = 1;
                g_StageEvents[i].state = 1;
                if (i == 0)
                    g_StageEventStart = g_BeatPosition;
                break;
            }
        }
        g_StageEventRequest[1] = 0;
    } else if (g_StageEventRequest[0] == 0 && g_StageEventRequest[1] == 0 && g_StageEventRequest[2] == 1) {
        for (i = 0; i < 3; i++) {
            if (g_StageEvents[i].state == -1) {
                g_StageEvents[i].cue = g_StageEventFirst[2];
                g_StageEvents[i].fever = g_StageEventFirst[2];
                g_StageEvents[i].kind = 2;
                g_StageEvents[i].state = 1;
                if (i == 0)
                    g_StageEventStart = g_BeatPosition;
                break;
            }
        }
        g_StageEventRequest[2] = 0;
    }
}

/* ------------------------------------------------------------------------ */
/* 8002FC80  StageEvent_Update                           Confirmed           */
/* Once per frame, first thing in Exe_FrameUpdateB 8002F1EC.                  */
void StageEvent_Update(StageRecord *stage)
{
    s8 old_fever = g_StageFeverCueKind;
    s16 old_cue = g_StageEventCue;

    g_StageEventCueChanged = 0;
    g_StageFeverCue = 0;
    g_StageEventNoRig = 0;
    g_8005FC00 = 0;
    StageEvent_QueueRequests();

    if (g_StageEvents[0].cue >= 0
        && g_StageCueTimes[stage->kind][g_StageEvents[0].cue] < g_BeatPosition - g_StageEventStart) {
        if (g_StageEvents[0].kind == 2 && g_StageEvents[0].cue == g_StageEventFirst[2])
            g_LampMatchPlayers = -1;
        g_StageEventCue = g_StageEvents[0].cue++;
        if (g_StageEventLast[g_StageEvents[0].kind] < g_StageEvents[0].cue) {
            g_StageEvents[0].cue = -1;
            g_StageEventEnd = g_BeatPosition;
        }
    }
    if (g_StageEvents[0].fever >= 0
        && g_StageFeverTimes[stage->kind][g_StageEvents[0].fever] < g_BeatPosition - g_StageEventStart) {
        g_StageFeverCueKind = g_StageEvents[0].fever++;
        if (g_StageEventLast[g_StageEvents[0].kind] < g_StageEvents[0].fever)
            g_StageEvents[0].fever = -1;
    }
    if (g_StageFeverCueKind != old_fever)
        g_StageFeverCue = 1;
    if (g_StageEventCue != old_cue)
        g_StageEventCueChanged = 1;

    if (g_StageEventCue == g_StageEventLast[g_StageEvents[0].kind] && g_StageEvents[0].state == 1
        && g_StageEventHold[stage->kind][g_StageEvents[0].kind] < g_BeatPosition - g_StageEventEnd
        && g_CamGoalDist != -1 && g_CamGoalDist < 20) {
        g_StageEvents[0] = g_StageEvents[1];
        g_StageEventStart = g_BeatPosition;
        if (g_StageEvents[0].state != 0) {
            g_StageEvents[1] = g_StageEvents[2];
            g_StageEvents[2].cue = -1;
            g_StageEvents[2].fever = -1;
            g_StageEvents[2].kind = -1;
            g_StageEvents[2].state = -1;
        }
    }
    g_HypeShotRequest = 0;
    g_HypeVoiceRequest = 0;
}
