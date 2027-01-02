/*
 * shared/blink.c -- one frame of a blink with both eyes or with one. Comet, Hiro, Kelly and Shorty have it, word for word. Their
 * headers say what the three variables are called: BLINK (1 = both eyes, 2 and 3 = one of them, 0 = none), BLINK_TIME
 * (frames since it started) and BLINK_FRAME (0 open, 1 half shut, 2 shut). The events 101..103 show eye A so, and 104..106
 * eye B.
 */

/* command: -1 reset; 1 both eyes, half shut for 6 frames, shut for 6, half shut for 6, open; 2 and 3 a wink with one of
 * them, which is shut for 24 frames; 0 go on. A blink starts only if none runs. */
void OWN(Blink)(Actor *a, int command)
{
    switch (command) {
    case -1:
        BLINK = 0;
        BLINK_TIME = 0;
        BLINK_FRAME = 0;
        break;
    case 1:
        if (BLINK == 0) {
            BLINK = 1;
            BLINK_TIME = 0;
        }
        break;
    case 2:
        if (BLINK == 0) {
            BLINK = 2;
            BLINK_TIME = 0;
        }
        return;
    case 3:
        if (BLINK == 0) {
            BLINK = 3;
            BLINK_TIME = 0;
        }
        return;
    }
    switch (BLINK) {
    case 1:
        if (BLINK_TIME < 6)
            BLINK_FRAME = 1;
        else if (BLINK_TIME < 12)
            BLINK_FRAME = 2;
        else if (BLINK_TIME < 18)
            BLINK_FRAME = 1;
        else
            BLINK_FRAME = 0;
        OWN(Event)(a, BLINK_FRAME + 101);
        OWN(Event)(a, BLINK_FRAME + 104);
        BLINK_TIME += g_FrameStep;
        if (BLINK_FRAME == 0)
            BLINK = 0;
        break;
    case 2:
        if (BLINK_TIME < 6)
            BLINK_FRAME = 1;
        else if (BLINK_TIME < 30)
            BLINK_FRAME = 2;
        else if (BLINK_TIME < 36)
            BLINK_FRAME = 1;
        else
            BLINK_FRAME = 0;
        OWN(Event)(a, BLINK_FRAME + 101);
        BLINK_TIME += g_FrameStep;
        if (BLINK_FRAME == 0)
            BLINK = 0;
        break;
    case 3:
        if (BLINK_TIME < 6)
            BLINK_FRAME = 1;
        else if (BLINK_TIME < 30)
            BLINK_FRAME = 2;
        else if (BLINK_TIME < 36)
            BLINK_FRAME = 1;
        else
            BLINK_FRAME = 0;
        OWN(Event)(a, BLINK_FRAME + 104);
        BLINK_TIME += g_FrameStep;
        if (BLINK_FRAME == 0)
            BLINK = 0;
        break;
    }
}
