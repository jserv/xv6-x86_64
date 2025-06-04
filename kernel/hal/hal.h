#ifndef XV6_HAL_H
#define XV6_HAL_H

#include "types.h" // For size_t, uintp, uint64_t etc.
#include "mmu.h"   // For pde_t (though this might become more abstract)

// Forward declaration for struct proc, as some HAL ops might take it as an argument
struct proc;

// Hardware Abstraction Layer (HAL) Operations
// This structure will hold function pointers to architecture-specific implementations.
struct hal_ops {
    // Initialization
    void (*early_init)(void);          // Very early arch-specific setup
    void (*init)(void);                // Main HAL initialization
    void (*post_init)(void);           // Post-scheduler/process initialization if needed

    // MMU/Paging Operations
    // Note: some of these signatures might need to be more abstract later
    // e.g., pgdir might become an abstract type, or use void*
    void (*mmu_init)(void);            // Initialize MMU for kernel space (e.g., kernel page table)
    void (*mmu_init_percpu)(void);     // Per-CPU MMU setup (e.g., GDT/LDT load, CR3 load)
    void (*mmu_switch_kvm)(void);      // Switch to kernel's address space context
    int  (*mmu_map_pages)(pde_t *pgdir, void *va, size_t size, uintp pa, int perm);
    void (*mmu_unmap_pages)(pde_t *pgdir, void *va, size_t size); // Simplified unmap
    void (*mmu_switch_uvm)(struct proc *p); // Switch to a user process's address space
    void (*mmu_free_vm)(pde_t *pgdir); // Free a page directory and associated user pages (was freevm)
                                       // Renamed to mmu_free_vm to avoid conflict if freevm is more general
    pde_t* (*mmu_setup_kvm)(void);     // Create a kernel page table mapping
    // User VM setup might be too complex for a single function pointer here,
    // but these are based on existing xv6 functions.
    void (*mmu_init_uvm)(pde_t *pgdir, char *init, uint size); // Initialize user address space with initcode
    int  (*mmu_load_uvm)(pde_t *pgdir, char *addr, struct inode *ip, uint offset, uint sz); // Load segment
    int  (*mmu_alloc_uvm)(pde_t *pgdir, uintp oldsz, uintp newsz);
    int  (*mmu_dealloc_uvm)(pde_t *pgdir, uintp oldsz, uintp newsz);
    char* (*mmu_uva2ka)(pde_t *pgdir, char *uva); // User VA to Kernel VA
    int  (*mmu_copyout)(pde_t *pgdir, uintp va, void *p, uintp len); // Copy to user VA

    // TLB Management
    void (*tlb_flush_all)(void);
    void (*tlb_flush_asid)(uint64_t asid); // ASID for ARM64, CR3 for x86 could be abstracted
    void (*tlb_flush_page)(void *va);     // Flush for a single virtual address

    // Interrupts/Traps
    void (*trap_init_vector)(void);    // Setup trap/interrupt vector table (e.g., IDT for x86, VBAR for ARM)
    void (*trap_init_percpu)(void);    // Per-CPU trap setup (e.g., lidt, lgdt for x86)
    void (*irq_enable)(void);          // Enable interrupts on current CPU
    void (*irq_disable)(void);         // Disable interrupts on current CPU
    int  (*irq_save_disable)(void);    // Disable interrupts and return old state/flags
    void (*irq_restore)(int flags);    // Restore interrupt state from flags
    void (*irq_eoi)(int irq_num);      // Send End Of Interrupt to controller

    // Timers
    void (*timer_init_percpu)(int hz); // Initialize per-CPU timer to fire at 'hz'
    uint64_t (*read_cycle_counter)(void); // Read cycle counter (e.g., RDTSC for x86)

    // Console/Output
    void (*console_init)(void);
    void (*console_putc)(int c);
    int  (*console_getc)(void);

    // Power Management
    void (*power_off)(void);
    void (*reboot)(void);

    // CPU Management
    int  (*cpu_id)(void);              // Get current CPU ID
    int  (*cpu_ncpus)(void);           // Get number of CPUs detected (might be set during init)
    void (*cpu_hlt)(void);             // Halt CPU (low power state)

    // FPU/SIMD Management (initial stubs)
    void (*fpu_init_context)(struct proc *p);     // Initialize FPU/SIMD context for a process
    void (*fpu_save_context)(struct proc *p);     // Save FPU/SIMD context
    void (*fpu_restore_context)(struct proc *p);  // Restore FPU/SIMD context
    void (*fpu_clear_ts)(void);                   // For x86 TS flag handling or equivalent
};

// Global pointer to the active HAL implementation.
// This will be set by architecture-specific code (e.g., in main_x86.c or main_arm.c)
// to point to either x86_hal_ops or arm64_hal_ops.
extern struct hal_ops *hal;

#endif // XV6_HAL_H
