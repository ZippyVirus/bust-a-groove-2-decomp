/*
 * shared/chain_follow.c -- one frame of a chain that trails its head: the beam and the plates of the flying saucer (ufo.c) and the
 * trails of the sparkles (props.c). The type Link is the including header's: ufo.h or props.h. In retail the routine lies between
 * the others of those files, behind ChainInit.
 */

/* The head goes to `at`, and every other link to where the one before it was. */
void OWN(ChainFollow)(SVECTOR *at, Link *link)
{
    link->old.vx = link->pos.vx = at->vx;
    link->old.vy = link->pos.vy = at->vy;
    link->old.vz = link->pos.vz = at->vz;
    for (link = link->next; link != 0; link = link->next) {
        link->old.vx = link->pos.vx;
        link->old.vy = link->pos.vy;
        link->old.vz = link->pos.vz;
        link->pos.vx = link->prev->old.vx;
        link->pos.vy = link->prev->old.vy;
        link->pos.vz = link->prev->old.vz;
    }
}
