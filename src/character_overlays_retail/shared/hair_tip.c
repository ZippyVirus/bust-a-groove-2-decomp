/*
 * shared/hair_tip.c -- where the tips of two strands of hair would be if they hung stiffly from their nodes: the node's place,
 * moved down its own y axis. The axis is 4096 long, so HAIR_LENGTH (from the character's header) is the length in units
 * times 32. Retail has the same routine twice, once for each strand.
 */
#define DOWN(axis) ((axis) * -HAIR_LENGTH / 0x80000 * 4)

void OWN(HairTipA)(MATRIX *m, VECTOR *tip)
{
    tip->vx = m->t[0] + DOWN(m->m[0][1]);
    tip->vy = m->t[1] + DOWN(m->m[1][1]);
    tip->vz = m->t[2] + DOWN(m->m[2][1]);
}

void OWN(HairTipB)(MATRIX *m, VECTOR *tip)
{
    tip->vx = m->t[0] + DOWN(m->m[0][1]);
    tip->vy = m->t[1] + DOWN(m->m[1][1]);
    tip->vz = m->t[2] + DOWN(m->m[2][1]);
}
