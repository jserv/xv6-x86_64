#ifndef XV6_ARCH_H
#define XV6_ARCH_H

// This file can be used for architecture-specific C language definitions,
// types, or macros that are not part of the HAL operations table (hal_ops)
// but are needed by common C code when compiled for a specific architecture.
//
// For example, it might include:
// - Specific constants related to an architecture's memory map details not covered by HAL.
// - Inline functions for simple arch-specific operations not suitable for hal_ops.
// - Arch-specific struct definitions used by common code but whose layout is arch-dependent.
//
// This file would typically be included by common C files after hal.h,
// and its content could be managed by being a symlink to (or including)
// an arch-specific file like arch/x86/arch.h or arch/arm64/arch.h.

#if defined(X86_64) || defined(X86_32) // Assuming X86_64 or X86_32 would be defined by makefile
// Potentially include arch/x86/arch_specific.h or define x86 specific things here
#elif defined(AARCH64)
// Potentially include arch/arm64/arch_specific.h or define ARM64 specific things here
#endif

#endif // XV6_ARCH_H
