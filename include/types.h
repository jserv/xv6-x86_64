#ifndef XV6_TYPES_H
#define XV6_TYPES_H

typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;

typedef unsigned int  uint32;
typedef unsigned long uint64;

#if defined(X64) || defined(AARCH64) // uintp is 64-bit for both x86-64 and aarch64
typedef unsigned long uintp;
#else // Default to 32-bit for x86 32-bit
typedef unsigned int  uintp;
#endif

typedef uintp pde_t;

// Guard definition of size_t as it might be defined by host compiler for mkfs.c
#ifndef _SIZE_T_DEFINED
#ifndef _SIZE_T
#ifndef __size_t__ // Different compilers/systems use different guards
#define _SIZE_T_DEFINED
#define _SIZE_T
#define __size_t__
typedef uintp size_t;
#endif
#endif
#endif

#endif /* XV6_TYPES_H */
