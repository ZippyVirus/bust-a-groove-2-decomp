/* Retail USA input judgement, 0x80011700..0x800120BC. See decomp/main_executable/coverage.md. */
#include "../game_flow_retail/game_flow.h"

typedef struct PadSample { u16 held, pressed, released, pad; } PadSample;

extern u8 g_PlayerCommandMode[2];       /* 8005FBBC */
extern u16 g_FinalMask[4];              /* 8004EDAC per command mode */
extern u16 g_EntryMask[4];              /* 8004EDB4 */
extern SideAnim g_SideAnim[2];          /* 8005E2E8 */
extern MatchSide g_MatchSide[2];        /* 8005FC18 */
extern PadSample g_PadRing[2][148];     /* 8005FDB8 */
extern volatile s32 g_PadRingIndex;     /* 800606F8 */
extern volatile s32 g_XaClock;          /* 8008A354 */
extern s32 g_FrameStep;                 /* 8006EE8C */
extern s16 g_BarStartFrame;             /* 8005FC0E */
extern s16 g_BarJudgeOffset;            /* 8005F7CA */
extern u8 g_JudgeWindowPerfect;         /* 8005FB4B */
extern u8 *g_DancerObjects[2][2];       /* 80060E30 {actor, companion} per side */
extern const u16 *g_CommandSeqs[4];     /* 8004F24C modes 0-1: {Jammer, Dodge, offered, 0} */
extern const u16 *g_CommandSeqsEasy[4]; /* 8004F25C mode 2 */
extern u8 g_CommandIds[4];              /* 8004F26C {0x6E, 0xAA, offered id, 0} */
extern u8 g_CommandTolerance[4];        /* 8004F270 {0xFF, 0xFF, 2, 0} */
extern const u16 **g_CommandTables[][4][2];     /* 8004EDCC [actor[4]][mode][actor[5]]: commands 1..42 */
extern const u16 **g_CommandTablesB[][4][2];    /* 8004F00C commands 50..80 */

#define ANIM(side) (&g_SideAnim[side])
#define MODE(side) g_PlayerCommandMode[side]
#define ENTRY_MASK(side) g_EntryMask[MODE(side)]
#define FINAL_MASK(side) g_FinalMask[MODE(side)]

/* Command modes (g_PlayerCommandMode 8005FBBC+side; names from the Move Studio):
 *   mode       FINAL_MASK 8004EDAC   ENTRY_MASK 8004EDB4   Jammer   Dodge
 *   0 Normal   0x006A (O X R1 R2)     0xF06A (+arrows)      R1 0x08  R2 0x02
 *   1 Mix      0x00FA (+Tri Sq)       0xF0FA                R1 0x08  R2 0x02
 *   2 Easy     0xF060 (arrows O X)    0xF060                O  0x20  X  0x40
 * (Jammer/Dodge one-button sequences: 8004EDBC/C0 for modes 0-1, 8004EDC4/C8 for 2.)
 * PsyQ pad bits: Up 0x1000 Right 0x2000 Down 0x4000 Left 0x8000, Tri 0x10,
 * O 0x20, X 0x40, Sq 0x80, L2 0x01 R2 0x02 L1 0x04 R1 0x08. Easy commands are
 * arrows only, so the final step of an Easy command is an arrow.
 *
 * History ring: 0x8005FDB8 + side*0x4A0, 148 entries of 8 bytes; +2 holds the
 * newly pressed buttons of that sample. Its write index is 0x800606F8.
 * Clock: g_XaClock 0x8008A354, 60 ticks per second.
 */

/* 80011700 PadJudge_OpenWindow, Confirmed (2026-11-06, Studio 80011700..80011754).
 * Called by Command_SelectNext (overlay 80099280) right after a new command is
 * chosen, with g_InputWindowDelay (0x8005FBF5, 5 after Chart_Load), and by
 * PadJudge_ResetSides with 0. Both sides, 0 then 1 (counter 1..0, pointer up).
 * Inputs older than window_open (+0x00) are ignored by ReadBar, so presses made
 * during the previous bar's judgement (beat 4 + good window) never count twice.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 1 of 23 words, 4 bytes longer. */
void PadJudge_OpenWindow(int delay)
{
    int side;
    for(side=0;side<2;side++) {
        SideAnim *anim=ANIM(side);
        if(anim->input_time==-1)anim->input_gauge_x=-1; /* no press last bar: hide marker */
        anim->input_time=-1;
        anim->entered_cmd=-1;
        anim->steps_entered=0;
        anim->last_read_clock=0;                       /* last_read_clock */
        anim->window_open=g_XaClock+delay; /* window_open clock */
    }
}

/* 80011758 PadJudge_CountCommandSteps, Confirmed purpose/argument roles.
 * The command is stored final-button-first, followed by preceding arrows in
 * reverse entry order. The original assumes a readable terminated list,
 * including its null-address path for command zero. Preserve that observation;
 * do not treat this analysis C as a portable null-safe implementation.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 11 of 103 words, same size. */
int PadJudge_CountCommandSteps(u8 *history,int last,const u16 *command,int frames,
                              int tolerance,int side,int final_opens,int first_clock)
{
    int length=0,matched,errors,i,index;
    while(command[length])length++;
    index=last-frames+1;
    if(index<0)index+=148;                 /* native adds once here */
    errors=0;
    matched=0;
    for(i=0;i<frames;i++) {
        u16 expected,pressed;
        if(first_clock+i<final_opens) {
            if(matched<length-1)expected=command[length-1-matched];
            else expected=0;
        } else {
            if(matched<length-1)expected=0;
            else if(matched==length-1)expected=*command;
            else {expected=0;errors=tolerance;}
        }
        pressed=((PadSample *)history)[index].pressed&ENTRY_MASK(side);
        if(pressed) {
            int bit,wrong=pressed&~expected&0xF0FA;
            if(wrong) {
                for(bit=0;bit<16;bit++,wrong>>=1)
                    if((wrong&1) && ++errors>tolerance)return -1;
            }
            if(expected && (pressed&expected)==expected) {
                matched++;errors=0;
            }
        }
        if(++index>147)index=0;
    }
    return matched;
}

#define MSIDE(side) (&g_MatchSide[side])

/* 800118F4 PadJudge_MatchBackward, Confirmed (2026-11-06, Studio pseudocode;
 * only caller PadJudge_RecognizeCommand 80011BBC).
 * Walks the history BACKWARD from index (newest first) for frames samples and
 * matches seq in stored order (final button first). Returns 1 when the whole
 * sequence was seen, 0 when it was not, -1 on too many wrong buttons.
 * errors starts at tolerance. In retail only tolerance 0xFF is passed: then a
 * wrong bit is fatal only while nothing has matched yet (errors still 0xFF), so
 * the newest press must be exactly the expected button(s); once it matched,
 * errors becomes 0 and later (older) wrong presses are ignored. For a smaller
 * tolerance the first wrong bit before any match already fails (errors starts
 * at the limit). Wrong bits are tested over 16 bits of pressed & ~want & 0xF0FA.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 31 of 68 words, same size. */
int PadJudge_MatchBackward(u8 *history,int index,const u16 *seq,int frames,
                           int tolerance,int side)
{
    int i,bit,errors=tolerance;
    for(i=0;i<frames;i++) {
        u16 pressed=*(u16 *)(history+index*8+2)&ENTRY_MASK(side);
        if(pressed) {
            u16 want=*seq;
            int wrong=pressed&~want&0xF0FA;
            if((tolerance<0xFF || errors==0xFF) && wrong) {
                for(bit=0;bit<16;bit++,wrong>>=1)
                    if((wrong&1) && ++errors>tolerance)return -1;
            }
            if(*seq && (pressed&want)==want) {seq++;errors=0;}
        }
        if(--index<0)index=147;
    }
    return *seq==0;
}

/* 80011A04 PadJudge_RecognizeCommand, Confirmed (2026-11-06; instructions
 * 80011A04..80011C38, loop 80011B9C..80011C04 re-read).
 * Decides WHICH command the side's final press completed. Candidates are tried
 * in order from a static table that this routine rewrites in place:
 *   seq  0x8004F24C (modes 0-1) / 0x8004F25C (mode 2): {Jammer, Dodge, offered, 0}
 *   id   0x8004F26C: {0x6E, 0xAA, offered command id, 0}
 *   tol  0x8004F270: {0xFF, 0xFF, 2, 0}   (slot 2's tolerance is never used)
 * Jammer/Dodge are recognized by PadJudge_MatchBackward from the final press.
 * The offered command is recognized when the forward step count from ReadBar
 * reached its length: (s8)steps_entered >= (u8)command_len (slt at 80011BE4).
 * An id outside 1..42 / 50..80 clears slot 2 (seq 0, id 0), which ends the
 * list after Dodge. Returns the id, 0 when nothing matched.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 7 of 142 words, 40 bytes shorter. */
u8 PadJudge_RecognizeCommand(u8 *history,int index,int frames,int command,int side)
{
    const u16 **seq=g_CommandSeqs;
    u8 *id,*tol;
    int i;
    if(MODE(side)>=2)seq=g_CommandSeqsEasy;
    id=g_CommandIds;
    tol=g_CommandTolerance;
    if(command>=1 && command<43) {
        seq[2]=g_CommandTables[g_DancerObjects[side][0][4]][MODE(side)][g_DancerObjects[side][0][5]][command];
        id[2]=command;
    } else if(command>=50 && command<81) {
        seq[2]=g_CommandTablesB[g_DancerObjects[side][0][4]][MODE(side)][g_DancerObjects[side][0][5]][command-50];
        id[2]=command;
    } else {
        seq[2]=0;
        id[2]=0;
    }
    for(i=0;*seq!=0;seq++,id++,tol++,i++) {
        if(i<2) {
            if(PadJudge_MatchBackward(history,index,*seq,frames,*tol,side)>0)
                return *id;
        } else {
            if(MSIDE(side)->command_len<=ANIM(side)->steps_entered)
                return *id;
        }
    }
    return 0;
}

/* 80011C3C PadJudge_ReadBar, Confirmed purpose and per-side data routing.
 * Replays newly sampled history in chronological order. The native entry mask
 * permits command arrows; only the separate final mask updates input_time.
 * In Mix, FINAL_MASK is 0x00FA and cannot react to a directional bit alone.
 * Actor +5 chooses the side-specific table, +4 the character, independently
 * of the controller index used for the history and mode.
 * Display audit 2026-11-04: the final-mask timestamp write below is independent
 * of steps_entered. In Mix a face-button entry can therefore update input_time
 * before the entry sequence is complete.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 3 of 177 words, 68 bytes shorter. */
void PadJudge_ReadBar(int side,int command,int final_opens)
{
    SideAnim *anim=ANIM(side);
    PadSample *ring=g_PadRing[side];
    int clock,index,i;
    anim->gauge_flash_req=0;
    anim->last_read_clock=g_XaClock;
    clock=g_XaClock-g_FrameStep+1;
    index=g_PadRingIndex-g_FrameStep+1;
    while(index<0)index+=148;
    for(i=0;i<g_FrameStep;i++) {
        if(clock>=anim->window_open && (ring[index].pressed&ENTRY_MASK(side))) {
            const u16 *buttons;
            if(command>=1 && command<43)
                buttons=g_CommandTables[g_DancerObjects[side][0][4]][MODE(side)][g_DancerObjects[side][0][5]][command];
            else if(command>=50 && command<81)
                buttons=g_CommandTablesB[g_DancerObjects[side][0][4]][MODE(side)][g_DancerObjects[side][0][5]][command-50];
            else
                buttons=0;
            anim->steps_entered=PadJudge_CountCommandSteps((u8 *)g_PadRing[side],index,buttons,
                clock-anim->window_open+1,2,side,final_opens,anim->window_open);
            if(ring[index].pressed&FINAL_MASK(side))
                anim->input_time=clock-g_BarStartFrame;
        }
        clock++;
        if(++index>147)index=0;
    }
}

/* 80011F00 PadJudge_FinishBar, Confirmed (2026-11-06; every instruction of
 * 80011F00..80012080 read). Called once per bar for each human side by
 * Match_UpdateFrame D6 at beat 4 + g_JudgeWindowGood, before the bar is judged.
 * Scans the ring BACKWARD from the newest sample to the earlier of window_open
 * (+0x00) and g_BarStartFrame and stops at the NEWEST sample that holds a
 * final-mask button. Only that one press is judged:
 *   pressed_final (+0x12) = its final-mask buttons (the Just pop-up icon)
 *   input_time    (+0x08) = clock - g_BarStartFrame
 *   entered_cmd   (+0x14) = PadJudge_RecognizeCommand(..), 0 = wrong command
 *   timing_offset (+0x0C) = clock - (g_BarStartFrame + g_BarJudgeOffset),
 *                           i.e. frames from the bar's 4th beat, signed
 *   just_flash    (+0x0E) = |timing_offset| <= g_JudgeWindowPerfect
 * With no final press, input_time stays -1 and entered_cmd stays -1 from
 * PadJudge_OpenWindow; Match_UpdateFrame then judges nothing for the bar (no
 * miss: the miss chain needs a press, input_time >= 0).
 * Loads: g_BarStartFrame is lh for the window minimum (slt, signed) but lhu in
 * both subtractions; g_BarJudgeOffset 0x8005F7CA lhu; the perfect window lb.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 0 of 109 words, 48 bytes longer. */
void PadJudge_FinishBar(int side,int command)
{
    SideAnim *anim=ANIM(side);
    PadSample *ring=g_PadRing[side];
    int clock=g_XaClock,start=g_BarStartFrame,count,i,index;
    count=clock-start+1;
    anim->gauge_flash_req=0;                       /* just_flash */
    if(anim->window_open<start)count=clock-anim->window_open+1;
    index=g_PadRingIndex;
    for(i=0;i<count;i++) {
        u16 pressed=ring[index].pressed&FINAL_MASK(side);
        if(pressed) {
            anim->first_mask=pressed;                  /* pressed_final */
            anim->input_time=clock-g_BarStartFrame;
            anim->entered_cmd=PadJudge_RecognizeCommand((u8 *)g_PadRing[side],index,count-i,command,side);
            anim->timing_offset=clock-(g_BarStartFrame+g_BarJudgeOffset);
            if((anim->timing_offset<0?-anim->timing_offset:anim->timing_offset)<=(s8)g_JudgeWindowPerfect)
                anim->gauge_flash_req=1;
            return;
        }
        clock--;
        index--;
        while(index<0)index+=148;
    }
}

/* 80012084 PadJudge_ResetSides, Confirmed (2026-11-06, Studio 80012084..800120BC).
 * Called by Match_ResetState (overlay 80099748) when a match (re)starts.
 * Sides 0 then 1, then a window that opens immediately.
 */
/* NONMATCHING (CC1PSX 2.95.2 -O2): 16 of 18 words, same size. */
void PadJudge_ResetSides(void)
{
    int side;
    for(side=0;side<2;side++) {
        SideAnim *anim=ANIM(side);
        anim->gauge_flash_timer=0;
        anim->input_time=-1;
        anim->gauge_flash_req=0;
    }
    PadJudge_OpenWindow(0);
}
