/*
 * story_pander.c -- the events of Pander's story ending (801DCDC8..801DCE80): the music is turned down and up again.
 * Retail reconstruction, 2027-01-01.
 */
#include "story_effects.h"

extern s16 g_StoryPanderVolume;                 /* 801E5BB4: the volume before */

void StoryPander_Event(u32 event)                                       /* 801DCDC8 */
{
    StoryEffects *s = &g_StoryEffects;

    switch (event) {
    case 0:
        Ending_ObjectInit(s);
        break;
    case 2:
        Sound_SetMixLevel(0x20, 0x20);
        g_StoryPanderVolume = g_MusicVolume;
        g_MusicVolume = 0x20;
        break;
    case 3:
        Sound_SetMixLevel(0, 0);
        g_MusicVolume = g_StoryPanderVolume;
        break;
    }
}

void StoryPander_Unused(void)                                           /* 801DCE70 */
{
}

void StoryPander_Update(void)                                           /* 801DCE78 */
{
}
