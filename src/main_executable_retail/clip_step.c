/*
 * clip_step.c -- playing a dancer's animation clip (Main Executable 8002A7DC, 8002A938, 8002ABA8).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/dancer_clip.py, randomized states). The byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * A clip is a list of poses, one per frame. The controller says how fast it plays: `rate` is added once per tick to
 * `fraction`, a number with 28 bits behind the point. The whole part moves the clip on by frames, the rest says how
 * far the dancer is between two frames. Anim_FitStep (anim_fit_step.c) picks the rate so that the clip's key frames
 * land on time.
 *
 * Behind its key frames a clip carries events: at frame N send an event to the character, or play a sound.
 */
#include "dancer.h"

typedef struct {                       /* clip event, 6 bytes; the list ends with type 0 */
    u16 type;                          /* +0 EVENT_... */
    u16 frame;                         /* +2 */
    u16 value;                         /* +4 */
} ClipEvent;

enum {
    EVENT_SEND = 1,                    /* Actor_SendEvent(value) */
    EVENT_VOICE = 2,                   /* sound `value`, another one for the second costume */
    EVENT_SOUND = 3,                   /* sound `value` in the side's own slot */
    EVENT_CLIP = 16                    /* the character's clip event handler */
};
#define NO_SOUND 0xFFFF

extern s16 g_GameType;                 /* 8005E6A4 1 1P, 2 VS, 3 practice, 4 Dance View, 5 ending */
extern u32 g_FrameStep;                /* 8006EE8C ticks since the previous update */
extern s16 g_SfxSide;                  /* 80080676 which side a character's sound belongs to: -1 P1, 1 P2 */

void Clip_RootOffset(Actor *actor, u16 clip, void *data, VECTOR *out, s32 frame);       /* 800128CC */
void Anim_FitStep(AnimCtrl *c);                                                         /* 8002AA5C */
void Actor_ClampRootTravel(VECTOR *origin, VECTOR *world, s32 limit, s32 *anchor);      /* 8002A858 */
void Actor_PoseAndDraw(Actor *actor);                                                   /* 8002BEB4 */
void Actor_SendEvent(Actor *actor, int event);                                          /* 80030600 */
void Actor_SendClipEvent(Actor *actor, int value, s32 ticks_left);                      /* 800306B4 */
int Sfx_Play(int id, int left, int right, int pitch);                                   /* 8002D230 */
int Sfx_PlayInSlot(int slot, int id, int left, int right, int pitch);                   /* 8002D050 */
void SystemError(int c, int code);                                                      /* 8004B64C */

/* ------------------------------------------------------------------------ */
/* 8002A7DC  Actor_RebaseRootOnClipChange                Confirmed           */
/* A new clip starts at its own place, so the dancer would jump. This moves
 * the root so that the clip's current frame lies where the dancer stands.    */
void Actor_RebaseRootOnClipChange(Actor *actor)
{
    VECTOR offset;

    if (actor->posed) {
        Clip_RootOffset(actor, actor->clip, actor->clip_data[actor->clip], &offset, actor->frame);
        actor->root.t[0] = actor->pos.vx - offset.vx;
        actor->root.t[2] = actor->pos.vz - offset.vz;
    }
}

/* ------------------------------------------------------------------------ */
/* 8002A938  Anim_PeekEndFlags                           Confirmed           */
/* Bit 0: the next step reaches the clip's end. Bit 1: the clip plays once.
 * QUIRK: it looks two steps ahead (the product is doubled).                  */
u32 Anim_PeekEndFlags(AnimCtrl *c)
{
    Actor *actor = c->actor;
    u32 flags = 0;

    if (actor != 0 && actor->kind != 0xFF) {
        u32 frame = actor->frame + ((c->fraction + c->rate * g_FrameStep * 2) >> 28);

        flags = frame >= actor->clip_len[actor->clip];
        if (actor->clip_desc[actor->clip]->once)
            flags |= 2;
    }
    return flags;
}

/* ------------------------------------------------------------------------ */
/* 8002ABA8  Anim_StepClip                               Confirmed           */
/* One dancer's frame. mode 0 plays on. 1: start `clip` at its first frame.
 * 2: start it at the frame the old clip was on. 3 and 4: the same two, but
 * without a cross-fade. `duration`: the clip's length in ticks, or <= 0 for
 * a fixed rate. Ends by posing and drawing the dancer.                       */
void Anim_StepClip(AnimCtrl *c, int mode, int clip, u32 weight, s32 duration)
{
    Actor *actor = c->actor;
    u32 i, before, length;
    int started, wrapped;
    u32 new_length;

    if (actor == 0 || actor->kind == 0xFF)
        return;

    before = actor->frame;
    for (i = 0; i < g_FrameStep; i++) {
        c->fraction += c->rate;
        actor->frame += c->fraction >> 28;
        c->fraction &= 0x0FFFFFFF;
        if (c->span != -1 && --c->span == 0)
            Anim_FitStep(c);
    }
    c->ticks_left -= g_FrameStep;

    /* 8002AC94: the events of the frames that have just passed */
    if (actor->side < 2 || g_GameType == 5) {
        ClipDesc *desc = actor->clip_desc[actor->clip];
        ClipEvent *event = (ClipEvent *)((u8 *)desc + (desc->frames * 2 + 4));
        u32 type;

        while ((type = event->type) != 0) {
            switch (type) {
            case EVENT_SEND:
                if (before < event->frame && actor->frame >= event->frame)
                    Actor_SendEvent(actor, event->value);
                event++;
                break;
            case EVENT_VOICE:
                if (actor->active && actor->shown_a && actor->shown_b && before < event->frame &&
                    actor->frame >= event->frame) {
                    u32 id = event->value;

                    if (actor->costume) {
                        switch (id) {
                        case 0x1400: id = 0x1402; break;
                        case 0x1401: id = 0x1403; break;
                        case 0x1800: id = 0x1802; break;
                        case 0x1801: id = 0x1803; break;
                        }
                    }
                    if (id != NO_SOUND) {
                        if (actor->side == 0)
                            g_SfxSide = -1;
                        else
                            g_SfxSide = 1;
                        Sfx_Play(id, -1, -1, -1);
                    }
                }
                event++;
                break;
            case EVENT_SOUND:
                if (actor->active && actor->shown_a && actor->shown_b && before < event->frame &&
                    actor->frame >= event->frame) {
                    u32 id = event->value;

                    if (id != NO_SOUND) {
                        if (actor->side == 0)
                            g_SfxSide = -1;
                        else
                            g_SfxSide = 1;
                        Sfx_PlayInSlot(actor->side + 17, id, -1, -1, -1);
                    }
                }
                event++;
                break;
            case EVENT_CLIP:
                if (before < event->frame && actor->frame >= event->frame && !(g_GameType == 3 || g_GameType == 4))
                    Actor_SendClipEvent(actor, event->value, c->ticks_left);
                event++;
                break;
            default:
                SystemError('P', 395);
                break;
            }
        }
    }

    /* 8002AF88: the end of the clip: stay on the last frame, or start again */
    length = actor->clip_len[actor->clip];
    if (actor->frame >= length) {
        if (actor->clip_desc[actor->clip]->once == 0)
            actor->frame = actor->frame % length;
        else
            actor->frame = length - 1;
    }

    started = 0;
    if (mode != 0) {
        /* 8002AFFC: a new clip */
        actor->clip = clip;
        c->duration = duration;
        c->ticks_left = duration;
        c->key_frame = 0;
        c->hold = 0;
        if (actor->side < 2 && c->silent == 0) {
            /* reset events; the character's own are (10 + id) * 100 + n */
            Actor_SendEvent(actor, 1);
            Actor_SendEvent(actor, 4);
            Actor_SendEvent(actor, 301);
            switch (actor->kind) {
            case 1:
                Actor_SendEvent(actor, 1101);
                Actor_SendEvent(actor, 1103);
                Actor_SendEvent(actor, 1111);
                Actor_SendEvent(actor, 1113);
                break;
            case 0:
                Actor_SendEvent(actor, 1001);
                break;
            case 3:
                Actor_SendEvent(actor, 1311);
                break;
            case 4:
                Actor_SendEvent(actor, 1411);
                break;
            case 9:
                Actor_SendEvent(actor, 1913);
                Actor_SendEvent(actor, 1922);
                break;
            case 10:
                Actor_SendEvent(actor, 2001);
                break;
            case 14:
                Actor_SendEvent(actor, 2407);
                Actor_SendEvent(actor, 2417);
                break;
            case 16:
                Actor_SendEvent(actor, 2601);
                break;
            }
        }
        switch (mode) {
        case 1:
            started = 1;
            actor->frame = 0;
            c->fraction = 0;
            break;
        case 2:
            new_length = actor->clip_len[actor->clip];
            actor->frame = before % new_length;
            started = 1;
            c->hold = 1;
            break;
        case 3:
            started = 2;
            actor->frame = 0;
            c->fraction = 0;
            break;
        case 4:
            new_length = actor->clip_len[actor->clip];
            actor->frame = before % new_length;
            started = 2;
            c->hold = 1;
            break;
        }
        c->key = actor->frame;
        if (duration <= 0) {
            c->rate = -duration;
            c->span = -1;
        } else {
            Anim_FitStep(c);
        }
    }

    /* 8002B25C: the frame after this one, and how far the dancer is on the way to it */
    actor->next_clip = actor->clip;
    actor->tween = c->fraction >> 16;
    if (actor->frame < length - 1)
        actor->next_frame = actor->frame + 1;
    else
        actor->next_frame = actor->frame;

    wrapped = 0;
    if (actor->posed && started == 0) {
        ClipDesc *desc = actor->clip_desc[actor->clip];

        if (desc->in_place == 0)
            wrapped = (before + desc->loop_shift) % length > (actor->frame + desc->loop_shift) % length;
    }
    if (started || wrapped)
        Actor_RebaseRootOnClipChange(actor);
    if (started == 1 || wrapped)
        c->blend = c->blend_start;
    c->blend += c->blend_rate;
    if (c->blend > 0x1000)
        c->blend = 0x1000;
    if (c->blend < weight)
        actor->blend = c->blend;
    else
        actor->blend = weight;

    if (actor->posed && c->clamp_travel)
        Actor_ClampRootTravel(&c->root_offset, &actor->pos, c->word_38, actor->root.t);
    Actor_PoseAndDraw(actor);
}
