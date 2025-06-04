#include "types.h"
#include "defs.h"   // For many existing function prototypes like consputc, kalloc, etc.
#include "param.h"
#include "hal/hal.h" // The HAL interface we are implementing
#include "mmu.h"     // For pde_t, SEG_KCODE etc.
#include "proc.h"    // For struct proc
#include "x86_specific.h" // For x86 specific functions like lidt, lgdt, sti, cli, hlt etc.
                        // and struct trapframe, segdesc, gatedesc

// --- Forward declarations for functions in other x86-specific files ---
// From vm_x86.c
void kvmalloc(void);
pde_t* setupkvm(void);
void switchkvm(void);
void switchuvm(struct proc *p);
int allocuvm(pde_t *pgdir, uintp oldsz, uintp newsz);
int deallocuvm(pde_t *pgdir, uintp oldsz, uintp newsz);
void freevm(pde_t *pgdir);
void inituvm(pde_t *pgdir, char *init, uint sz);
int loaduvm(pde_t *pgdir, char *addr, struct inode *ip, uintp offset, uintp sz);
char* uva2ka(pde_t *pgdir, char *uva);
int copyout(pde_t *pgdir, uintp va, void *p, uintp len);
int mappages(pde_t *pgdir, void *va, size_t size, uintp pa, int perm);
// Note: Unmap needs a specific implementation if mmu_unmap_pages is to be more than deallocuvm of one page
// For now, we can make a simple one or rely on deallocuvm for larger unmappings.

// From trap_x86.c (formerly trap.c)
void tvinit(void); // Trap vector init (builds IDT)
void idtinit(void); // Loads IDT register (lidt)

// From timer_x86.c (formerly timer.c)
void timerinit_x86(void); // Assuming it's renamed or specific

// From console.c (remains common, but HAL calls it)
void consoleinit(void);
void consputc(int c);
int  consgetc(void);

// From lapic.c (x86 specific)
void lapiceoi(void);

// From main.c (x86 specific, for ncpu, cpu_id_x86)
// int cpunum(void); // This is x86 specific from lapic.c, use that.
extern struct cpu cpus[NCPU]; // from proc.c, but used for ncpu count idea
extern int ncpu; // from proc.c or main.c

// --- HAL Wrapper Implementations ---

// Initialization
static void x86_hal_early_init(void) { /* uartearlyinit might go here if made arch-specific */ }
static void x86_hal_init(void) {
    // Corresponds to parts of main() after kinit1/kvmalloc before startothers
    // like lapicinit, picinit, ioapicinit, consoleinit, uartinit, pinit, tvinit, binit, fileinit, iinit, ideinit
    // For HAL, we'd call individual HAL component init functions here.
    // For now, many of these are still called directly in x86/main.c
    // This function could call a sequence of more granular HAL inits.
    // hal->console_init(); // Example
    // hal->trap_init_vector();
    // hal->trap_init_percpu();
    // ...
}
static void x86_hal_post_init(void) { /* timerinit might be part of this if it needs scheduler */ }

// MMU/Paging
static void x86_hal_mmu_init(void) { kvmalloc(); } // Sets up kernel page table
static void x86_hal_mmu_init_percpu(void) { seginit(); } // GDT, TSS, GS segment
static void x86_hal_mmu_switch_kvm(void) { switchkvm(); }
static int x86_hal_mmu_map_pages(pde_t *pgdir, void *va, size_t size, uintp pa, int perm) {
    return mappages(pgdir, va, size, pa, perm);
}
static void x86_hal_mmu_unmap_pages(pde_t *pgdir, void *va, size_t size) {
    // xv6 deallocuvm unmaps and frees. A pure unmap might just clear PTEs.
    // For simplicity, if size is PGSIZE, can walk and clear.
    // This requires a more specific implementation if we don't want to kfree.
    // For now, let's assume this is for a known set of pages not necessarily kalloc'd one by one.
    // Or, it's a higher level concept that uses deallocuvm.
    // A true unmap_pages without freeing memory would be:
    uintp a;
    pte_t *pte;
    for (a = (uintp)va; a < (uintp)va + size; a += PGSIZE) {
        pte = walkpgdir(pgdir, (void*)a, 0);
        if (pte && (*pte & PTE_P)) {
            *pte = 0; // Clear the page table entry
        }
    }
    // Caller needs to handle kfree if memory was allocated per page.
}
static void x86_hal_mmu_switch_uvm(struct proc *p) { switchuvm(p); }
static void x86_hal_mmu_free_vm(pde_t *pgdir) { freevm(pgdir); } // Renamed from freevm
static pde_t* x86_hal_mmu_setup_kvm(void) { return setupkvm(); }
// mmu_setup_uvm is essentially what exec does by calling setupkvm then inituvm/loaduvm.
// For HAL, perhaps mmu_setup_uvm just creates an empty page table.
static pde_t* x86_hal_mmu_setup_uvm(void) {
    pde_t *pgdir = setupkvm(); // User page table starts with kernel mappings
    // User space will be mapped by allocuvm, loaduvm etc.
    return pgdir;
}
static void x86_hal_mmu_init_uvm(pde_t *pgdir, char *init, uint size) { inituvm(pgdir, init, size); }
static int x86_hal_mmu_load_uvm(pde_t *pgdir, char *addr, struct inode *ip, uintp offset, uintp sz) {
    return loaduvm(pgdir, addr, ip, offset, sz);
}
static int x86_hal_mmu_alloc_uvm(pde_t *pgdir, uintp oldsz, uintp newsz) {
    // allocuvm returns new size or 0 on error. HAL expects int, 0 for success, <0 for error.
    uintp result = allocuvm(pgdir, oldsz, newsz);
    if (newsz > oldsz && result != newsz) return -1; // Error if growth failed
    if (newsz < oldsz && result != newsz) return -1; // Error if shrink failed (less likely for current allocuvm)
    return 0; // Success (or new size if preferred, but HAL sig is int)
}
static int x86_hal_mmu_dealloc_uvm(pde_t *pgdir, uintp oldsz, uintp newsz) {
    // deallocuvm returns new smaller size. HAL expects int.
    deallocuvm(pgdir, oldsz, newsz); // Original deallocuvm returns new size, not error code
    return 0; // Assuming success
}
static char* x86_hal_mmu_uva2ka(pde_t *pgdir, char *uva) { return uva2ka(pgdir, uva); }
static int x86_hal_mmu_copyout(pde_t *pgdir, uintp va, void *p, uintp len) {
    return copyout(pgdir, va, p, len);
}

// TLB Management
static void x86_hal_tlb_flush_all(void) { lcr3(rcr3()); } // Reload CR3 to flush TLB
static void x86_hal_tlb_flush_asid(uint64_t asid) { lcr3(asid); } // ASID on ARM, CR3 on x86
static void x86_hal_tlb_flush_page(void *va) { invlpg((uintp)va); }

// Interrupts/Traps
static void x86_hal_trap_init_vector(void) { tvinit(); } // Builds IDT entries
static void x86_hal_trap_init_percpu(void) { idtinit(); } // Loads IDTR per CPU
static void x86_hal_irq_enable(void) { sti(); }
static void x86_hal_irq_disable(void) { cli(); }
static int x86_hal_irq_save_disable(void) {
    int eflags = readeflags();
    cli();
    return eflags;
}
static void x86_hal_irq_restore(int flags) {
    if (flags & FL_IF) sti();
}
static void x86_hal_irq_eoi(int irq_num) {
    if (irq_num >= 8) picseoi(irq_num); // Send EOI to slave PIC
    picseoi(irq_num);                  // Send EOI to master PIC
    if (lapic) lapiceoi();             // Send EOI to local APIC
}

// Timers
static void x86_hal_timer_init_percpu(int hz) {
    // x86 timerinit (PIT or APIC) is usually global or complex.
    // This HAL function implies per-CPU timer setup.
    // For now, if not SMP, call timerinit_x86. If SMP, APIC timer is init by lapicinit.
    if(!ismp) timerinit_x86(); // PIT based timer for uniprocessor from timer_x86.c
    // For SMP, lapicinit handles the APIC timer.
    // 'hz' is not directly used by existing xv6 timerinit.
}
static uint64_t x86_hal_read_cycle_counter(void) { return rdtsc(); }

// Console/Output
static void x86_hal_console_init(void) { consoleinit(); }
static void x86_hal_console_putc(int c) { consputc(c); }
static int  x86_hal_console_getc(void) { return consgetc(); }

// Power Management
static void x86_hal_power_off(void) {
    // Simple mechanism: out to 0x604 with value 0x2000 (QEMU)
    // This is non-portable. A proper ACPI shutdown would be better.
    outw(0x604, 0x2000);
    // Fallback for other systems or if above fails
    outb(0x92, 0x3); // Fast A20 reset / CPU reset (might reboot)
    while(1) hlt(); // Halt if shutdown fails
}
static void x86_hal_reboot(void) {
    // Trigger a reset, e.g. via keyboard controller or port 0x92
    outb(0x64, 0xFE); // Pulse reset line via keyboard controller
    while(1) hlt();   // Halt if it fails
}

// CPU Management
static int x86_hal_cpu_id(void) { return cpunum(); } // From lapic.c for x86 SMP
static int x86_hal_cpu_ncpus(void) { return ncpu; } // Global ncpu
static void x86_hal_cpu_hlt(void) { hlt(); }

// FPU/SIMD Management (Stubs)
static void x86_hal_fpu_init_context(struct proc *p) { (void)p; /* TODO */ }
static void x86_hal_fpu_save_context(struct proc *p) { (void)p; /* TODO: fxsave */ }
static void x86_hal_fpu_restore_context(struct proc *p) { (void)p; /* TODO: fxrstor */ }
static void x86_hal_fpu_clear_ts(void) { lcr0(rcr0() & ~CR0_TS); /* TODO: use clts() intrinsic if available */ }


// The HAL operations structure instance for x86
struct hal_ops x86_hal_ops_instance;

// Global HAL pointer, defined in hal.h as extern
struct hal_ops *hal;

void hal_x86_init(void) {
    x86_hal_ops_instance.early_init = x86_hal_early_init;
    x86_hal_ops_instance.init = x86_hal_init;
    x86_hal_ops_instance.post_init = x86_hal_post_init;

    x86_hal_ops_instance.mmu_init = x86_hal_mmu_init;
    x86_hal_ops_instance.mmu_init_percpu = x86_hal_mmu_init_percpu;
    x86_hal_ops_instance.mmu_switch_kvm = x86_hal_mmu_switch_kvm;
    x86_hal_ops_instance.mmu_map_pages = x86_hal_mmu_map_pages;
    x86_hal_ops_instance.mmu_unmap_pages = x86_hal_mmu_unmap_pages;
    x86_hal_ops_instance.mmu_switch_uvm = x86_hal_mmu_switch_uvm;
    x86_hal_ops_instance.mmu_free_vm = x86_hal_mmu_free_vm;
    x86_hal_ops_instance.mmu_setup_kvm = x86_hal_mmu_setup_kvm;
    x86_hal_ops_instance.mmu_setup_uvm = x86_hal_mmu_setup_uvm;
    x86_hal_ops_instance.mmu_init_uvm = x86_hal_mmu_init_uvm;
    x86_hal_ops_instance.mmu_load_uvm = x86_hal_mmu_load_uvm;
    x86_hal_ops_instance.mmu_alloc_uvm = x86_hal_mmu_alloc_uvm;
    x86_hal_ops_instance.mmu_dealloc_uvm = x86_hal_mmu_dealloc_uvm;
    x86_hal_ops_instance.mmu_uva2ka = x86_hal_mmu_uva2ka;
    x86_hal_ops_instance.mmu_copyout = x86_hal_mmu_copyout;

    x86_hal_ops_instance.tlb_flush_all = x86_hal_tlb_flush_all;
    x86_hal_ops_instance.tlb_flush_asid = x86_hal_tlb_flush_asid;
    x86_hal_ops_instance.tlb_flush_page = x86_hal_tlb_flush_page;

    x86_hal_ops_instance.trap_init_vector = x86_hal_trap_init_vector;
    x86_hal_ops_instance.trap_init_percpu = x86_hal_trap_init_percpu;
    x86_hal_ops_instance.irq_enable = x86_hal_irq_enable;
    x86_hal_ops_instance.irq_disable = x86_hal_irq_disable;
    x86_hal_ops_instance.irq_save_disable = x86_hal_irq_save_disable;
    x86_hal_ops_instance.irq_restore = x86_hal_irq_restore;
    x86_hal_ops_instance.irq_eoi = x86_hal_irq_eoi;

    x86_hal_ops_instance.timer_init_percpu = x86_hal_timer_init_percpu;
    x86_hal_ops_instance.read_cycle_counter = x86_hal_read_cycle_counter;

    x86_hal_ops_instance.console_init = x86_hal_console_init;
    x86_hal_ops_instance.console_putc = x86_hal_console_putc;
    x86_hal_ops_instance.console_getc = x86_hal_console_getc;

    x86_hal_ops_instance.power_off = x86_hal_power_off;
    x86_hal_ops_instance.reboot = x86_hal_reboot;

    x86_hal_ops_instance.cpu_id = x86_hal_cpu_id;
    x86_hal_ops_instance.cpu_ncpus = x86_hal_cpu_ncpus;
    x86_hal_ops_instance.cpu_hlt = x86_hal_cpu_hlt;

    x86_hal_ops_instance.fpu_init_context = x86_hal_fpu_init_context;
    x86_hal_ops_instance.fpu_save_context = x86_hal_fpu_save_context;
    x86_hal_ops_instance.fpu_restore_context = x86_hal_fpu_restore_context;
    x86_hal_ops_instance.fpu_clear_ts = x86_hal_fpu_clear_ts;

    hal = &x86_hal_ops_instance;
}
