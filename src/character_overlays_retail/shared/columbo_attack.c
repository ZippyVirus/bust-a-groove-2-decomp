/*
 * shared/columbo_attack.c -- Columbo's attack: was the target hit, and the squash. Columbo and Shorty have it word for
 * word; only the sound of the hit differs (SQUASH_SFX). What falls on the target is each overlay's own.
 */

/* Every frame while an attack is on. On stage 11 the stage has to be told about a hit, until it answers. */
void OWN(AttackUpdate)(Actor *a)
{
    if (attack.on != 1)
        return;
    OWN(SquashUpdate)(a);
    if (prop.on == 1)
        OWN(PropUpdate)(a);
    if (stage_hit == 1 && stage_hit_told == 0)
        stage_hit_told = Stage11_Event3C78(4, 0, 0, 8);
}

#define SPRING_BACK() \
    attack_actors[2]->scale_a.vz = (g_SinTable[squash.angle & 0xFFF] * squash.rise[0] >> 12) + squash.flat[0]; \
    if (attack_actors[3] != 0) \
        attack_actors[3]->scale_a.vz = (g_SinTable[squash.angle & 0xFFF] * squash.rise[1] >> 12) + squash.flat[1]

/* attack.phase:
 *   0  wait until the bar is judged. A hit: phase 1. A counter: attacker and target change places, the prop flies back,
 *      and this phase asks again. A miss: phase 10.
 *   1  wait until the attack's time is over, then the target and its companion are flat.
 *   2  they spring back in 256 frames. The attack is over then, or as soon as a second squash hits the same target.
 *   10 after a miss: a squash from before may still have to spring back. */
void OWN(SquashUpdate)(Actor *a)
{
    switch (attack.phase) {
    case 0:
        if (g_JudgeTick == 0)
            break;
        if (g_MatchSide[attack_actors[2]->side].hit == 1) {
            attack.phase = 1;
            squash.angle = 0;
            attack_actors[2]->squashes++;
            attack_actors[2]->squash = 0;
            if (attack_actors[3] != 0)
                attack_actors[3]->squash = 0;
            if (ON_STAGE_11 && attack_actors[2]->side != g_Stage11Side) {
                stage_hit = 1;
                stage_hit_told = 0;
            }
            Sfx_Play(SQUASH_SFX, -1, -1, -1);
        } else if (g_MatchSide[a->side].attack_state == 2) {
            OWN(SwapActors)(attack_actors);
            attack.phase = 0;
            prop.phase = PROP_RETURNS;
            OWN(PropRetarget)(a);
        } else {
            attack.phase = 10;
            prop.on = 0;
        }
        break;
    case 1:
        if (g_MatchSide[a->side].attack_timer > 0)
            break;
        attack.phase = 2;
        if (attack_actors[2]->squash != 0)
            break;
        attack_actors[2]->squash = 0x1000;
        attack_actors[2]->scale_a.vz = 16;
        if (!ON_STAGE_11) {
            if (attack_actors[2]->id == 12)
                attack_actors[2]->scale_a.vz = 6;
            if (attack_actors[2]->id == 13 || attack_actors[2]->id == 14)
                attack_actors[2]->scale_a.vz = 8;
        } else if (attack_actors[2]->side != g_Stage11Side) {
            attack_actors[2]->scale_a.vz = 4;
        }
        squash.flat[0] = attack_actors[2]->scale_a.vz;
        squash.rise[0] = attack_actors[2]->scale_base.vz - attack_actors[2]->scale_a.vz;
        if (attack_actors[3] != 0) {
            attack_actors[3]->squash = 0x1000;
            attack_actors[3]->scale_a.vz = 16;
            if (!ON_STAGE_11) {
                if (attack_actors[2]->id == 5)
                    attack_actors[3]->scale_a.vz = 6;
                if (attack_actors[2]->id == 14)
                    attack_actors[3]->scale_a.vz = 8;
            } else if (attack_actors[2]->side != g_Stage11Side) {
                attack_actors[3]->scale_a.vz = 4;
            }
            squash.flat[1] = attack_actors[3]->scale_a.vz;
            squash.rise[1] = attack_actors[3]->scale_base.vz - attack_actors[3]->scale_a.vz;
        }
        break;
    case 2:
        if (attack_actors[2]->squashes < 2) {
            squash.angle += g_FrameStep * 4;
            if (squash.angle >= 0x400) {
                squash.angle = 0x400;
                prop.on = 0;
                attack.on = 0;
                stage_hit = 0;
            }
            SPRING_BACK();
        } else {
            prop.on = 0;
            attack.on = 0;
            stage_hit = 0;
        }
        break;
    case 10:
        if (attack_actors[2]->squashes != 0) {
            if (squash.angle < 0x400 && squash.rise[0] != 0) {
                squash.angle += g_FrameStep * 4;
                if (squash.angle >= 0x400) {
                    squash.angle = 0x400;
                    attack.on = 0;
                    stage_hit = 0;
                }
                SPRING_BACK();
            } else {
                attack.on = 0;
                stage_hit = 0;
            }
        } else {
            attack.on = 0;
            stage_hit = 0;
        }
        break;
    }
}
