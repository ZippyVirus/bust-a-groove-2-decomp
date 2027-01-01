/* Retail USA Title and Options: the opening movie, main states 4 and 5. The player itself is movie_player.c. */
#include "bag2_options.h"

extern s32 g_MovieActive;       /* 8005E6A0 */

void Movie_Start(const char *name, u8 *buffer, u32 end_frame);          /* 80097E80 */
void Movie_Update(void);                        /* 800981B8 */
void Movie_Stop(void);                          /* 800982EC */

void Opening_Init(void);                        /* 800924A8 */
void Opening_Update(void);                      /* 800924F0 */

#define OPENING_END_FRAME 921

/* 800924A8: main state 4. Entered after the logos. */
void Opening_Init(void)
{
    Xa_Stop();
    Xa_ApplyTrackVolume(16);
    Movie_Start("\\STR\\BUST2_OP.STR;1", g_RankingArchive, OPENING_END_FRAME);
    g_GlobalState = 5;
}

/* 800924F0: main state 5, one frame. Start on either pad stops the movie. The title is main state 6 after a skip and 8
 * after the whole movie: another song and a shorter wait (Title_Init). */
void Opening_Update(void)
{
    int skipped;

    Movie_Update();
    skipped = 0;
    if ((g_PadWords[0].pressed | g_PadWords[1].pressed) & PAD_START) {
        skipped = 1;
        Movie_Stop();
    }
    if (g_MovieActive == 0) {
        g_GlobalState = 8;
        if (skipped)
            g_GlobalState = 6;
    }
}