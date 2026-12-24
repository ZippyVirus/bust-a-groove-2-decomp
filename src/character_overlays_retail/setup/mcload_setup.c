/* McLoad's overlay Setup (CharOverlay_Setup[side][16], ovl+0x2DC8; P1 801CF2D8, P2 801D692C), USA BAG2. Run on
 * every overlay load and RETRY (Match_ReplayReset). What it does: only the overlay's own init routines (the third
 * without arguments, the fourth with the actor). */

void McLoad_Event(void *actor, int flag);    /* ovl+0x28FC (shape as Columbo_Event) */
void McLoad_InitProps(void *actor, int which);  /* ovl+0x2BDC (calls ovl+0x28FC) */
void McLoad_Init104(void);                      /* ovl+0x104 */
void McLoad_Init2658(void *actor);              /* ovl+0x2658 */

void McLoad_Setup(void *actor)
{
    McLoad_Event(actor, 0);
    McLoad_InitProps(actor, -1);
    McLoad_Init104();
    McLoad_Init2658(actor);
}
