# Kernel configuration

The host bootstrap builds the DVD kernel with the options in
`Kernel/KCfg.inc`. The reference collects its configuration through
`KCfgNew` in `Kernel/Kernel.PRJ`, then emits the resulting values and code
into the kernel during compilation. NASM supplies the initial settings.
You can also run the original prompts on the DVD and save a configured
copy of the native kernel.

## Configure a kernel in the guest

At the DVD's HolyC prompt, load the configuration module and its
declarations. The module runs the prompts from `Kernel/KCfg.UCPP`
and calls `Mount2` to write the drive setup into a document.

```c
Load("::/Kernel/KCfg.BIN");
ExeFile2("::/Kernel/KCfg.HH");
```

To use Terry A. Davis's original prompts, start a fresh task and run
`ExeFile2("::/Kernel/KCfg.HC.Z");` in place of those two commands.
Both versions return the 56-byte `CKCfg` record that the native kernel
packer reads. Continue with these commands in the same task.

```c
Load("::/Compiler/Native/NativeKernelImage.BIN");
extern I64 NativeKernelConfigFile(U8 *src,U8 *dst,CKCfg *c,CHeapCtrl *heap);
CKCfg *cfg=KCfgNew;
```

For a DVD, choose T as the boot drive. Add B, leave the RAM address
blank and enter `Scale2Mem(2048,0x40000)` for its block count. Add T,
acknowledge the drive report and leave the port blank to detect the boot
DVD. Press Enter to finish adding drives. Accept the default cache size,
then enter option names one at a time. Press Enter again to finish.

Turning a setting off can still bring up a value prompt. In
`Kernel/KCfg.HC`, the chained assignment in `KCfgOptions` stores a
single option byte, then reads eight bytes for `state`. A neighboring
option or initialization value can keep that test true. The option
itself stays off. `KCfgState` in `Kernel/KCfg.asm` preserves this
behavior.

```c
NativeKernelConfigFile("::/0000Boot/0000Kernel.BIN.C","B:/Configured.BIN.C",cfg,Fs->data_heap);
KCfgDel(cfg);
```

Zero means the packer wrote the file. Drive B lives in RAM. To keep the
kernel, copy it to writable storage before restarting. When making a DVD
with `RedSeaISO`, put the new file at `0000Boot/0000Kernel.BIN.C` in the
source tree and pass that file as the boot image. Make sure the selected
home directory exists in that tree.

The packer also accepts a linked kernel ELF. It applies the same settings
after converting the ELF to a boot image. Status 10 means the image or
configuration cannot be used. An unsupported configuration leaves the
destination untouched.

### Account and staff DVD settings

Terry A. Davis's `Demo/AcctExample/TOS/TOSCfg.HC` defines two useful
examples. With the default machine number, `TOS_CFG` accepts the current
drive, adds B and lets `MountIDEAuto` find the boot drive. Enter
`Scale2Mem(2048,0x100000,4*1024*1024*1024)` for B's block count.
`TOS_DVD_CFG` requests a fixed `0x20000` blocks and adds T with automatic
port detection. Both profiles enable StaffMode, start IDE drive lettering
at C and T, and use the default cache settings.

`make test-native-kernel-image` feeds both strings from the original file
to `KCfgNew` and boots the resulting DVDs. On the test PC, the same
`Account.ISO.C` reports B's last block as `0x40000` at 512 MiB and
`0x80000` at 1024 MiB. `Staff.ISO.C` reports `0x20000` at 512 MiB.
These values include the allocator's rounding. The test uses T as the
current drive and leaves the hard disk installation scripts alone.

In VMware, attach the account DVD to [primary master](VMware.md#choose-the-ide-port).
The guest keeps the IDE order from `Kernel/BlkDev/DskATAId.HC`. If the
configured boot drive fails to mount, `KMain` stops before setting
`RLF_BLKDEV` or starting the other processors. The native serial console
prints `Could not mount the configured boot drive`.

## Trace heap allocations

Build the kernel, compiler and Adam together with `make HEAP_DEBUG=1 all`.
The DVD is `build/heap-debug/unholyos.iso`. A plain `make all` still
builds `build/unholyos.iso` with the 16-byte headers from the original
DVD. Boot the matching DVD after switching builds. The layouts differ,
so changing the value of `sys_heap_dbg` in a running guest cannot switch
the allocator.

The debug build follows `Doc/HeapDbg.DD` and the first branch of
`_CFG_HEAP_DBG` in `Kernel/KernelA.HH`. Only the editable copy of that
header changes on the DVD. The archive under `Doc/Source` keeps the
original text. From HolyC, inspect `Fs->data_heap->next_um` and follow
`next` to the list head at
`(&Fs->data_heap->next_um)(U8 *)-offset(CMemUsed.next)`. The last item
links back to the head. A live record includes the heap, two caller
addresses, the links and the allocation size. A free record keeps the
freeing addresses until reuse.

Run the allocator, boot and memory report checks with

```sh
make HEAP_DEBUG=1 test-adam-heap test-boot test-memory-report test-boot-startup-512
```

The archived `RuntimeProbe.BIN` and `DocProbe.BIN` include three totals
calculated with 16-byte headers. The startup test still runs both
binaries unchanged. It expects masks `FF` and `7F` on the default kernel
and `FE` and `7C` on the debug kernel. `HeapLayoutProbe.HC` repeats those
three cases with the active sizes. Its JIT and AOT runs must both return
all three bits on each kernel, including the reboot from the guest-built DVD.

To compare with the original DVD in VMware, set
`TEMPLEOS_REFERENCE_ISO` to that image and choose a new output directory.

```sh
make HEAP_DEBUG=1 vmware-heap VMWARE_CPUS=4 VMWARE_MEMORY=3072 VMWARE_DIR=VMs/Heap
```

Start `TempleOS-Heap/Boot.vmx` and `UnholyOS-Heap/Boot.vmx` under
`VMs/Heap`. After both serial logs show `End heap checks`, run

```sh
make HEAP_DEBUG=1 test-vmware-heap VMWARE_CPUS=4 VMWARE_DIR=VMs/Heap
```

Both guests run the same HolyC probes. The stock DVD uses its normal
headers. Each worker checks 1,024 allocations and frees on the shared
heap. The test reports any difference between the retained bytes and
`used_u8s` before and after freeing the last blocks. TempleOS can lose
updates when multiple processors free blocks together. The test requires
zero drift on one CPU and on every UnholyOS run.

## Host build options

| Setting | DVD default | Consumer |
| --- | --- | --- |
| `KCFG_MEM_INIT` | `-1` | Fill newly admitted free physical memory. |
| `KCFG_HEAP_INIT` | `-1` | Fill the usable bytes of each MAlloc allocation. |
| `KCFG_VAR_INIT` | `-1` | Fill otherwise uninitialized HolyC global variable storage. |
| `KCFG_STAFF_MODE` | `0` | Log six caller locations on task exit when set to 1. |
| `KCFG_NO_MP` | `0` | Boot with only CPU 0 when set to 1. |
| `KCFG_TEXT_MODE` | `0` | Skip the BIOS graphics mode call and start Adam in 80×25 VGA text mode when set to 1. |
| `KCFG_BOOT_DRV_LET` | `'T'` | Mount the boot DVD at the chosen letter (T through Z). |
| `KCFG_DONT_PROBE` | `0` | Select the boot DVD by entering its command port and unit when set to 1. |
| `KCFG_BOOT_DVD_BASE0` | `0` | Set the DVD command port. Zero selects automatic or manual lookup. |
| `KCFG_BOOT_DVD_BASE1` | `0` | Set the control port for a DVD with a configured command port. |
| `KCFG_BOOT_DVD_UNIT` | `0` | Select master (0) or slave (1) for a DVD with a configured command port. |
| `KCFG_HOME_DIR` | `"::/Home"` | Set the account directory for path resolution and new tasks. |
| `KCFG_FIRST_HD_DRV_LET` | `'C'` | First drive letter for ATA partitions (C through L). |
| `KCFG_FIRST_DVD_DRV_LET` | `'T'` | First drive letter for automatically mounted ATAPI drives (T through Z). |
| `KCFG_MOUNT_IDE_AUTO` | `0` | Mount legacy IDE drives before registering the explicit boot DVD. |
| `KCFG_MOUNT_PRIMARY_HD` | `0` | With IDE auto-mount off, set this to `1` to mount the primary IDE disk. The instrumented storage fixtures use `1`. |
| `KCFG_CACHE_MIN` | `0x80000` | Minimum disk cache request in bytes. |
| `KCFG_CACHE_MAX` | `0x8000000` | Maximum disk cache request in bytes. |
| `KCFG_CACHE_LIMIT` | `0x80000000` | Pool size at which the cache reaches its maximum. |

The standard DVD sets up B and T, as specified by `STD_DISTRO_DVD_CFG`
in `Kernel/KernelA.HH`. Attaching a disk leaves C unmounted. To make
its partitions available on a PC with a primary IDE master, run
`ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);` in the terminal. The VM installer
finds the disk with `ATARep` and `ATAIDDrvs` before partitioning it.

`KCFG_MEM_INIT`, `KCFG_HEAP_INIT` and `KCFG_VAR_INIT` accept -1 to
disable filling or a byte from 0 through 255. The compiler can also change
the variable initialization flag and value at runtime. CAlloc still
zeros the requested bytes after MAlloc, as in the reference.

Use an absolute account directory with a drive prefix: `::/Home` resolves
to the configured boot drive, and `D:/Account` selects an explicit drive.
The selected drive and directory must be available when tasks use them.
Set both cache bounds to the same value to request a fixed cache size.
The cache allocator still determines its actual size and can decline
requests below its minimum.

The DVD answers two separate size prompts. In `Misc/DoDistro.HC`,
`STD_DISTRO_DVD_CFG` selects T as the boot drive and asks for B with
an empty RAM address. `Adam/ABlkDev/Mount.HC::Mount2` reads
`Scale2Mem(2048,0x40000)` as a count of 512-byte blocks for B. The
script then selects the boot DVD and leaves the disk cache prompt
blank. `Kernel/KCfg.HC::KCfgNew` supplies the default byte count
`Scale2Mem(0x80000,0x8000000)` for `DskCacheInit`. Changing the
cache bounds leaves the RAM drive request alone. Installed disks
use the fixed `0x20000` blocks from `Misc/OSInstall.HC::VMInstallDrv`.

Edit `Kernel/KCfg.inc` and rebuild to change the configuration. NASM
defines in `KCFG_NASMFLAGS` can also override the settings; use a fresh
`BUILD` directory when changing command-line defines so all affected
objects are rebuilt.

Run `make test-kernel-cfg` for a host check of the assembled configuration
data, the memory scaling calculation, drive prefix handling and mutable
initialization flags.

The focused boot test uses a separate ISO with a small HolyC fixture.
It tests the actual boot drive, home aliases and idle task directory,
disk cache allocation, small and large heap fills, CAlloc, sampled free
memory and compiled HolyC globals. The host checks the expected
configuration against the serial report. For the text configuration it
also checks window bounds and border glyphs in VGA text memory and
evaluates a HolyC expression in the terminal.
Run the following profiles in separate build directories:

```sh
make BUILD=build/cfg-default test-kernel-cfg-boot
make BUILD=build/cfg-alt CXX=clang++-20 HOSTCXX=clang++-20 \
    KCFG_NASMFLAGS='-DKCFG_MEM_INIT=107 -DKCFG_HEAP_INIT=165 -DKCFG_VAR_INIT=60 -DKCFG_BOOT_DRV_LET=85 -DKCFG_FIRST_HD_DRV_LET=68 -DKCFG_HOME_DIR=58,58,47,65,99,99,111,117,110,116 -DKCFG_CACHE_MIN=32768 -DKCFG_CACHE_MAX=32768' \
    KCFG_TEST_PROFILE=alt test-kernel-cfg-boot
make BUILD=build/cfg-alt CXX=clang++-20 HOSTCXX=clang++-20 \
    KCFG_NASMFLAGS='-DKCFG_MEM_INIT=107 -DKCFG_HEAP_INIT=165 -DKCFG_VAR_INIT=60 -DKCFG_BOOT_DRV_LET=85 -DKCFG_FIRST_HD_DRV_LET=68 -DKCFG_HOME_DIR=58,58,47,65,99,99,111,117,110,116 -DKCFG_CACHE_MIN=32768 -DKCFG_CACHE_MAX=32768' \
    KCFG_TEST_PROFILE=alt KCFG_TEST_MEMORY=3072 test-kernel-cfg-boot
make BUILD=build/cfg-text CXX=clang++-20 HOSTCXX=clang++-20 \
    KCFG_NASMFLAGS='-DKCFG_TEXT_MODE=1 -DKCFG_MEM_INIT=0 -DKCFG_HEAP_INIT=0 -DKCFG_VAR_INIT=0 -DKCFG_BOOT_DRV_LET=86 -DKCFG_FIRST_HD_DRV_LET=68 -DKCFG_MOUNT_PRIMARY_HD=0 -DKCFG_CACHE_MIN=0 -DKCFG_CACHE_MAX=0' \
    KCFG_TEST_PROFILE=text test-kernel-cfg-boot
```

The alternate profile encodes `::/Account` as a sequence of NASM byte
values to avoid shell quoting of a string definition. It mounts the DVD
as U: and the primary disk as D:. The text profile selects V: and
disables primary disk discovery and the disk cache.

`make test-kernel-cfg-ide` boots the IDE auto-mount profile with U: as
both the first automatic DVD letter and the explicit boot letter.
The FAT32 disk appears at D:. The boot DVD's explicit mapping has
control port zero and shares the controller lock with the automatically
registered device. The test checks that the automatic count remains two
and that the kernel saves the explicit DVD's ports as the installer ports.

With a configured command port, the kernel registers the DVD at the
first available letter from `KCFG_BOOT_DRV_LET`, as the reference
`Mount2` does for a supplied port. If the IDE scan already assigned
the boot letter, startup opens that automatic mapping.
`make test-kernel-cfg-explicit-ide` checks U: from the scan and the
configured port entry at V:.

The same alternate build can be tested with `KCFG_TEST_MEMORY=4608`.
On QEMU 8.2.2 with machine pc, CPU qemu64 and a snapshot of the primary
IDE FAT disk, the GCC default profile passed at 512 MiB and the
Clang 20 alternate profile passed at 512, 3072 and 4608 MiB. The
4608 MiB run used data allocations above 4 GiB. The Clang 20 text profile
passed at 512 MiB. Each run reported the complete eight-bit guest check
mask (0xFF).

Run `make test-text-desktop` to exercise the text-mode distribution DVD.
The test maximizes a terminal, checks its 80×25 geometry and CP437 border
in VGA memory, and evaluates `6*7` at the HolyC prompt. It saves raw VGA
cells and a screenshot in `build/text-desktop/`.

The reference command accepts a TempleOS DVD built with
`CFG_TEXT_MODE` enabled. The pinned comparison can also use a separate
copy of the final TempleOS DVD with the two bytes `CD 10` at image offset
`0xE0DE` replaced by `90 90`. These bytes are the BIOS graphics mode call
that `Kernel/KStart16.HC::CORE0_16BIT_INIT` omits for `CFG_TEXT_MODE`.
Keep the original DVD and source checkout intact.

```sh
build/Linux/TestBoot --text-desktop-reference qemu-system-x86_64 \
    /path/to/TOS_TextMode.ISO build/text-desktop-reference
```

`KCFG_NO_MP=1` implements the `NoMP` option in `Kernel/KCfg.HC`.
As in `Kernel/KMain.HC`, `Core0Init` initializes the bootstrap CPU's
local APIC before the interrupt table. `NoMP` skips the later secondary
CPU startup and leaves `RLf_MP` and the AP startup lock clear. With
`NoMP` disabled, the startup code sets `RLf_MP` even on a one-CPU VM. In that case `MPInt`
raises `MultCore` for an out-of-range CPU. With `NoMP` enabled, the same
request returns.

`make test-kernel-mp` boots the regular kernel with one and four vCPUs
and the NoMP kernel with four vCPUs. It checks the guest CPU count and
run level, CPU 0's TSS, the AP startup lock and the result of calling
`MPInt` outside the active CPU range.

The same test supports the stock TempleOS DVD for `one-cpu` and `smp`
and a TempleOS DVD built with `NoMP` for `no-mp`. For the pinned stock
DVD, a separate reference copy can replace the `6A 00` at image offset
`0x3640F` with `EB 1C`. This jumps past the boot message, `Core0StartMP`
and the instruction that sets `RLf_MP` in `Kernel/KMain.HC`. Keep the
original DVD intact.

```sh
build/Linux/TestBoot --kernel-mp-reference qemu-system-x86_64 \
    /path/to/TOS_NoMP.ISO no-mp build/kernel-no-mp-reference
```

`KCFG_STAFF_MODE=1` sets the boot byte corresponding to `CFG_STAFF_MODE`
in `Kernel/KCfg.HC` and `SYS_STAFF_MODE_FLAG` in `Kernel/KStart32.HC`.
HolyC can also change the `U8 sys_staff_mode_flag` at runtime.

`Kernel/KTask.HC::Exit` writes a six-field `%p` trace through `AdamLog`
before ending the task. The assembly entry calls `Caller` eight times
from the exit frame and passes the results to the HolyC entry for
`AdamLog`. The HolyC entry for `Exit` preserves the
focused debugger path. The native and HolyC exits and the task return
trampoline share the same logging path. The formatter resolves callers
inside the native exit body to `&Exit`. Native code addresses and
offsets reflect the UnholyOS call adapter and linker layout. As in
`Exit`, the logger passes eight caller addresses to a format with six
fields. When a task returns, the second field reads the word at the
stack limit. Its value depends on the allocation.

Run `make test-staff-mode` to check the default flag, explicit `Exit`,
task return and disabling logging again. The test reads Adam's DolDoc
log and compares the second field with the word the worker saved
just before returning. `StaffFrames.HC` checks both paths with single-user
mode on and off. It checks the allocation and release of the message and
the job that delivers it to Adam. On the distribution DVD,
`--staff-mode-boot` declines installation and the tour before checking
the configured boot flag.

```sh
build/Linux/TestBoot --staff-mode-reference qemu-system-x86_64 \
    /path/to/TOS_Distro.ISO build/staff-mode-reference
make BUILD=build/staff-dvd KCFG_NASMFLAGS=-DKCFG_STAFF_MODE=1 all
build/Linux/TestBoot --staff-mode-boot qemu-system-x86_64 \
    build/staff-dvd/unholyos.iso build/staff-mode-enabled
```

### Manual CD/DVD port entry

`KCFG_DONT_PROBE=1` activates the manual branch of
`Kernel/BlkDev/DskAddDev.HC::GetBaseUnit` when the boot DVD has no configured
command port. An initial search that finds no boot disc also opens the
prompt. Enter a hexadecimal command port and press Enter, then press
`0` for master or `1` for slave. The control port stays zero. An empty
or zero port cancels the selection. The selected unit must contain the
disc that booted the kernel.

The separate `MountIDEAuto` setting runs before DVD selection. As in
`Adam/ABlkDev/Mount.HC::Mount2`, a configured DVD command port bypasses
the prompt.

Run `make test-dont-probe test-boot-case-q35 test-kernel-cfg-explicit-ide`.
The tests check the VGA prompts and keyboard input, both units of the
secondary IDE controller, a wrong unit, cancellation after an automatic
search on Q35, and an explicit port with `DontProbe` enabled.

```sh
make BUILD=build/manual-dvd KCFG_NASMFLAGS=-DKCFG_DONT_PROBE=1 all
qemu-system-x86_64 -machine pc,accel=tcg -cpu qemu64 -m 512 -smp 1 \
    -boot d -cdrom build/manual-dvd/unholyos.iso
```

On the pinned TempleOS DVD, the manual branch displays the port prompt
and faults in `FifoU8Rem` before accepting a key. The comparison used a
separate DVD copy with the `GetBaseUnit` probe immediate at image offset
`0x2C400` changed from `01` to `00`. It ran in QEMU 8.2.2 with
`-machine pc,accel=tcg -cpu qemu64 -m 512 -smp 1 -boot d -cdrom dont-probe.iso`.
`Kernel/KMain.HC` calls `BlkDevsInitAll` before `KbdMsInit`.
UnholyOS initializes the input queues and keyboard when the prompt
opens so that input works during boot.

`Kernel/BlkDev/DskATAId.HC::BootDVDProbeAll` prints the PCI device and
probed ports. `BootDVDProbe` reports ATAPI startup and the result of each
attempt until it finds the kernel's compile timestamp. The host bootstrap
sets `SYS_COMPILE_TIME` in `Kernel/KStart16.asm` at link time from the
UTC clock. Set `SOURCE_DATE_EPOCH` on a fresh build to use a fixed POSIX
second. Images that share a timestamp and sector offset can match the
same search.

The PC master, PC slave and Q35 boot cases check the ordered probe lines
observed on the unmodified TempleOS DVD in QEMU 8.2.2. A debugger run
changed the running kernel's timestamp by one tick in each guest. Both
read the boot sector twice, reported `Read Read Nope` and rejected it.
In a second QEMU check, two UnholyOS DVDs had timestamps one second apart.
With the BIOS booting the newer disc from the IDE slave, the kernel
rejected the older master and mounted the slave.

## Compatibility limits

The native BIOS path reads up to 26 `Mount2` entries in order after
optional IDE auto-mount. It accepts RAM drives, ATA partitions,
ATAPI drives and ISO read and write requests. Add at least one drive. Select the
boot drive explicitly or let `MountIDEAuto` assign it within the configured
IDE letter ranges. Boot still requires a mounted drive at that letter.
The kernel has 26 block device slots in total, including devices found
by the IDE scan. Older images (`CFG1` through `CFG4`) can store eight
explicit entries.

At the IDE prompts, enter a device number from the report or a port
with a hexadecimal prefix. For example, after skipping the report,
`0x1F7-ATAR0_CMD` and `0x3F6-ATAR1_CTRL` select the primary ATA ports
`0x1F0` and `0x3F4`. The secondary ATAPI command port can be written
as `0x177-ATAR0_STAT`. Leave the DVD port blank to request detection.
An explicit expression that evaluates to zero is invalid there.

The packer checks the final integer value of each port. The command
base must be between 1 and `0xFFF8` so the status register fits. The
ATA control base must be between 1 and `0xFFFD`. ATAPI allows the
full 16-bit control field and normally uses zero. The prompts still
check the leading number for a device selection before saving the
expression. Only size expressions can use `Scale2Mem` and `BIOSTotalMem`.

Block counts, RAM addresses and cache sizes accept decimal, binary
and hexadecimal integers, parentheses, arithmetic, shifts, bitwise
operations, comparisons and unary `+`, `-`, `!` and `~`. For example, `0b1<<26`
selects an address at 64 MiB. `DVD_BLK_SIZE/BLK_SIZE` gives four
512-byte blocks. Block counts and cache sizes also accept
`Scale2Mem(min,max[,limit])`. As in `Compiler/CInit.HC`, shifts bind more
tightly than multiplication and bitwise operators bind more tightly than
addition. Sizes must fit a nonnegative signed 32-bit value. RAM drives
need a positive block count at both ends of the range. Home paths must
fit in 144 bytes including the terminator.

Use HolyC's postfix casts on integer values. The parser accepts `I8`,
`U8`, `I16`, `U16`, `I32`, `U32`, `I64`, `U64`, their internal names
ending in `i`, and `Bool`. For a scalar expression the cast changes the
class used by the next operator and preserves the value's bits. For
example, `0x1FE(U8)` gives 510. `0x100(Bool)` gives 256 and
`ToBool(0x100)` gives 1. `ToI64` selects signed interpretation of an
integer value. These rules follow `Compiler/PrsExp.HC` and
`Compiler/OptPass012.HC`.

The distinction between a constant and a boot-time value matters.
HolyC folds `(-3)/2` to -1. It compiles `Scale2Mem(-3,-3)/2` to an
arithmetic right shift, which produces -2. Adjacent constant shifts
in the same direction share one x86 count. For variable shifts, division
and remainder, `Compiler/BackA.HC` uses the result class selected by
`OptFixupBinaryOp1` in `Compiler/OptLib.HC`. The packer records these
choices in the existing boot operations. A BIOS kernel that understands
`KEX1` can read the resulting image.

The boot path evaluates `Scale2Mem` against the target machine's memory
pool. For example, `Scale2Mem(4096,2048,)` starts at 4096 and decreases
to 2048 at the default 2 GiB limit. A zero or negative limit always
selects the second argument, so the packer stores that size as a fixed
value. Positive limits fit in 32 bits on `CFG1` and in a signed 64-bit
field on `CFG2` through `CFG5`.

Use `CeilU64(bytes,BLK_SIZE)/BLK_SIZE` to count blocks including the
last partial block. Replace `bytes` with an integer expression. The
packer accepts the I64 and U64 forms of `Ceil`, `Floor`, `Clamp`, `Min`,
`Max` and `Sqr`, plus `AbsI64`, `SignI64` and `RoundI64`.

Current BIOS kernels can use the boot machine's memory in a larger
expression. For a cache rounded up to a sector boundary, enter
`CeilU64(Scale2Mem(4096,65536)+1,BLK_SIZE)`. For a RAM drive that
doubles above 768 MiB, enter `0x10000<<(BIOSTotalMem>0x30000000)`.
`BIOSTotalMem` uses the larger of the E801 and E820 memory totals.
`Scale2Mem` uses the size of the data pool, or the code pool when there
is no separate data pool. You can nest these calls.

A fixed size or a single `Scale2Mem` with constant arguments fits in the
original fields. Longer integer calculations require the `KEX1` marker
before `HDV1` in `Kernel/KStart16.asm`. The integer evaluator rejects
division by zero. The boot kernel checks for negative results, values
above `I32_MAX` and zero-length drives before allocating the cache or
mounting a drive. A zero cache size disables caching.

For floating-point calculations, use the guest packer and a BIOS kernel
with `KHC1` before `KEX1`. For example, `ToI64(Sqr(ToF64(Scale2Mem(256,256))))`
gives 65,536 blocks. `ToI64(Ceil(Sqrt(16384.0)*1.28e2-0.25))` gives
16,384 cache bytes. The packer calls the HolyC compiler. Its output
runs during boot, so calls to `BIOSTotalMem` and `Scale2Mem` see the
target machine. Use `Pow10` for the cache calculation. As in
`Kernel/KMain.HC::SysGlblsInit`, the kernel fills the `Pow10I64` table
after it starts the cache.

These functions share the path buffer with integer calculations and
image names. The packer rejects a configuration that exceeds the space
or requires a calculation an older kernel cannot read.

`Bsf` and `Bsr` find the lowest and highest set bit. Both return -1
for zero. For example, `Bsf(BLK_SIZE)` gives 9 and
`Bsf(FAT32_ENTRIES_PER_BLK)` gives 4. `BCnt` counts the set bits in
all 64 bits of its argument. `EndianU16`, `EndianU32` and `EndianI64`
reverse the bytes in the low 16, 32 or 64 bits.

Comparisons can share an operand. In `9>=BLK_SIZE_BITS>1`, both
comparisons use the value of `BLK_SIZE_BITS`. The logical operators bind
in the order `&&`, `^^`, then `||`. These expressions produce values.
Both operands are evaluated, so `0&&1/0` and `2<1<1/0` are invalid.
An integer literal with bit 63 set is unsigned. For example,
`U64_MAX>>63` gives 1, while `I64_MIN>>63` gives -1.

Character constants hold up to eight bytes, low byte first. For
example, `'AB'` gives `0x4241` and `1<<('Z'-'A'+1)` selects 64 MiB.
The packer reads HolyC escapes, doubled dollar signs and nested block
comments. A line comment needs a newline because the kernel appends
the rest of the statement after the expression.

Use `sizeof(CRedSeaBoot)` for one 512-byte sector or `sizeof(U8 *)`
for an eight-byte pointer. The packer knows the HolyC integer types,
`Bool`, `F64` and the following records from `Kernel/KernelA.HH`.

* `CGDTEntry`, `CGDT`, `CSysLimitBase` and `CMemE820`
* `CBinFile`, `CPatchTableAbsAddr`, `CKernel`, `CAP16BitInit` and `CATARep`
* `CMBRPrt`, `CMasterBoot` and `CRedSeaBoot`
* `CFAT32Boot`, `CFAT32FileInfoSect`, `CFAT32DirEntry` and `CFAT32DirEntryLong`
* `CDirEntry`, `CFile`, `CDate`, `CBlkDev` and `CDrv`

Use `offset(CFile.de.size)` or `CFile.de.size` for the byte position of
the file size. Both give 104. The expression `sizeof(CFile.de.size)`
gives 8. Array sizes include every element, so `sizeof(CMasterBoot.p)`
gives 64 for the four partition records.

`sizeof(CKernel.mem_E820)` gives 960 bytes for all 48 BIOS entries.
`CKernel.mem_E820.type` gives the offset of the first entry's type
byte from the start of the kernel. `CKernel.start` and
`CKernel.boot_base` both give 60.

`CDIR_FILENAME_LEN` includes the terminating zero. `CDIR_SIZE` gives
the 64 bytes stored on disk. Its definition in `Kernel/KernelA.HH`
subtracts `offset(CDirEntry.start)` from `sizeof(CDirEntry)`. The
zero-byte `start` member shares the offset of `attr`.

When you pack a kernel inside the guest, you can also use the classes,
globals and functions visible to the task running the packer. For example,
define these before you build the image.

```holyc
class CCachePage
{
  U8 pad[7];
  U32 words[2][3];
};
CCachePage pages[32];
#define CACHE_BYTES (sizeof(pages)*BLK_SIZE)
```

At the cache prompt, `CACHE_BYTES` gives 507,904 bytes. The 32 pages
take 992 bytes. Each page has a seven-byte prefix and six four-byte words.
`sizeof(pages.words)` gives 24 and `offset(pages.words)` gives 7.
`CCachePage.words` also gives 7. Use the explicit `offset` form with a
global since `pages.words` would read the field. The guest resolves these
sizes and offsets when you build the image. The new kernel does not
need your class declarations.

The packer recognizes these case-sensitive names from `KernelA.HH`.

* Disk expressions can use `BLK_SIZE`, `BLK_SIZE_BITS`, `DVD_BLK_SIZE`,
  `INVALID_CLUS`, `FAT32_ENTRIES_PER_BLK`, `FAT32_ENTRIES_BITS`,
  `BLKDEVS_NUM` and `DRVS_NUM`. The ATA command, status and register
  names from `KernelA.HH` begin with `ATA_`, `ATAS_`, `ATAR0_` or `ATAR1_`.
* Boot expressions can use `BOOT_RAM_BASE`, `BOOT_RAM_LIMIT`,
  `BOOT_STK_SIZE`, `MP_PROCESSORS_NUM`, `MEM_E820_ENTRIES_NUM`,
  `AOT_BIN_BLK_BITS` and `AOT_BIN_BLK_SIZE`.
* Memory sizes include `MEM_PAG_SIZE`, `MEM_PAG_BITS`,
  `MEM_HEAP_HASH_SIZE`, `MEM_FREE_PAG_HASH_SIZE`, `MEM_EXTRA_HASH2_PAGS`,
  `MEM_MIN_MEG` and the Adam, Seth, interrupt and default stack sizes.

All expressions can also use `STR_LEN`, `TRUE`, `FALSE`, `ON`, `OFF`,
`NULL` and the signed and unsigned integer limits. The guest expands
`#define` names in the cache, device size, RAM address and port expressions.
Use parentheses around a sum if you want to multiply the whole sum.
With `#define COUNT 2+3`, the expression `4*COUNT` gives 11. A definition
can refer to other names, including `Scale2Mem` and `BIOSTotalMem`,
which still run at boot. The packer accepts 24 nested definitions and
4,096 expansions per expression. A recursive definition fails the build.

At the RAM disk address prompt, press Enter to let Adam allocate the
drive. Since `CFG3`, you can also enter a fixed byte address. The next prompt
still takes a count of 512-byte blocks. `Adam/ABlkDev/Mount.HC::Mount2`
writes these values to `RAM_dsk` and `max_blk`. A fixed drive keeps the
requested block count. A drive allocated by Adam uses the usable size of
the allocation, including any extra blocks from page rounding.

Choose a fixed address only if you know the region is free. As in
`Kernel/BlkDev/DskBlkDev.HC::BlkDevInit`, a fixed drive borrows memory
without reserving it in the allocator. Formatting it can overwrite other
data, and later allocations can overwrite the drive. Outside an embedded
debug distribution, the native BIOS path requires the whole extent to fit
in usable memory from the initial heap base up. When E820 is unavailable it uses the
contiguous memory size. The fixed address occupies the partition field
of a RAM device from `CFG3` on. The packer rejects nonzero addresses for
`CFG1` and `CFG2`, whose kernels ignore that field on RAM drives.

A or B can be the boot drive. The drive must already contain a RedSea
volume with the compiler, startup files and account directory when the
kernel mounts it. Use the address of the entire image, including the
88 blocks before the RedSea boot sector. Enter the size in 512-byte
blocks. The same layout works with a RedSea DVD image in memory.

An allocated RAM drive can survive `BootRAM` if the allocator returns
the same region and the contents survive startup. A new or invalid
volume gets formatted. It will lack the files required to start Adam.

To mount a RedSea image at boot, add its backing drive first, then
choose M through P and enter the image filename. For example, add T
before mounting `T:/Probe.ISO.C` on M. `Mount2` resolves the path on the
configuration machine. In `CFG5`, names and boot calculations share
2,048 bytes. Versions `CFG2` through `CFG4` have 288 bytes. Each name
can take up to 144 bytes including its terminator. Use plain absolute
paths without embedded quotes or escapes.

In `Kernel/KMain.HC`, `DskChg(':')` refreshes the boot drive after
`BlkDevsInitAll`. The native kernel pins a DVD while an image on it is
mounted. In that case it selects the already initialized drive with
`Drv(':')` so a second probe cannot invalidate the mounted image.

A second ATAPI letter on the same unit can still read the disc. In
`Kernel/BlkDev/DskDrv.HC`, `Drv` calls `DskChg` to initialize that letter
on its first use. The native driver reads the volume without resetting
the hardware. It still rejects a media change on an initialized drive
while an image depends on it. `make test-optical-image` checks both cases.

`make test-native-kernel-image` builds a DVD with T, U and V on the
secondary master, four read-only images on M through P and two RAM
drives. In VMware, boot a copy of
`build/native-kernel-image/Configured.ISO.C` with a single IDE DVD at
1:0. Once the prompt opens at `T:/Account>`, run
`build/Linux/TestVMwareMP --boot-devices 1 path/to/guest.vmem` to check
the nine device records and the `NoMP` setting.

### Write a mount document in HolyC

On a BIOS kernel with the `KMD1` marker, you can put a loop or a
conditional in `CKCfg.add_dev`. The guest packer compiles the document
as a function with two locals. `bd` is a `CBlkDev *` and `i` starts at
`DRVS_NUM`. Drive discovery runs first if you selected `MountIDEAuto`.

For example, these statements choose B's size on the machine that boots
the DVD. Append the statements for your boot drive to the same document.

```c
bd=BlkDevNextFreeSlot('B',BDT_RAM);
if (BIOSTotalMem>0x30000000)
  bd->max_blk=0x1FFFF;
else
  bd->max_blk=0xFFFF;
bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;
BlkDevAdd(bd,,FALSE,FALSE);
```

The compiler reads the kernel headers from the current boot drive and
links calls against the kernel you are packing. The document runs before
Adam loads. Functions defined only in the current task are unavailable.
The code, literals and any cache calculation must fit in 2,048 bytes.
The packer keeps the compact records for standard `Mount2` statements.
EFI and AHCI still use their own drive setup.

`make test-native-kernel-image` produces
`build/native-kernel-image/Mount.ISO.C`. Boot the same DVD in VMware
with one CPU, IDE 1:0 and 512 MiB, then 1,024 MiB. Run
`build/Linux/TestVMwareMP --boot-mount 1 path/to/guest.vmem` while the
guest is running. B's final block changes from `0x10000` to `0x20000`.
A stays at address 64 MiB and the cache grows from zero to 30 sectors.
The test also calls `Drv(':')` before opening `T:/Probe.ISO.C` on M.
Even with an explicit path, `DirNameAbs` asks for the current drive.

### Embed a debug distribution

With a `CFG4` or `CFG5` BIOS kernel, choose `DbgDistro` in `KCfgNew`. Enter a
filename and the physical address for its first byte. The packer uses
the default extension `.BIN` and expands a compressed file before copying
it. Use the original kernel as input each time.

As in `Kernel/KMain.HC`, the packer fills the gap after `SYS_KERNEL_END`
with zeros, copies the expanded file and moves the export table past it.
For an embedded RedSea drive, set the RAM device to the same physical
address and give its size in 512-byte blocks. Include the 88 blocks
before the boot sector. The entire drive must precede the export table.

The conventional range starts at `0x7C00 + patch_table_offset` in the
input kernel. The gap and expanded file together must fit in
`0x8EA00 - file_size` bytes. That leaves room for the DVD loader and
boot stack. The formula in `Demo/AcctExample/TOS/TOSCfg.HC::TOSDbgDistro1`
assumes the compiler and debug files fit there. They exceed the space
left by the native kernel.

For a full [debug DVD](Boot.md#supplemental-debug-startup), use the
native BIOS DVD extension. Set A to `0x1000000` and 4096 blocks, add B
with an automatic address and `Scale2Mem(2048,0x40000)` blocks, and
choose A as the boot drive. Select `NoMP`, `TextMode`, `DontProbe` and
`DbgDistro`. Enter the drive filename and `0x1000000` for the start.
`make debug-distro` supplies this configuration and the three original
Supplemental 1 debug files.

Both the loader and the kernel must support `HDV1`. The high range
starts at 16 MiB and ends before 32 MiB, including exports and final
alignment. The DVD writer aligns the kernel to a 2048-byte sector.
`BootDVD.asm` reads the conventional kernel, skips the zero gap and
checks for contiguous usable E820 memory before copying the high data.
`BlkPoolsInit` keeps that range out of the heap and its initialization
fill. Hard disk, EFI and `BootRAM` loaders retain their own size limits.

For MemInit, the low memory fill begins at the free heap base after the
fixed area and page tables, using the same contiguous E801 range as the
early allocator. Above 16 MiB the fill intersects each newly admitted
pool with the usable BIOS E820 ranges, or the E801 extended memory range
if E820 is unavailable. This preserves the existing allocator's memory
admission assumptions. The defaults leave physical and heap
initialization disabled.

In both modes, `Kernel/KMain.UCPP::SysGrInit` selects the dimensions before
`StartOS` loads Adam. Native drawing routines use the same boot geometry
that `Adam/Gr/GrGlbls.HC` captures in `TEXT_ROWS` and `TEXT_COLS`.
The row and cell counts occupy unused space in the existing
`CSysFixedArea` reservation. This keeps them out of the low-memory boot
image and preserves the compiler module's import table.
`Adam/Gr/GrScrn.UCPP::GrUpdateTextModeText` writes character and attribute
words through `text.vga_text_alias`, using the text cache and VGA flush flag
from `Adam/Gr/GrScrn.HC`. The text-mode window manager applies the pointer
highlight through the final screen callback in `Adam/Win.UCPP`.
