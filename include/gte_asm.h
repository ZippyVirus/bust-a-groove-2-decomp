/*
 * gte_asm.h -- the GTE (COP2) instructions the hand-written retail routines execute inline, as C macros. Register numbers and command words are psx-spx's / PsyQ's (inline_n.h):
 * a macro is one instruction (or one command), so a C routine states the same transfers and commands in the same
 * order as the retail listing. tools/gte_model.py executes them in tools/main_exe_diff.py.
 *
 *   data registers   0 VXY0  1 VZ0  2 VXY1  3 VZ1  4 VXY2  5 VZ2  6 RGBC  7 OTZ  8..11 IR0..IR3  12..14 SXY0..2
 *                    15 SXYP  16..19 SZ0..SZ3  20..22 RGB0..2  24 MAC0  25..27 MAC1..3  28 IRGB 29 ORGB 30 LZCS 31 LZCR
 *   control          0..4 rotation matrix  5..7 TR  8..12 light matrix  13..15 BK  16..20 light colour  21..23 FC
 *                    24 OFX  25 OFY  26 H  27 DQA  28 DQB  29 ZSF3  30 ZSF4  31 FLAG
 */
#ifndef GTE_ASM_H
#define GTE_ASM_H

#define GTE_STR_(x) #x
#define GTE_STR(x) GTE_STR_(x)

/* register transfers (reg is a literal register number). Each is assembled under .set noreorder, so the assembler
 * never moves one into a branch delay slot (the model skips the instruction by moving the PC, which a delay slot
 * would not survive); a read is followed by a nop for its load delay. */
#define GTE_NR(text) ".set push; .set noreorder; " text "; .set pop"
#define gte_mtc2(value, reg)  __asm__ volatile(GTE_NR("mtc2 %0, $" GTE_STR(reg)) :: "r"((unsigned)(value)))
#define gte_ctc2(value, reg)  __asm__ volatile(GTE_NR("ctc2 %0, $" GTE_STR(reg)) :: "r"((unsigned)(value)))
#define gte_mfc2(reg) ({ unsigned v_; __asm__ volatile(GTE_NR("mfc2 %0, $" GTE_STR(reg) "; nop") : "=r"(v_)); v_; })
#define gte_cfc2(reg) ({ unsigned v_; __asm__ volatile(GTE_NR("cfc2 %0, $" GTE_STR(reg) "; nop") : "=r"(v_)); v_; })
#define gte_lwc2(reg, ptr)    __asm__ volatile(GTE_NR("lwc2 $" GTE_STR(reg) ", 0(%0)") :: "r"(ptr) : "memory")
#define gte_swc2(reg, ptr)    __asm__ volatile(GTE_NR("swc2 $" GTE_STR(reg) ", 0(%0)") :: "r"(ptr) : "memory")

/* commands (PsyQ inline_n.h words); the two nops are the transfer-to-command delay the retail code keeps */
#define gte_cmd(word)         __asm__ volatile(GTE_NR("nop; nop; cop2 " GTE_STR(word)) ::: "memory")
#define GTE_RTPS        0x0180001   /* sf=1 */
#define GTE_RTPT        0x0280030   /* sf=1 */
#define GTE_NCLIP       0x1400006
#define GTE_OP12        0x178000C   /* OP sf=1 */
#define GTE_SQR0_LM     0x0A00428   /* SQR sf=0 lm=1 */
#define GTE_SQR12_LM    0x0A80428   /* SQR sf=1 lm=1 */
#define GTE_GPF0        0x190003D   /* GPF sf=0 */
#define GTE_GPF12       0x198003D   /* GPF sf=1 */
#define GTE_GPL12       0x1A8003E   /* GPL sf=1 */
#define GTE_NCDS        0x0E80413   /* sf=1 lm=1 */
#define GTE_NCDT        0x0F80416   /* sf=1 lm=1 */
#define GTE_CDP         0x1280414   /* sf=1 lm=1 */
#define GTE_MVMVA_LV0   0x04A6412   /* MVMVA sf=1 mx=light v=V0 cv=none lm=1 */

/* The retail busy wait after a command: li at,N / bnez at,self / addiu at,at,-1 (N passes, at = -1 after). The CPU
 * stalls by itself when a result register is read early, so the loop only costs time. Not observable in memory,
 * registers or the GTE: timing only. */
#define GTE_WAIT(n) __asm__ volatile(".set push\n\t.set noreorder\n\t.set noat\n\taddiu $1, $0, " GTE_STR(n) \
                                     "\n1:\tbnez $1, 1b\n\taddiu $1, $1, -1\n\tnop\n\t.set pop" ::: "$1")

#endif
