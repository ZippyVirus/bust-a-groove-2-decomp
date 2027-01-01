/*
 * commands.inc -- the command lists of Capoeira's moves, and the six tables that name them (data.c includes this file).
 *
 * A list is what the player has to enter for one move, LAST button first, closed by 0. The tables have one list for each
 * move: "short" ones for the moves of one bar, "long" ones for the solo's, at three levels (the level names are Likely).
 * The executable's tables 8004EDCC and 8004F00C point at the six.
 */
#define UP       0x1000
#define RIGHT    0x2000
#define DOWN     0x4000
#define LEFT     0x8000
#define TRIANGLE 0x0010
#define CIRCLE   0x0020
#define CROSS    0x0040
#define SQUARE   0x0080

u16 easy_short_1[] = {LEFT, 0};
u16 easy_short_2[] = {RIGHT, RIGHT, 0};
u16 easy_short_3[] = {UP, DOWN, 0};
u16 easy_short_4[] = {DOWN, UP, UP, 0};
u16 easy_short_5[] = {LEFT, DOWN, 0};
u16 easy_short_6[] = {LEFT, RIGHT, 0};
u16 easy_short_7[] = {RIGHT, DOWN, 0};
u16 easy_short_8[] = {UP, LEFT, 0};
u16 easy_short_9[] = {DOWN, RIGHT, 0};
u16 easy_short_10[] = {UP, DOWN, UP, 0};
u16 easy_short_11[] = {RIGHT, LEFT, 0};
u16 easy_short_12[] = {LEFT, UP, UP, 0};
u16 easy_short_13[] = {DOWN, DOWN, UP, 0};
u16 easy_short_14[] = {DOWN, DOWN, LEFT, 0};
u16 easy_short_15[] = {LEFT, DOWN, DOWN, 0};
u16 easy_short_16[] = {LEFT, UP, LEFT, 0};
u16 easy_short_17[] = {DOWN, DOWN, DOWN, 0};
u16 easy_short_18[] = {UP, LEFT, UP, 0};
u16 easy_short_19[] = {RIGHT, RIGHT, DOWN, 0};
u16 easy_short_20[] = {UP, RIGHT, LEFT, 0};
u16 easy_short_21[] = {RIGHT, DOWN, LEFT, 0};
u16 easy_short_22[] = {UP, LEFT, RIGHT, 0};
u16 easy_short_23[] = {RIGHT, LEFT, RIGHT, 0};
u16 easy_short_24[] = {DOWN, LEFT, RIGHT, 0};
u16 easy_short_25[] = {RIGHT, LEFT, DOWN, 0};
u16 easy_short_26[] = {UP, RIGHT, UP, 0};
u16 easy_short_27[] = {LEFT, RIGHT, DOWN, 0};
u16 easy_short_28[] = {DOWN, RIGHT, UP, 0};
u16 easy_short_29[] = {DOWN, RIGHT, LEFT, 0};
u16 easy_short_30[] = {UP, DOWN, LEFT, 0};
u16 easy_short_31[] = {RIGHT, DOWN, LEFT, LEFT, 0};
u16 easy_short_32[] = {DOWN, DOWN, RIGHT, UP, 0};
u16 easy_short_33[] = {RIGHT, RIGHT, UP, DOWN, 0};
u16 easy_short_34[] = {RIGHT, DOWN, DOWN, LEFT, 0};
u16 easy_short_35[] = {RIGHT, UP, LEFT, LEFT, 0};
u16 easy_short_36[] = {DOWN, DOWN, UP, RIGHT, 0};
u16 easy_short_37[] = {UP, RIGHT, DOWN, UP, 0};
u16 easy_short_38[] = {DOWN, UP, DOWN, LEFT, 0};
u16 easy_short_39[] = {UP, LEFT, DOWN, DOWN, 0};
u16 easy_short_40[] = {DOWN, LEFT, UP, UP, 0};
u16 easy_short_41[] = {UP, RIGHT, UP, RIGHT, 0};
u16 easy_short_42[] = {UP, UP, LEFT, DOWN, RIGHT, 0};
u16 easy_long_2[] = {DOWN, DOWN, 0};
u16 easy_long_1[] = {RIGHT, UP, 0};
u16 easy_long_0[] = {LEFT, DOWN, UP, 0};
u16 easy_long_13[] = {RIGHT, 0};
u16 easy_long_14[] = {UP, UP, 0};
u16 easy_long_11[] = {UP, RIGHT, 0};
u16 easy_long_12[] = {DOWN, LEFT, 0};
u16 easy_long_9[] = {DOWN, LEFT, UP, 0};
u16 easy_long_10[] = {UP, LEFT, DOWN, 0};
u16 easy_long_7[] = {LEFT, DOWN, LEFT, 0};
u16 easy_long_8[] = {LEFT, RIGHT, LEFT, 0};
u16 easy_long_5[] = {LEFT, DOWN, RIGHT, 0};
u16 easy_long_6[] = {UP, DOWN, RIGHT, 0};
u16 easy_long_3[] = {UP, DOWN, UP, DOWN, 0};
u16 easy_long_4[] = {UP, LEFT, RIGHT, DOWN, 0};
u16 easy_long_27[] = {DOWN, 0};
u16 easy_long_28[] = {LEFT, LEFT, 0};
u16 easy_long_29[] = {UP, DOWN, DOWN, 0};
u16 easy_long_30[] = {UP, DOWN, UP, 0};
u16 easy_long_23[] = {RIGHT, RIGHT, 0};
u16 easy_long_24[] = {RIGHT, LEFT, UP, 0};
u16 easy_long_25[] = {LEFT, LEFT, UP, 0};
u16 easy_long_26[] = {UP, RIGHT, DOWN, 0};
u16 easy_long_19[] = {RIGHT, DOWN, DOWN, 0};
u16 easy_long_20[] = {LEFT, LEFT, RIGHT, 0};
u16 easy_long_21[] = {LEFT, LEFT, DOWN, LEFT, 0};
u16 easy_long_22[] = {RIGHT, RIGHT, RIGHT, UP, 0};
u16 easy_long_15[] = {DOWN, UP, RIGHT, 0};
u16 easy_long_16[] = {LEFT, UP, RIGHT, 0};
u16 easy_long_17[] = {RIGHT, UP, DOWN, DOWN, 0};
u16 easy_long_18[] = {RIGHT, UP, DOWN, LEFT, 0};
u16 normal_short_1[] = {CIRCLE, 0};
u16 normal_short_2[] = {CROSS, DOWN, RIGHT, 0};
u16 normal_short_3[] = {CROSS, LEFT, UP, 0};
u16 normal_short_4[] = {CROSS, LEFT, RIGHT, RIGHT, 0};
u16 normal_short_5[] = {CROSS, RIGHT, 0};
u16 normal_short_6[] = {CIRCLE, UP, UP, 0};
u16 normal_short_7[] = {CROSS, RIGHT, DOWN, 0};
u16 normal_short_8[] = {CIRCLE, LEFT, RIGHT, RIGHT, 0};
u16 normal_short_9[] = {CROSS, DOWN, LEFT, UP, 0};
u16 normal_short_10[] = {CIRCLE, UP, UP, UP, 0};
u16 normal_short_11[] = {CROSS, LEFT, RIGHT, 0};
u16 normal_short_12[] = {CROSS, UP, UP, 0};
u16 normal_short_13[] = {CROSS, LEFT, DOWN, DOWN, 0};
u16 normal_short_14[] = {CROSS, UP, UP, UP, 0};
u16 normal_short_15[] = {CROSS, LEFT, LEFT, RIGHT, 0};
u16 normal_short_16[] = {CIRCLE, LEFT, RIGHT, UP, RIGHT, 0};
u16 normal_short_17[] = {CIRCLE, UP, DOWN, 0};
u16 normal_short_18[] = {CROSS, RIGHT, LEFT, 0};
u16 normal_short_19[] = {CIRCLE, LEFT, UP, UP, 0};
u16 normal_short_20[] = {CIRCLE, RIGHT, RIGHT, LEFT, 0};
u16 normal_short_21[] = {CIRCLE, DOWN, UP, UP, DOWN, 0};
u16 normal_short_22[] = {CROSS, LEFT, UP, RIGHT, DOWN, 0};
u16 normal_short_23[] = {CIRCLE, DOWN, RIGHT, UP, 0};
u16 normal_short_24[] = {CROSS, UP, LEFT, UP, 0};
u16 normal_short_25[] = {CIRCLE, LEFT, DOWN, LEFT, 0};
u16 normal_short_26[] = {CROSS, LEFT, UP, RIGHT, UP, 0};
u16 normal_short_27[] = {CROSS, RIGHT, LEFT, UP, DOWN, 0};
u16 normal_short_28[] = {CIRCLE, DOWN, RIGHT, RIGHT, LEFT, 0};
u16 normal_short_29[] = {CROSS, DOWN, RIGHT, DOWN, LEFT, 0};
u16 normal_short_30[] = {CIRCLE, UP, UP, RIGHT, DOWN, UP, 0};
u16 normal_short_31[] = {CROSS, DOWN, DOWN, RIGHT, 0};
u16 normal_short_32[] = {CROSS, UP, LEFT, RIGHT, UP, 0};
u16 normal_short_33[] = {CROSS, DOWN, DOWN, LEFT, DOWN, 0};
u16 normal_short_34[] = {CROSS, DOWN, RIGHT, UP, DOWN, 0};
u16 normal_short_35[] = {CIRCLE, RIGHT, DOWN, UP, LEFT, UP, 0};
u16 normal_short_36[] = {CROSS, DOWN, LEFT, RIGHT, DOWN, LEFT, 0};
u16 normal_short_37[] = {CIRCLE, UP, RIGHT, LEFT, DOWN, 0};
u16 normal_short_38[] = {CROSS, UP, DOWN, LEFT, RIGHT, DOWN, 0};
u16 normal_short_39[] = {CIRCLE, UP, DOWN, LEFT, DOWN, UP, 0};
u16 normal_short_40[] = {CROSS, DOWN, DOWN, RIGHT, DOWN, UP, 0};
u16 normal_short_41[] = {CIRCLE, RIGHT, DOWN, LEFT, UP, LEFT, 0};
u16 normal_short_42[] = {CIRCLE, DOWN, RIGHT, LEFT, UP, LEFT, DOWN, 0};
u16 normal_long_2[] = {CIRCLE, 0};
u16 normal_long_1[] = {CIRCLE, RIGHT, 0};
u16 normal_long_0[] = {CIRCLE, LEFT, RIGHT, 0};
u16 normal_long_13[] = {CIRCLE, RIGHT, RIGHT, RIGHT, 0};
u16 normal_long_14[] = {CIRCLE, RIGHT, UP, RIGHT, 0};
u16 normal_long_11[] = {CROSS, LEFT, LEFT, LEFT, 0};
u16 normal_long_12[] = {CROSS, RIGHT, DOWN, LEFT, 0};
u16 normal_long_9[] = {CIRCLE, LEFT, DOWN, UP, 0};
u16 normal_long_10[] = {CIRCLE, LEFT, LEFT, RIGHT, 0};
u16 normal_long_7[] = {CROSS, DOWN, UP, RIGHT, 0};
u16 normal_long_8[] = {CROSS, RIGHT, RIGHT, LEFT, 0};
u16 normal_long_5[] = {CIRCLE, RIGHT, DOWN, UP, RIGHT, 0};
u16 normal_long_6[] = {CIRCLE, RIGHT, UP, DOWN, LEFT, 0};
u16 normal_long_3[] = {CROSS, DOWN, UP, DOWN, UP, 0};
u16 normal_long_4[] = {CROSS, DOWN, UP, UP, DOWN, 0};
u16 normal_long_27[] = {CIRCLE, UP, LEFT, UP, 0};
u16 normal_long_28[] = {CROSS, DOWN, DOWN, 0};
u16 normal_long_29[] = {CIRCLE, UP, 0};
u16 normal_long_30[] = {CIRCLE, RIGHT, UP, RIGHT, UP, RIGHT, 0};
u16 normal_long_23[] = {CROSS, RIGHT, UP, 0};
u16 normal_long_24[] = {CIRCLE, LEFT, LEFT, 0};
u16 normal_long_25[] = {CIRCLE, DOWN, 0};
u16 normal_long_26[] = {CIRCLE, LEFT, DOWN, LEFT, DOWN, LEFT, 0};
u16 normal_long_19[] = {CROSS, DOWN, LEFT, DOWN, 0};
u16 normal_long_20[] = {CIRCLE, RIGHT, DOWN, RIGHT, 0};
u16 normal_long_21[] = {CROSS, UP, 0};
u16 normal_long_22[] = {CROSS, DOWN, RIGHT, DOWN, RIGHT, DOWN, 0};
u16 normal_long_15[] = {CIRCLE, RIGHT, DOWN, 0};
u16 normal_long_16[] = {CROSS, DOWN, 0};
u16 normal_long_17[] = {CIRCLE, UP, RIGHT, DOWN, RIGHT, DOWN, 0};
u16 normal_long_18[] = {CROSS, UP, LEFT, UP, LEFT, UP, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {CIRCLE, CIRCLE, 0};
u16 mix_short_3[] = {CIRCLE, CIRCLE, CROSS, 0};
u16 mix_short_4[] = {SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_short_5[] = {CIRCLE, CROSS, 0};
u16 mix_short_6[] = {CROSS, CIRCLE, CIRCLE, 0};
u16 mix_short_7[] = {CIRCLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_8[] = {TRIANGLE, SQUARE, SQUARE, 0};
u16 mix_short_9[] = {SQUARE, SQUARE, TRIANGLE, 0};
u16 mix_short_10[] = {CROSS, TRIANGLE, CIRCLE, 0};
u16 mix_short_11[] = {TRIANGLE, CIRCLE, CIRCLE, 0};
u16 mix_short_12[] = {TRIANGLE, CROSS, TRIANGLE, 0};
u16 mix_short_13[] = {CIRCLE, TRIANGLE, CIRCLE, 0};
u16 mix_short_14[] = {SQUARE, CROSS, TRIANGLE, 0};
u16 mix_short_15[] = {SQUARE, CROSS, SQUARE, 0};
u16 mix_short_16[] = {SQUARE, CIRCLE, TRIANGLE, 0};
u16 mix_short_17[] = {SQUARE, SQUARE, CROSS, 0};
u16 mix_short_18[] = {CROSS, CROSS, SQUARE, SQUARE, 0};
u16 mix_short_19[] = {CIRCLE, TRIANGLE, CIRCLE, TRIANGLE, 0};
u16 mix_short_20[] = {CROSS, CIRCLE, CROSS, CIRCLE, 0};
u16 mix_short_21[] = {CROSS, CROSS, CIRCLE, 0};
u16 mix_short_22[] = {CROSS, CROSS, CIRCLE, CIRCLE, 0};
u16 mix_short_23[] = {SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_24[] = {TRIANGLE, CROSS, CIRCLE, CROSS, CIRCLE, 0};
u16 mix_short_25[] = {CROSS, CROSS, SQUARE, TRIANGLE, 0};
u16 mix_short_26[] = {CIRCLE, CIRCLE, TRIANGLE, CIRCLE, 0};
u16 mix_short_27[] = {TRIANGLE, CIRCLE, TRIANGLE, CIRCLE, 0};
u16 mix_short_28[] = {CIRCLE, CIRCLE, CIRCLE, SQUARE, 0};
u16 mix_short_29[] = {CIRCLE, CIRCLE, CROSS, CROSS, 0};
u16 mix_short_30[] = {CROSS, SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_31[] = {SQUARE, TRIANGLE, TRIANGLE, CROSS, CROSS, 0};
u16 mix_short_32[] = {SQUARE, CIRCLE, CIRCLE, CROSS, CROSS, 0};
u16 mix_short_33[] = {CROSS, CROSS, CIRCLE, CROSS, 0};
u16 mix_short_34[] = {SQUARE, TRIANGLE, SQUARE, TRIANGLE, 0};
u16 mix_short_35[] = {CIRCLE, CIRCLE, CROSS, CIRCLE, CROSS, 0};
u16 mix_short_36[] = {CROSS, TRIANGLE, CROSS, TRIANGLE, CROSS, 0};
u16 mix_short_37[] = {CROSS, CROSS, TRIANGLE, TRIANGLE, CROSS, 0};
u16 mix_short_38[] = {TRIANGLE, SQUARE, CROSS, CIRCLE, TRIANGLE, 0};
u16 mix_short_39[] = {TRIANGLE, SQUARE, SQUARE, SQUARE, TRIANGLE, 0};
u16 mix_short_40[] = {SQUARE, TRIANGLE, CROSS, CIRCLE, CROSS, 0};
u16 mix_short_41[] = {CROSS, SQUARE, TRIANGLE, TRIANGLE, CROSS, 0};
u16 mix_short_42[] = {TRIANGLE, SQUARE, TRIANGLE, CROSS, CIRCLE, 0};
u16 mix_long_2[] = {CIRCLE, 0};
u16 mix_long_1[] = {SQUARE, CIRCLE, 0};
u16 mix_long_0[] = {CIRCLE, TRIANGLE, 0};
u16 mix_long_13[] = {CIRCLE, CIRCLE, 0};
u16 mix_long_14[] = {CROSS, CIRCLE, 0};
u16 mix_long_11[] = {TRIANGLE, CIRCLE, 0};
u16 mix_long_12[] = {CIRCLE, CIRCLE, TRIANGLE, 0};
u16 mix_long_9[] = {CIRCLE, CROSS, CIRCLE, 0};
u16 mix_long_10[] = {SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_long_7[] = {CIRCLE, SQUARE, SQUARE, 0};
u16 mix_long_8[] = {SQUARE, TRIANGLE, CIRCLE, 0};
u16 mix_long_5[] = {CROSS, CROSS, TRIANGLE, TRIANGLE, 0};
u16 mix_long_6[] = {CIRCLE, CIRCLE, SQUARE, SQUARE, 0};
u16 mix_long_3[] = {CROSS, TRIANGLE, TRIANGLE, CROSS, 0};
u16 mix_long_4[] = {CROSS, CIRCLE, CROSS, SQUARE, 0};
u16 mix_long_27[] = {CIRCLE, CROSS, 0};
u16 mix_long_28[] = {CROSS, CIRCLE, CIRCLE, 0};
u16 mix_long_29[] = {CIRCLE, CROSS, CROSS, 0};
u16 mix_long_30[] = {TRIANGLE, TRIANGLE, SQUARE, 0};
u16 mix_long_23[] = {CROSS, CROSS, CROSS, 0};
u16 mix_long_24[] = {TRIANGLE, CROSS, CROSS, 0};
u16 mix_long_25[] = {CIRCLE, SQUARE, TRIANGLE, 0};
u16 mix_long_26[] = {CIRCLE, SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_long_19[] = {TRIANGLE, CROSS, CROSS, TRIANGLE, 0};
u16 mix_long_20[] = {CIRCLE, TRIANGLE, CIRCLE, TRIANGLE, 0};
u16 mix_long_21[] = {CIRCLE, SQUARE, CIRCLE, SQUARE, 0};
u16 mix_long_22[] = {TRIANGLE, CROSS, TRIANGLE, CROSS, TRIANGLE, 0};
u16 mix_long_15[] = {TRIANGLE, CROSS, CIRCLE, 0};
u16 mix_long_16[] = {TRIANGLE, TRIANGLE, CROSS, CIRCLE, 0};
u16 mix_long_17[] = {TRIANGLE, TRIANGLE, CROSS, CROSS, CIRCLE, 0};
u16 mix_long_18[] = {TRIANGLE, SQUARE, TRIANGLE, CROSS, CIRCLE, 0};

u16 *capoeira_easy_short[43] = {  /* ovl+0x362C */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *capoeira_easy_long[31] = {  /* ovl+0x36D8 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7, easy_long_8,
    easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15, easy_long_16,
    easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23, easy_long_24,
    easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *capoeira_normal_short[43] = {  /* ovl+0x3754 */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *capoeira_normal_long[31] = {  /* ovl+0x3800 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *capoeira_mix_short[43] = {  /* ovl+0x387C */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *capoeira_mix_long[31] = {  /* ovl+0x3928 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25, mix_long_26,
    mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
