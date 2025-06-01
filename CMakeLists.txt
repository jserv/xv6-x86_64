cmake_minimum_required(VERSION 3.16)

# Top level project configuration. We use both C and assembly.
project(xv6 LANGUAGES C ASM)

# Toggle between 64 and 32 bit builds. Default to 64 bit.
option(X64 "Build a 64 bit kernel" ON)

# Architecture dependent flags and linker script selection.
if(X64)
    set(BITS 64)
    set(XFLAGS "-m64 -DX64 -mcmodel=kernel -mtls-direct-seg-refs -mno-red-zone -fno-pie")
    set(LD_FLAGS "-melf_x86_64 -z nodefaultlib")
else()
    set(BITS 32)
    set(XFLAGS "-m32")
    set(LD_FLAGS "-melf_i386 -z nodefaultlib")
endif()

# Convert linker flags into a list for the add_custom_command call.
string(REPLACE " " ";" LD_FLAGS_LIST "${LD_FLAGS}")

# Kernel C flags mirroring the Makefile.
set(KERNEL_C_FLAGS
    "-fno-pic -static -fno-builtin -fno-strict-aliasing -Wall -Werror"
    "-g -MD -fno-omit-frame-pointer -ffreestanding -fno-common"
    "-nostdlib -gdwarf-2 ${XFLAGS} -O0"
)
set(KERNEL_ASM_FLAGS "${KERNEL_C_FLAGS}")

# Split the flag strings for CMake consumption.
string(REPLACE " " ";" KERNEL_C_FLAGS_LIST "${KERNEL_C_FLAGS}")
string(REPLACE " " ";" KERNEL_ASM_FLAGS_LIST "${KERNEL_ASM_FLAGS}")

# Apply compiler flags globally.
add_compile_options(${KERNEL_C_FLAGS_LIST})
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS} ${KERNEL_ASM_FLAGS}")
set(CMAKE_C_STANDARD 17)

# Header search path.
include_directories(include)

# Sources for the kernel proper.
set(KERNEL_SRC
    kernel/bio.c
    kernel/console.c
    kernel/cpuid.c
    kernel/exec.c
    kernel/file.c
    kernel/fs.c
    kernel/ide.c
    kernel/ioapic.c
    kernel/kalloc.c
    kernel/kbd.c
    kernel/lapic.c
    kernel/log.c
    kernel/main.c
    kernel/mp.c
    kernel/acpi.c
    kernel/picirq.c
    kernel/pipe.c
    kernel/proc.c
    kernel/spinlock.c
    kernel/string.c
    kernel/swtch${BITS}.S
    kernel/syscall.c
    kernel/sysfile.c
    kernel/sysproc.c
    kernel/timer.c
    kernel/trapasm${BITS}.S
    kernel/trap.c
    kernel/uart.c
    kernel/vectors.S
    kernel/vm.c
    kernel/vm64.c
)

# Early entry and init code.
set(ENTRY_SRC
    kernel/entry${BITS}.S
    kernel/initcode${BITS}.S
)

# Objects from the kernel sources.
add_library(kernel_objs OBJECT ${KERNEL_SRC} ${ENTRY_SRC})

# Link the final kernel image with GNU ld.
add_custom_command(
    OUTPUT kernel.elf
    COMMAND ld -T ${CMAKE_SOURCE_DIR}/kernel/kernel${BITS}.ld ${LD_FLAGS_LIST} -okernel.elf "$<JOIN:$<TARGET_OBJECTS:kernel_objs>, >"
    DEPENDS kernel_objs
    COMMENT "Linking kernel.elf"
)

# Convenience target to build the kernel whenever make is run.
add_custom_target(kernel ALL DEPENDS kernel.elf)

