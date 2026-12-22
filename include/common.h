/* Shared header for whole-program decomp sources (src/<program>/*.c). New for BAG2 CE (2026-11-07). */
#ifndef COMMON_H
#define COMMON_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

/* Byte offset of a struct member as a constant expression. The retail compiler (CC1PSX, GCC 2.95.2) has no
 * __builtin_offsetof; newer GCC accepts the null-pointer form only as an extension. */
#if __GNUC__ < 4
#define OFFSETOF(type, member) ((u32)&((type *)0)->member)
#else
#define OFFSETOF(type, member) __builtin_offsetof(type, member)
#endif

#include "include_asm.h"

#endif
