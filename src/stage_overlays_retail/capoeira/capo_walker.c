/* capo_walker.c -- the animal on four legs that walks through Capoeira's stage, and the key frames that move it.
 *
 * A mover follows a list of keys. Each key says at which vblank it starts and what it does: set a place, a speed or an
 * angle, switch on an acceleration, or glide to a point. Two movers add up to the animal's place: `walk` goes from post to
 * post, and `hop` repeats one step of 64 vblanks, which also swings the legs. */
#include "capo_stage.h"

/* 801DB24C, 124 bytes */
s32 CapoMover_Reset(CapoMover *m)
{
    MATRIX *mat;

    memset(m, 0, sizeof(CapoMover));
    mat = &m->m;
    COPY_ROTATION(mat, &g_IdentityMatrix);
    m->accelKey = &g_CapoNoKey;
    m->dragKey = &g_CapoNoKey;
    m->spinKey = &g_CapoNoKey;
    m->glideKey = &g_CapoNoKey;
    return 1;
}

/* 801DB2C8, 1896 bytes: one vblank. Returns 0 at the end of the list, else 1 or what key 14 gives. */
s32 CapoMover_Step(CapoMover *m, CapoKey *key)
{
    s32 result = 1;

    while (key->time <= m->time) {
        switch (key->kind) {
        case 0:                 /* be at a place */
            MAT_PLACE(&m->m, key->x, key->y, key->z);
            break;
        case 1: {               /* be at a point of the model */
            StageMesh *mesh = NODE(12)->mesh;
            s32 point = key->x;

            m->m.t[0] = mesh->v[point].vx >> 2;
            m->m.t[1] = mesh->v[point].vy >> 2;
            m->m.t[2] = mesh->v[point].vz >> 2;
            break;
        }
        case 2:
            VEC_SET(SVECTOR, &m->vel, key->x, key->y, key->z);
            break;
        case 3:
            VEC_ADD(SVECTOR, m->vel, key->x, key->y, key->z);
            break;
        case 4:
            VEC_SET(SVECTOR, &m->rot, key->x, key->y, key->z);
            break;
        case 5:
            VEC_ADD(SVECTOR, m->rot, key->x, key->y, key->z);
            break;
        case 6:
            VEC_SET(SVECTOR, &m->accel, key->x, key->y, key->z);
            break;
        case 7:
            m->accelKey = key;
            break;
        case 8:
            VEC_SET(SVECTOR, &m->drag, key->x, key->y, key->z);
            break;
        case 9:
            m->dragKey = key;
            break;
        case 10:                /* glide to a place */
            m->left.vx = (key->x - m->m.t[0]) >> key->shift;
            m->left.vy = (key->y - m->m.t[1]) >> key->shift;
            m->left.vz = (key->z - m->m.t[2]) >> key->shift;
            key->end = key->time + (1 << key->shift);
            m->glideKey = key;
            break;
        case 11: {              /* glide to a point of the model */
            StageMesh *mesh = NODE(12)->mesh;
            s32 point = key->x;

            m->left.vx = (mesh->v[point].vx >> 2) - m->m.t[0];
            m->left.vy = (mesh->v[point].vy >> 2) - m->m.t[1];
            m->left.vz = (mesh->v[point].vz >> 2) - m->m.t[2];
            m->glideKey = key;
            key->end = key->time + (1 << key->shift);
            break;
        }
        case 12:
            VEC_SET(SVECTOR, &m->spin, key->x, key->y, key->z);
            break;
        case 13:
            m->spinKey = key;
            break;
        case 14:
            result = key->x;
            break;
        case 15:
            return 0;
        }
        m->key++;
        key++;
    }

    VEC_ADD(SVECTOR, m->accel, m->accelKey->x, m->accelKey->y, m->accelKey->z);
    VEC_ADD(SVECTOR, m->drag, m->dragKey->x, m->dragKey->y, m->dragKey->z);
    VEC_ADD(SVECTOR, m->spin, m->spinKey->x, m->spinKey->y, m->spinKey->z);
    VEC_ADD(SVECTOR, m->vel, m->accel.vx, m->accel.vy, m->accel.vz);
    if (m->glideKey != &g_CapoNoKey && (1 << m->glideKey->shift) != m->time - m->glideKey->time) {
        SVECTOR d;

        d.vx = m->left.vx / ((1 << m->glideKey->shift) - (m->time - m->glideKey->time));
        d.vy = m->left.vy / ((1 << m->glideKey->shift) - (m->time - m->glideKey->time));
        d.vz = m->left.vz / ((1 << m->glideKey->shift) - (m->time - m->glideKey->time));
        MAT_MOVE(m->m, d.vx, d.vy, d.vz);
        VEC_SUB(SVECTOR, m->left, d.vx, d.vy, d.vz);
    }
    VEC_ADD(SVECTOR, m->rot, m->spin.vx, m->spin.vy, m->spin.vz);
    if (m->drag.vx + m->drag.vy + m->drag.vz != 0) {        /* slow down, but never below 0 */
        m->vel.vx -= m->drag.vx;
        m->vel.vy -= m->drag.vy;
        m->vel.vz -= m->drag.vz;
        m->vel.vx -= m->vel.vx * ((m->vel.vx >> 15) & 1);
        m->vel.vy -= m->vel.vy * ((m->vel.vy >> 15) & 1);
        m->vel.vz -= m->vel.vz * ((m->vel.vz >> 15) & 1);
    }
    MAT_MOVE(m->m, m->vel.vx, m->vel.vy, m->vel.vz);
    RotMatrix(&m->rot, &m->m);
    if (m->time >= m->accelKey->time + m->accelKey->end)
        m->accelKey = &g_CapoNoKey;
    if (m->time >= m->dragKey->time + m->dragKey->end)
        m->dragKey = &g_CapoNoKey;
    if (m->time >= m->spinKey->time + m->spinKey->end)
        m->spinKey = &g_CapoNoKey;
    if (m->time >= m->glideKey->end) {
        VEC_SET(SVECTOR, &m->left, 0, 0, 0);
        m->glideKey = &g_CapoNoKey;
    }
    m->time++;
    return result;
}

/* 801DC594, 244 bytes: opens or closes the eyes; returns whether they are open now */
s32 CapoWalker_Blink(void)
{
    RECT r;

    g_CapoWalker.eyes ^= 1;
    if (g_CapoWalker.eyes) {
        NODE(7)->scale.vy = 0x1000;
        setRECT(&r, g_CapoSheets[0].clut_rect.x, g_CapoSheets[0].clut_rect.y + 6, 16, 1);
        MoveImage(&r, g_CapoSheets[0].clut_rect.x, g_CapoSheets[0].clut_rect.y);
        return 1;
    } else {
        NODE(7)->scale.vy -= 0x400;
        setRECT(&r, g_CapoSheets[0].clut_rect.x, g_CapoSheets[0].clut_rect.y + 5, 16, 1);
        MoveImage(&r, g_CapoSheets[0].clut_rect.x, g_CapoSheets[0].clut_rect.y);
        return 0;
    }
}

/* 801DC688, 1456 bytes */
s32 CapoWalker_Step(void)
{
    s32 i;

    COPY_ROTATION(NODE(1)->local, &g_IdentityMatrix);
    COPY_ROTATION(NODE(6)->local, &g_IdentityMatrix);
    COPY_ROTATION(NODE(2)->local, &g_IdentityMatrix);
    COPY_ROTATION(NODE(5)->local, &g_IdentityMatrix);
    RotMatrixX(g_CapoWalker.side * 5 * g_CapoWalker.hop.vel.vy, NODE(1)->local);
    RotMatrixX(g_CapoWalker.side * 5 * g_CapoWalker.hop.vel.vy, NODE(6)->local);
    RotMatrixX(g_CapoWalker.side * -5 * g_CapoWalker.hop.vel.vy, NODE(2)->local);
    RotMatrixX(g_CapoWalker.side * -5 * g_CapoWalker.hop.vel.vy, NODE(5)->local);
    COPY_ROTATION(NODE(3)->local, &g_IdentityMatrix);
    COPY_ROTATION(NODE(4)->local, &g_IdentityMatrix);
    RotMatrixZ((SIN(g_CapoTick << 8) >> 3) - 0x200, NODE(3)->local);
    RotMatrixZ(-(SIN(g_CapoTick << 8) >> 3) + 0x200, NODE(4)->local);
    for (i = 0; i < (s32)g_FrameStep; i++) {
        if (!CapoMover_Step(&g_CapoWalker.walk, &g_CapoWalkKeys[g_CapoWalker.walk.key])) {
            if (g_HypeLevel > 0) {
                g_CapoFlags &= ~CAPO_WALKER;
                g_CapoFlags |= CAPO_READY;
                g_StageObject->draw[0] = 0;
                g_StageObject->draw[1] = 0;
                g_StageObject->draw[2] = 0;
                g_StageObject->draw[3] = 0;
                g_StageObject->draw[4] = 0;
                g_StageObject->draw[5] = 0;
                g_StageObject->draw[6] = 0;
                g_StageObject->draw[7] = 0;
                g_CapoGates[0] = 0;
                g_CapoGates[1] = 0;
                break;
            }
            g_CapoWalker.walk.time = 0;
            g_CapoWalker.walk.key = 0;
            CapoWalker_Blink();
            break;
        }
        switch (g_CapoWalker.walk.key) {
        case 2:
            CapoGate_Open(&g_CapoGates[1]);
            CapoGate_Close(&g_CapoGates[0]);
            break;
        case 7:
            CapoGate_Close(&g_CapoGates[1]);
            break;
        case 16:
            CapoGate_Open(&g_CapoGates[0]);
            break;
        }
        if (!CapoMover_Step(&g_CapoWalker.hop, &g_CapoHopKeys[g_CapoWalker.hop.key])) {
            g_CapoWalker.hop.time = 0;
            g_CapoWalker.hop.key = 0;
            g_CapoWalker.hop.vel.vy *= -1;
            g_CapoWalker.side *= -1;
        }
        COPY_ROTATION(NODE(0)->local, &g_CapoWalker.walk.m);
        g_StageObject->object[0].t[0] = g_CapoWalker.walk.m.t[0] + g_CapoWalker.hop.m.t[0];
        g_StageObject->object[0].t[1] = g_CapoWalker.walk.m.t[1] + g_CapoWalker.hop.m.t[1] + g_StageObject->origin[0].vy;
        g_StageObject->object[0].t[2] = g_CapoWalker.walk.m.t[2] + g_CapoWalker.hop.m.t[2];
    }
    return 1;
}

/* 801DCC38, 44 bytes: returns 0 once it is open */
s32 CapoGate_Open(s32 *gate)
{
    if (!((*gate + 0x40) & 0x400)) {
        *gate += 0x80;
        return 1;
    }
    return 0;
}

/* 801DCC64, 40 bytes: returns 0 once it is shut */
s32 CapoGate_Close(s32 *gate)
{
    if (*gate - 0x40 >= 0) {
        *gate -= 0x80;
        return 1;
    }
    return 0;
}
