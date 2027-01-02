/*
 * shared/blink_plain.c -- one frame of a blink with everything that blinks at once. Columbo has it, Sushi Boy, Hustle Kong, and
 * Shorty for her companion, word for word. Their headers say what the three variables are called: PLAIN_BLINK (1 = a blink runs),
 * PLAIN_TIME (frames since it started) and PLAIN_FRAME (0 open, 1 half shut, 2 shut); and the number of the event that shows
 * open eyes, PLAIN_EVENT. The next two events show the other frames. blink.c is the one that can also wink.
 */

/* command: -1 reset, 1 start a blink if none runs, 0 go on. Half shut for 6 frames, shut for 6, half shut for 6, open. */
void PLAIN(Blink)(Actor *a, int command)
{
    switch (command) {
    case -1:
        PLAIN_BLINK = 0;
        PLAIN_TIME = 0;
        PLAIN_FRAME = 0;
        break;
    case 1:
        if (PLAIN_BLINK == 0) {
            PLAIN_BLINK = 1;
            PLAIN_TIME = 0;
        }
        break;
    }
    if (PLAIN_BLINK == 1) {
        if (PLAIN_TIME < 6)
            PLAIN_FRAME = 1;
        else if (PLAIN_TIME < 12)
            PLAIN_FRAME = 2;
        else if (PLAIN_TIME < 18)
            PLAIN_FRAME = 1;
        else
            PLAIN_FRAME = 0;
        OWN(Event)(a, PLAIN_FRAME + PLAIN_EVENT);
        PLAIN_TIME += g_FrameStep;
        if (PLAIN_FRAME == 0)
            PLAIN_BLINK = 0;
    }
}
