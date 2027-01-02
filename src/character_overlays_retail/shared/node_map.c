/*
 * shared/node_map.c -- which node of the model is what, for Capoeira's dancers and for Hiro: their models are numbered alike.
 */

/* Which channel of a clip moves which node (each its own), and which node each body part is. */
void OWN(NodeMap)(Actor *a)
{
    u8 *channel = a->channel, *part = a->part;

    channel[0] = 0;
    channel[1] = 1;
    channel[2] = 2;
    channel[3] = 3;
    channel[4] = 4;
    channel[5] = 5;
    channel[6] = 6;
    channel[7] = 7;
    channel[8] = 8;
    channel[9] = 9;
    channel[10] = 10;
    channel[11] = 11;
    channel[12] = 12;
    channel[13] = 13;
    channel[14] = 14;
    channel[15] = 15;
    channel[16] = 16;
    channel[17] = 17;
    channel[18] = 18;
    part[0] = 0;
    part[1] = 1;
    part[2] = 2;
    part[3] = 3;
    part[4] = 4;
    part[5] = 6;
    part[6] = 8;
    part[7] = 16;
    part[8] = 13;
    part[9] = 11;
    part[10] = 14;
    part[11] = 15;
    part[12] = 17;
    part[13] = 18;
    a->head = 12;
    a->hand_b = 5;
    a->hand_a = 7;
    a->chest = 8;
}
