// Memory layout

#ifdef AARCH64

#define KERNBASE 0x40080000         // Kernel base address for ARM64 (matches kernelarm.ld)
                                    // QEMU virt machine RAM often starts at 0x40000000.
                                    // This will be a physical address initially until MMU is up.
#define PHYSTOP  (KERNBASE + 128*1024*1024) // Placeholder: KERNBASE + 128MB RAM
                                           // Actual PHYSTOP depends on QEMU config / HW.
#define DEVSPACE 0x09000000         // MMIO region for devices like PL011 UART (example)
                                    // This is a physical address.
// EXTMEM and KERNLINK are x86 specific concepts related to legacy memory layout.
// For ARM64, the memory map is typically flatter or defined by device tree.
// These might not be directly applicable or need redefinition.
// For now, we'll mostly rely on KERNBASE and PHYSTOP for memory.
// DEVBASE for ARM64 would map to physical device addresses, not a fixed high VA.

#else // Not AARCH64 (i.e., x86)

#define EXTMEM   0x100000            // Start of extended memory
#define PHYSTOP  0xE000000           // Top physical memory (for x86)
#define DEVSPACE 0xFE000000         // Other devices are at high addresses (for x86)

// Key addresses for address space layout (see kmap in vm.c for layout)
#if X64
#define KERNBASE 0xFFFFFFFF80000000 // First kernel virtual address
#define DEVBASE  0xFFFFFFFF40000000 // First device virtual address
#else
#define KERNBASE 0x80000000         // First kernel virtual address
#define DEVBASE  0xFE000000         // First device virtual address
#endif
#define KERNLINK (KERNBASE+EXTMEM)  // Address where kernel is linked (x86 specific)

#endif // AARCH64

#ifndef __ASSEMBLER__
// For ARM64, v2p and p2v might be more complex if KERNBASE is a virtual address
// in high memory later. For now, assuming KERNBASE is a direct physical load address.
// If KERNBASE is the load address (physical = virtual at boot):
// static inline uintp v2p(void *a) { return (uintp)a; }
// static inline void *p2v(uintp a) { return (void*)a; }
// But if KERNBASE is a virtual mapping of physical memory starting at another address (e.g. 0):
// static inline uintp v2p(void *a) { return ((uintp) (a)) - KERNBASE; } // If KERNBASE is VA for PA 0
// static inline void *p2v(uintp a) { return (void *) ((a) + KERNBASE); } // If KERNBASE is VA for PA 0

// The original v2p/p2v assumed KERNBASE is a virtual address mapping lower physical memory.
// If ARM64 KERNBASE (0x40080000) is a physical address where kernel is loaded AND runs initially,
// then v2p/p2v might be identity or need different logic until MMU setup creates a higher VA.
// For now, let's assume KERNBASE is the link address and also the initial physical run address.
// The x86 defs are for a higher-half kernel.
// The ARM64 defs for now are for a kernel running at its load address.

#ifdef AARCH64
// Initial simple mapping if KERNBASE is physical load address
// and kernel virtual addresses are same as physical before MMU full setup.
// This will need to change significantly once MMU is enabled with a different mapping.
static inline uintp v2p(void *a) { return (uintp)a; } // Placeholder
static inline void *p2v(uintp a) { return (void*)a; } // Placeholder
#else

static inline uintp v2p(void *a) { return ((uintp) (a)) - KERNBASE; } // Original x86 logic
static inline void *p2v(uintp a) { return (void *) ((a) + KERNBASE); } // Original x86 logic
#endif


#endif // __ASSEMBLER__

#ifdef AARCH64
// For ARM64, these macros will also need careful review once MMU is up.
// Assuming KERNBASE is physical load address for now.
#define V2P(a) ((uintp)(a))
#define P2V(a) ((void*)(a))
// IO2V for ARM64 needs a proper device memory map, DEVSPACE is physical here.
// This macro might not be directly applicable as is.
#define IO2V(a) ((void*)(a)) // Placeholder - direct map for now
#else
#define V2P(a) (((uintp) (a)) - KERNBASE)
#define P2V(a) (((void *) (a)) + KERNBASE)
#define IO2V(a) (((void *) (a)) + DEVBASE - DEVSPACE) // x86 specific
#endif

#define V2P_WO(x) ((x) - KERNBASE)    // same as V2P, but without casts - CAREFUL with ARM64
#define P2V_WO(x) ((x) + KERNBASE)    // same as V2P, but without casts - CAREFUL with ARM64
