/*
 * pad_read.c -- the resident pad routines (Main Executable): Pad_Read 80022940, Pad_RecordSample 800229FC,
 * Pad_ReadPressedCheckConnected 80035554.
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/pad_read.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;

typedef struct PadRecord {          /* g_Pad (8005FD60), one 8-byte record a side (Confirmed) */
    u16 held;                       /* +0 buttons down, active high (PAD_TRIANGLE 0x10, CIRCLE 0x20, CROSS 0x40 ...) */
    u16 pressed;                    /* +2 down this frame, up the last */
    u16 released;                   /* +4 up this frame, down the last */
    u16 previous;                   /* +6 held, kept for next frame's edges */
} PadRecord;

typedef struct PadBuffer {          /* the controller receive buffers (8005FD70, 0x22 bytes a side; PadInitDirect) */
    u8 status;                      /* +0 0xFF: no controller */
    u8 type;                        /* +1 high nibble 4 = digital pad, 7 = analog (others are ignored) */
    u8 buttons_hi, buttons_lo;      /* +2, +3 active low */
    u8 rest[0x1E];
} PadBuffer;

extern PadBuffer g_PadBuffers[2];   /* 8005FD70 */
extern u16 g_PadStatus[2];          /* 800606FC: status | type << 8 */
extern PadRecord g_Pad[2];          /* 8005FD60 */
extern PadRecord g_PadMatch[2];     /* 80060700: the match's copy (Pad_Read from the VSync sampler 8001ED0C) */
extern volatile int g_PadRingIndex; /* 800606F8: 0..147 */
extern u16 g_PadRing[2][148][4];    /* 8005FDB8: per side held / pressed / released per sample (Likely: replay) */
extern s16 g_GameType;              /* 8005E6A4: 2 = VERSUS */
extern s8 g_ActiveSide;             /* 8005FBB8 */

/* 80022940 Pad_Read(records), Confirmed. Called by Game_Main for g_Pad (8001E96C, 8001EB58) and by the VSync sampler
 * 8001ED0C for the match's copy at 80060700. */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 47 words, 8 bytes shorter. */
void Pad_Read(PadRecord *pad)
{
    int side;
    for (side = 0; side < 2; side++, pad++) {
        u16 held;
        g_PadStatus[side] = g_PadBuffers[side].status + (g_PadBuffers[side].type << 8);
        if (g_PadBuffers[side].status == 0xFF
            || ((g_PadBuffers[side].type >> 4) != 4 && (g_PadBuffers[side].type >> 4) != 7)) {
            g_PadBuffers[side].buttons_hi = 0xFF;         /* nothing (usable) connected: no buttons */
            g_PadBuffers[side].buttons_lo = 0xFF;
        }
        held = ~(g_PadBuffers[side].buttons_lo | g_PadBuffers[side].buttons_hi << 8);
        pad->held = held;
        pad->pressed = held & (held ^ pad->previous);
        pad->released = pad->previous & (held ^ pad->previous);
    pad->previous = held;
    }
}

/* 800229FC Pad_RecordSample, Likely (called once a VSync from 8001ED20 after Pad_Read of the match copy): appends
 * both sides' held / pressed / released to a 148-sample ring. */
void Pad_RecordSample(void)
{
    if (++g_PadRingIndex >= 148)
        g_PadRingIndex = 0;
    g_PadRing[0][g_PadRingIndex][1] = g_PadMatch[0].pressed;
    g_PadRing[0][g_PadRingIndex][0] = g_PadMatch[0].held;
    g_PadRing[0][g_PadRingIndex][2] = g_PadMatch[0].released;
    g_PadRing[1][g_PadRingIndex][1] = g_PadMatch[1].pressed;
    g_PadRing[1][g_PadRingIndex][0] = g_PadMatch[1].held;
    g_PadRing[1][g_PadRingIndex][2] = g_PadMatch[1].released;
}

static int Pad_Usable(u16 s)       /* a standard (4) or analog (7) pad answered */
{
    return (s & 0xFF) == 0 && ((s >> 12) == 4 || (s >> 12) == 7);
}

/* 80035554 Pad_ReadPressedCheckConnected(pressed), Likely: the pause screen's input (80034FC8: CANCEL / QUIT /
 * CONTROLLER REMOVED). Returns 1 when the pads it reads are connected. Game Flow has the same routine at 80097384
 * (decomp/game_flow/readable/game_flow/flow_pause_sound_gauge.c). */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 63 words, 4 bytes longer. */
int Pad_ReadPressedCheckConnected(u32 *pressed)
{
    int connected = 0;
    u16 s0, s1, status;

    if (g_GameType == 2) {                /* VS: both pads */
        *pressed = g_Pad[0].pressed | g_Pad[1].pressed;
        s0 = g_PadStatus[0];
        if ((s0 & 0xFF) == 0) {
            s1 = g_PadStatus[1];
            if ((s1 & 0xFF) == 0 && ((s0 >> 12) == 4 || (s0 >> 12) == 7) && ((s1 >> 12) == 4 || (s1 >> 12) == 7))
                connected = 1;
        }
    } else {
        *pressed = g_Pad[g_ActiveSide].pressed;
        status = g_PadStatus[g_ActiveSide];
        if ((status & 0xFF) == 0 && ((status >> 12) == 4 || (status >> 12) == 7))
            connected = 1;
    }
    return connected;
}
