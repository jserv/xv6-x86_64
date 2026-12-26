# x64 64 位修正 Bug-Fix 记录

- 日期：2026-12-26
- 仓库：https://github.com/McDoll-cn/xv6-x86_64.git
- 分支：`fs-double-indirect`（基线 `e037763` → HEAD `2ee8ca5`）
- 改动规模：14 个文件，+130 / -46 行
- 终验结论：R1–R7 全部通过（2026-12-26 独立复跑）

---

## 1. 64 位工作状态检查结果

> 以下为 2026-12-24 检查阶段记录（仓库检查基线 `e037763`，分支 `fs-double-indirect`）。

### 1.1 检查结果总表

| 检查项 | 结果 |
|---|---|
| 编译参数 | `Makefile:5,10-11`：默认 `X64=1` → `BITS=64`，`-m64 -DX64 -mcmodel=kernel -mtls-direct-seg-refs -mno-red-zone`，链接 `-m elf_x86_64` |
| 内核 ELF | `out/kernel.elf`：**ELF64、x86-64**，入口 `0xffffffff801000e9`，VMA `0xffffffff80100000`、LMA `0x100000` |
| 内核目标文件 | `.kobj/*.o` 全部为 **ELF64 x86-64 relocatable** |
| 用户目标文件 | `.uobj/*.o` 全部为 **ELF64 x86-64 relocatable** |
| 用户程序 | `.fs/` 下所有程序（cat/sh/usertests/init…）均为 **ELF64 x86-64 静态链接可执行文件** |
| 主机工具 | `out/mkfs`、`out/opfs` 均为 **ELF64 x86-64** 主机进程 |
| 启动路径 | `bootblock`（16 位实模式→32 位保护模式，x86 启动协议要求）→ `entry64.S`（`.code32` 设置 PAE/EFER.LME/CR0.PG 后 `ljmp` 到 `.code64`）；AP 通过 `entryother.S`（16→32 位）→ `entry32mp` → 长模式 |
| 分页 | `kernel/vm64.c`：4 级页表 PML4→PDPT→PD→PT，`KERNBASE = 0xFFFFFFFF80000000`，`CR3` 切换 |
| CPU 局部存储 | `kernel/vm64.c:95` 用 `wrmsr(0xC0000100, …)` 设置 `%fs` 基址；反汇编确认 `__thread cpu/proc` 通过 `%fs:` 访问（如 `mov %fs:(%rax),%rax`） |
| 上下文切换 | `include/proc.h:54-64` 的 `struct context`（8 个 `uintp`）与 `kernel/swtch64.S` 的 `push/pop %r15…%rbp` + `ret` 布局一致 |
| 中断/陷阱 | `kernel/trapasm64.S` 保存 15 个 64 位通用寄存器 + `trapno/err`，`iretq` 返回；与 `include/x86.h:162-190` 的 `struct trapframe`（全 `uint64`）一致 |
| 系统调用 | `ulib/usys.S` 用 `int $0x40`（`%eax` 存号）；`kernel/syscall.c:53-68` 按 x86-64 C ABI 从 `rdi/rsi/rdx/rcx/r8/r9` 取参数 |
| ELF 加载 | `include/elf.h:25-35` 使用 ELF64 `proghdr`；`kernel/exec.c:81-84` 为 64 位入口准备 `rdi=argc, rsi=argv` |
| 运行时验证 | clean build 后 QEMU 运行 `usertests`：输出 `big files ok`、`ALL TESTS PASSED`，无 panic |

### 1.2 源码中仍保留的 32 位代码（说明）

- **设计必需**：
  - `kernel/bootasm.S` / `kernel/bootmain.c` / `out/bootblock`：16→32 位引导扇区（CPU 上电即 16 位实模式）
  - `kernel/entryother.S`：AP 启动 16→32 位跳板
  - `kernel/entry64.S`：`.code32` 初始化长模式后进入 `.code64`
- **旧 32 位实现（`X64=1` 时不参与编译，保留用于兼容 32 位构建）**：
  `kernel/entry.S`、`kernel/initcode.S`、`kernel/swtch.S`、`kernel/trapasm.S`、`kernel/kernel.ld`、`tools/vectors.pl`，以及 `kernel/vm.c`、`kernel/trap.c` 中 `#ifndef X64` 的段。
- **文件系统**：磁盘格式字段（`size`、`addrs`）仍是 32 位 `uint`（xv6 惯例），双间接改造保持 32 位块号，单文件上限约 8MB；这是磁盘格式而非 CPU 模式。

### 1.3 发现的 32 位残留 / 64 位移植瑕疵

#### 1.3.1 内核 `cprintf` 的 `%x`/`%d` 会截断 64 位值

- 位置：`kernel/console.c:38,92`
- `printint(va_arg(ap, int), 16, 0)` 用 `int` 取参，而 `kernel/trap.c:84-92` 传入 `tf->eip`（`uint64`）、`rcr2()`（`uintp`）。
- 影响：内核高地址 `0xffffffff8010xxxx` 打印时只剩低 32 位（`%p` 正确，使用 `uintp`）。只影响诊断输出。

#### 1.3.2 用户态 `printf` 的 `%x`/`%p` 同样截断指针

- 位置：`ulib/printf.c:59-62`
- `va_arg(ap, int)` 打印 64 位指针只输出低 32 位（如 `usertests` 的 sbrk 失败信息）。

#### 1.3.3 `usertests` 中仍有 32 位假设

- 位置：`user/usertests.c:1470`、`:1542`、`:1556`
- `:1470`、`:1542` 用 `(char*)0xffffffff` 判断 `sbrk` 失败；64 位下失败返回 `(char*)-1 = 0xFFFFFFFFFFFFFFFF`，这两个检查实际失效（后续断言仍能发现错误）。
- `:1556` `validateint()` 被 `#ifndef X64` 整体编译掉（`README.64bit` 的 TODO：“fix validateint() of usertests for 64bit”）。

#### 1.3.4 64 位 TSS 的 I/O Map Base 偏移写错

- 位置：`kernel/vm64.c:92`
- `tss[16] = 0x00680000` 写入的是 TSS 偏移 64（落在 IST4 区域）；64 位 TSS 的 I/O 位图基址字段在偏移 `0x66`（102），应写 `tss[25] = 0x00680000`。
- 目前该字段为 0，用户态 `in/out` 的低端口权限位图指向 TSS 开头而非被拒绝（xv6 用户态本不使用 I/O 端口，但这是真实的安全/正确性隐患）。

#### 1.3.5 用户虚拟内存接口仍以 32 位 `uint` 传递地址/大小

- 位置：`include/defs.h:180-188`、`kernel/vm.c`
- `allocuvm`、`loaduvm`、`copyuvm`、`copyout` 的地址/长度参数是 `uint`；`freevm` 上限 `0x3fa00000`；`kernel/vm64.c` 只启用 `pdpt[0]`，用户地址空间实际约 1GB（`README.64bit` 写的“4GB - 8KB”并未实现）。
- 影响：容量上限，不影响当前 512MB 内存配置。

#### 1.3.6 用户程序也继承了 `-mcmodel=kernel`

- 位置：`Makefile:118`
- `CFLAGS_user` 复用 `XFLAGS`，用户程序反汇编可见 `mov $0x1051,%rdi` 这类 32 位绝对地址形式。
- 当前用户程序链接在 `0x0`（<2GB）所以工作正常；若将来用户程序/内存映射超过 2GB 会出错。建议用户态改用 `-mcmodel=small`。

#### 1.3.7 `sys_sbrk` 取参类型不一致

- 位置：`kernel/sysproc.c:45-56`
- 用户原型 `char* sbrk(int)`（`int`），内核却用 `arguintp` 取 64 位 `n`，靠 `growproc(n)` 的 `int` 参数截断恢复负数（如 `sbrk(-4096)`）。
- 当前可用，但依赖隐式截断，建议改为 `argint` 或明确处理符号扩展。

### 1.4 验证命令与结果摘要

```sh
make clean && make
file out/kernel.elf .fs/cat .fs/sh .fs/usertests out/mkfs out/opfs
readelf -h out/kernel.elf
readelf -h .fs/sh
nm out/kernel.elf | grep -E " (_start|entry64high|main|syscall|trap)$"
# QEMU 中运行 usertests
(sleep 6; printf 'usertests\n') | timeout 240 make qemu-nox
```

结果：

- 构建成功；所有内核/用户目标文件与用户程序均为 ELF64 x86-64。
- 内核入口 `0xffffffff801000e9`，链接地址 `0xffffffff80100000`。
- QEMU 输出 `big files ok`、`ALL TESTS PASSED`，无 panic / unexpected trap。
- `usertests` 会写入 `usertests.ran` 等文件，验证后已重新生成干净的 `fs.img`。

---

## 2. 修改文件位置清单（按 R1–R7）

### R1（P0）修复 TSS I/O Map Base 与 I/O 权限位图 — `c1a97c8`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `kernel/vm64.c` | `:92-94`（`seginit`） | `tss[16] = 0x00680000` 改为 `tss[25] = 0x00680000`，I/O Map Base 落在 TSS 偏移 `0x66`，值 0x68 超过 TSS limit 0x67 |
| `kernel/vm.c` | `:175-177`（`switchuvm`，`#ifndef X64` 段内） | 增加 `cpu->ts.iomb = (ushort) 0xFFFF;` |
| `user/usertests.c` | `:1553-1581`（`ioporttest`）、`:1769`（`main` 调用） | 新增用户态 `inb $0x80` 权限测试：被拒绝则 `ioport test ok`，被放行则标记文件 `ioport_ok` 出现并报失败 |

### R2（P1）修正内核 `cprintf` 的 64 位格式参数 — `1b3fdf6`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `kernel/console.c` | `:62-64` | 注释明确 `%d/%x` 取 `int`，`%p` 取 `uintp` |
| `kernel/trap.c` | `:75-76`（spurious interrupt）、`:84-85`（unexpected trap）、`:89-91`（用户 trap 诊断） | 64 位 `cs/eip/trapno/err/cr2` 改用 `%p` + `(uintp)`，`trapno/err` 显式 `(int)` |
| `kernel/lapic.c` | `:115-117` | `__builtin_return_address(0)` 改用 `%p` + `(uintp)` |

### R3（P1）修正用户态 `printf` 的 `%p` 与指针打印 — `f7a9414`、`2ee8ca5`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `ulib/printf.c` | `:13`、`:15-21`、`:71-74` | `digits` 提升为文件作用域；新增 `printptr(int fd, uintp x)` 固定打印 `sizeof(uintp)*2` 位；`%x` 保持 `va_arg(ap, int)`，`%p` 改用 `va_arg(ap, uintp)` |
| `ulib/printf.c` | `printint` 内（`2ee8ca5`） | 删除遮蔽文件作用域 `digits` 的局部同名数组 |
| `user/usertests.c` | `:1434`、`:1476`、`:1484`、`:1496`、`:1509` | 指针诊断信息由 `%x` 改为 `%p` 并显式 `(uintp)` 转换 |

### R4（P1）修复 `usertests` 的 `sbrk` 失败判定与 64 位 `validateint` — 与 R3 合并于 `f7a9414`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `user/usertests.c` | `:1470`、`:1542` | `(char*)0xffffffff` 改为 `(char*)-1`，使 64 位下失败判断生效 |
| `user/usertests.c` | `:1584-1601` | `validateint()` 增加 `#if X64` 分支：`chdir((char*)p)` 走 `argstr/fetchstr` 用户指针边界检查；保留 `#else` 32 位栈指针测试 |
| `user/usertests.c` | `:1614`（`validatetest` 循环） | 保持对 `validateint((int*)(uintp)p)` 的 0..1100KB 指针探测调用 |

### R5（P1）修正 `sys_sbrk` / `growproc` 的参数类型 — `401c442`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `kernel/sysproc.c` | `:46-57`（`sys_sbrk`） | `arguintp(0, &n)` 改为 `argint(0, &n)`，本地变量 `int n`，消除隐式截断 |
| `kernel/proc.c` | `:110-126`（`growproc`） | 局部 `sz` 由 `uint` 改为 `uintp`；正增长增加 `sz + (uintp)n < sz` 溢出检查，负增长使用无符号回绕 |

### R6（P2）统一用户虚拟内存接口为 64 位安全类型并修正文档 — `2d1599d`、`20d522c`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `include/memlayout.h` | `:31-39` | 新增 `USER_VA_LIMIT`（X64 为 `0x3FA00000` = 509*2MB；32 位为 `KERNBASE`） |
| `include/defs.h` | `:180-188` | `allocuvm`/`deallocuvm` 返回 `uintp`；`inituvm`、`loaduvm`、`copyuvm`、`copyout` 地址/大小参数统一 `uintp`（`loaduvm` 磁盘偏移/长度仍 `uint`） |
| `kernel/vm.c` | `:189`（`inituvm`）、`:204`（`loaduvm`）、`:220`（`readi` 显式 `(uint)` 转换）、`:230-242`（`allocuvm` 64 位 `newsz > USER_VA_LIMIT` 返回 0）、`:264`（`deallocuvm` 返回 `uintp`）、`:297`（`freevm` 使用 `USER_VA_LIMIT`）、`:323`（`copyuvm`）、`:371`（`copyout` 去掉 `(uint)PGROUNDDOWN`） | 消除 32 位截断；超限返回 0 而非 `panic("remap")` |
| `kernel/exec.c` | `:47`（`vaddr + memsz` 溢出检查）、`:51-57`（`ph.off > 0xffffffffULL` 拒绝 + 显式 `(uint)ph.off`） | 防止 ELF 段地址/偏移溢出和截断 |
| `README.64bit` | `:96-103` | 修正用户地址空间描述为实际约 1018 MiB（`USER_VA_LIMIT = 0x3FA00000`），完整 4GB 支持列为后续工作 |

### R7（P2）用户态改用 `-mcmodel=small` — `4fe2e8f`

| 文件 | 位置 | 修改内容 |
|---|---|---|
| `Makefile` | `:11`、`:15` | X64 分支新增 `UFLAGS = -mcmodel=small`；32 位分支 `UFLAGS =`（不传该选项） |
| `Makefile` | `:120-122` | `CFLAGS_user = $(filter-out -O1 -O2 -mcmodel=kernel,$(CFLAGS)) $(UFLAGS) -Os`，内核仍经 `XFLAGS` 保持 `-mcmodel=kernel` |

---

## 3. 全量修改文件汇总

| # | 文件 | 对应项 | 提交 |
|---|---|---|---|
| 1 | `Makefile` | R7 | `4fe2e8f` |
| 2 | `README.64bit` | R6 文档 | `20d522c` |
| 3 | `include/defs.h` | R6 | `2d1599d` |
| 4 | `include/memlayout.h` | R6 | `2d1599d` |
| 5 | `kernel/console.c` | R2 | `1b3fdf6` |
| 6 | `kernel/exec.c` | R6 | `2d1599d` |
| 7 | `kernel/lapic.c` | R2 | `1b3fdf6` |
| 8 | `kernel/proc.c` | R5 | `401c442` |
| 9 | `kernel/sysproc.c` | R5 | `401c442` |
| 10 | `kernel/trap.c` | R2 | `1b3fdf6` |
| 11 | `kernel/vm.c` | R1、R6 | `c1a97c8`、`2d1599d` |
| 12 | `kernel/vm64.c` | R1 | `c1a97c8` |
| 13 | `ulib/printf.c` | R3 | `f7a9414`、`2ee8ca5` |
| 14 | `user/usertests.c` | R1、R3、R4 | `c1a97c8`、`f7a9414` |

未修改磁盘格式相关文件：`include/fs.h`（dinode 布局、间接块格式、superblock 字段、`NDIRECT`/`MAXFILE`/`FSSIZE` 均未改动）。

---

## 4. 说明与遗留事项

1. **R3 与 R4 合并提交**：`f7a9414` 同时包含 R3（`ulib/printf.c` 与 `usertests.c` 的 `%p`）和 R4（`usertests.c` 两处 `(char*)-1` 与 `validateint` 64 位分支），属提交时序偏差，不影响功能与验收；如需严格拆分历史可后续 rebase。
2. **R7 验收口径更正**：`readelf -r .uobj/*.o | grep R_X86_64_32S` 在 GCC 11 `-fno-pie` 下不可达成（静态数组取址仍生成 32S）；残留 32S 全部指向用户程序低地址静态数据，链接基址 `0x0` 下无害。已采纳更正的判据。
3. **32 位构建**：仅保证可编译（`make X64=` 通过、无警告），真实 32 位硬件回归不在本轮范围。
