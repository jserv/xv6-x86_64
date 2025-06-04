// Routines to let C code use special x86 instructions.
#ifndef XV6_X86_SPECIFIC_H // Renamed header guard
#define XV6_X86_SPECIFIC_H

// This file is x86-specific. Do not include AARCH64 material here.

#include "types.h" // For uintp, size_t, ushort, uint etc.
#include "mmu.h"   // For struct gatedesc, segdesc

static inline uchar
inb(ushort port)
{
  uchar data;
  asm volatile("in %1,%0" : "=a" (data) : "d" (port));
  return data;
}

static inline void
insl(int port, void *addr, size_t cnt)
{
  asm volatile("cld; rep insl" :
               "=D" (addr), "=c" (cnt) :
               "d" (port), "0" (addr), "1" (cnt) :
               "memory", "cc");
}

static inline void
outb(ushort port, uchar data)
{
  asm volatile("out %0,%1" : : "a" (data), "d" (port));
}

static inline void
outw(ushort port, ushort data)
{
  asm volatile("out %0,%1" : : "a" (data), "d" (port));
}

static inline void
outsl(int port, const void *addr, size_t cnt)
{
  asm volatile("cld; rep outsl" :
               "=S" (addr), "=c" (cnt) :
               "d" (port), "0" (addr), "1" (cnt) :
               "cc");
}

static inline void
stosb(void *addr, int data, size_t cnt)
{
  asm volatile("cld; rep stosb" :
               "=D" (addr), "=c" (cnt) :
               "0" (addr), "1" (cnt), "a" (data) :
               "memory", "cc");
}

static inline void
stosl(void *addr, int data, size_t cnt)
{
  asm volatile("cld; rep stosl" :
               "=D" (addr), "=c" (cnt) :
               "0" (addr), "1" (cnt), "a" (data) :
               "memory", "cc");
}

// struct segdesc is defined in mmu.h
static inline void
lgdt(struct segdesc *p, size_t size)
{
  volatile ushort pd[5];
  pd[0] = size-1;
  pd[1] = (uintp)p;
  pd[2] = (uintp)p >> 16;
#if X64
  pd[3] = (uintp)p >> 32;
  pd[4] = (uintp)p >> 48;
#endif
  asm volatile("lgdt (%0)" : : "r" (pd));
}

// struct gatedesc is defined in mmu.h
static inline void
lidt(struct gatedesc *p, size_t size)
{
  volatile ushort pd[5];
  pd[0] = size-1;
  pd[1] = (uintp)p;
  pd[2] = (uintp)p >> 16;
#if X64
  pd[3] = (uintp)p >> 32;
  pd[4] = (uintp)p >> 48;
#endif
  asm volatile("lidt (%0)" : : "r" (pd));
}

static inline void
ltr(ushort sel)
{
  asm volatile("ltr %0" : : "r" (sel));
}

static inline uintp
readeflags(void)
{
  uintp eflags;
  asm volatile("pushf; pop %0" : "=r" (eflags));
  return eflags;
}

static inline void
loadgs(ushort v)
{
  asm volatile("movw %0, %%gs" : : "r" (v));
}

static inline void
cli(void)
{
  asm volatile("cli");
}

static inline void
sti(void)
{
  asm volatile("sti");
}

static inline void
hlt(void)
{
  asm volatile("hlt");
}

static inline uint
xchg(volatile uint *addr, uintp newval)
{
  uint result;
  asm volatile("lock; xchgl %0, %1" :
               "+m" (*addr), "=a" (result) :
               "1" ((uint)newval) :
               "cc");
  return result;
}

static inline uintp
rcr2(void)
{
  uintp val;
  asm volatile("mov %%cr2,%0" : "=r" (val));
  return val;
}

static inline void
lcr3(uintp val) 
{
  asm volatile("mov %0,%%cr3" : : "r" (val));
}

// Trapframe defined in mmu.h for x86 context
// No, it's defined here. mmu.h contains segment/gate descriptors.
#if X64
struct trapframe {
  uint64 eax; uint64 rbx; uint64 rcx; uint64 rdx; uint64 rbp; uint64 rsi; uint64 rdi;
  uint64 r8; uint64 r9; uint64 r10; uint64 r11; uint64 r12; uint64 r13; uint64 r14; uint64 r15;
  uint64 trapno; uint64 err;
  uint64 eip; uint64 cs; uint64 eflags; uint64 esp; uint64 ds;
};
#else // 32-bit x86
struct trapframe {
  uint edi; uint esi; uint ebp; uint oesp;
  uint ebx; uint edx; uint ecx; uint eax;
  ushort gs; ushort padding1;
  ushort fs; ushort padding2;
  ushort es; ushort padding3;
  ushort ds; ushort padding4;
  uint trapno;
  uint err; uint eip; ushort cs; ushort padding5; uint eflags;
  uint esp; ushort ss; ushort padding6;
};
#endif

#endif /* XV6_X86_SPECIFIC_H */
