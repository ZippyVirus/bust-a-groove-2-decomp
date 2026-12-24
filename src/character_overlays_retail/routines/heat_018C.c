/* Heat's overlay ovl+0x18C (P1 801CC69C, P2 801D3CF0; costume 1 and 2 copies alike), USA BAG2: Heat_StartFlame.
 * DECOMPILED 2026-11-27 from the retail bytes, every instruction (66 words; the P2 copy is the same code
 * relocated). What it does: runs ovl+0x4 on the actor with the record at ovl+0x4E60, keeps the side's texture-slot
 * record (CharTexSlots[side][Heat]) in ovl+0x6428, then starts the first free one of three 0x14-byte slots at
 * ovl+0x4E70 (active, timers, the start parameter) and hands its index and angle (param / 3 * 2, as a short) to
 * ovl+0x92C, the projectile setup. On the Robo-Z Gold stage (stage kind byte 0 == 11) it then calls the stage
 * overlay's event routine 801E3C1C with 4. Names: Speculative (from this code only). */

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;

#define CHAR_HEAT 0                              /* Heat's character id: the column this overlay reads */
#define CHAR_ROWS 19

typedef struct TexSlot TexSlot;                  /* a dancer's texture-slot record (opaque here) */
typedef struct Actor {
    u8 opaque0[5];
    u8 side;                                     /* +0x05 */
} Actor;
typedef struct FlameSlot {                       /* 0x14 bytes */
    s16 active;                                  /* +0x00 0 = free */
    s16 h2;                                      /* +0x02 set to 1 */
    s16 h4;                                      /* +0x04 */
    s16 h6;                                      /* +0x06 */
    s16 param;                                   /* +0x08 the start parameter (low half) */
    s16 hA;                                      /* +0x0A */
    u8 opaqueC[4];
    u8 b10, b11;                                 /* +0x10, +0x11 cleared after the setup call */
    u8 opaque12[2];
} FlameSlot;

extern TexSlot *CharTexSlots[2][CHAR_ROWS];      /* 800548CC [side][character] */
extern u8 *g_StageObject;                        /* 8008A2C8 byte 0 = stage kind */
extern u8 Heat_Ovl4E60[];                        /* ovl+0x4E60 the record ovl+0x4 receives */
extern FlameSlot Heat_FlameSlots[3];             /* ovl+0x4E70 */
extern TexSlot *Heat_TexSlot;                    /* ovl+0x6428 */

void Heat_Ovl0004(Actor *actor, void *record);   /* ovl+0x4 */
void Heat_Ovl092C(int slot, int angle);          /* ovl+0x92C the projectile setup */
void Stage11_Event(int code);                    /* 801E3C1C the Robo-Z Gold stage overlay */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 67 words, 4 bytes longer. */
void Heat_StartFlame(Actor *actor, u32 param)
{
    FlameSlot *s = Heat_FlameSlots;
    s16 third;
    int i;

    Heat_Ovl0004(actor, Heat_Ovl4E60);
    Heat_TexSlot = CharTexSlots[actor->side][CHAR_HEAT];
    third = (s16)(param / 3);                    /* unsigned divide (multu 0xAAAAAAAB), kept as a short */
    for (i = 0; i < 3; i++, s++) {
        if (s->active == 0) {
            s->active = 1;
            s->h4 = 0;
            s->h2 = 1;
            s->h6 = 0;
            s->param = param;
            s->hA = 0;
            Heat_Ovl092C(i, third * 2);
            s->b10 = 0;
            s->b11 = 0;
            break;
        }
    }
    if (*g_StageObject == 11)
        Stage11_Event(4);
}
