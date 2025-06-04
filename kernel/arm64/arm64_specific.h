#ifndef XV6_ARM64_SPECIFIC_H
#define XV6_ARM64_SPECIFIC_H

#include "types.h"
#include "mmu.h"  // For struct gatedesc (though not really used by ARM stubs)
#include "defs.h" // For memset in stosb/stosl stubs

// Minimal stubs for ARM64 to allow compilation of common files.
// These will need proper ARM64 implementations.

// These declarations must match those in defs.h (not static) if they are to be globally visible
// and used by common code. For now, these are static inline if only used as replacements
// for x86 functions that were static inline.
// The ones declared in defs.h (like pushcli, popcli) must not be static here.

inline void cli(void) { /* TODO: ARM64 disable interrupts (msr daifset, #2) */ }
inline void sti(void) { /* TODO: ARM64 enable interrupts (msr daifclr, #2) */ }

inline uintp readeflags(void) { return 0; /* TODO: ARM64 read PSTATE (mrs x0, SPSR_EL1 or similar) */ }

// These are declared in defs.h, so they must not be static here.
void pushcli(void);
void popcli(void);
void getcallerpcs(void *v, uintp pcs[]);
void getstackpcs(uintp *ebp, uintp pcs[]);


// Implementation of those non-static inline functions (stubs)
// These could also go into a .c file for ARM64 if they become complex.
inline void pushcli_impl(void) { /* TODO: ARM64 save interrupt state and disable */ }
inline void popcli_impl(void) { /* TODO: ARM64 restore interrupt state */ }
inline void getcallerpcs_impl(void *v, uintp pcs[]) { for(int i=0; i<10; ++i) pcs[i] = 0; }
inline void getstackpcs_impl(uintp *ebp, uintp pcs[]) { for(int i=0; i<10; ++i) pcs[i] = 0; }

// Make the defs.h declared functions point to these stubs for now
#define pushcli pushcli_impl
#define popcli popcli_impl
#define getcallerpcs getcallerpcs_impl
#define getstackpcs getstackpcs_impl


inline uint xchg(volatile uint *addr, uintp newval) {
    // TODO: ARM64 atomic exchange using LDXR/STXR or similar.
    // This is a placeholder and NOT ATOMIC.
    uint old = *addr;
    *addr = newval;
    return old;
}

// ARM64 equivalent for hlt (Wait For Interrupt)
static inline void hlt(void) { asm volatile("wfi"); }

static inline uchar inb(ushort port) { return 0; }
static inline void insl(int port, void *addr, size_t cnt) { (void)port; (void)addr; (void)cnt; }
static inline void outb(ushort port, uchar data) { (void)port; (void)data; }
static inline void outw(ushort port, ushort data) { (void)port; (void)data; }
static inline void outsl(int port, const void *addr, size_t cnt) { (void)port; (void)addr; (void)cnt; }
static inline void stosb(void *addr, int data, size_t cnt) { memset(addr, data, cnt); }
static inline void stosl(void *addr, int data, size_t cnt) {
    uint *d = (uint*)addr;
    for(size_t i=0; i < cnt; ++i) d[i] = data;
}

static inline void lidt(struct gatedesc *p, size_t size) { (void)p; (void)size; /* TODO: ARM64 set VBAR_ELx */ }
static inline uintp rcr2(void) { return 0; /* TODO: ARM64 read FAR_ELx */ }

// Placeholder for ARM64 trapframe structure
struct trapframe {
  uintp regs[31]; // For x0-x30 (General purpose registers)
  uintp sp_el0;   // Stack pointer for EL0
  uintp elr_el1;  // Exception Link Register (return address from EL1 exception)
  uintp spsr_el1; // Saved Program Status Register (PSTATE at exception)
  uintp far_el1;  // Fault Address Register (for EL1)
  uintp esr_el1;  // Exception Syndrome Register (for EL1)

  // Fields for syscall argument passing and return, if needed explicitly here
  // uintp syscall_args[6]; // Or access via regs[0-5]
  uintp syscall_ret;   // Typically regs[0] (x0)

  // Compatibility fields previously added to allow x86-centric proc.c to compile.
  // These should be eventually removed or mapped properly.
  uintp eax;      // Mapped to regs[0] or syscall_ret for return values
  uintp esp;      // Mapped to sp_el0
  uintp eip;      // Mapped to elr_el1
  uintp eflags;   // Mapped to spsr_el1
  ushort cs, ds, es, ss; // Not directly applicable to ARM64 in the same way
  uint trapno;    // Can be derived from esr_el1 or be a specific IRQ number
  uint err;       // Can be derived from esr_el1
};

#endif // XV6_ARM64_SPECIFIC_H
