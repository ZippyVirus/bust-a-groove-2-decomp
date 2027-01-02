"""The whole characters under src/character_overlays_retail/<name>/: what the behaviour units and the scorer leave open.

A character takes one entry in CHARACTERS. Its routines' behaviour: tools/overlay_copies_diff.py; its bytes:
tools/overlay_score.py character_overlays.
"""
import csv
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import unittest

import overlay_copies_diff as copies
import main_exe_diff
from bag2_decomp import compile_psyq, toolchain
import capoeira
import chichi_sally
import columbo
import comet
import hiro
import hustle_kong
import kelly
import mcload
import shorty
import strike
import sushi_boy

ROOT = Path(__file__).resolve().parents[1]
BASES = {'P1': 0x801CC510, 'P2': 0x801D3B64}
# the executable's tables of each character's routines: (address, rows for each side)
TABLES = {'setup': (0x80054964, 19), 'init': (0x800549FC, 19), 'event': (0x800565DC, 19), 'attack': (0x80056674, 18),
          'pre_pose': (0x80052CE0, 19), 'post_pose': (0x80052D78, 19)}

# routines that only look alike: the same steps with other numbers
ALIKE = [
    # each dancer's own list of nodes; Hiro's is Capoeira's (shared/node_map.c), in Hustle Kong's 7 of the 14 parts differ
    ['Capoeira_NodeMap', 'Hiro_NodeMap', 'HustleKong_NodeMap'],
    # if the attack is on: judge it, and go on with it. Each attack has its own variables and its own two routines
    ['Capoeira_AttackUpdate', 'ChichiSally_AttackUpdate', 'Kelly_AttackUpdate', 'McLoad_AttackUpdate'],
]


def broken_ufo(character):
    """One wrong detail for each routine of shared/actors.c and shared/ufo.c."""
    return {f'{character}_{routine}': change for routine, change in {
        'GetActors': ('out[0] = g_DancerObjects[a->side][0]', 'out[0] = g_DancerObjects[a->side][1]'),
        'SwapActors': ('actors[3] = t;', ''),
        'AttackReset': ('ufo_attack.wait = 0;', ''),
        'AttackStart': ('a->shrinks < 2', 'a->shrinks < 1'),
        'AttackUpdate': ('attack_actors[0]', 'attack_actors[2]'),
        'UfoUpdate': ('opp->nodes[24].bind.scale', 'opp->nodes[23].bind.scale'),
        'AttackJudge': ('if (ufo_attack.left <= 0)', 'if (ufo_attack.left < 0)'),
        'BeamReset': ('0x2000 / ', '0x1000 / '),
        'BeamUpdate': ('ufo_attack.swing = 0x2000;', ''),
        'ChainInit': ('i == count - 1', 'i == count'),
        'ChainFollow': ('link->pos.vz = link->prev->old.vz', 'link->pos.vz = link->prev->old.vy'),
        'BeamDraw': ('beam_frame > 13', 'beam_frame > 12'),
        'LineDraw': ('setRGB1(p, r1, g1, b1)', 'setRGB1(p, r1, g1, b0)'),
        'UfoArrive': ('centre.vy + 200', 'centre.vy + 201'),
        'UfoCircleIn': ('* 25 >> 12', '* 24 >> 12'),
        'UfoCircleOut': ('ufo.radius > 900', 'ufo.radius >= 900'),
        'UfoDraw': ('ufo_turn + 128', 'ufo_turn + 127'),
        'PlateDraw': ('v[3].vx = 30;', 'v[3].vx = 31;'),
    }.items()}


def broken_cage(character):
    """The same for shared/actors.c, cage.c and the two sprites."""
    return {f'{character}_{routine}': change for routine, change in {
        'GetActors': ('out[2] = g_DancerObjects[a->side ^ 1][0]', 'out[2] = g_DancerObjects[a->side][0]'),
        'SwapActors': ('actors[3] = t;', ''),
        'AttackReset': ('cage_ring[i].age = 0;', 'cage_ring[i].age = 1;'),
        'AttackStart': ('cage_stage_event = 0;', ''),
        'AttackUpdate': ('cage_timer[i] += g_FrameStep;', 'cage_timer[i]++;'),
        'StateIdle': ('return 1;', 'return 0;'),
        'StateRise': ('speed.vy = -3;', 'speed.vy = -2;'),
        'StateFly': ('step < 2000', 'step < 3000'),
        'StateDrop': ('(cage_frames[slot] >> 1)', '(cage_frames[slot] >> 1) - 1'),
        'StateJudge': ('return 2;', 'return 1;'),
        'StateShrink': ('j < 2', 'j < 3'),
        'StateHop': ('cage_state[slot]++;', ''),
        'StateHopGlow': ('b->frame++;', ''),
        'StateGrow': ('size->vz >= 0x1000', 'size->vz >= 0xFFF'),
        'StateRest': ('cage_timer[slot] += g_FrameStep;', ''),
        'StateMiss': ('- cage_timer[slot] < 0', '- cage_timer[slot] <= 0'),
        'StateCounter': ('cage_state[slot] = CAGE_FLY;', 'cage_state[slot] = CAGE_DROP;'),
        'BouncersOn': ('t->id == 6', 't->id == 2'),
        'Burst': ('p->to_z = to.vz;', ''),
        'BouncersInit': ('rand() % 4', 'rand() % 3'),
        'BouncersDraw': ('b->kind == 2', 'b->kind == 3'),
        'GlowDraw': ('* 8 + 100', '* 8 + 99'),
        'ParticlesOff': ('i < PARTICLES', 'i < PARTICLES - 1'),
        'ParticleAdd': ('i == PARTICLES', 'i == PARTICLES - 1'),
        'ParticlesMove': ('p->y < 0', 'p->y < 9'),
        'ParticlesDraw': ('q->vy += 90;', 'q->vy += 91;'),
        'RingsUpdate': ('r->age >= 32', 'r->age > 32'),
        'RingsLand': ('r->step = 0;', ''),
        'FlashAdd': ('s->life = 16;', 's->life = 15;'),
        'FlashesDraw': ('s->life <= 16', 's->life <= 15'),
        'RingSpawn': ('height = 250', 'height = 249'),
        'RingDraw': ('depth[i] + depth[0]', 'depth[i] + depth[1]'),
        'SparksOff': ('i < CAGE_SPARKS', 'i < CAGE_SPARKS - 1'),
        'SparkAdd': ('rand() & 0x7F', 'rand() & 0x3F'),
        'SparksMove': ('if (s->vy < 4)', 'if (s->vy < 5)'),
        'SparksDraw': ('+ 320', '+ 256'),
        'SpriteTurned': ('/ 5 / depth', '/ 6 / depth'),
        'SpriteStanding': ('- y * 2', '- y'),
    }.items()}


def broken_card(character):
    """The same for shared/actors.c and card.c."""
    return {f'{character}_{routine}': change for routine, change in {
        'GetActors': ('out[2] = g_DancerObjects[a->side ^ 1][0]', 'out[2] = g_DancerObjects[a->side][0]'),
        'SwapActors': ('actors[3] = t;', ''),
        'AttackReset': ('setVector(&card_start[1], 0, 0, 0);', ''),
        'AttackStart': ('card_stage_event = 0;', ''),
        'AttackUpdate': ('card_stage_event ^=', 'card_stage_event ='),
        'StateIdle': ('return 1;', 'return 0;'),
        'StateHold': ('- CARD_LEAD', '- CARD_LEAD + 1'),
        'StateThrow': ('card.speed += CARD_FASTER;', ''),
        'StateJudge': ('bar_timer >> 1', 'bar_timer >> 2'),
        'StateHit': ('card_frames[slot] >> 1', 'card_frames[slot]'),
        'StateFall': (') << 2', ') << 1'),
        'StateDone': ('CARD_IDLE', 'CARD_HOLD'),
        'StateCounter': ('card_timer[slot] -= card_frames[slot];', 'card_timer[slot] = card_frames[slot];'),
        'StateMiss': ('CARD_DONE', 'CARD_FALL'),
        'CardToScreen': ('card.m.t[1] = screen.vy;', 'card.m.t[1] = screen.vx;'),
        'CardReset': ('rand() & 1', 'rand() & 3'),
        'CardMove': ('>> 8 & 0xFFF', '>> 9 & 0xFFF'),
        'CardFlat': ('y += dy;', ''),
        'CardDraw': ('CORNER(2, -, 1)', 'CORNER(2, -, 0)'),
        'ViewToWorld': ('out->vz += g_CameraPos.vz;', ''),
        'RibbonAdd': ('r->count = RIBBON_POINTS - 1;', 'r->count = RIBBON_POINTS;'),
        'RibbonAddXY': ('r->point[0].vy = y;', ''),
        'RibbonsSpread': ('right->vx += 64;', 'right->vx += 63;'),
        'RibbonClear': ('i < RIBBON_POINTS', 'i < RIBBON_POINTS - 1'),
        'RibbonDraw': ('RAINBOW_B(i) * i / 8', 'RAINBOW_B(i) * i / 9'),
        'RibbonDrawLate': ('i < a->count - 1', 'i < a->count'),
        'QuadGT4': ('(semi - 1) << 5', 'semi << 5'),
        'QuadG4': ('poly->code |= 2;', ''),
    }.items()}


def broken_props(character):
    """The same for shared/actors.c and props.c."""
    return {f'{character}_{routine}': change for routine, change in {
        'GetActors': ('out[2] = g_DancerObjects[a->side ^ 1][0]', 'out[2] = g_DancerObjects[a->side][0]'),
        'SwapActors': ('actors[3] = t;', ''),
        'AttackReset': ('p->turn.vz = 0;', ''),
        'Retarget': ('circle = wait - 2;', 'circle = wait - 1;'),
        'AttackUpdate': ('g_JudgeTick == 1', 'g_JudgeTick == 2'),
        'AttackJudge': ('props_missed = 2;', ''),
        'PropDraw': ('0x339C', '0x339D'),
        'LineStep': ('dx >= i', 'dx > i'),
        'RingsInit': ('i * 0x400', 'i * 0x401'),
        'RingsUpdate': ('* 75 >> 10', '* 74 >> 10'),
        'RingDraw': ('(u32)ring_depth < 0x1000', '(u32)ring_depth <= 0x1000'),
        'SparkleScatter': ('+ 0x670', '+ 0x671'),
        'ChainInit': ('i == count - 1', 'i == count'),
        'ChainFollow': ('link->pos.vz = link->prev->old.vz', 'link->pos.vz = link->prev->old.vy'),
        'SparksClear': ('s->on = 0;', ''),
        'SparkAt': ('s->frame = 0;', ''),
        'SparksDraw': ('s->frame >= 4', 's->frame > 4'),
    }.items()}


CHARACTERS = {
    'strike': dict(
        id=1, disc='Strike', routines=strike.ROUTINES, units=strike.UNITS, data=(0x30CC, 0x3E16),
        tables=dict(setup='Strike_NodeMap', init='Strike_Setup', event='Strike_Event', attack='Strike_AttackEvent',
                    pre_pose='Strike_PrePose', post_pose='Strike_PostPose'),
        # one wrong detail for each routine; its unit must notice. PrePose is empty.
        broken={
            'Strike_GetActors': ('out[3] = g_DancerObjects[a->side ^ 1][1]', 'out[3] = g_DancerObjects[a->side][1]'),
            'Strike_SwapActors': ('actors[3] = t;', 'actors[2] = t;'),
            'Strike_AttackReset': ('strike_elapsed[0] = strike_elapsed[1] = 0;', 'strike_elapsed[0] = 0;'),
            'Strike_AttackStart': ('strike_stage_event = 0;', ''),
            'Strike_AttackUpdate': ('strike_stage_event == 1 &&', ''),
            'Strike_AttackIdle': ('return 1;', 'return 0;'),
            'Strike_AttackCrack': ('strike_unused[slot] = 0;', ''),
            'Strike_AttackJudge': ('strike_actor[0]->side == 1', 'strike_actor[0]->side == 0'),
            'Strike_AttackShatter': ('strike_elapsed[slot] < 12', 'strike_elapsed[slot] < 13'),
            'Strike_AttackWait': ('> 64', '> 65'),
            'Strike_AttackEnd': ('strike_state[slot] = 0;', 'strike_state[slot] = 1;'),
            'Strike_AttackCounter': ('{0, 0, 512, 240}', '{0, 0, 512, 239}'),
            'Strike_CrackDraw': ('depth < 0x1060', 'depth < 0x1061'),
            'Strike_SparksDraw': ('s->frame++;', 's->frame += 2;'),
            'Strike_SparkSpawn': ('i == SPARKS', 'i == SPARKS - 1'),
            'Strike_ShardsInit': ('CLAMP(p->vx, 511);', 'CLAMP(p->vx, 510);'),
            'Strike_ShardsDraw': ('i < 55', 'i < 56'),
            'Strike_ShardsScatter': ('s->x - 256 < 320', 's->x - 256 < 330'),
            'Strike_NodeMap': ('part[14] = 20', 'part[14] = 21'),
            'Strike_ArmSpinA': ('-angle', 'angle'),
            'Strike_ArmSpinB': ('strike_arm_b', 'strike_arm_a'),
            'Strike_PaletteRowA': ('t->clut_y + 8', 't->clut_y + 9'),
            'Strike_PaletteRowB': ('strike_row_b = version;', ''),
            'Strike_Event': ('strike_face = 0xFF;', 'strike_face = 0;'),
            'Strike_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Strike_PostPose': ('g_FrameStep * 196', 'g_FrameStep * 195'),
            'Strike_Setup': ('strike_part_b = 43;', 'strike_part_b = 42;'),
        }),
    'columbo': dict(
        id=12, disc='Columbo', routines=columbo.ROUTINES, units=columbo.UNITS, data=(0x1784, 0x2448),
        tables=dict(setup='Columbo_NodeMap', init='Columbo_Setup', event='Columbo_Event', attack='Columbo_AttackEvent',
                    pre_pose='Columbo_PrePose', post_pose='Columbo_PostPose'),
        broken={
            'Columbo_GetActors': ('out[1] = g_DancerObjects[a->side][1]', 'out[1] = g_DancerObjects[a->side][0]'),
            'Columbo_SwapActors': ('actors[1] = actors[3];', ''),
            'Columbo_AttackReset': ('stage_hit = 0;', ''),
            'Columbo_AttackStart': ('prop.height = 0x2800', 'prop.height = 0x2801'),
            'Columbo_PropRetarget': ('* 0x400 >> 8', '* 0x401 >> 8'),
            'Columbo_AttackUpdate': ('stage_hit_told == 0', 'stage_hit_told != 2'),
            'Columbo_SquashUpdate': ('->id == 13', '->id == 15'),
            'Columbo_PropUpdate': ('case PROP_LANDS:', 'case PROP_DONE:'),
            'Columbo_PropFlyBack': ('p->angle >= 0x400', 'p->angle > 0x400'),
            'Columbo_PropFall': ('prop.angle >= 0x600', 'prop.angle > 0x600'),
            'Columbo_PropBounce': ('prop.wobbles >= 4', 'prop.wobbles >= 3'),
            'Columbo_PropDraw': ('m.t[1] = prop.pos.vy;', 'm.t[1] = prop.pos.vz;'),
            'Columbo_NodeMap': ('channel[15] = 16', 'channel[15] = 15'),
            'Columbo_Event': ('SHOW_EYE(1)', 'SHOW_EYE(2)'),
            'Columbo_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Columbo_Blink': ('PLAIN_TIME < 12', 'PLAIN_TIME < 11'),
            'Columbo_PostPose': ('g_PauseFlag == 0', '1'),
            'Columbo_Setup': ('Columbo_Event(a, 0);', ''),
        }),
    'kelly': dict(
        id=4, disc='Kelly', routines=kelly.ROUTINES, units=kelly.UNITS, data=(0x54F0, 0x61EC),
        tables=dict(setup='Kelly_NodeMap', init='Kelly_Setup', event='Kelly_Event', attack='Kelly_AttackEvent',
                    pre_pose='Kelly_PrePose', post_pose='Kelly_PostPose'),
        broken={
            **broken_props('Kelly'),
            'Kelly_AttackStart': ('wait / 6 * 5', 'wait / 5 * 4'),
            'Kelly_PropsUpdate': ('kelly_sounds_wait <= 0', 'kelly_sounds_wait < 0'),
            'Kelly_SparklesInit': ('% 48 + 48', '% 48 + 47'),
            'Kelly_SparklesUpdate': ('* 25 >> 8) + 400', '* 25 >> 8) + 401'),
            'Kelly_SparkleFall': ('s->dx -= 2;', 's->dx -= 1;'),
            'Kelly_SoundsInit': ('{0, 20, 40}', '{0, 20, 39}'),
            'Kelly_SoundsUpdate': ('kelly_sounds_on == 1', 'kelly_sounds_on != 0'),
            'Kelly_RibbonOff': ('a->costume == 0', 'a->costume != 2'),
            'Kelly_RibbonStart': ('ribbon_start_a', 'ribbon_edge_a'),
            'Kelly_RibbonUpdate': ('a->shown_b == 1', 'a->shown_b != 2'),
            'Kelly_RibbonInit': ('0x100 - i * 0x20', '0x100 - i * 0x1F'),
            'Kelly_RibbonDraw': ('l->prev->old_b.vy', 'l->prev->old_a.vy'),
            'Kelly_MatrixNormal': ('sh $t2, 0xa($a1)', 'sh $t2, 0x8($a1)'),
            'Kelly_VecNormalize': ('li $at, -0x2', 'li $at, -0x1'),
            'Kelly_HairTip': ('m->m[1][1]', 'm->m[1][2]'),
            'Kelly_HairUpdate': ('GUARD(kelly_guard_2, NEAR_WAY)', 'GUARD(kelly_guard_2, FAR_WAY)'),
            'Kelly_PoseNodes': ('kelly_posed == kelly_hair_3', 'kelly_posed == kelly_hair_2'),
            'Kelly_Pose': ('Kelly_PoseNodes(node->sibling, place, scale)', 'Kelly_PoseNodes(node->sibling, root, scale)'),
            'Kelly_NodeMap': ('part[14] = 21', 'part[14] = 20'),
            'Kelly_Event': ('kelly_mouth_shown = 0xFF;', ''),
            'Kelly_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Kelly_Blink': ('BLINK_TIME < 30', 'BLINK_TIME < 29'),
            'Kelly_PostPose': ('/ 120', '/ 121'),
            'Kelly_Setup': ('kelly_hair = 14;', 'kelly_hair = 15;'),
        }),
    'shorty': dict(
        id=5, disc='Shorty', routines=shorty.ROUTINES, units=shorty.UNITS, data=(0x4658, 0x52DC),
        tables=dict(setup='Shorty_NodeMap', init='Shorty_Setup', event='Shorty_Event', attack='Shorty_AttackEvent',
                    pre_pose='Shorty_PrePose', post_pose='Shorty_PostPose'),
        broken={
            'Shorty_GetActors': ('out[2] = g_DancerObjects[a->side ^ 1][0]', 'out[2] = g_DancerObjects[a->side][0]'),
            'Shorty_SwapActors': ('actors[1] = actors[3];', ''),
            'Shorty_AttackReset': ('prop.on = 0;', ''),
            'Shorty_AttackStart': ('prop.height = 0x2800', 'prop.height = 0x2801'),
            'Shorty_PropRetarget': ('(size * g_StageObject->scale >> 8) / 14', '(size * g_StageObject->scale >> 8) / 15'),
            'Shorty_AttackUpdate': ('stage_hit_told == 0', 'stage_hit_told != 2'),
            'Shorty_SquashUpdate': ('->id == 13', '->id == 15'),
            'Shorty_PropUpdate': ('case 99:', 'case 98:'),
            'Shorty_PropFlyBack': ('p->angle >= 0x400', 'p->angle > 0x400'),
            'Shorty_PropFall': ('prop.angle >= 0x600', 'prop.angle > 0x600'),
            'Shorty_PropBounce': ('s * 0x500', 's * 0x501'),
            'Shorty_DrawDrops': ('d->left == 0', 'd->left != 0'),
            'Shorty_PropDraw': ('node[6]', 'node[5]'),
            'Shorty_SpriteTurned': ('/ 5 / depth', '/ 6 / depth'),
            'Shorty_ColumboInit': ('jump.state = -1;', 'jump.state = 0;'),
            'Shorty_ColumboJump': ('(s16)jump.angle <= 0x400', '(s16)jump.angle < 0x400'),
            'Shorty_ColumboRelease': ('g_GameType == 4', 'g_GameType == 3'),
            'Shorty_NodeMap': ('part[14] = 21', 'part[14] = 20'),
            'Shorty_ColumboNodeMap': ('channel[15] = 16', 'channel[15] = 15'),
            'Shorty_Event': ('n[34].type = 4;', 'n[34].type = 0;'),
            'Shorty_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Shorty_Blink': ('BLINK_TIME < 30', 'BLINK_TIME < 29'),
            'Shorty_ColumboBlink': ('PLAIN_TIME < 12', 'PLAIN_TIME < 11'),
            'Shorty_MatrixNormal': ('sh $t2, 0xa($a1)', 'sh $t2, 0x8($a1)'),
            'Shorty_VecNormalize': ('li $at, -0x2', 'li $at, -0x1'),
            'Shorty_HairTipA': ('m->m[1][1]', 'm->m[1][2]'),
            'Shorty_HairTipB': ('m->t[2]', 'm->t[1]'),
            'Shorty_HairSpring': ('turned >= 100', 'turned > 100'),
            'Shorty_ColumboPrePose': ('Shorty_ColumboJump(a);', ''),
            'Shorty_PostPose': ('/ 120', '/ 121'),
            'Shorty_Setup': ('shorty_head = 14', 'shorty_head = 15'),
        }),
    'capoeira': dict(
        id=10, disc='Capoeira', routines=capoeira.ROUTINES, units=capoeira.UNITS, data=(0x2D60, 0x39A4),
        tables=dict(setup='Capoeira_NodeMap', init='Capoeira_Setup', event='Capoeira_Event', attack='Capoeira_AttackEvent',
                    pre_pose='Capoeira_PrePose', post_pose='Capoeira_PostPose'),
        empty=[],
        broken={
            **broken_ufo('Capoeira'),
            'Capoeira_FlashOff': ('capoeira_flashes = 0;', ''),
            'Capoeira_PaletteEvent': ('case 2001:\n        capoeira_flashes = 0;', 'case 2001:'),
            'Capoeira_PaletteCycle': ('g_MatchTimer >> 2', 'g_MatchTimer >> 3'),
            'Capoeira_NodeMap': ('part[5] = 6', 'part[5] = 5'),
            'Capoeira_Event': ('n[14].child = &n[19]', 'n[14].child = &n[18]'),
            'Capoeira_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Capoeira_PrePose': ('Capoeira_PaletteCycle(a);', ''),
            'Capoeira_PostPose': ('Capoeira_AttackUpdate(a);', ''),
            'Capoeira_Setup': ('PLACE_LIKE(21, 15);', 'PLACE_LIKE(21, 18);'),
        }),
    'chichi_sally': dict(
        id=14, disc='Chichi and Sally', routines=chichi_sally.ROUTINES, units=chichi_sally.UNITS, data=(0x3558, 0x42B0),
        tables=dict(setup='ChichiSally_NodeMap', init='ChichiSally_Setup', event='ChichiSally_Event',
                    attack='ChichiSally_AttackEvent', pre_pose='ChichiSally_PrePose', post_pose='ChichiSally_PostPose'),
        empty=[],
        broken={
            **broken_ufo('ChichiSally'),
            'ChichiSally_HeadReset': ('lights[SALLY].on = 0;', ''),
            'ChichiSally_HeadEvent': ('code == 2417', 'code == 2416'),
            'ChichiSally_HeadsUpdate': ('i < 2', 'i < 1'),
            'ChichiSally_LightIfShown': ('a->shown_b == 1', '1'),
            'ChichiSally_HeadUpdate': ('h->phase >= 2048', 'h->phase > 2048'),
            'ChichiSally_DrawLight': ('size * 3 >> 2', 'size * 3 >> 3'),
            'ChichiSally_NodeMap': ('channel[12] = 13', 'channel[12] = 11'),
            'ChichiSally_Event': ('case 2417:', ''),
            'ChichiSally_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'ChichiSally_Blink': ('chichi_sally_blink_time < 12', 'chichi_sally_blink_time < 11'),
            'ChichiSally_PrePose': ('ChichiSally_HeadsUpdate(a);', ''),
            'ChichiSally_PostPose': ('ChichiSally_LightIfShown(a, CHICHI);', 'ChichiSally_LightIfShown(a, SALLY);'),
            'ChichiSally_CompanionPost': ('SALLY', 'CHICHI'),
            'ChichiSally_Setup': ('ChichiSally_Blink(a, -1);', ''),
            'ChichiSally_TreeWalkA': ('number == 4', 'number == 5'),
            'ChichiSally_DrawTreeA': ('number = -1;', 'number = 0;'),
            'ChichiSally_TreeWalkB': ('&n->light', '&n->world'),
            'ChichiSally_DrawTreeB': ('number = -1;', 'number = -2;'),
        }),
    'comet': dict(
        id=2, disc='Comet', routines=comet.ROUTINES, units=comet.UNITS, data=(0x5314, 0x60B4),
        tables=dict(setup='Comet_NodeMap', init='Comet_Setup', event='Comet_Event', attack='Comet_AttackEvent',
                    pre_pose='Comet_PrePose', post_pose='Comet_PostPose'),
        broken={
            **broken_cage('Comet'),
            'Comet_NodeMap': ('part[13] = 23', 'part[13] = 22'),
            'Comet_TreeWalkA': ('number == 4', 'number == 5'),
            'Comet_DrawTreeA': ('number = -1;', 'number = 0;'),
            'Comet_TreeWalkB': ('TREE_B_NEARER(number)', 'TREE_B_NEARER(number + 1)'),
            'Comet_DrawTreeB': ('number = -1;', 'number = -2;'),
            'Comet_Event': ('SHOW(comet_shown_b, four, nine, twelve)', 'SHOW(comet_shown_b, four, eight, twelve)'),
            'Comet_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Comet_Blink': ('BLINK_TIME < 30', 'BLINK_TIME < 29'),
            'Comet_PostPose': ('g_MatchTimer / 120', 'g_MatchTimer / 121'),
            'Comet_Setup': ('comet_joint_nine = 29;', 'comet_joint_nine = 28;'),
        }),
    'sushi_boy': dict(
        id=13, disc='Sushi Boy', routines=sushi_boy.ROUTINES, units=sushi_boy.UNITS, data=(0x4630, 0x53A0),
        tables=dict(setup='SushiBoy_NodeMap', init='SushiBoy_Setup', event='SushiBoy_Event', attack='SushiBoy_AttackEvent',
                    pre_pose='SushiBoy_PrePose', post_pose='SushiBoy_PostPose'),
        empty=['SushiBoy_PrePose'],
        broken={
            **broken_cage('SushiBoy'),
            'SushiBoy_TrailInit': ('i == TRAIL - 1', 'i == TRAIL'),
            'SushiBoy_TrailUpdate': ('a->shown_b == 1', '1'),
            'SushiBoy_TrailDraw': ('sushi_boy_pulse >= 0x800', 'sushi_boy_pulse > 0x800'),
            'SushiBoy_NodeMap': ('part[6] = 14', 'part[6] = 13'),
            'SushiBoy_PaletteSet': ('sushi_boy_palette_step[version]', 'version'),
            'SushiBoy_Event': ('sushi_boy_shown_b = a->part[8] = 18;', 'a->part[8] = 18;'),
            'SushiBoy_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'SushiBoy_Blink': ('PLAIN_TIME < 12', 'PLAIN_TIME < 11'),
            'SushiBoy_PostPose': ('(u8)g_MatchTimer >> 5', '(u8)g_MatchTimer >> 4'),
            'SushiBoy_Setup': ('COPY_POSE(n, 20, 14);', 'COPY_POSE(n, 20, 17);'),
        }),
    'hiro': dict(
        id=8, disc='Hiro', routines=hiro.ROUTINES, units=hiro.UNITS, data=(0x4378, 0x50B8),
        tables=dict(setup='Hiro_NodeMap', init='Hiro_Setup', event='Hiro_Event', attack='Hiro_AttackEvent',
                    pre_pose='Hiro_PrePose', post_pose='Hiro_PostPose'),
        empty=[],
        broken={
            **broken_card('Hiro'),
            'Hiro_PropReset': ('g_GameType != 5', 'g_GameType != 4'),
            'Hiro_PropEvent': ('prop->bind.scale.vy >>= 4;', ''),
            'Hiro_PropUpdate': ('a->costume != 0', 'a->costume == 0'),
            'Hiro_SmokeMaybe': ('rand() & 0xFF', 'rand() & 0x7F'),
            'Hiro_PropDraw': ('angle >= 0x800', 'angle > 0x800'),
            'Hiro_FlightDraw': ('event == 1601', 'event == 1602'),
            'Hiro_SmokeStart': ('hiro_smoke.count = 0;', ''),
            'Hiro_SmokeAnimate': ('v + 127', 'v + 128'),
            'Hiro_SmokeFrame': ('clut_y + 9)', 'clut_y + 10)'),
            'Hiro_NodeMap': ('part[10] = 14', 'part[10] = 13'),
            'Hiro_Event': ('a->head = 25;', ''),
            'Hiro_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'Hiro_Blink': ('BLINK_TIME < 30', 'BLINK_TIME < 29'),
            'Hiro_PrePose': ('Hiro_PropUpdate(a);', ''),
            'Hiro_PostPose': (' && hiro_no_blink == 0', ''),
            'Hiro_Setup': ('COPY_POSE(n, 20, 18);', 'COPY_POSE(n, 20, 15);'),
        }),
    'hustle_kong': dict(
        id=17, disc='Hustle Kong', routines=hustle_kong.ROUTINES, units=hustle_kong.UNITS, data=(0x2D20, 0x39EC),
        tables=dict(setup='HustleKong_NodeMap', init='HustleKong_Setup', event='HustleKong_Event',
                    attack='HustleKong_AttackEvent', pre_pose='HustleKong_PrePose', post_pose='HustleKong_PostPose'),
        empty=['HustleKong_PrePose'],
        broken={
            **broken_card('HustleKong'),
            'HustleKong_NodeMap': ('part[10] = 17', 'part[10] = 16'),
            'HustleKong_Event': ('hustle_kong_shown_b = a->part[11] = 20;', 'a->part[11] = 20;'),
            'HustleKong_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'HustleKong_Blink': ('PLAIN_TIME < 12', 'PLAIN_TIME < 11'),
            'HustleKong_PostPose': (' && g_PauseFlag == 0', ''),
            'HustleKong_Setup': ('COPY_POSE(n, 20, 18);', 'COPY_POSE(n, 20, 15);'),
        }),
    'mcload': dict(
        id=16, disc='McLoad', routines=mcload.ROUTINES, units=mcload.UNITS, data=(0x2E0C, 0x3B94),
        tables=dict(setup='McLoad_NodeMap', init='McLoad_Setup', event='McLoad_Event', attack='McLoad_AttackEvent',
                    pre_pose='McLoad_PrePose', post_pose='McLoad_PostPose'),
        empty=[],
        broken={
            **broken_props('McLoad'),
            'McLoad_AttackStart': ('frames >> 5', 'frames >> 6'),
            'McLoad_PropsUpdate': ('p->vy += 25;', 'p->vy += 24;'),
            'McLoad_SparklesInit': ('i * 585', 'i * 584'),
            'McLoad_SparklesUpdate': ('world.t[2] + 300', 'world.t[2] + 301'),
            'McLoad_SparkleFall': ('s->dx -= 2;', 's->dx -= 1;'),
            'McLoad_SoundsInit': ('{0, 35, 55}', '{0, 35, 54}'),
            'McLoad_SoundsUpdate': ('s->delay <= 0', 's->delay < 0'),
            'McLoad_ShakeOff': ('= SHAKE_OFF', '= SHAKE_ON'),
            'McLoad_ShakeEvent': ('speed = 32', 'speed = 31'),
            'McLoad_ShakeIfOn': ('!= SHAKE_OFF', '== SHAKE_ON'),
            'McLoad_Shake': ('>= 0x800', '> 0x800'),
            'McLoad_NodeMap': ('part[6] = 13', 'part[6] = 14'),
            'McLoad_Event': ('mcload_face = 0xFF;', ''),
            'McLoad_AttackEvent': ('(a, frames, value)', '(a, value, frames)'),
            'McLoad_Blink': ('PLAIN_TIME < 12', 'PLAIN_TIME < 11'),
            'McLoad_PrePose': ('McLoad_ShakeIfOn(a);', ''),
            'McLoad_PostPose': (' && g_PauseFlag == 0', ''),
            'McLoad_Setup': ('McLoad_ShakeOff(a);', ''),
        }),
}


def body(archive, disc, side, costume=1):
    return copies.copy_code(archive, f'{disc} - Costume {costume} - {side}')


def data_block(folder, base, offset, work):
    """data.c, built with the retail compiler for one side: (its constants, its data block)."""
    source, tools = folder / 'data.c', toolchain()
    obj, ld, elf = work / 'data.o', work / 'data.ld', work / 'data.elf'
    compile_psyq(source, obj, includes=[folder], defines=[f'OVL_BASE=0x{base:08X}u'])
    known = main_exe_diff.addresses(main_exe_diff.source_text(source), base)
    names = subprocess.run([str(tools['nm']), '-u', str(obj)], capture_output=True, text=True, check=True).stdout.split()
    ld.write_text(''.join(f'{n} = 0x{known[n]:08X};\n' for n in names if n != 'U') + f'SECTIONS {{ .rodata 0x{base:08X} : '
                  f'{{ *(.rodata*) }} .data 0x{base + offset:08X} : {{ *(.data*) }} /DISCARD/ : {{ *(*) }} }}\n',
                  encoding='utf-8')
    subprocess.run([str(tools['ld']), '-EL', '-T', str(ld), '-o', str(elf), str(obj)], check=True)
    out = []
    for section in ('.rodata', '.data'):
        subprocess.run([str(tools['objcopy']), '-O', 'binary', '-j', section, str(elf), str(work / 'x.bin')], check=True)
        out.append((work / 'x.bin').read_bytes())
    return out


class WholeCharacters(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.archive = copies.m.project_file('extracted/USA/BUST2.BIN').read_bytes()
        cls.ram = copies.m.base_image()

    def test_both_costumes_are_the_same_bytes(self):
        for name, ch in CHARACTERS.items():
            for side in BASES:
                with self.subTest(name, side=side):
                    self.assertEqual(body(self.archive, ch['disc'], side), body(self.archive, ch['disc'], side, 2))

    def test_the_data_block_is_retails(self):
        with tempfile.TemporaryDirectory(prefix='character_data_') as work:
            for name, ch in CHARACTERS.items():
                for side, base in BASES.items():
                    with self.subTest(name, side=side):
                        retail = body(self.archive, ch['disc'], side)
                        constants, data = data_block(ROOT / 'src/character_overlays_retail' / name, base,
                                                     ch['data'][0], Path(work))
                        self.assertEqual(constants, retail[:len(constants)])
                        self.assertEqual(data, retail[slice(*ch['data'])])

    def test_the_table_of_square_roots_is_one(self):
        """Kelly's stands behind the constants of her routines and Shorty's in front of her data, which is compared above."""
        kelly_code, shorty_code = (body(self.archive, CHARACTERS[n]['disc'], 'P1') for n in ('kelly', 'shorty'))
        self.assertEqual(kelly_code[0x64:0x1E4], shorty_code[4:0x184])

    def test_the_executable_calls_these_routines(self):
        for name, ch in CHARACTERS.items():
            for number, base in enumerate(BASES.values()):
                for table, routine in ch['tables'].items():
                    with self.subTest(name, side=number, table=table):
                        address, rows = TABLES[table]
                        at = (address + 4 * (number * rows + ch['id'])) & 0x1FFFFF
                        self.assertEqual(struct.unpack_from('<I', self.ram, at)[0], base + ch['routines'][routine])

    def test_the_ledgers_have_every_routine(self):
        folder = ROOT / 'decomp/character_overlays'
        with (folder / 'retail_ledger.csv').open(encoding='utf-8', newline='') as f:
            once = {r['name']: (int(r['address'], 16), int(r['bytes'])) for r in csv.DictReader(f)}
        with (folder / 'side_ledger.csv').open(encoding='utf-8', newline='') as f:
            sides = {(r['name'], int(r['address'], 16)): int(r['bytes']) for r in csv.DictReader(f)}
        for name, ch in CHARACTERS.items():
            for u in ch['units']:
                with self.subTest(name, routine=u['name']):
                    self.assertEqual(sides[u['symbol'], u['entry']], u['size'])
                    if u['side'] == 0:
                        self.assertEqual(once[u['symbol']], (u['entry'], u['size']))

    def test_a_routine_that_two_characters_have_is_written_once(self):
        """Retail's routines of 12 instructions or more, without the addresses and other 16-bit constants in them, beside
        where the C has them."""
        seen, source = {}, {}
        for name, ch in CHARACTERS.items():
            folder = ROOT / 'src/character_overlays_retail' / name
            for include in re.findall(r'^#include "\.\./shared/(\w+\.c)"$', (folder / 'overlay.c').read_text(
                    encoding='utf-8'), re.M):
                text = (folder.parent / 'shared' / include).read_text(encoding='utf-8')
                for macro, prefix in copies.shared_names(folder):
                    source.update({prefix + r: include for r in re.findall(rf'^ *\w+ \*?{macro}\((\w+)\)\([^;{{]*\)\n *\{{',
                                                                           text, re.M)})
                    source.update({prefix + r: include for r in re.findall(rf'^"?TEXT\({macro}\((\w+)\)\) ": "', text, re.M)})
            code = body(self.archive, ch['disc'], 'P1')
            for u in (u for u in ch['units'] if u['side'] == 0 and u['size'] >= 0x30):
                at = ch['routines'][u['symbol']]
                words = struct.unpack_from(f'<{u["size"] // 4}I', code, at)
                shape = tuple(w if w >> 26 == 0 else w & 0xFC000000 if w >> 26 in (2, 3) else w & 0xFFFF0000 for w in words)
                seen.setdefault(shape, {})[name] = u['symbol']
        for names in (sorted(s.values()) for s in seen.values()):
            if len(names) > 1 and names not in ALIKE:
                with self.subTest(names):
                    self.assertEqual(len({source.get(n, n) for n in names}), 1, 'move it to shared/')

    def test_a_broken_routine_fails_its_unit(self):
        for name, ch in CHARACTERS.items():
            source = ROOT / 'src/character_overlays_retail' / name / 'overlay.c'
            text = copies.whole_source(source)
            untested = {u['symbol'] for u in ch['units'] if u['symbol'] not in ch['broken']}
            self.assertEqual(untested, set(ch.get('empty', [f'{name.title()}_PrePose'])))
            with tempfile.TemporaryDirectory(prefix='character_broken_') as work:
                # beside a copy of the headers, so that the includes still work
                folder = Path(work) / 'src' / name
                folder.mkdir(parents=True)
                for header in (source.parent.parent / 'character.h', *source.parent.glob('*.h'),
                               *(source.parent.parent / 'shared').glob('*.h')):
                    at = folder.parent / header.relative_to(source.parent.parent)
                    at.parent.mkdir(exist_ok=True)
                    at.write_bytes(header.read_bytes())
                for u in (u for u in ch['units'] if u['symbol'] in ch['broken']):
                    with self.subTest(u['name']):
                        routine, (right, wrong) = u['symbol'], ch['broken'][u['symbol']]
                        # a C routine (a nested one is indented), or one of the few that are assembly in retail too
                        start, end = re.search(rf'^( *)[^\n;]*\b{routine}\([^;{{]*\)\n\1\{{.*?^\1\}}|'
                                               rf'^TEXT\({routine}\) ": ".*?\.size " TEXT\({routine}\)', text, re.M | re.S).span()
                        self.assertIn(right, text[start:end])
                        bad = folder / f'{routine}.c'
                        bad.write_text(text[:start] + text[start:end].replace(right, wrong, 1) + text[end:],
                                       encoding='utf-8')
                        problem = copies.run_unit(dict(u, source=bad), 200, Path(work), self.archive, self.ram)
                        self.assertIsNotNone(problem)
                        self.assertRegex(problem, '^state ', 'it must fail by its behaviour')


if __name__ == '__main__':
    unittest.main()
