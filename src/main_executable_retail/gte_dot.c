/*
 * gte_dot.c -- 80035C48 Gte_Dot (Main Executable; name Speculative; 21 instructions).
 *
 * DECOMPILED from the USA bytes and proven equal to them by tools/main_exe_diff.py (units in
 * tools/main_exe_units/gte_dot.py, randomized states). That is behaviour only; the byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * The dot product of two 3-vectors given as 32-bit components (only their low halfwords are read) on the GTE:
 * V0 = a (VXY0, VZ0), rotation row 3 = b (R31R32, R33), MVMVA (sf 0, mx = rotation, v = V0, no translation, lm 0),
 * result MAC3 = b.x * a.x + b.y * a.y + b.z * a.z (32 bits, no shift). Quirk kept: it overwrites row 3 of the GTE
 * rotation matrix and leaves MAC1/MAC2/IR1..3 changed.
 */

/* NONMATCHING (CC1PSX 2.95.2 -O2): 5 of 22 words, 4 bytes longer;
 * reads as PsyQ library or hand-written assembly, not as output of this compiler. */
int Gte_Dot(const int *a, const int *b)
{
    unsigned int vxy = (unsigned short)a[0] | (unsigned int)(unsigned short)a[1] << 16;
    unsigned int vz = (unsigned short)a[2];
    unsigned int r3132 = (unsigned short)b[0] | (unsigned int)(unsigned short)b[1] << 16;
    unsigned int r33 = (unsigned short)b[2];
    int mac3;
    __asm__ volatile(
        ".set push\n\t.set noreorder\n\t.set noat\n\t"
        "mtc2  %1, $0\n\t"          /* VXY0 */
        "mtc2  %2, $1\n\t"          /* VZ0 */
        "ctc2  %3, $3\n\t"          /* R31R32 */
        "ctc2  %4, $4\n\t"          /* R33 */
        ".word 0x4A406012\n\t"      /* MVMVA sf 0, mx 0 (rotation), v 0, cv 3 (none), lm 0 */
        "li    $at, 2\n"
        "1:\tbnez $at, 1b\n\t"
        "addiu $at, $at, -1\n\t"
        "mfc2  %0, $27\n\t"         /* MAC3 */
        "nop\n\t.set pop"
        : "=r"(mac3) : "r"(vxy), "r"(vz), "r"(r3132), "r"(r33) : "at", "memory");
    return mac3;
}
