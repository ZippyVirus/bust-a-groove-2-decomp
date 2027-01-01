/*
 * shared/columbo_node_map.c -- which node of Columbo's model each channel of his clips moves. He has it, and so has
 * Shorty for her companion, word for word.
 */
void COLUMBO(NodeMap)(Actor *a)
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
    channel[15] = 16;
    part[0] = 0;
    part[1] = 2;
    part[2] = 3;
    part[3] = 12;
    part[5] = 15;
    part[4] = 13;
    part[6] = 5;
    part[7] = 7;
    a->head = 12;
    a->chest = 8;
    a->hand_a = 7;
    a->hand_b = 5;
}
