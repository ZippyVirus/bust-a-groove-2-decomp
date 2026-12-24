/* Columbo's overlay Setup (CharOverlay_Setup[side][12], ovl+0x1748; P1 801CDC58, P2 801D52AC), USA BAG2. DECOMPILED
 * 2026-11-27 from the retail bytes (both copies: the same code relocated). Run by the executable on every overlay
 * load and RETRY (Match_ReplayReset). */

void Columbo_Event(void *actor, int flag);    /* ovl+0x11F0 */
void Columbo_InitProps(void *actor, int which);  /* ovl+0x1574 */
void Columbo_InitStage(void);                    /* ovl+0xA4 */

void Columbo_Setup(void *actor)
{
    Columbo_Event(actor, 0);
    Columbo_InitProps(actor, -1);
    Columbo_InitStage();
}
