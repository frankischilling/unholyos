# Live EFI boot on iMac8,1

Build the regular RedSea DVD and its x86-64 EFI wrapper on Linux or WSL.

```sh
make -j12 --output-sync=target efi test-usb-hid
sha256sum build/EFI/BOOT/BOOTX64.EFI
```

The loader uses Clang 20's Windows x64 target, NASM and GNU ld with
`i386pep` support. Set `EFI_CXX` to another Clang executable if needed.
Copy `build/EFI/BOOT/BOOTX64.EFI` to `/EFI/BOOT/BOOTX64.EFI` on a spare
FAT volume. Keep any existing bootloader safe. Check the copy's SHA-256
and unmount the volume. Hold Option (left Alt on a PC keyboard) at startup
and select the USB EFI entry.

The file contains the entire distribution DVD, including all three
supplemental discs. T is the read-only DVD in memory. B is a temporary
RedSea disk. Booting this file does not install a system on the internal
disk. Changes on B disappear when the machine restarts.

## Boot and driver differences

* Terry A. Davis's `Adam/Opt/Boot/BootDVD.HC` loads a DVD extent through
  the BIOS. `Adam/Opt/Boot/BootEFI.UCPP` reads that extent from the
  embedded ISO. It checks the memory map and exits EFI boot services.
  `BootEFI.asm` copies the kernel to 0x7C00 and uses the kernel GDT.
  `Kernel/KStart16.asm` enters `CORE0_32BIT_INIT` through a compatibility
  stub. The EFI extension follows the existing CKernel and RAM boot data.
* `Kernel/Mem/BlkPool.HC` assumes a contiguous code pool above 16 MiB.
  The EFI loader stops at the first unavailable range or 1 GiB and needs
  at least 192 MiB of low address space. It checks the initial heap,
  kernel and stack separately. The iMac reserves 0x8F000 through 0x8FFFF
  for ACPI NVS. The kernel must end before that page. EFI starts one CPU.
* `Kernel/PCIBIOS.HC` calls BIOS32. EFI uses PCI configuration mechanism 1.
  `Kernel/BlkDev/DskAddDev.HC` normally probes IDE. EFI skips automatic
  disk discovery and uses port zero for its virtual ATAPI DVD. Reads
  still go through `ISOInit` and the RedSea filesystem.
* `Kernel/Display.HC` and `Adam/Gr/GrScrn.HC` write VGA memory. EFI uses
  the current 32-bit Apple Screen Info or GOP framebuffer. The desktop
  stays 640 by 480. `GrUpdateVGAGraphics` converts changed groups of eight
  pixels from the original four planes. `GrPaletteColorSet` keeps the
  VGA DAC's six bits per channel. This path leaves the Radeon mode alone.
* `Kernel/SerialDev/KUSB.UCPP` extends the UHCI work in Terry's
  `Sup1CodeScraps/KUSB.HC`. It handles the ICH8M EHCI companion handoff,
  then enumerates directly attached USB boot keyboards and mice on Intel
  UHCI root ports. Attach them before boot. The driver feeds set 1
  bytes into `KbdBuildSC` and three-byte packets into `MsHardHndlr`.
  PS/2 remains available when the matching USB device is absent.
  Hubs, hotplug, keyboard LEDs, wheel reports and USB storage after
  firmware exit are outside this driver.

## On-demand SATA access

Boot the EFI file and enter `MountIDEAuto;` in the HolyC terminal to
probe the first active SATA disk on the first AHCI controller. The EFI
path through Terry A. Davis's `Kernel/BlkDev/DskATAId.HC` entry point
uses `Kernel/BlkDev/DskAHCI.UCPP`. BIOS retains the IDE probe.
An EFI boot alone does not probe the disk.

The driver reports the sector count after IDENTIFY and a read of sector
zero. On the iMac's current disk, look for `AHCI disk 312581808 sectors`
and `GPT disk left unmounted`. A return value of zero means no new
mount. This is the expected result for a protective MBR.

One primary MBR partition containing RedSea or FAT32 can mount at the
first free hard-drive letter. Writes are limited to that partition, even
for raw block operations. Partitioning, GPT mounts, hotplug, port
multipliers, ATAPI over SATA and disks with 4 KiB logical sectors are
unsupported. The driver uses one command slot, 48-bit DMA commands,
512-byte sectors and a 32-bit block range. A command failure takes the
disk offline until reboot.

### SATA checks

`make -j12 --output-sync=target efi test-ahci test-distro-boot` builds
the live image and checks capacity decoding, command tables, partition
bounds and the BIOS boot paths. For a separate runtime check, put the
EFI file on a disposable GPT image as described below. Use a second
disposable raw SATA image with a primary FAT32 partition.

```sh
qemu-system-x86_64 -machine q35,i8042=off,usb=off -cpu core2duo -smp 2 -m 4096 \
  -drive if=pflash,format=raw,readonly=on,file=OVMF_CODE_4M.fd \
  -drive if=pflash,format=raw,file=OVMF_VARS_4M.fd \
  -drive if=none,id=boot,format=raw,file=boot.img,snapshot=on \
  -device ide-hd,drive=boot,bus=ide.1,bootindex=1 \
  -drive if=none,id=sata,format=raw,file=sata.img \
  -device ide-hd,drive=sata,bus=ide.0 \
  -device ich9-usb-uhci1,id=usb1,addr=1d.0 \
  -device ich9-usb-uhci4,id=usb2,addr=1a.0 \
  -device usb-kbd,bus=usb1.0,port=2 -device usb-mouse,bus=usb2.0,port=1 \
  -display none -monitor stdio -serial file:ahci.log -no-reboot
```

Under QEMU 8.2.2, `MountIDEAuto;` mounted the test disk as C.
`FileWrite("C:/U.TXT","TEST42",6);` wrote six bytes. After a cold boot
and another mount, `Type("C:/U.TXT");` printed `TEST42`. With a GPT disk
in the same slot, the probe returned zero and its SHA-256 stayed the same.

## Boot and input checks

`make test-usb-hid` checks a composite keyboard, a mouse interface,
truncated descriptors, rollover, modifiers and key transitions.
`make -j12 --output-sync=target test-distro-boot` covers the BIOS DVD
and hard-drive paths.

For an EFI check, put the file on a FAT EFI system partition in a
disposable GPT disk image. VMware Workstation 17.6.4 booted the image
with EFI, one vCPU, 1024 MiB of RAM, IDE 0:0, 3D disabled and a serial
log. The log reached `UnholyOS: kernel entered in 64-bit mode` after
loading Adam. The stock TempleOS DVD uses BIOS and has no corresponding
EFI entry.

The USB test uses QEMU 8.2.2 with OVMF. Use a fresh copy of
`OVMF_VARS_4M.fd` for each run. Assign both root ports explicitly.
Otherwise QEMU can put the mouse behind a hub.

```sh
qemu-system-x86_64 -machine pc -cpu core2duo -smp 1 -m 1024 \
  -drive if=pflash,format=raw,readonly=on,file=OVMF_CODE_4M.fd \
  -drive if=pflash,format=raw,file=OVMF_VARS_4M.fd \
  -drive format=raw,file=build/efitest/boot.img,snapshot=on \
  -device piix3-usb-uhci,id=usb -device usb-kbd,bus=usb.0,port=1 \
  -device usb-mouse,bus=usb.0,port=2 -display none -monitor stdio \
  -serial file:build/efitest/usb10.log -no-reboot -d cpu_reset \
  -D build/efitest/usb10.reset
```

Both UHCI devices appeared in the log. Monitor key events typed
`"%d\n",6*7;` and the terminal displayed 42. A relative mouse event
moved the cursor. These VMs exercise GOP and emulated input. The Apple
framebuffer and ICH8M port routing need separate physical checks.
See [issue #992](https://github.com/frankischilling/unholyos/issues/992)
for hardware observations and the remaining drivers.
