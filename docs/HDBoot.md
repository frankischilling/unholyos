# Booting from a hard drive

For the default VMware Workstation setup, use `make run-vmware-hd`.
The [VMware guide](VMware.md) explains how to keep the C drive across builds.

For a [ThinkPad W541 on SATA](ThinkPad.md#build-the-disk-image), use
`make ahci-hd` and set `AHCI_BOOT_LBA` to the first sector of the target
primary partition. That build mounts a 65 GiB FAT32 volume as C. The
standalone image includes an MBR. Never copy the whole image onto a
shared disk.

## Standalone image for QEMU

Build a standalone image with GNU Make, GCC or Clang, GNU binutils, and NASM.
Start a PC VM with a primary-master IDE disk, one vCPU, and 512 MiB of RAM.
Select **1. Drive D** in the BIOS boot menu.

```sh
make -j4 --output-sync=target hard-drive
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -boot c \
  -drive file=build/unholyos-hd.img,if=ide,index=0,format=raw,snapshot=on
```

The image has 136,332,288 logical bytes. Its FAT32 partition starts at
sector 2048. On startup, `Once.HC` displays the tip of the day and
offers the tour. Answer **No** to work at `D:/Home>`. With QEMU's
`snapshot=on`, writes go to a temporary overlay.
`make test-distro-boot` exercises the HolyC prompt and saves the boot
menu, serial log, tour prompt and terminal capture in
`build/distro-hd-boot/`.

`make test-distro-tour` takes the tour on the DVD and hard drive. It
runs the second chapter, toggles plain text in the personal menu and
checks that `6*7` returns 42 at Home. See the screenshots in
`build/distro-dvd-tour/` and `build/distro-hd-tour/`.

The installer DVD identity defaults to port `0x170`, control port zero,
unit zero. `HDD_BOOT_LETTER` controls the compiled drive letter and menu.
Use `HDD_KCFG_NASMFLAGS` for the compiled ATA ports, unit, or partition.
Build into a fresh `BUILD` directory when changing those settings.

## Source mapping

Terry A. Davis's `Adam/Opt/Boot/BootMHD.HC`, `BootMHD2.HC`, and `BootHD.HC`
are the basis for the NASM loaders at the same paths. `BMHD_HISTART`
reads the menu file with BIOS extended reads. `BMHD2_HISTART` reads
the selected volume boot record and restores the saved BIOS registers.
`BHD_HISTART` reads contiguous 512-byte kernel sectors and jumps to the
header at `07C0:0000` with `EAX=3` and `EBX=0`.

The assembly uses NASM's far jump syntax and stores the build-time patch
offsets after each loader template. `Linux/Bootstrap/MakeFAT32.cpp` uses these
offsets to patch the contiguous file extents and copies only the loader
bytes to disk. As in `BootMHDIns.HC`, the image holds `/0000Boot/OldMBR.BIN.C`
and `/0000Boot/BootMHD2.BIN.C`. The master boot code occupies bytes 0–439.
The volume boot record keeps the FAT32 BPB. Its code begins at byte 90.
The host image uses a fixed media ID for reproducibility and preserves
the original blank boot record as menu entry zero.

The loaders guard zero and oversized extents. They invoke BIOS recovery
on an unreadable stage or kernel sector. A failed read of a selected
volume sector returns to the menu. The port omits `BootMHD2.HC`'s writes
to `FS:[0]` before drawing the menu. The image builder mirrors the volume
boot record to the FAT32 backup sector.

`Kernel/BlkDev/DskAddDev.UCPP::BootHDMount` registers the compiled ATA
device and selects the boot drive. That device is writable. The loader
handoff still uses zero for `SYS_BOOT_BLK`, so the compiled `Mount2`
equivalent supplies the ports, unit, and partition. `Kernel/KMain.UCPP`
retains the installer DVD's identity when the guest boots from ATA.

## Runtime comparison

The pinned TempleOS guest at `c26482bb6ad3f80106d28504ec5db3c6a360732c`
used `BootHDIns('D')` and `BootMHDIns('D',"D")` to install to a scratch
FAT32 disk with the same geometry. Both guests started cold in QEMU 8.2.2
with the machine, CPU, RAM, and IDE settings above and no optical media.
Both reached `D:/Home>` and executed the same HolyC probe. It reported
these lines in the guest terminal.

```text
IDE BOOT 3 D 2 1F0 3F4 0
IDE VOLUME 2 800 20422
IDE INSTALL 170 0 0
IDE END
```

`make test-hard-drive-boot` builds `build/hard-drive-test.img`, selects
the BIOS menu entry, runs `HDBootProbe.HC` through `ExeFile` in the
desktop, and writes and reads back a file on FAT32. It saves the BIOS
menu, terminal capture, and serial log in `build/hard-drive-test/`.
This image links the guest test probes and packages the HolyC fixture.

## Guest master boot installation

`BootMHDIns('D')` installs the master boot menu to the disk containing
`D:`. The second argument can limit the menu to a list of partitions on
that disk. The installer saves sector zero at `/0000Boot/OldMBR.BIN.C`,
writes the contiguous `/0000Boot/BootMHD2.BIN.C` file, and changes the
master boot code. The partition table and any nonzero media ID are
preserved. `BootMHDOldRead`, `BootMHDOldWrite`, and `BootMHDZero` expose
the same sector-zero operations as the reference.

The installer caps the menu at its eight slots, including the saved
record. It keeps the stage file's physical extent during reinstall and
updates its recorded size when the sector count matches. It reports
failure if the existing file lacks a matching contiguous extent. This
keeps the previous MBR pointing to allocated sectors while reinstalling.

Before writing to the test disk, `make test-master-boot-install` runs
[`MHDCallers.HC`](../Linux/Fixtures/MHDCallers.HC) on a private RAM
drive. It checks the callers in 25 diagnostics and the return values,
current drive and exceptions in 14 cases. In Terry A. Davis's
`BootMHDIns.HC`, `BootMHDIns` catches an invalid drive and calls
`PutExcept`. The backup, restore and clear commands let `Drv` escape.

The test then saves, clears and restores sector zero on a scratch
copy of a FAT32 disk. It installs the menu twice, checks the stage size
and compares the partition table byte for byte. Finally it boots the
installed disk without the DVD and reads back a file written from Home.

The pinned TempleOS installer ran the same sector-zero probe on a copy
of the test image. Its installed MBR also booted the native partition.
The guest installer can place the menu on a writable RedSea ATA volume.
Installation and stage-size updates were verified on a scratch RedSea
partition formatted by the pinned guest.

## Guest partition boot installation

On a HolyC project disk, `BootHDIns('D')` selects the destination and runs
`Compiler/Compiler.PRJ` and `Kernel/Kernel.PRJ` in that order. The original
`Kernel/KCfg.HC` asks for the boot drive and device information.
On RAM and ATA drives, the command moves the compiled kernel to
`/Kernel.BIN.C` and installs the partition loader. The DVD command
shares the build step and moves its output to `/0000Boot/0000Kernel.BIN.C`.
Both `MakeAll` entries call `Cmp` directly, in the order used by
`BootHDIns.HC` and `BootDVDIns.HC`. On a missing project the DolDoc lexer
reports a file error and supplies empty input. The compiler still writes
a 48-byte module and returns zero. A missing compiler project therefore
doesn't prevent a kernel build.

The native disk installers add a check in `BootInsBuild` after selecting
the target drive. Both projects must be readable and nonempty before the
installers build or configure a kernel. This protects the existing kernel and boot
record if either project is missing. Calling `MakeAll` on its own leaves
the reference behavior intact.

`BootHDInsRecord('D')` installs the partition boot record using an
existing `D:/Kernel.BIN.C`. It accepts writable ATA FAT32, ATA RedSea,
and RAM RedSea volumes. It checks that the kernel has a valid TOSB
header and a contiguous, allocated extent that fits below the relocated
BIOS loader.

This implements the record-writing stage of Terry A. Davis's
`Adam/Opt/Boot/BootHDIns.HC::BootHDIns`. It writes the jump at bytes 0–2
and the loader at bytes 90–509. The existing volume header and signature
are preserved. As in the reference, the installer writes the primary
record, leaving the FAT32 backup sector untouched. The installed loader
uses the kernel file's absolute sector address and rounded-up sector
count. The partition and master record writers live in the compiler
module with their build commands and writable BIOS templates. The boot
kernel supplies the block, drive and file operations.

`make test-partition-boot-install` clears the primary boot code in a
scratch FAT32 image. It also formats a second scratch disk as RedSea and
copies the kernel and startup files to it from the installer DVD. It
checks the record and referenced kernel bytes on both disks, then boots
each from the master menu without optical media. The same test patches
a RAM RedSea volume and checks that missing and malformed kernel files
leave the record intact. Calling `BootHDIns` without the compiler
project leaves the partition boot record intact.

The pinned TempleOS guest also installed to an ATA RedSea partition and
cold-booted from it under the same QEMU configuration. Both guests
reached `D:/Home>` and ran `HDBootProbe.HC`. The filesystem record
reported `IDE VOLUME 1 800 20422` on RedSea. The BIOS handoff, ATA ports,
and installer DVD identity matched the FAT32 runs above.

## Native installation wizard

The live DVD doubles as the installer. Both `make` and
`make native-install-iso` build `build/unholyos.iso`. The
[Workstation installer](VMware.md#install-to-a-blank-virtual-disk)
attaches it to a new VM with a blank IDE disk.

Terry A. Davis's [Once.HC](../Once.HC) starts the original
[installation wizard](../Misc/OSInstall.HC). The virtual machine branch
partitions the disk and installs the system on C and D. Each partition
receives its own Home directory, including the original `MakeHome.HC`.
The disk uses the native kernel and compiler from the installer DVD.

`BootHDIns` checks both projects. A disk with `/StartOS.HC` uses the
original project build, even when it also carries the native tools. On a
native distribution the installer finds `/Compiler/Native/NativeKernelImage.BIN`
and checks the target compiler, configuration module and linked kernel
before opening the dialog. It loads the tools from the boot drive. `KCfgNew` records the wizard's choices. The image
writer applies them to the linked kernel and writes `/Kernel/Kernel.BIN.Z`.
The partition installer moves that file to `/Kernel.BIN.C` and writes
the loader only if the move succeeds. Direct calls to `MakeAll` still rebuild the HolyC projects.

On both installations `VMInstallDrv` selects C as the first drive on
the ATA disk. A mount with a negative partition number scans the whole
disk. A nonnegative number limits the scan to that partition and its
predecessors. The configuration can select D when the mount starting
at C reaches that far. At boot, `BlkDevsInitAll` still requires a
mounted drive at the chosen letter.

```sh
make -j4 test-native-install-wizard
```

The test runs the unmodified wizard against a fresh 514,080-sector
image. It checks the master record and both partition loaders, removes
the DVD and boots both menu choices in parallel. Each QEMU process
uses a separate snapshot of the finished disk. One selects C and the
other selects D. Each guest must run HolyC and return 42 before the
runner saves the disk path. The media checker compares every copied
file, including both supplemental layouts. It constructs the expected
kernel bytes from the DVD and the three drive choices in
`VMInstallDrv`, independently of the guest image writer. Look for the
disk path in
`build/native-install-wizard/installed-disk.txt`.

## Original installation wizard

The original `Once.HC` runs Terry A. Davis's unmodified `Misc/OSInstall.HC`
when the DVD user chooses to install. The wizard opens `Doc/Install.DD` in
the other terminal and asks whether the machine is a VM. Its VM branch
partitions the disk, copies the distribution to `C:` and `D:`, builds the
original HolyC projects, and installs the master boot menu.

Build the installer profile from the pinned checkout and exercise it on a
blank image created by the QEMU runner.

```sh
make -j8 TEMPLEOS_STARTUP_ROOT=/path/to/pinned/TempleOS test-original-install-wizard
```

The profile uses the original Adam startup sources on the UnholyOS kernel.
Its installer builds the TempleOS HolyC kernel and compiler on the two
partitions. The bootable installer is `build/unholyos-original-install.iso`.
The runner uses QEMU 8.2.2 with `-machine pc -cpu qemu64 -smp 1 -m 512`, an
IDE disk, and `-rtc clock=rt`. It saves the wizard screen, disk image, and
BIOS menus under `build/original-install-wizard/`. `make test-stock-once`
covers opening the wizard, displaying the guide, and declining the regular
install branch.

The runner watches for the partition loader that `VMInstallWiz` writes
after each copy and build. It checks the disk every 250 ms and stops
if QEMU exits, six minutes pass without a write, or one partition takes
an hour. It then gives the reboot prompt six minutes to appear. Set
`FRAME_ACCEL=kvm` on a host with KVM access to use it for the installer
and both cold boots. The default machine stays `pc`.

At the reboot prompt the runner checks both FAT32 loaders and the
master boot record. It then boots each partition from the master boot
menu with the DVD detached, checks the HolyC result of `42` and verifies
both copies of the supplemental files on each partition.

The host compares each DVD file with its copy on both partitions. It also
checks the two files that `InstallDrv` adds to `Home`. Three files should
change when `Adam/Opt/Boot/BootHDIns.HC` runs `MakeAll`. The check expands
both rebuilt maps and the compiler, checks the compiler's `TOSB` signature
and requires the new boot kernel at `/Kernel.BIN.C`. This checks that the
build produced readable output. It does not compare generated machine code
with a stock build.

## Deferred account install

`TOSStdIns` copies Terry A. Davis's account example to `/Home` and
queues `TOSBootHDIns` in `/Home/Registry.HC`. On the next boot,
`/Once.HC` runs the queued command after `MakeHome.HC` loads it.
The command builds the original HolyC compiler and kernel and installs
both boot records. The test starts with a single FAT32 partition at
`C:`, matching the first drive in the account's `MountIDEAuto`
configuration.

```sh
make -j8 TEMPLEOS_STARTUP_ROOT=/path/to/pinned/TempleOS test-account-deferred-install
```

The runner copies `build/account-deferred-install.img` to a scratch disk
and runs three VM boots with QEMU 8.2.2, `-machine pc -cpu qemu64 -smp 1
-m 512 -rtc clock=rt`, and the disk attached as primary IDE. It checks
that the first boot reports all three supplemental discs installed and
queues the command without changing either boot record. The second boot
updates both records while preserving the partition table and FAT32
volume header. The runner then copies the pinned `0000Boot/StartOS.HC` to
the volume root from the guest terminal. This keeps the native account
installer active for the first two boots. The third boot loads the
guest-built TempleOS kernel without a DVD, reaches `C:/Home>`, evaluates
`6*7`, and checks that the registry queue is empty. The runner then
compares the supplemental files on disk with the originals. Captures are under
`build/account-deferred-install/`.

## RAM boot

`BootRAM` follows Terry A. Davis's `Adam/Opt/Boot/BootRAM.HC`. It
defaults to `::/Kernel.BIN.C` on an installed drive. On the native DVD,
pass `"::/0000Boot/0000Kernel.BIN.C"` explicitly. The command preserves
the BIOS memory map, GDT and current display mode, halts secondary CPUs
and copies the kernel into low memory from code running above 1 MiB.
It enters 32-bit startup without a hardware reset.

`make -j8 test-boot-ram` builds `build/ram-boot-test.iso` and
`build/hard-drive-test.img`. The runner uses QEMU 8.2.2 with
`-machine pc -cpu qemu64 -smp 1` or `-smp 4`, `-m 512 -no-reboot`,
IDE media, and QMP and serial capture. The DVD returns to `T:/Home>`
after both a reboot into the same image and a reboot into a kernel with
a different 32-bit entry address. The ATA run starts unmodified
`Demo/OnceDemo.HC` from the pinned TempleOS tree, accepts its reboot
prompt, and runs the queued commands in the first terminal at `D:/Home>`.
Both guests report RAM boot source 2, block 0, and the expected CPU count.

Each run also writes eight bytes to `B:/Warm.TXT` before rebooting. The
test checks the backing address and reads the file after each reboot.
`Kernel/BlkDev/DskAddDev.UCPP` tries to mount an intact RedSea volume
before formatting a newly allocated RAM drive. This follows
`Kernel/BlkDev/DskBlkDev.HC::BlkDevInit` and the RAM disk tip in
`Doc/Tips.DD`. The native mount checks the volume geometry as well as
the signatures. The file can disappear if the allocation moves or if
memory initialization overwrites it.

`make test-native-kernel-image` packs a DVD with the answers in
`Linux/Fixtures/KernelProjectRAMCfg.HC`. Drive B uses Adam's heap and
drive A uses 2,048 blocks at 64 MiB in a disposable 512 MiB VM.
The test writes different files to A and B and reads both after
`BootRAM`. To build the original kernel with the same answers and
run this comparison, use the pinned source directory and DVD.

```sh
make test-original-ram-drives TEMPLEOS_STARTUP_ROOT=/path/to/TempleOS \
  TEMPLEOS_REFERENCE_ISO=/path/to/TOS_Distro.ISO
```

Run the stock DVD comparison with
`build/Linux/TestBoot --boot-ram-reference qemu-system-x86_64 TOS_Distro.ISO build/boot-ram-reference`.
The stock guest reports the same boot source and block with one and
four vCPUs. That comparison stops at the handoff. The native command
also accepts original relocatable TempleOS kernel images. The
[original project test](Boot.md#rebuilding-the-original-holyc-kernel-and-compiler)
boots a freshly compiled TempleOS kernel through to its HolyC prompt
from both operating systems.
