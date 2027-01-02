/*
 * shared/post_pose.c -- what Columbo and Hustle Kong do in every frame, after the pose. It comes behind blink_plain.c and the
 * attack.
 */

/* The blink (a new one starts in 1 of 256 frames) and the attack. */
void OWN(PostPose)(Actor *a)
{
    u32 i;

    for (i = 0; i < g_FrameStep; i++) {
        if ((rand() & 0xFF) == 0 && g_PauseFlag == 0)
            PLAIN(Blink)(a, 1);
        else
            PLAIN(Blink)(a, 0);
    }
    OWN(AttackUpdate)(a);
}
