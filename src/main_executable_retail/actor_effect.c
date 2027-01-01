/*
 * actor_effect.c -- an actor's running effect (Main Executable 80019BA4, 80019D18).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (units in tools/main_exe_units/actor_effect.py, randomized states). That is behaviour only; the byte-match
 * score is in decomp/main_executable/byte_match.csv.
 *
 * An actor runs one effect at a time. Its id is at actor +0x1724 (0 = none) and its state at actor +0x15A0; Actor_StartEffect
 * (actor_core.c) fills both. Ids: 1 hit A, 2 and 3 hit B, 10..14 the bursts (each followed by the fan), 15..19 the burst levels,
 * 21 the counter ring. Ids 4..9 and 20 do nothing.
 */

typedef unsigned char  u8;
typedef short          s16;
typedef int            s32;

typedef struct { s16 m[3][3]; s16 pad; s32 t[3]; } MATRIX;
typedef struct { u8 state[0x184]; s16 id; s16 elapsed; } Effect;        /* at actor +0x15A0 */

extern MATRIX g_CameraView;             /* 8005E4D0 */

void    Sound_UpdateVoiceSlots(void);   /* 8002CFCC */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);         /* 8004572C */
void    SetRotMatrix(MATRIX *m);        /* 80045F4C */
void    SetTransMatrix(MATRIX *m);      /* 80045FDC */
void Effect_UpdateHitA(u8 *actor);      /* 8001A8AC */
void Effect_UpdateHitB(u8 *actor);      /* 80019E0C */
void Effect_UpdateBurst10(u8 *actor);   /* 8001C4F4 */
void Effect_UpdateBurst11(u8 *actor);   /* 8001C568 */
void Effect_UpdateBurst12(u8 *actor);   /* 8001C630 */
void Effect_UpdateBurst13(u8 *actor);   /* 8001C6EC */
void Effect_UpdateBurst14(u8 *actor);   /* 8001C820 */
void Effect_UpdateBurst15(u8 *actor);   /* 8001CAAC */
void Effect_UpdateBurst16(u8 *actor);   /* 8001CBC8 */
void Effect_UpdateBurst17(u8 *actor);   /* 8001CCE4 */
void Effect_UpdateBurst18(u8 *actor);   /* 8001CE00 */
void Effect_UpdateBurst19(u8 *actor);   /* 8001CF0C */
void Effect_DrawBurstFan(u8 *actor);    /* 8001D028 */
s32  Effect_UpdateCounterRing(u8 *actor);       /* 80018DD8 */

/* ------------------------------------------------------------------------ */
/* 80019BA4  Actor_UpdateEffect                          Confirmed           */
/* One frame of the running effect, drawn with the camera and the actor's
 * root matrix (actor +0x14C4) in the GTE.                                   */
void Actor_UpdateEffect(u8 *actor)
{
    MATRIX m;
    Effect *fx = (Effect *)(actor + 0x15A0);

    if (fx->id == 0)
        return;
    Sound_UpdateVoiceSlots();
    CompMatrix(&g_CameraView, (MATRIX *)(actor + 0x14C4), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    switch (fx->id) {
    case 1:
        Effect_UpdateHitA(actor);
        break;
    case 2:
    case 3:
        Effect_UpdateHitB(actor);
        break;
    case 10:
        Effect_UpdateBurst10(actor);
        Effect_DrawBurstFan(actor);
        break;
    case 11:
        Effect_UpdateBurst11(actor);
        Effect_DrawBurstFan(actor);
        break;
    case 12:
        Effect_UpdateBurst12(actor);
        Effect_DrawBurstFan(actor);
        break;
    case 13:
        Effect_UpdateBurst13(actor);
        Effect_DrawBurstFan(actor);
        break;
    case 14:
        Effect_UpdateBurst14(actor);
        Effect_DrawBurstFan(actor);
        break;
    case 15:
        Effect_UpdateBurst15(actor);
        break;
    case 16:
        Effect_UpdateBurst16(actor);
        break;
    case 17:
        Effect_UpdateBurst17(actor);
        break;
    case 18:
        Effect_UpdateBurst18(actor);
        break;
    case 19:
        Effect_UpdateBurst19(actor);
        break;
    case 21:
        Effect_UpdateCounterRing(actor);
        break;
    }
}

/* ------------------------------------------------------------------------ */
/* 80019D18  Actor_ClearEffect                           Confirmed           */
void Actor_ClearEffect(u8 *actor)
{
    *(s16 *)(actor + 0x1724) = 0;
}
