#ifndef COPY_ROTATION_H
#define COPY_ROTATION_H

/*
 * copy_rotation.h -- copies a matrix without its place (5 words). Retail does it with these very instructions, in a macro:
 * the last store comes too early for the load before it, which no compiler writes. On the console it therefore stores the
 * first word again instead of the fifth. In the identity matrix the two are equal (Shorty's hair). In a turned one they are
 * not: there the copy's last number is a wrong one (Hiro's prop).
 *
 * The first load has a line of its own, so that the assembler puts a nop before it if `from` was loaded just before.
 */
#define COPY_ROTATION(to, from) \
    __asm__ volatile("lw $8, 0(%0)\n" \
        ".set push; .set noreorder; lw $9, 4(%0); lw $10, 8(%0); lw $11, 12(%0); " \
        "sw $8, 0(%1); sw $9, 4(%1); sw $10, 8(%1); sw $11, 12(%1); " \
        "lw $8, 16(%0); sw $8, 16(%1); .set pop" \
        : : "r"(from), "r"(to) : "$8", "$9", "$10", "$11", "memory")

#endif
