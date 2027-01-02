/* scale_rows.h -- scales the three rows of a matrix with the GTE; used for the widened x row of the camera and of a
 * stage's floor. Needs no types of its own. */
#ifndef SCALE_ROWS_H
#define SCALE_ROWS_H

/* row r of m times scale[r] >> 12, r = 0..2: IR0 = the scale, IR1..3 = the row, GPF, the results in MAC1..3. Each
 * row's results are read while the next one is set up. */
#define SCALE_ROWS(m, scale)                                                                                    \
    __asm__ volatile(                                                                                           \
        ".set push\n\t.set noreorder\n\t"                                                                       \
        "lwc2  $8, 0(%1)\n\t"                                                                                   \
        "lh    $8, 0(%0)\n\t"                                                                                   \
        "lh    $9, 2(%0)\n\t"                                                                                   \
        "lh    $10, 4(%0)\n\t"                                                                                  \
        "mtc2  $8, $9\n\t"                                                                                      \
        "mtc2  $9, $10\n\t"                                                                                     \
        "mtc2  $10, $11\n\t"                                                                                    \
        ".word 0x4B98003D\n\t"                          /* GPF sf 1 */                                          \
        "lwc2  $8, 4(%1)\n\t"                                                                                   \
        "lh    $8, 6(%0)\n\t"                                                                                   \
        "lh    $9, 8(%0)\n\t"                                                                                   \
        "lh    $10, 10(%0)\n\t"                                                                                 \
        "mtc2  $8, $9\n\t"                                                                                      \
        "mtc2  $9, $10\n\t"                                                                                     \
        "mtc2  $10, $11\n\t"                                                                                    \
        "mfc2  $11, $25\n\t"                            /* row 0 */                                             \
        "mfc2  $12, $26\n\t"                                                                                    \
        "mfc2  $13, $27\n\t"                                                                                    \
        ".word 0x4B98003D\n\t"                                                                                  \
        "lwc2  $8, 8(%1)\n\t"                                                                                   \
        "lh    $8, 12(%0)\n\t"                                                                                  \
        "lh    $9, 14(%0)\n\t"                                                                                  \
        "lh    $10, 16(%0)\n\t"                                                                                 \
        "mtc2  $8, $9\n\t"                                                                                      \
        "mtc2  $9, $10\n\t"                                                                                     \
        "mtc2  $10, $11\n\t"                                                                                    \
        "mfc2  $14, $25\n\t"                            /* row 1 */                                             \
        "mfc2  $15, $26\n\t"                                                                                    \
        "mfc2  $24, $27\n\t"                                                                                    \
        ".word 0x4B98003D\n\t"                                                                                  \
        "sh    $11, 0(%0)\n\t"                                                                                  \
        "sh    $12, 2(%0)\n\t"                                                                                  \
        "sh    $13, 4(%0)\n\t"                                                                                  \
        "sh    $14, 6(%0)\n\t"                                                                                  \
        "sh    $15, 8(%0)\n\t"                                                                                  \
        "sh    $24, 10(%0)\n\t"                                                                                 \
        "mfc2  $8, $25\n\t"                             /* row 2 */                                             \
        "mfc2  $9, $26\n\t"                                                                                     \
        "mfc2  $10, $27\n\t"                                                                                    \
        "sh    $8, 12(%0)\n\t"                                                                                  \
        "sh    $9, 14(%0)\n\t"                                                                                  \
        "sh    $10, 16(%0)\n\t"                                                                                 \
        ".set pop"                                                                                              \
        :: "r"(m), "r"(scale) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "memory")

#endif
