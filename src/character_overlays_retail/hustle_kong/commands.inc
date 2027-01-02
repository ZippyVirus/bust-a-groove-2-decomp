/*
 * commands.inc -- the command lists of Hustle Kong's moves, and the six tables that name them (data.c includes this file).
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

u16 easy_short_1[] = {DOWN, 0};
u16 easy_short_2[] = {UP, DOWN, 0};
u16 easy_short_3[] = {LEFT, UP, 0};
u16 easy_short_4[] = {RIGHT, UP, UP, 0};
u16 easy_short_5[] = {RIGHT, UP, 0};
u16 easy_short_6[] = {LEFT, DOWN, 0};
u16 easy_short_7[] = {RIGHT, DOWN, DOWN, 0};
u16 easy_short_8[] = {RIGHT, RIGHT, UP, 0};
u16 easy_short_9[] = {RIGHT, LEFT, LEFT, 0};
u16 easy_short_10[] = {UP, UP, DOWN, 0};
u16 easy_short_11[] = {DOWN, DOWN, UP, 0};
u16 easy_short_12[] = {UP, DOWN, DOWN, 0};
u16 easy_short_13[] = {LEFT, RIGHT, UP, 0};
u16 easy_short_14[] = {DOWN, RIGHT, DOWN, 0};
u16 easy_short_15[] = {DOWN, DOWN, LEFT, 0};
u16 easy_short_16[] = {LEFT, LEFT, RIGHT, 0};
u16 easy_short_17[] = {RIGHT, LEFT, UP, 0};
u16 easy_short_18[] = {LEFT, RIGHT, DOWN, 0};
u16 easy_short_19[] = {UP, LEFT, LEFT, 0};
u16 easy_short_20[] = {UP, UP, RIGHT, 0};
u16 easy_short_21[] = {RIGHT, RIGHT, LEFT, 0};
u16 easy_short_22[] = {RIGHT, DOWN, RIGHT, 0};
u16 easy_short_23[] = {UP, RIGHT, LEFT, 0};
u16 easy_short_24[] = {DOWN, LEFT, RIGHT, 0};
u16 easy_short_25[] = {DOWN, DOWN, LEFT, UP, 0};
u16 easy_short_26[] = {LEFT, LEFT, DOWN, UP, 0};
u16 easy_short_27[] = {UP, LEFT, UP, 0};
u16 easy_short_28[] = {DOWN, LEFT, DOWN, 0};
u16 easy_short_29[] = {DOWN, RIGHT, UP, 0};
u16 easy_short_30[] = {RIGHT, RIGHT, LEFT, DOWN, 0};
u16 easy_short_31[] = {RIGHT, LEFT, DOWN, DOWN, 0};
u16 easy_short_32[] = {UP, UP, LEFT, RIGHT, 0};
u16 easy_short_33[] = {RIGHT, RIGHT, UP, LEFT, 0};
u16 easy_short_34[] = {LEFT, LEFT, UP, LEFT, 0};
u16 easy_short_35[] = {DOWN, DOWN, UP, DOWN, 0};
u16 easy_short_36[] = {RIGHT, DOWN, DOWN, RIGHT, 0};
u16 easy_short_37[] = {DOWN, RIGHT, LEFT, RIGHT, 0};
u16 easy_short_38[] = {UP, DOWN, RIGHT, LEFT, 0};
u16 easy_short_39[] = {RIGHT, RIGHT, RIGHT, LEFT, 0};
u16 easy_short_40[] = {UP, DOWN, RIGHT, RIGHT, 0};
u16 easy_short_41[] = {UP, RIGHT, DOWN, LEFT, 0};
u16 easy_short_42[] = {RIGHT, UP, DOWN, LEFT, 0};
u16 easy_long_2[] = {DOWN, LEFT, 0};
u16 easy_long_1[] = {RIGHT, UP, 0};
u16 easy_long_0[] = {LEFT, DOWN, UP, 0};
u16 easy_long_13[] = {DOWN, DOWN, DOWN, 0};
u16 easy_long_14[] = {LEFT, LEFT, LEFT, 0};
u16 easy_long_11[] = {DOWN, LEFT, LEFT, 0};
u16 easy_long_12[] = {UP, RIGHT, RIGHT, 0};
u16 easy_long_9[] = {LEFT, LEFT, DOWN, 0};
u16 easy_long_10[] = {UP, UP, LEFT, 0};
u16 easy_long_7[] = {UP, RIGHT, UP, 0};
u16 easy_long_8[] = {RIGHT, UP, LEFT, 0};
u16 easy_long_5[] = {LEFT, DOWN, RIGHT, 0};
u16 easy_long_6[] = {LEFT, UP, RIGHT, 0};
u16 easy_long_3[] = {UP, LEFT, DOWN, LEFT, 0};
u16 easy_long_4[] = {RIGHT, DOWN, LEFT, UP, 0};
u16 easy_long_27[] = {DOWN, DOWN, 0};
u16 easy_long_28[] = {UP, UP, UP, 0};
u16 easy_long_29[] = {DOWN, RIGHT, RIGHT, 0};
u16 easy_long_30[] = {UP, LEFT, DOWN, 0};
u16 easy_long_23[] = {LEFT, UP, UP, 0};
u16 easy_long_24[] = {LEFT, RIGHT, RIGHT, 0};
u16 easy_long_25[] = {RIGHT, DOWN, DOWN, 0};
u16 easy_long_26[] = {UP, RIGHT, DOWN, 0};
u16 easy_long_19[] = {DOWN, UP, LEFT, 0};
u16 easy_long_20[] = {UP, DOWN, RIGHT, 0};
u16 easy_long_21[] = {UP, LEFT, RIGHT, 0};
u16 easy_long_22[] = {RIGHT, UP, DOWN, 0};
u16 easy_long_15[] = {RIGHT, RIGHT, UP, DOWN, 0};
u16 easy_long_16[] = {LEFT, LEFT, UP, RIGHT, 0};
u16 easy_long_17[] = {DOWN, DOWN, UP, RIGHT, 0};
u16 easy_long_18[] = {LEFT, RIGHT, DOWN, UP, 0};
u16 normal_short_1[] = {CROSS, 0};
u16 normal_short_2[] = {CROSS, DOWN, DOWN, 0};
u16 normal_short_3[] = {CROSS, UP, DOWN, 0};
u16 normal_short_4[] = {CROSS, RIGHT, DOWN, DOWN, 0};
u16 normal_short_5[] = {CIRCLE, LEFT, 0};
u16 normal_short_6[] = {CROSS, LEFT, LEFT, 0};
u16 normal_short_7[] = {CROSS, LEFT, DOWN, 0};
u16 normal_short_8[] = {CIRCLE, DOWN, RIGHT, DOWN, 0};
u16 normal_short_9[] = {CIRCLE, UP, UP, DOWN, 0};
u16 normal_short_10[] = {CROSS, LEFT, UP, DOWN, 0};
u16 normal_short_11[] = {CIRCLE, RIGHT, DOWN, 0};
u16 normal_short_12[] = {CIRCLE, LEFT, DOWN, 0};
u16 normal_short_13[] = {CROSS, LEFT, UP, LEFT, 0};
u16 normal_short_14[] = {CIRCLE, UP, LEFT, DOWN, 0};
u16 normal_short_15[] = {CROSS, LEFT, LEFT, DOWN, 0};
u16 normal_short_16[] = {CROSS, UP, LEFT, DOWN, 0};
u16 normal_short_17[] = {CIRCLE, RIGHT, UP, 0};
u16 normal_short_18[] = {CIRCLE, DOWN, RIGHT, 0};
u16 normal_short_19[] = {CROSS, RIGHT, DOWN, RIGHT, 0};
u16 normal_short_20[] = {CIRCLE, UP, LEFT, RIGHT, 0};
u16 normal_short_21[] = {CROSS, LEFT, LEFT, UP, UP, 0};
u16 normal_short_22[] = {CROSS, LEFT, UP, LEFT, UP, 0};
u16 normal_short_23[] = {CIRCLE, LEFT, DOWN, UP, 0};
u16 normal_short_24[] = {CROSS, UP, DOWN, UP, 0};
u16 normal_short_25[] = {CROSS, DOWN, LEFT, RIGHT, 0};
u16 normal_short_26[] = {CIRCLE, LEFT, LEFT, LEFT, RIGHT, 0};
u16 normal_short_27[] = {CIRCLE, DOWN, RIGHT, UP, UP, 0};
u16 normal_short_28[] = {CROSS, DOWN, RIGHT, UP, LEFT, 0};
u16 normal_short_29[] = {CIRCLE, UP, UP, DOWN, RIGHT, 0};
u16 normal_short_30[] = {CROSS, UP, UP, UP, DOWN, RIGHT, 0};
u16 normal_short_31[] = {CIRCLE, UP, RIGHT, LEFT, 0};
u16 normal_short_32[] = {CROSS, LEFT, RIGHT, DOWN, DOWN, 0};
u16 normal_short_33[] = {CROSS, DOWN, LEFT, LEFT, RIGHT, 0};
u16 normal_short_34[] = {CIRCLE, UP, LEFT, UP, RIGHT, 0};
u16 normal_short_35[] = {CIRCLE, DOWN, UP, LEFT, UP, LEFT, 0};
u16 normal_short_36[] = {CROSS, UP, DOWN, LEFT, LEFT, RIGHT, 0};
u16 normal_short_37[] = {CIRCLE, UP, DOWN, RIGHT, LEFT, 0};
u16 normal_short_38[] = {CIRCLE, RIGHT, DOWN, RIGHT, UP, UP, 0};
u16 normal_short_39[] = {CROSS, LEFT, UP, DOWN, RIGHT, LEFT, 0};
u16 normal_short_40[] = {CROSS, DOWN, UP, DOWN, LEFT, RIGHT, 0};
u16 normal_short_41[] = {CROSS, RIGHT, LEFT, RIGHT, LEFT, RIGHT, 0};
u16 normal_short_42[] = {CROSS, UP, DOWN, UP, DOWN, RIGHT, LEFT, 0};
u16 normal_long_2[] = {CROSS, DOWN, 0};
u16 normal_long_1[] = {CIRCLE, RIGHT, DOWN, 0};
u16 normal_long_0[] = {CROSS, RIGHT, LEFT, RIGHT, 0};
u16 normal_long_13[] = {CIRCLE, DOWN, DOWN, 0};
u16 normal_long_14[] = {CIRCLE, UP, UP, 0};
u16 normal_long_11[] = {CIRCLE, LEFT, LEFT, 0};
u16 normal_long_12[] = {CROSS, DOWN, LEFT, 0};
u16 normal_long_9[] = {CIRCLE, LEFT, UP, UP, 0};
u16 normal_long_10[] = {CROSS, DOWN, DOWN, UP, 0};
u16 normal_long_7[] = {CROSS, RIGHT, UP, DOWN, 0};
u16 normal_long_8[] = {CROSS, DOWN, LEFT, RIGHT, 0};
u16 normal_long_5[] = {CIRCLE, UP, LEFT, UP, 0};
u16 normal_long_6[] = {CROSS, UP, DOWN, DOWN, UP, 0};
u16 normal_long_3[] = {CROSS, DOWN, DOWN, UP, UP, 0};
u16 normal_long_4[] = {CROSS, RIGHT, LEFT, DOWN, UP, 0};
u16 normal_long_27[] = {CROSS, DOWN, DOWN, 0};
u16 normal_long_28[] = {CIRCLE, RIGHT, DOWN, RIGHT, 0};
u16 normal_long_29[] = {CIRCLE, DOWN, UP, DOWN, 0};
u16 normal_long_30[] = {CIRCLE, UP, UP, RIGHT, 0};
u16 normal_long_23[] = {CROSS, DOWN, UP, DOWN, 0};
u16 normal_long_24[] = {CIRCLE, RIGHT, DOWN, DOWN, 0};
u16 normal_long_25[] = {CIRCLE, UP, DOWN, LEFT, 0};
u16 normal_long_26[] = {CROSS, RIGHT, UP, LEFT, 0};
u16 normal_long_19[] = {CIRCLE, DOWN, LEFT, RIGHT, 0};
u16 normal_long_20[] = {CROSS, DOWN, RIGHT, RIGHT, 0};
u16 normal_long_21[] = {CIRCLE, UP, UP, DOWN, DOWN, 0};
u16 normal_long_22[] = {CROSS, LEFT, RIGHT, UP, DOWN, 0};
u16 normal_long_15[] = {CIRCLE, RIGHT, LEFT, UP, 0};
u16 normal_long_16[] = {CROSS, UP, LEFT, LEFT, UP, 0};
u16 normal_long_17[] = {CIRCLE, RIGHT, DOWN, LEFT, UP, 0};
u16 normal_long_18[] = {CROSS, RIGHT, UP, DOWN, RIGHT, RIGHT, 0};
u16 easy_short_0[] = {0};
u16 mix_short_1[] = {CIRCLE, 0};
u16 mix_short_2[] = {SQUARE, SQUARE, SQUARE, 0};
u16 mix_short_3[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_4[] = {CIRCLE, CROSS, CROSS, CIRCLE, 0};
u16 mix_short_5[] = {CROSS, 0};
u16 mix_short_6[] = {TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_7[] = {CROSS, CIRCLE, CIRCLE, CROSS, 0};
u16 mix_short_8[] = {CROSS, TRIANGLE, TRIANGLE, CROSS, 0};
u16 mix_short_9[] = {TRIANGLE, TRIANGLE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_10[] = {CROSS, SQUARE, SQUARE, CROSS, 0};
u16 mix_short_11[] = {CROSS, CROSS, 0};
u16 mix_short_12[] = {CROSS, CIRCLE, CROSS, 0};
u16 mix_short_13[] = {SQUARE, CIRCLE, CIRCLE, SQUARE, 0};
u16 mix_short_14[] = {TRIANGLE, CROSS, CROSS, TRIANGLE, 0};
u16 mix_short_15[] = {CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, CIRCLE, 0};
u16 mix_short_16[] = {CROSS, CIRCLE, SQUARE, SQUARE, CIRCLE, CROSS, 0};
u16 mix_short_17[] = {TRIANGLE, TRIANGLE, 0};
u16 mix_short_18[] = {CIRCLE, TRIANGLE, CIRCLE, 0};
u16 mix_short_19[] = {TRIANGLE, CIRCLE, CIRCLE, TRIANGLE, 0};
u16 mix_short_20[] = {SQUARE, CROSS, CROSS, SQUARE, 0};
u16 mix_short_21[] = {CROSS, TRIANGLE, TRIANGLE, TRIANGLE, CROSS, 0};
u16 mix_short_22[] = {SQUARE, SQUARE, TRIANGLE, TRIANGLE, SQUARE, SQUARE, 0};
u16 mix_short_23[] = {SQUARE, SQUARE, 0};
u16 mix_short_24[] = {TRIANGLE, SQUARE, TRIANGLE, 0};
u16 mix_short_25[] = {CIRCLE, SQUARE, SQUARE, CIRCLE, 0};
u16 mix_short_26[] = {CIRCLE, TRIANGLE, TRIANGLE, CIRCLE, 0};
u16 mix_short_27[] = {SQUARE, CIRCLE, CIRCLE, CIRCLE, SQUARE, 0};
u16 mix_short_28[] = {TRIANGLE, CROSS, TRIANGLE, TRIANGLE, CROSS, TRIANGLE, 0};
u16 mix_short_29[] = {TRIANGLE, TRIANGLE, CROSS, CROSS, TRIANGLE, TRIANGLE, 0};
u16 mix_short_30[] = {CROSS, CROSS, TRIANGLE, TRIANGLE, CROSS, CROSS, 0};
u16 mix_short_31[] = {SQUARE, TRIANGLE, TRIANGLE, SQUARE, 0};
u16 mix_short_32[] = {TRIANGLE, SQUARE, SQUARE, TRIANGLE, 0};
u16 mix_short_33[] = {CROSS, SQUARE, CROSS, SQUARE, CROSS, 0};
u16 mix_short_34[] = {CIRCLE, CIRCLE, SQUARE, SQUARE, CIRCLE, CIRCLE, 0};
u16 mix_short_35[] = {CIRCLE, CIRCLE, TRIANGLE, TRIANGLE, CIRCLE, CIRCLE, 0};
u16 mix_short_36[] = {CROSS, CROSS, CIRCLE, CIRCLE, CROSS, CROSS, 0};
u16 mix_short_37[] = {CROSS, SQUARE, SQUARE, SQUARE, CROSS, 0};
u16 mix_short_38[] = {TRIANGLE, TRIANGLE, SQUARE, SQUARE, TRIANGLE, TRIANGLE, 0};
u16 mix_short_39[] = {SQUARE, SQUARE, CIRCLE, CIRCLE, SQUARE, SQUARE, 0};
u16 mix_short_40[] = {CROSS, CROSS, SQUARE, SQUARE, CROSS, CROSS, 0};
u16 mix_short_41[] = {CIRCLE, CIRCLE, CROSS, CROSS, CIRCLE, CIRCLE, 0};
u16 mix_short_42[] = {SQUARE, SQUARE, CROSS, CROSS, SQUARE, SQUARE, 0};
u16 mix_long_2[] = {TRIANGLE, UP, TRIANGLE, 0};
u16 mix_long_1[] = {SQUARE, DOWN, SQUARE, 0};
u16 mix_long_0[] = {SQUARE, LEFT, RIGHT, SQUARE, 0};
u16 mix_long_13[] = {CIRCLE, SQUARE, CIRCLE, 0};
u16 mix_long_14[] = {TRIANGLE, SQUARE, TRIANGLE, 0};
u16 mix_long_11[] = {SQUARE, CROSS, SQUARE, 0};
u16 mix_long_12[] = {CROSS, TRIANGLE, CROSS, 0};
u16 mix_long_9[] = {TRIANGLE, CIRCLE, TRIANGLE, 0};
u16 mix_long_10[] = {SQUARE, CIRCLE, SQUARE, 0};
u16 mix_long_7[] = {TRIANGLE, DOWN, DOWN, TRIANGLE, 0};
u16 mix_long_8[] = {SQUARE, RIGHT, LEFT, SQUARE, 0};
u16 mix_long_5[] = {CIRCLE, UP, UP, CIRCLE, 0};
u16 mix_long_6[] = {TRIANGLE, LEFT, RIGHT, TRIANGLE, 0};
u16 mix_long_3[] = {SQUARE, DOWN, DOWN, SQUARE, 0};
u16 mix_long_4[] = {CROSS, RIGHT, LEFT, CROSS, 0};
u16 mix_long_27[] = {CIRCLE, DOWN, CIRCLE, 0};
u16 mix_long_28[] = {TRIANGLE, CROSS, TRIANGLE, 0};
u16 mix_long_29[] = {SQUARE, UP, SQUARE, 0};
u16 mix_long_30[] = {SQUARE, TRIANGLE, SQUARE, 0};
u16 mix_long_23[] = {SQUARE, UP, UP, SQUARE, 0};
u16 mix_long_24[] = {TRIANGLE, RIGHT, LEFT, TRIANGLE, 0};
u16 mix_long_25[] = {CIRCLE, TRIANGLE, TRIANGLE, CIRCLE, 0};
u16 mix_long_26[] = {CROSS, SQUARE, SQUARE, CROSS, 0};
u16 mix_long_19[] = {TRIANGLE, DOWN, CROSS, DOWN, TRIANGLE, 0};
u16 mix_long_20[] = {SQUARE, RIGHT, CIRCLE, LEFT, SQUARE, 0};
u16 mix_long_21[] = {TRIANGLE, UP, SQUARE, UP, TRIANGLE, 0};
u16 mix_long_22[] = {SQUARE, TRIANGLE, TRIANGLE, TRIANGLE, SQUARE, 0};
u16 mix_long_15[] = {CROSS, CROSS, TRIANGLE, CROSS, CROSS, 0};
u16 mix_long_16[] = {SQUARE, UP, DOWN, UP, SQUARE, 0};
u16 mix_long_17[] = {TRIANGLE, RIGHT, UP, LEFT, TRIANGLE, 0};
u16 mix_long_18[] = {SQUARE, DOWN, LEFT, RIGHT, DOWN, SQUARE, 0};

u16 *hustle_kong_easy_short[43] = {  /* ovl+0x3674 */
    easy_short_0, easy_short_1, easy_short_2, easy_short_3, easy_short_4, easy_short_5, easy_short_6, easy_short_7,
    easy_short_8, easy_short_9, easy_short_10, easy_short_11, easy_short_12, easy_short_13, easy_short_14,
    easy_short_15, easy_short_16, easy_short_17, easy_short_18, easy_short_19, easy_short_20, easy_short_21,
    easy_short_22, easy_short_23, easy_short_24, easy_short_25, easy_short_26, easy_short_27, easy_short_28,
    easy_short_29, easy_short_30, easy_short_31, easy_short_32, easy_short_33, easy_short_34, easy_short_35,
    easy_short_36, easy_short_37, easy_short_38, easy_short_39, easy_short_40, easy_short_41, easy_short_42,
};

u16 *hustle_kong_easy_long[31] = {  /* ovl+0x3720 */
    easy_long_0, easy_long_1, easy_long_2, easy_long_3, easy_long_4, easy_long_5, easy_long_6, easy_long_7, easy_long_8,
    easy_long_9, easy_long_10, easy_long_11, easy_long_12, easy_long_13, easy_long_14, easy_long_15, easy_long_16,
    easy_long_17, easy_long_18, easy_long_19, easy_long_20, easy_long_21, easy_long_22, easy_long_23, easy_long_24,
    easy_long_25, easy_long_26, easy_long_27, easy_long_28, easy_long_29, easy_long_30,
};

u16 *hustle_kong_normal_short[43] = {  /* ovl+0x379C */
    easy_short_0, normal_short_1, normal_short_2, normal_short_3, normal_short_4, normal_short_5, normal_short_6,
    normal_short_7, normal_short_8, normal_short_9, normal_short_10, normal_short_11, normal_short_12, normal_short_13,
    normal_short_14, normal_short_15, normal_short_16, normal_short_17, normal_short_18, normal_short_19,
    normal_short_20, normal_short_21, normal_short_22, normal_short_23, normal_short_24, normal_short_25,
    normal_short_26, normal_short_27, normal_short_28, normal_short_29, normal_short_30, normal_short_31,
    normal_short_32, normal_short_33, normal_short_34, normal_short_35, normal_short_36, normal_short_37,
    normal_short_38, normal_short_39, normal_short_40, normal_short_41, normal_short_42,
};

u16 *hustle_kong_normal_long[31] = {  /* ovl+0x3848 */
    normal_long_0, normal_long_1, normal_long_2, normal_long_3, normal_long_4, normal_long_5, normal_long_6,
    normal_long_7, normal_long_8, normal_long_9, normal_long_10, normal_long_11, normal_long_12, normal_long_13,
    normal_long_14, normal_long_15, normal_long_16, normal_long_17, normal_long_18, normal_long_19, normal_long_20,
    normal_long_21, normal_long_22, normal_long_23, normal_long_24, normal_long_25, normal_long_26, normal_long_27,
    normal_long_28, normal_long_29, normal_long_30,
};

u16 *hustle_kong_mix_short[43] = {  /* ovl+0x38C4 */
    easy_short_0, mix_short_1, mix_short_2, mix_short_3, mix_short_4, mix_short_5, mix_short_6, mix_short_7,
    mix_short_8, mix_short_9, mix_short_10, mix_short_11, mix_short_12, mix_short_13, mix_short_14, mix_short_15,
    mix_short_16, mix_short_17, mix_short_18, mix_short_19, mix_short_20, mix_short_21, mix_short_22, mix_short_23,
    mix_short_24, mix_short_25, mix_short_26, mix_short_27, mix_short_28, mix_short_29, mix_short_30, mix_short_31,
    mix_short_32, mix_short_33, mix_short_34, mix_short_35, mix_short_36, mix_short_37, mix_short_38, mix_short_39,
    mix_short_40, mix_short_41, mix_short_42,
};

u16 *hustle_kong_mix_long[31] = {  /* ovl+0x3970 */
    mix_long_0, mix_long_1, mix_long_2, mix_long_3, mix_long_4, mix_long_5, mix_long_6, mix_long_7, mix_long_8,
    mix_long_9, mix_long_10, mix_long_11, mix_long_12, mix_long_13, mix_long_14, mix_long_15, mix_long_16, mix_long_17,
    mix_long_18, mix_long_19, mix_long_20, mix_long_21, mix_long_22, mix_long_23, mix_long_24, mix_long_25, mix_long_26,
    mix_long_27, mix_long_28, mix_long_29, mix_long_30,
};
