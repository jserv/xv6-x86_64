// ARM64 Boot Assembly

.section .text.boot

// Entry point for ARM64 execution
.global _start
_start:
    // ARM64 systems typically start on core 0.
    // We need to identify the primary core if multi-core startup is complex,
    // but for now, assume current core is primary.

    // Read Core ID Register (MPIDR_EL1)
    // mrs x0, mpidr_el1
    // and x0, x0, #3 // Mask to get affinity level 0 (core ID within cluster)
    // cbz x0, primary_core_setup // If core ID is 0, proceed with setup

    // For non-primary cores (if any eventually handled here), loop or park.
// secondary_core_loop:
    // wfe // Wait for event
    // b secondary_core_loop

// primary_core_setup:
    // Setup a temporary stack pointer for the primary core.
    // The linker script should define __stack_top or similar.
    // For now, use an arbitrary high address, assuming it's available RAM.
    // This will need to be coordinated with memory layout and kmain_arm.
    // Example: Load address of the top of a pre-defined boot stack.
    // Ensure this address is 16-byte aligned as per ARM AAPCS.
    ldr x0, =__boot_stack_top // Symbol to be defined in linker script or C
    mov sp, x0

    // Zero out frame pointer and link register for stack unwinding, good practice.
    mov x29, xzr // fp (frame pointer)
    mov x30, xzr // lr (link register)

    // Jump to a C function (kmain_arm)
    // This function will perform further kernel initialization.
    bl kmain_arm

    // Should not return from kmain_arm. If it does, loop indefinitely.
halt_loop:
    wfi // Wait for interrupt (low power state)
    b halt_loop

// Minimal stack area for boot. This should be properly defined in the linker script later.
// For now, just a label to make the LDR instruction above work symbolically if __boot_stack_top
// isn't immediately available from a linker script in this environment.
// This is more of a placeholder.
// .section .bss
// .align 4 // 16-byte alignment for stack
// .skip 4096 // Reserve 4KB for boot stack
// __boot_stack_top: // Points to the top of this reserved space (higher address)
// We'll assume kmain_arm sets up its own proper stack.
// The symbol __boot_stack_top should ideally come from the linker script.
// For now, we can imagine it's a fixed address or a label at the end of a .bss section.
// To make this self-contained for now, let's define a small bss section for it.

.section .bss.stack
.align 4 // 16-byte alignment
.space 4096 // 4KB stack
__boot_stack_top: // This label points to the END of the allocated space (top of stack)
                  // The actual LDR instruction should load the address of this label.

.end
