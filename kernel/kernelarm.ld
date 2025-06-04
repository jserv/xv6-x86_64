/*
 * Basic ARM64 Linker Script for xv6 variant
 */

ENTRY(_start)

/* Define a higher-half kernel base address for ARM64 */
/* Example: 0xffffffff80000000, but for simplicity with QEMU virt,
   let's initially load it at a lower, known physical address like 0x40080000
   which is common for QEMU's virt machine RAM start + a small offset for bootloader/ATF.
   This will need to be refined with proper MMU setup.
   For now, assuming direct physical mapping or very early stage boot.
*/
KERNEL_BASE = 0x40080000; /* QEMU virt machine RAM often starts at 0x40000000 */

SECTIONS
{
    . = KERNEL_BASE;

    .text : {
        *(.text.boot)   /* Boot code from bootarm.S */
        *(.text .text.*)
    }

    .rodata : {
        *(.rodata .rodata.*)
    }

    .data : {
        *(.data .data.*)
    }

    .bss : {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    }

    /* Define a stack for boot/initialization */
    /* This will be at the end of the BSS section */
    . = ALIGN(16); /* ARM AAPCS requires stack to be 16-byte aligned */
    __boot_stack_start = .;
    . = . + 4096; /* 4KB boot stack */
    __boot_stack_top = .; /* Points to the top (higher address) of the stack */

    /DISCARD/ : {
        *(.eh_frame)
        *(.comment)
    }

    end = .;
}
