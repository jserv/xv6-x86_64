# Top-level Makefile for xv6

# Default architecture and variant:
ARCH ?= x86_64
VARIANT ?= common

# Build directory structure
BUILD_DIR := build/$(ARCH)-$(VARIANT)
OUT := $(BUILD_DIR)/out
KOBJ_DIR := $(BUILD_DIR)/.kobj
UOBJ_DIR := $(BUILD_DIR)/.uobj
FS_DIR := $(BUILD_DIR)/.fs

# Ensure MKDIR_P is defined
MKDIR_P = mkdir -p

# Create build directories early.
$(shell $(MKDIR_P) $(OUT) $(KOBJ_DIR) $(UOBJ_DIR) $(FS_DIR))

# Include architecture-specific makefile first
ARCH_MAKEFILE := arch/$(ARCH)/Makefile.$(VARIANT)
ifneq ($(wildcard $(ARCH_MAKEFILE)),)
-include $(ARCH_MAKEFILE)
else
$(warning Arch-specific Makefile $(ARCH_MAKEFILE) not found!)
endif

# --- Default Toolchain (can be overridden by arch-specific Makefile) ---
CROSS_COMPILE ?=
CC := $(CROSS_COMPILE)gcc
AS := $(CROSS_COMPILE)gas
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
HOST_CC ?= gcc

# --- VPATH for source file lookup (still useful for other objects and user/ulib) ---
VPATH := kernel:kernel/$(ARCH):user:ulib # Added user:ulib for VPATH for user programs

# --- Common Flags (applied to all architectures) ---
OPT ?= -O0
COMMON_CFLAGS = -fno-pic -static -fno-builtin -fno-strict-aliasing -Wall -Werror \
                -g -MD -MP -MF "$(@:.o=.d)" \
                -fno-omit-frame-pointer \
                -ffreestanding -fno-common -nostdlib -Iinclude -Ikernel/hal -Ikernel -gdwarf-2 \
                $(call cc-option, -fno-stack-protector, "") \
                $(call cc-option, -fno-stack-protector-all, "") \
                -std=gnu17
ifeq ($(ARCH),arm64)
  COMMON_CFLAGS += -DAARCH64
else ifeq ($(ARCH),x86_64)
  COMMON_CFLAGS += -DX64
endif
COMMON_ASFLAGS = -gdwarf-2 -Iinclude -Ikernel -MD -MP -MF "$(@:.o=.d)"


# --- Compose final flags ---
ARCH_CFLAGS ?=
ARCH_ASFLAGS ?=
ARCH_LDFLAGS ?=
CFLAGS = $(COMMON_CFLAGS) $(ARCH_CFLAGS) $(OPT)
ASFLAGS = $(COMMON_ASFLAGS) $(ARCH_ASFLAGS)
LDFLAGS_BASE = $(ARCH_LDFLAGS)

# --- Kernel Object Files (DEBUGGING - VERY REDUCED LIST) ---
OBJS_COMMON_DEBUG := # syscall.o removed as it's now arch-specific (syscall_x86.o)
OBJS_ARCH_SPECIFIC_DEBUG :=
ifeq ($(ARCH),x86_64)
  OBJS_ARCH_SPECIFIC_DEBUG += main.o syscall_x86.o entry64.o
else ifeq ($(ARCH),arm64)
  OBJS_ARCH_SPECIFIC_DEBUG += main_arm64.o # Add arm specific debug objects here
endif

DEBUG_KERNEL_OBJS = $(addprefix $(KOBJ_DIR)/, $(OBJS_COMMON_DEBUG) $(OBJS_ARCH_SPECIFIC_DEBUG))

# Define HEADERS_KERNEL (basic set, can be expanded)
HEADERS_KERNEL := $(wildcard include/*.h) $(wildcard kernel/hal/*.h) include/param.h Makefile $(ARCH_MAKEFILE)
ifeq ($(ARCH),x86_64)
  HEADERS_KERNEL += $(wildcard kernel/x86_64/*.h)
else ifeq ($(ARCH),arm64)
  HEADERS_KERNEL += $(wildcard kernel/arm64/*.h)
endif


# --- Phony Targets ---
.PHONY: all kernel_elf clean qemu qemu-run qemu-gdb-run kernelmemfs.img

# --- Default Target ---
all: kernel_elf fs.img
ifeq ($(ARCH),x86_64)
    all: xv6.img
endif

kernel_elf:
ifeq ($(ARCH),arm64)
	$(MAKE) $(OUT)/kernelarm.elf
else
	$(MAKE) $(OUT)/kernel.elf
endif

# --- Explicit Kernel Compilation Rules for Debugged Objects ---
# These rules are for files that are part of the DEBUG_KERNEL_OBJS set.
# They explicitly state the source file path.

ifeq ($(ARCH),x86_64)
$(KOBJ_DIR)/main.o: $(CURDIR)/kernel/x86_64/main.c $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling Explicit x86_64 C $(CURDIR)/kernel/x86_64/main.c -> $@"
	$(CC) $(CFLAGS) -c -o $@ $(CURDIR)/kernel/x86_64/main.c
$(KOBJ_DIR)/syscall_x86.o: $(CURDIR)/kernel/x86_64/syscall_x86.c $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling Explicit x86_64 C $(CURDIR)/kernel/x86_64/syscall_x86.c -> $@"
	$(CC) $(CFLAGS) -c -o $@ $(CURDIR)/kernel/x86_64/syscall_x86.c
$(KOBJ_DIR)/entry64.o: $(CURDIR)/kernel/x86_64/entry64.S $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling Explicit x86_64 S $(CURDIR)/kernel/x86_64/entry64.S -> $@"
	$(CC) $(ASFLAGS) -c -o $@ $(CURDIR)/kernel/x86_64/entry64.S
else ifeq ($(ARCH),arm64)
$(KOBJ_DIR)/main_arm64.o: $(CURDIR)/kernel/arm64/main_arm64.c $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling Explicit arm64 C $(CURDIR)/kernel/arm64/main_arm64.c -> $@"
	$(CC) $(CFLAGS) -c -o $@ $(CURDIR)/kernel/arm64/main_arm64.c
# Add rules for other ARM64 debug objects if any
endif

# --- VPATH Kernel Compilation Rules for other common objects (if any in OBJS_COMMON_DEBUG) ---
$(KOBJ_DIR)/%.o: %.c $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling Common C (VPATH) $< -> $@"
	$(CC) $(CFLAGS) -c -o $@ $<
$(KOBJ_DIR)/%.o: %.S $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling Common S (VPATH) $< -> $@"
	$(CC) $(ASFLAGS) -c -o $@ $<

# --- Kernel Linking Rules (DEBUGGING - uses DEBUG_KERNEL_OBJS) ---
# x86 Kernel
$(OUT)/kernel.elf: $(DEBUG_KERNEL_OBJS) $(KOBJ_DIR)/entryother.o $(KOBJ_DIR)/initcode.o kernel/kernel$(BITS).ld
	@$(MKDIR_P) $(@D)
	@echo "Linking x86 kernel: $@"
	@echo "Objects: $^" # Will show all prerequisites including DEBUG_KERNEL_OBJS and others
	# The order of objects for linking: entry point first, then others.
	# DEBUG_KERNEL_OBJS already has $(KOBJ_DIR)/entry64.o for x86_64 if ARCH=x86_64
	# We need to ensure entry$(BITS).o (which is entry64.o) is first.
	$(LD) $(LDFLAGS_BASE) -T kernel/kernel$(BITS).ld -o $@ \
		$(KOBJ_DIR)/entry$(BITS).o \
		$(filter-out $(KOBJ_DIR)/entry$(BITS).o,$(DEBUG_KERNEL_OBJS)) \
		-b binary $(KOBJ_DIR)/initcode.o $(KOBJ_DIR)/entryother.o
	$(OBJDUMP) -S $@ > $(OUT)/kernel.asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $(OUT)/kernel.sym
# ARM64 Kernel
$(OUT)/kernelarm.elf: $(DEBUG_KERNEL_OBJS) kernel/kernelarm.ld
	@$(MKDIR_P) $(@D)
	@echo "Linking ARM64 kernel: $@"
	@echo "Objects: $^"
	$(LD) $(LDFLAGS_BASE) -o $@ $^
	$(OBJDUMP) -S $@ > $(OUT)/kernelarm.asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $(OUT)/kernelarm.sym

# --- x86 Specific Boot/Auxiliary Files ---
ifeq ($(filter x86_64 x86_32,$(ARCH)),$(ARCH))
$(KOBJ_DIR)/bootmain.o: kernel/x86_64/bootmain.c $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling x86 bootmain $< -> $@"
	$(CC) $(CFLAGS) -m32 -Os -nostdinc -fno-builtin -fno-pic -c $< -o $@
$(KOBJ_DIR)/bootasm.o: kernel/x86_64/bootasm.S $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling x86 bootasm $< -> $@"
	$(CC) $(ASFLAGS) -m32 -nostdinc -fno-builtin -fno-pic -c $< -o $@
$(OUT)/bootblock: $(KOBJ_DIR)/bootasm.o $(KOBJ_DIR)/bootmain.o
	@$(MKDIR_P) $(@D)
	$(LD) -m elf_i386 -z nodefaultlib --omagic -e start -Ttext 0x7C00 \
		-o $(OUT)/bootblock.o $(KOBJ_DIR)/bootasm.o $(KOBJ_DIR)/bootmain.o
	$(OBJDUMP) -S $(OUT)/bootblock.o > $(OUT)/bootblock.asm
	$(OBJCOPY) -S -O binary -j .text $(OUT)/bootblock.o $@
	tools/sign.pl $@
$(KOBJ_DIR)/entryother.o: kernel/x86_64/entryother.S $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling x86 entryother $< -> $@"
	$(CC) $(CFLAGS) -fno-pic -nostdinc -I. -c $< -o $@
INITCODE_S_PATH = kernel/x86_64/initcode$(BITS).S
$(KOBJ_DIR)/initcode.o: $(INITCODE_S_PATH) $(HEADERS_KERNEL)
	@$(MKDIR_P) $(@D)
	@echo "Compiling x86 initcode $< -> $@"
	$(CC) $(CFLAGS) -nostdinc -I. -c $< -o $@
kernel/x86_64/vectors.S: tools/vectors$(BITS).pl
	@$(MKDIR_P) kernel/x86_64
	perl $< > $@
# $(KOBJ_DIR)/vectors.o rule will use VPATH to find kernel/x86_64/vectors.S
# It should be listed in OBJS_ARCH_SPECIFIC_KERNEL in arch/x86_64/Makefile.common
xv6.img: $(OUT)/bootblock $(OUT)/kernel.elf fs.img
	@$(MKDIR_P) $(@D)
	dd if=/dev/zero of=$@ count=20000
	dd if=$(OUT)/bootblock of=$@ conv=notrunc
	dd if=$(OUT)/kernel.elf of=$@ seek=1 conv=notrunc
kernelmemfs.img: $(OUT)/bootblock $(OUT)/kernel.elf
	@$(MKDIR_P) $(@D)
	dd if=/dev/zero of=$@ count=20000
	dd if=$(OUT)/bootblock of=$@ conv=notrunc
	dd if=$(OUT)/kernel.elf of=$@ seek=1 conv=notrunc
else
$(OUT)/bootblock kernel/x86_64/vectors.S $(KOBJ_DIR)/entryother.o $(KOBJ_DIR)/initcode.o xv6.img kernelmemfs.img:
	@echo "Target $@ is x86-specific and not built for $(ARCH)."
endif

# --- User Programs and ULIB ---
ULIB_OBJS := ulib.o usys.o printf.o umalloc.o
ULIB := $(addprefix $(UOBJ_DIR)/,$(ULIB_OBJS))
CFLAGS_USER = $(filter-out -O1 -O2 -mcmodel=kernel -mtls-direct-seg-refs -mno-red-zone, $(CFLAGS)) -Os

$(UOBJ_DIR)/%.o: %.c Makefile $(ARCH_MAKEFILE) $(wildcard include/*.h)
	@$(MKDIR_P) $(@D)
	@echo "Compiling User C ($<) -> $@"
	$(CC) $(CFLAGS_USER) -c -o $@ $<
$(UOBJ_DIR)/%.o: %.S Makefile $(ARCH_MAKEFILE) $(wildcard include/*.h)
	@$(MKDIR_P) $(@D)
	@echo "Compiling User S ($<) -> $@"
	$(CC) $(ASFLAGS) -c -o $@ $<

LDFLAGS_USER = $(LDFLAGS_BASE) --entry=main --section-start=.text=0x0
ifeq ($(filter x86_64 x86_32,$(ARCH)),$(ARCH))
  LDFLAGS_USER += --omagic
endif
UPROGS_GENERAL := cat chmod echo forktest grep init kill ln ls mkdir rm sh stressfs wc zombie
UPROGS := $(addprefix $(FS_DIR)/,$(UPROGS_GENERAL))

$(FS_DIR)/%: $(UOBJ_DIR)/%.o $(ULIB)
	@$(MKDIR_P) $(@D) $(OUT)
	$(LD) $(LDFLAGS_USER) -o $@ $^
	$(OBJDUMP) -S $@ > $(OUT)/$(*F).asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $(OUT)/$(*F).sym
$(FS_DIR)/forktest: $(UOBJ_DIR)/forktest.o $(UOBJ_DIR)/ulib.o $(UOBJ_DIR)/usys.o
	@$(MKDIR_P) $(@D) $(OUT)
	$(LD) $(LDFLAGS_USER) -o $@ $^
	$(OBJDUMP) -S $@ > $(OUT)/forktest.asm

# --- Filesystem Image ---
$(FS_DIR)/README: README
	@$(MKDIR_P) $(FS_DIR)
	cp -f $(CURDIR)/README $(FS_DIR)/README
$(OUT)/mkfs: tools/mkfs.c include/fs.h include/types.h include/param.h
	@$(MKDIR_P) $(@D)
	$(HOST_CC) -Werror -Wall -Iinclude -o $@ tools/mkfs.c
fs.img: $(OUT)/mkfs $(FS_DIR)/README $(UPROGS)
	@$(MKDIR_P) $(@D)
	$(OUT)/mkfs $@ $(filter-out $(OUT)/mkfs,$^)

# --- Misc ---
cc-option = $(shell if $(CC) $(1) -S -o /dev/null -xc /dev/null > /dev/null 2>&1; then echo "$(1)"; else echo "$(2)"; fi ;)
.PRECIOUS: $(UOBJ_DIR)/%.o $(KOBJ_DIR)/%.o

# Dependency files
DEP_KERNEL_OBJS_D = $(DEBUG_KERNEL_OBJS:.o=.d)
ifeq ($(ARCH),x86_64)
  DEP_KERNEL_OBJS_D += $(KOBJ_DIR)/entryother.o.d $(KOBJ_DIR)/initcode.o.d
endif
ULIB_D = $(ULIB:.o=.d)
UPROGS_OBJS = $(addprefix $(UOBJ_DIR)/, $(UPROGS_GENERAL:=.o))
UPROGS_D = $(UPROGS_OBJS:.o=.d)
-include $(DEP_KERNEL_OBJS_D) $(ULIB_D) $(UPROGS_D)


# --- Clean ---
clean:
	rm -rf build kernel/x86_64/vectors.S xv6.img kernelmemfs.img fs.img .gdbinit* # Corrected path
	@echo "Cleaned build directory and root artifacts."

# --- QEMU ---
QEMU_X86_64 ?= qemu-system-x86_64
QEMU_ARM64 ?= qemu-system-aarch64
ifeq ($(ARCH),arm64)
  QEMU_CMD ?= $(QEMU_ARM64)
  QEMUOPTS_ARCH ?= $(QEMU_OPTS)
else
  QEMU_CMD ?= $(QEMU_X86_64)
  QEMUOPTS_ARCH ?= -net none \
	    -drive file=fs.img,index=1,media=disk,format=raw \
	    -drive file=xv6.img,index=0,media=disk,format=raw \
	    -smp $(CPUS) -m 512 $(QEMUEXTRA)
endif
GDBPORT = $(shell expr `id -u` % 5000 + 25000)
QEMUGDB = $(shell if $(QEMU_CMD) -help | grep -q '^-gdb'; \
	then echo "-gdb tcp::$(GDBPORT)"; \
	else echo "-s -p $(GDBPORT)"; fi)
ifndef CPUS
CPUS := $(shell grep -c ^processor /proc/cpuinfo 2>/dev/null || sysctl -n hw.ncpu || echo 1)
endif

qemu: all
	@echo "To run QEMU: make ARCH=$(ARCH) qemu-run"
	@echo "To run QEMU with GDB: make ARCH=$(ARCH) qemu-gdb-run"
qemu-run: all
ifeq ($(ARCH),arm64)
	$(QEMU_CMD) $(QEMUOPTS_ARCH)
else
	@echo Ctrl+a h for help
	$(QEMU_CMD) -serial mon:stdio $(QEMUOPTS_ARCH)
endif
qemu-gdb-run: all
ifeq ($(ARCH),arm64)
	@echo "*** Now run 'gdb-multiarch -q -x tools/gdbinit.arm64'" 1>&2
	$(QEMU_CMD) $(QEMUOPTS_ARCH) -S $(QEMUGDB)
else
	@echo "*** Now run 'gdb -q -x .gdbinit'." 1>&2
	$(QEMU_CMD) -serial mon:stdio $(QEMUOPTS_ARCH) -S $(QEMUGDB)
endif

# GDB init files
.gdbinit: tools/gdbinit.tmpl
	sed "s/localhost:1234/localhost:$(GDBPORT)/" < $^ > $@
.gdbinit64: tools/gdbinit64.tmpl $(OUT)/kernel.asm $(OUT)/bootblock.asm
ifeq ($(ARCH),x86_64)
	cat tools/gdbinit64.tmpl | sed "s/localhost:1234/localhost:$(GDBPORT)/" | sed "s/TO32/$(shell grep 'call\s*\*0x1c' $(OUT)/bootblock.asm  | cut -f 1 -d: |sed -e 's/^\s*/\*0x/')/" | sed "s/TO64/$(shell grep 'ljmp' -A 1 $(OUT)/kernel.asm  | grep 'ffffffff80' | cut -f 1 -d: | sed "s/ffffffff80/\*0x/")/" > $@
else
	@echo ".gdbinit64 is x86_64 specific" > /dev/null
endif
.gdbinit64-2: tools/gdbinit64-2.tmpl
ifeq ($(ARCH),x86_64)
	sed "s/localhost:1234/localhost:$(GDBPORT)/" < $^ > $@
else
	@echo ".gdbinit64-2 is x86_64 specific" > /dev/null
endif

.DEFAULT:
	@echo "No rule to make target $@"
