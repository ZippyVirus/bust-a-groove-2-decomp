/*
 * pad_vibration.c -- controller start-up and vibration (Main Executable 80022838..80022CD0, without
 * Pad_Read 80022940 and PadHistory_Record 800229FC, which are in pad_read.c / annotations).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP 2026-12-08 and proven equal to the untouched retail bytes
 * by tools/main_exe_diff.py (units in tools/main_exe_units/pad_vibration.py, randomized states). That is behaviour only;
 * the byte-match score is in decomp/main_executable/byte_match.csv.
 *
 * How vibration works on the PS1 (PsyQ libpad): the game owns a small "actuator" buffer per
 * controller and hands its address to the library ONCE with PadSetAct. From then on the library
 * sends the buffer's bytes to the controller on every poll, so changing vibration is just writing
 * two bytes. A DualShock also needs PadSetActAlign once (which byte drives which motor); until
 * that has succeeded the game keeps re-registering. The third byte of each buffer remembers that
 * registration is done; it is cleared when libpad reports the pad was (re)found, so a controller
 * plugged in later is set up again.
 *
 * Motor bytes the game writes (Pad_SendActuator):
 *   DualShock (PadInfoMode current extended id != 0): {small motor, large motor}: on = {1, 0xFF}.
 *   other pads:                                       {0x40, value}:              on = {0x40, 1}.
 *
 * Timing: Pad_SetVibration(1+, port, frames) starts a countdown; Game_Main calls
 * Pad_SetVibration(0, 0, 0) once a frame, which keeps the motors on while the countdown runs and
 * turns them off when it reaches 0. With the Options vibration byte off, or Pad_SetVibration(-1),
 * both countdowns are cleared and both motors stop at once.
 */

typedef unsigned char  u8;
typedef unsigned short u16;
typedef int            s32;

typedef struct PadActuator {            /* 3 bytes; [side][multitap slot] */
    u8 motor[2];                        /* the bytes libpad sends: see the header */
    u8 registered;                      /* 1 once PadSetAct (and the alignment) succeeded */
} PadActuator;

extern u8          g_PadBuffers[2][0x22];   /* 8005FD70  receive buffers; byte 0 = status, 0 = pad answered */
extern u16         g_PadRing[2][148][4];    /* 8005FDB8  per-side input history (pad_read.c) */
extern volatile int g_PadRingIndex;         /* 800606F8 */
extern u16         g_PadMatch[2][4];        /* 80060700  the match's pad records */
extern PadActuator g_PadActuators[2][4];    /* 8005FD48 */
extern s32         g_VibrationFrames1;      /* 8005FD38  countdown of port 1 */
extern s32         g_VibrationFrames2;      /* 8005FD3C  countdown of port 2 */
extern u8          g_OptionVibration;       /* 8004F666  save block +0x16: 0 = vibration off */
extern u8          g_PadActAlign[6];        /* 80052840  {0, 1, 0xFF, 0xFF, 0xFF, 0xFF} */

void bzero(void *p, int n);                                 /* 8004B5AC */
void PadInitDirect(u8 *port1, u8 *port2);                   /* 8004C42C */
void PadStartCom(void);                                     /* 8004C31C */
int  PadInfoMode(int port, int term, int offs);             /* 8004C21C */
int  PadGetState(int port);                                 /* 8004C14C */
void PadSetAct(int port, u8 *data, int len);                /* 8004BF9C */
int  PadSetActAlign(int port, u8 *table);                   /* 8004BFDC */
int  VSync(int mode);                                       /* 8004010C */

#define PAD_PORT1 0x00                  /* libpad port ids: 0x00 port 1, 0x10 port 2 (+ multitap slot) */
#define PAD_PORT2 0x10
#define InfoModeCurExID   2
#define PadStateFindPad   1
#define PadStateFindCTP1  2
#define PadStateStable    6

void Pad_SetVibration(int mode, int port, int frames);

/* ------------------------------------------------------------------------ */
/* 80022838  Pad_Init                                    Confirmed           */
/* Called once by Game_Main: clear the input history, receive buffers, match
 * records and actuators, start libpad on both ports, stop the motors.      */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 58 of 66 words, same size. */
void Pad_Init(void)
{
    int side, i;

    g_PadRingIndex = 0;
    for (side = 0; side < 2; side++)
        for (i = 0; i < 148; i++)
            {
            g_PadRing[side][i][1] = 0;
            g_PadRing[side][i][0] = 0;
            g_PadRing[side][i][2] = 0;
            g_PadRing[side][i][3] = 0;
        }
    for (side = 0; side < 2; side++)
        for (i = 0x21; i >= 0; i--)
            g_PadBuffers[side][i] = 0;
    for (side = 0; side < 2; side++)
        {
        g_PadMatch[side][0] = 0;
        g_PadMatch[side][1] = 0;
        g_PadMatch[side][2] = 0;
        g_PadMatch[side][3] = 0;
    }
    bzero(g_PadActuators, sizeof g_PadActuators);
    PadInitDirect(g_PadBuffers[0], g_PadBuffers[1]);
    Pad_SetVibration(-1, 0, 0);
    PadStartCom();
    VSync(0);
}

/* ------------------------------------------------------------------------ */
/* 80022AB4  Pad_SendActuator                            Confirmed           */
/* Writes the two motor bytes for libpad port id `port` and registers the
 * buffer with libpad until that has succeeded. Returns 1 if the port's
 * receive buffer reports no controller, else 0. Port 0 reads buffer 1's
 * status, every other id buffer 2's.                                         */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 76 words, 8 bytes shorter. */
int Pad_SendActuator(int port, int small, int large)
{
    const u8 *buf;
    PadActuator *act;
    int state;

    if (port == 0)
        buf = g_PadBuffers[0];
    else
        buf = g_PadBuffers[1];
    if (buf[0] != 0)
        return 1;
    act = &g_PadActuators[port >> 4][port & 3];
    if (PadInfoMode(port, InfoModeCurExID, 0) != 0) {
        act->motor[0] = (u8)small;
        act->motor[1] = (u8)large;
    } else {
        act->motor[0] = 0x40;
        act->motor[1] = (u8)small;
    }
    state = PadGetState(port);
    if (state == PadStateFindPad)       /* newly found: register again */
        act->registered = 0;
    if (act->registered != 0)
        return 0;
    PadSetAct(port, act->motor, 2);
    if (state == PadStateFindCTP1) {
        act->registered = 1;
    } else if (state == PadStateStable) {
        if (PadSetActAlign(port, g_PadActAlign) != 0)
            act->registered = 1;
    }
    return 0;
}

/* ------------------------------------------------------------------------ */
/* 80022BE4  Pad_SetVibration                            Confirmed           */
/* mode > 0: start a countdown of `frames` on port 1 (port == 0) or port 2.
 * mode == 0: the per-frame update (motors on while counting down).
 * mode < 0, or the Options byte off during an update: stop everything.     */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 2 of 67 words, 28 bytes longer. */
void Pad_SetVibration(int mode, int port, int frames)
{
    if (mode < 0) {
        g_VibrationFrames1 = 0;
        g_VibrationFrames2 = 0;
        Pad_SendActuator(PAD_PORT1, 0, 0);
        Pad_SendActuator(PAD_PORT2, 0, 0);
    } else if (mode == 0) {
        if (g_OptionVibration != 0) {
            if (g_VibrationFrames1 != 0) {
                g_VibrationFrames1--;
                Pad_SendActuator(PAD_PORT1, 1, 0xFF);
            } else {
                Pad_SendActuator(PAD_PORT1, 0, 0);
            }
            if (g_VibrationFrames2 != 0) {
                g_VibrationFrames2--;
                Pad_SendActuator(PAD_PORT2, 1, 0xFF);
            } else {
                Pad_SendActuator(PAD_PORT2, 0, 0);
            }
        } else {
            g_VibrationFrames1 = 0;
            g_VibrationFrames2 = 0;
            Pad_SendActuator(PAD_PORT1, 0, 0);
            Pad_SendActuator(PAD_PORT2, 0, 0);
        }
    } else if (port == 0) {
        g_VibrationFrames1 = frames;
    } else {
        g_VibrationFrames2 = frames;
    }
}
