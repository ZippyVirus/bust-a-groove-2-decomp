#ifndef CARD_H
#define CARD_H

/*
 * shared/card.h -- the types of card.c, the attack that Hustle Kong and Hiro have: a card flies at the opponent and draws
 * four ribbons behind it. A character's header declares the variables, because their places differ, and says what `OWN` and
 * these are:
 *
 *   CARD_HAND                       the node of the attacker's hand, where the card starts
 *   CARD_SFX_HIT                    the sound of a hit
 *   CARD_TEX                        the texture record the card's two pictures are in
 *   CARD_FLAT_U, CARD_FLAT_V        where the picture starts when the card lies flat on the screen
 *   CARD_U, CARD_V                  and when it flies
 *   CARD_CLUT                       its palette
 */
#include "copy_rotation.h"

#define CARD_RIBBONS 4
#define RIBBON_POINTS 8

typedef struct {                       /* the card, 44 bytes */
    MATRIX m;                          /* +0x00 rows 0 and 1 are its half diagonals, t its middle. Once the attack is judged
                                          t is a place on the screen */
    u32 angle;                         /* +0x20 how far along its way: a quarter turn, 0x80000, is all of it */
    s16 picture;                       /* +0x24 which of the two */
    s32 speed;                         /* +0x28 added to the angle in each frame, and grows itself */
} Card;

typedef struct {                       /* where a corner was in the last frames, the newest first; 36 bytes */
    s32 count;                         /* +0x00 points in use, 7 at most */
    DVECTOR point[RIBBON_POINTS];      /* +0x04 on the screen */
} Ribbon;

typedef struct {                       /* who takes part; actors.c fills it as one array of four */
    Actor *pair[2];                    /* +0x00 the attacker and its companion */
    Actor *target[2];                  /* +0x08 the opponent and its companion */
} CardActors;

typedef int (*CardState)(Actor *a, int slot);

/* the numbers of card_state_fn's routines */
enum { CARD_IDLE, CARD_HOLD, CARD_THROW, CARD_JUDGE, CARD_HIT, CARD_FALL, CARD_DONE, CARD_COUNTER, CARD_MISS };

#endif
