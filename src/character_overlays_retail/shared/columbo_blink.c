/*
 * shared/columbo_blink.c -- one frame of Columbo's blink. He has it, and so has Shorty for her companion, word for word;
 * only the number of the event that shows his open eye differs (COLUMBO_EYE).
 */

/* command: -1 reset, 1 start a blink if none runs, 0 go on. Half shut for 6 frames, shut for 6, half shut for 6, open. */
void COLUMBO(Blink)(Actor *a, int command)
{
    switch (command) {
    case -1:
        columbo_blink = 0;
        columbo_blink_time = 0;
        columbo_blink_frame = 0;
        break;
    case 1:
        if (columbo_blink == 0) {
            columbo_blink = 1;
            columbo_blink_time = 0;
        }
        break;
    }
    if (columbo_blink == 1) {
        if (columbo_blink_time < 6)
            columbo_blink_frame = 1;
        else if (columbo_blink_time < 12)
            columbo_blink_frame = 2;
        else if (columbo_blink_time < 18)
            columbo_blink_frame = 1;
        else
            columbo_blink_frame = 0;
        OWN(Event)(a, columbo_blink_frame + COLUMBO_EYE);
        columbo_blink_time += g_FrameStep;
        if (columbo_blink_frame == 0)
            columbo_blink = 0;
    }
}
