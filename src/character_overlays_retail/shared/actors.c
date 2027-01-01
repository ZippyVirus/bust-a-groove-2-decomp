/*
 * shared/actors.c -- who takes part in an attack. Every character whose attack can be countered has these two, word for
 * word the same. How shared files work: decomp/character_overlays/HOW_TO_ADD.md.
 */

/* the dancer, its companion, the opponent and the opponent's companion */
void OWN(GetActors)(Actor *a, Actor **out)
{
    out[0] = g_DancerObjects[a->side][0];
    out[1] = g_DancerObjects[a->side][1];
    out[2] = g_DancerObjects[a->side ^ 1][0];
    out[3] = g_DancerObjects[a->side ^ 1][1];
}

/* A countered attack comes back: attacker and target change places. */
void OWN(SwapActors)(Actor **actors)
{
    Actor *t;

    t = actors[0];
    actors[0] = actors[2];
    actors[2] = t;
    t = actors[1];
    actors[1] = actors[3];
    actors[3] = t;
}
