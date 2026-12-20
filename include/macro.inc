# Label macros used by the splat/spimdisasm assembly (GNU as). New for BAG2 CE (2026-11-07).
.ifndef BAG2_MACRO_INC
.set BAG2_MACRO_INC, 1

.macro glabel label, visibility=global
    .\visibility \label
    .type \label, @function
    \label:
.endm

.macro endlabel label
    .size \label, . - \label
.endm

.macro dlabel label, visibility=global
    .\visibility \label
    .type \label, @object
    \label:
.endm

.macro enddlabel label
    .size \label, . - \label
.endm

.macro jlabel label, visibility=local
    \label:
.endm

.macro alabel label, visibility=global
    .\visibility \label
    \label:
.endm

# Marks a block that is still assembly; tools/bag2_decomp.py status counts INCLUDE_ASM lines instead.
.macro nonmatching label, size=1
.endm

.endif
