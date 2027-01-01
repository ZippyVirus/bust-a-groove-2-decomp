/*
 * shared/matrix_normal.c -- a matrix made orthonormal again, by hand on the GTE. This is assembly in retail too: the
 * second routine takes its vector in t0..t2, which no compiler does. (Likely from Sony's library: it is the sister of
 * MatrixNormal_1 in the executable.) Shorty has it, and the 1st Groove's hair used the same words.
 *
 * void MatrixNormal(MATRIX *in, MATRIX *out): from the rows 0 and 1 of `in`. Row 1 keeps its direction:
 *     n = row 1 x row 0;  a = n x row 1;  out = { a, row 1, -n }, each with the length 4096.
 *
 * VecNormalize: t0..t2 *= 4096 / length. The sum of the squares s = m * 4^e with m from 1 to 4, so that
 * 1 / sqrt(s) = inverse_sqrt[(m - 1) * 64] >> e. It changes at, v0, v1 and t6..t9.
 *
 * One line for the assembler, with `;`: the step that adds a nop after a load where the next instruction needs the value
 * leaves a line alone that starts with a directive. Retail has none there.
 */
void OWN(MatrixNormal)(MATRIX *in, MATRIX *out);

#define TEXT_(x) #x
#define TEXT(x) TEXT_(x)

__asm__(
".set push; "
".set noreorder; "
".set noat; "
".section .text." TEXT(OWN(MatrixNormal)) ", \"ax\", @progbits; "
".align 2; "
".globl " TEXT(OWN(MatrixNormal)) "; "
".type " TEXT(OWN(MatrixNormal)) ", @function; "
TEXT(OWN(MatrixNormal)) ": "
"    addiu $sp, $sp, -0x8; "
"    sw $ra, 0x0($sp); "
"    lh $t0, 0x0($a0); "                    /* row 0 of the matrix: t0..t2 */
"    lh $t1, 0x2($a0); "
"    lh $t2, 0x4($a0); "
"    lh $t3, 0x6($a0); "                    /* row 1: t3..t5 */
"    lh $t4, 0x8($a0); "
"    lh $t5, 0xa($a0); "
"    cfc2 $v0, $0; "                        /* the GTE takes one vector from its rotation diagonal: save it */
"    cfc2 $v1, $2; "
"    cfc2 $a2, $4; "
"    ctc2 $t3, $0; "                        /* n = row 1 x row 0 */
"    ctc2 $t4, $2; "
"    ctc2 $t5, $4; "
"    mtc2 $t2, $11; "
"    mtc2 $t0, $9; "
"    mtc2 $t1, $10; "
"    nop; "
"    cop2 0x178000C; "
"    li $at, 0x1; "                         /* wait for the GTE */
"1: "
"    bne $at, $zero, 1b; "
"    addiu $at, $at, -0x1; "
"    mfc2 $t7, $25; "
"    mfc2 $t8, $26; "
"    mfc2 $t9, $27; "
"    ctc2 $t7, $0; "                        /* a = n x row 1 */
"    ctc2 $t8, $2; "
"    ctc2 $t9, $4; "
"    mtc2 $t5, $11; "
"    mtc2 $t3, $9; "
"    mtc2 $t4, $10; "
"    nop; "
"    cop2 0x178000C; "
"    mtc2 $t7, $0; "                        /* n waits in V0 */
"    mtc2 $t8, $1; "
"    mtc2 $t9, $2; "
"    nop; "
"    nop; "
"    mfc2 $t0, $25; "                       /* a */
"    mfc2 $t1, $26; "
"    mfc2 $t2, $27; "
"    ctc2 $v0, $0; "                        /* the diagonal back */
"    ctc2 $v1, $2; "
"    ctc2 $a2, $4; "
"    jal " TEXT(OWN(VecNormalize)) "; "     /* row 0 = a, length 1 */
"    nop; "
"    sh $t0, 0x0($a1); "
"    sh $t1, 0x2($a1); "
"    sh $t2, 0x4($a1); "
"    addu $t0, $t3, $zero; "                       /* row 1 = row 1, length 1 */
"    addu $t1, $t4, $zero; "
"    jal " TEXT(OWN(VecNormalize)) "; "
"    addu $t2, $t5, $zero; "
"    sh $t0, 0x6($a1); "
"    sh $t1, 0x8($a1); "
"    sh $t2, 0xa($a1); "
"    mfc2 $t0, $0; "                        /* row 2 = -n, length 1 */
"    mfc2 $t1, $1; "
"    mfc2 $t2, $2; "
"    jal " TEXT(OWN(VecNormalize)) "; "
"    nop; "
"    subu $t0, $zero, $t0; "
"    sh $t0, 0xc($a1); "
"    subu $t1, $zero, $t1; "
"    sh $t1, 0xe($a1); "
"    subu $t2, $zero, $t2; "
"    j 4f; "
"    sh $t2, 0x10($a1); "
".size " TEXT(OWN(MatrixNormal)) ", . - " TEXT(OWN(MatrixNormal)) "; "
".section .text." TEXT(OWN(VecNormalize)) ", \"ax\", @progbits; "
".align 2; "
".globl " TEXT(OWN(VecNormalize)) "; "
".type " TEXT(OWN(VecNormalize)) ", @function; "
TEXT(OWN(VecNormalize)) ": "
"    mtc2 $t0, $9; "                        /* the three squares */
"    mtc2 $t1, $10; "
"    mtc2 $t2, $11; "
"    cop2 0x0A00428; "
"    nop; "
"    nop; "
"    nop; "
"    nop; "
"    mfc2 $t7, $25; "
"    mfc2 $t8, $26; "
"    mfc2 $t9, $27; "
"    addu $t7, $t7, $t8; "                  /* v0 = their sum */
"    addu $v0, $t7, $t9; "
"    mtc2 $v0, $30; "                       /* v1 = how many bits are free above it, made even */
"    li $t6, 0x1f; "
"    nop; "
"    mfc2 $v1, $31; "
"    li $at, -0x2; "
"    and $v1, $v1, $at; "
"    subu $t6, $t6, $v1; "                  /* t6 = half the exponent: the shift at the end */
"    addiu $t7, $v1, -0x18; "               /* t8 = the sum as 1.0 to 4.0, in 1/64ths */
"    bltz $t7, 2f; "
"    sra $t6, $t6, 0x1; "
"    j 3f; "
"    sllv $t8, $v0, $t7; "
"2: "
"    li $t7, 0x18; "
"    subu $t7, $t7, $v1; "
"    srav $t8, $v0, $t7; "
"3: "
"    addiu $t8, $t8, -0x40; "               /* t9 = 4096 / its root */
"    sll $t8, $t8, 0x1; "
"    lui $at, %hi(inverse_sqrt); "
"    addu $at, $at, $t8; "
"    lh $t9, %lo(inverse_sqrt)($at); "
"    mtc2 $t0, $9; "                        /* the vector times t9 */
"    mtc2 $t9, $8; "
"    mtc2 $t1, $10; "
"    mtc2 $t2, $11; "
"    cop2 0x190003D; "
"    nop; "
"    nop; "
"    nop; "
"    nop; "
"    mfc2 $t0, $25; "
"    mfc2 $t1, $26; "
"    mfc2 $t2, $27; "
"    srav $t0, $t0, $t6; "                  /* and shifted back */
"    srav $t1, $t1, $t6; "
"    jr $ra; "
"    srav $t2, $t2, $t6; "
"4: "
"    lw $ra, 0x0($sp); "                    /* the end of MatrixNormal */
"    nop; "
"    jr $ra; "
"    addiu $sp, $sp, 0x8; "
".size " TEXT(OWN(VecNormalize)) ", . - " TEXT(OWN(VecNormalize)) "; "
".set pop; "
" .text"
);
