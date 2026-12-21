# Live EFI boot on iMac8,1

## Built-in iSight

From `D:/Home`, enter `#include "WebCam.HC"` to start a local color
preview in a separate terminal. Drag a corner to resize it. The picture
scales to fit the window at 4:3, up to the 640 by 480 desktop. Resizing
leaves the capture resolution unchanged. Click the X on the title bar
to close the stream. For the HolyC API and examples, open `Doc/iMac.DD`
and `Doc/WebCam.DD`. The preview does not record video or audio. Keep the EFI loader and `Compiler/Compiler.BIN` from the same
build so the HolyC declaration and kernel entry point agree.

The iMac8,1 here has an Apple 05ac:8502 on EHCI 00:1d.7 port 4.
The driver checks the device ID, negotiates UVC 1.0 YUY2 at 320 by 240
and draws the preview inside its task window. It drops damaged or
incomplete frames. The window manager stops the stream if the program
exits or frames stop arriving. If a drive already uses that controller,
the preview reports it as busy. The Bluetooth controller (05ac:820f)
and infrared receiver (05ac:8242) are separate devices.

This extends the supplemental `KUSB.HC` work. The reference has no
iSight interface. The window manager draws the preview after DolDoc. The EFI screen
update substitutes color pixels only where the preview marker remains
visible after controls, other windows and the mouse pointer are drawn.

## Programming the drivers

Open `Ed("D:/Doc/iMac.DD");` for the API index. `MacInfo` takes
a HolyC packed name such as `'Drive'` and an optional uppercase letter.
It reports the current device type through the mounted block device and
checks the USB connection and disk generation. A letter can be reused.
Check its type again after reconnecting. Display, audio and camera status
queries never start capture.

Include `~/Snippets/Mac.HC` for drive discovery, bounded frame waits,
RGB and luma sampling and BMP output. `WebCamPreview` lets a program
show or hide live video while it owns a stream. Call `WebCamStop` to
release it. `~/Snippets/PhotoBooth.HC` reads frames in a yielding loop,
then closes the camera before saving and displaying a shot requested with Space.
Other keys cancel. Reopen a saved shot with `DocPhoto;`. For an older
top-down capture, use `DocPhoto(,"B:/Old.BMP");`. The standard
`BMPRead` routine rejects negative heights.
These additions extend the supplemental
`Sup1CodeScraps/KUSB.HC` example and the window update in
`Adam/Gr/GrScrn.HC` without changing the reference task or drive records.

## Build


Build the regular RedSea DVD and its x86-64 EFI wrapper on Linux or WSL.

```sh
make -j12 --output-sync=target efi test-usb-hid
sha256sum build/EFI/BOOT/BOOTX64.EFI
```

The loader uses Clang 20's Windows x64 target, NASM and GNU ld with
`i386pep` support. Set `EFI_CXX` to another Clang executable if needed.
Use the default GCC build for the guest kernel on this iMac. Check the
little-endian 64-bit value at offset 16 in `build/0000Boot/0000Kernel.BIN.C`
against the 553,984-byte gap from 0x7C00 to 0x8F000. This is the size up
to the patch table. EFI keeps the patch table in the original image.
`Kernel/KLoad.UCPP` reads the exports there after checking the bounds.
BIOS still places the table immediately after the kernel.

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
  The EFI loader passes usable RAM as up to 47 sorted E820 entries.
  It merges adjacent boot services and conventional memory after firmware
  exit, excluding runtime pages and loader allocations. The first range
  above 16 MiB must reach 192 MiB. The code pool ends at or before the
  first hole. The data pool can use separate ranges above it, including
  RAM remapped above 4 GiB. The loader checks the initial heap,
  kernel and stack separately. The iMac reserves 0x8F000 through 0x8FFFF
  for ACPI NVS. The kernel must end before that page. EFI checks the page at 0x97000 for the
  startup vector used by `Kernel/MultiProc.HC` in `Core0StartMP`. If the
  page is unavailable, the kernel stays on one CPU. `CFG_NO_MP` still
  disables startup of additional processors.
* `Kernel/PCIBIOS.HC` calls BIOS32. EFI uses PCI configuration mechanism 1.
  `Kernel/BlkDev/DskAddDev.HC` normally probes IDE. EFI skips automatic
  disk discovery on live USB and uses port zero for its virtual ATAPI DVD.
  The hard-drive build probes bus-zero IDE optical units unless
  `DontProbe` is set. `MountIDEAuto;` also runs this probe on demand.
  Native channels use their PCI command and control BARs. Compatibility
  channels use the primary and secondary IDE ports. An empty drive can
  register before a disc is inserted. With a data DVD inserted, run
  `Drv('T');` before `Dir("T:/*");` on an internal boot. Selecting the
  drive initializes the media. A live boot uses T, so check U there.
* `Kernel/Display.HC` and `Adam/Gr/GrScrn.HC` write VGA memory. EFI uses
  the current 32-bit Apple Screen Info or GOP framebuffer. The desktop
  stays 640 by 480 internally. `GrUpdateVGAGraphics` converts groups of eight
  pixels from the original four planes. `GrPaletteColorSet` keeps the
  VGA DAC's six bits per channel. This path leaves the Radeon mode alone.
* `Kernel/SerialDev/KUSB.UCPP` extends the UHCI work in Terry's
  `Sup1CodeScraps/KUSB.HC`. It handles the ICH8M EHCI companion handoff,
  then enumerates USB boot keyboards and mice on Intel UHCI root ports
  and through one level of full-speed hubs with up to eight ports. The driver feeds set 1
  bytes into `KbdBuildSC`. A mouse with a button byte followed by signed
  relative X, Y and wheel bytes uses HID report protocol. The driver sends
  four-byte packets to `MsHardHndlr` in `Kernel/SerialDev/Mouse.HC` order.
  A larger wheel delta takes several signed nibbles. Other boot mice keep
  the three-byte protocol. PS/2 remains available when the matching USB
  device is absent. WinMgr checks root ports every 125 ms, releases
  held keys and buttons on disconnect and updates keyboard LEDs through
  HID SET_REPORT. Each hub reports changed ports through its interrupt
  endpoint. A keyboard or mouse on a root port takes priority over
  the same kind of device on a hub, even if the hub appeared first.
  Nested hubs and storage behind a hub are unsupported.

## USB storage

Connect one full-speed or high-speed USB mass storage device directly to the iMac.
Use a disposable stick with one primary MBR FAT32 partition, 512-byte
sectors and 64-byte UHCI or 512-byte EHCI bulk endpoints. After the desktop starts, run
`MountIDEAuto;` and `Dir("F:/*");`. The driver uses the first available
hard-drive letter starting at F. The EFI boot stick might use FAT16,
which the guest cannot mount.

The Kingston DataTraveler 0930:653D reports a third endpoint for
interrupts. The driver checks the two bulk endpoints and leaves the
interrupt endpoint unused. The probe sends TEST UNIT READY and reads
sense data on a failed command before requesting capacity.

On a diagnostic build, `MountIDEAuto;` prints the root port state and
the last storage step. A dash means no storage interface. T means the
device was detected, C queries capacity, R reads the MBR, P checks
the partition, F opens FAT32 and M means the volume mounted. The TD
value records the last failed transfer, if any. E, D and I indicate an
EHCI port reset, device descriptor and interface probe respectively.

If UHCI cannot enumerate a device, `MountIDEAuto;` tries the matching
ICH8M or ICH9 EHCI port. The driver returns the other ports to their
companions and keeps the asynchronous schedule idle between transfers.
Removing the device stops the
controller and returns all ports to UHCI. Reconnect and run the probe
again to mount a replacement.

In QEMU 8.2.2, an ICH9 EHCI controller at 1A.7 detected a virtual
stick on port four after boot. The diagnostic printed `EHCI high speed`
and the guest wrote and read back four bytes on F. In a separate run,
a write after disconnect returned zero.

The driver uses SCSI READ CAPACITY, READ(10), WRITE(10) and SYNCHRONIZE
CACHE over USB Bulk-Only Transport. Raw writes must stay in the selected
partition. Close files and switch back to D before unplugging the device.
After reconnecting, run `MountIDEAuto;` again. Old drive records cannot
write to a different device. A busy drive can prevent remounting.

QEMU 8.2.2 with two UHCI controllers and PS/2 disabled detected a
replacement keyboard and wheel mouse. A virtual FAT32 stick mounted on
F. After the guest wrote a file, the host read it with mtools. The guest
read the same bytes after reconnecting the stick to the other controller.
With a keyboard and mouse on an emulated hub, moving the keyboard to a
different port restored input and `mp_cnt;` printed 2.

## Built-in sound

`Kernel/KMisc.HC` in Terry A. Davis's source uses a PIT divisor for
`Snd`. EFI keeps that path and sends the same divisor to the HDA driver.
The driver builds a repeating stereo square wave at 48 kHz. On the
iMac8,1 ALC889A it checks the headphone jack when each new note starts.
Try `Beep(60);` with the jack empty and again with headphones plugged in.
The speaker pins are 0x14 and 0x16. Pin 0x15 drives the jack.

`HDMicRead` is an extension. It reads 1 to 4096 stereo frames on
request. The caller supplies four bytes per frame. The result is the
number of frames copied, or zero if the capture failed. Each frame holds
two signed 16-bit samples. For example, run the following with the
matching compiler installed.

```c
U16 *samples=MAlloc(4096);
HDMicRead(samples,1024);
Free(samples);
```

`make test-hda` checks note duration, sample bounds and stereo levels.
QEMU 8.2.2 with an ICH9 HDA controller at 00:1b.0 and hda-duplex
produced a 440.235 Hz recording for `Snd(60);`. A separate run with the
null audio backend returned 1024 frames. The virtual codec uses different
pins. The iMac operator heard the test tone on the built-in speakers.
Headphone switching and physical input levels still need testing.

## Display size, wheel and CPU checks

Press **Ctrl+Alt+W** on an EFI display larger than 640 by 480. Press it
again to return to the centered view. In `D:/Home` or `T:/Home` you can
also run `ExeFile("Snippets/Stretch.HC");`. The snippet uses the same
callback registered through `Kernel/KeyDev.HC`'s `CtrlAltCBSet` interface.
The initial view is centered after every boot.

Press **Ctrl+Alt+Y** to cycle through 80%, 60%, 40% and full brightness.
This scales the RGB channels in the last EFI copy. It leaves the panel
backlight, `GrPaletteColorGet` and captured pixels unchanged. A Q35 test
sampled white pixels at 255, 204, 153, 102 and 255 across four presses.

Stretch fills the entire panel, so a circle looks wider on a widescreen
monitor. It replicates pixels after the existing zoom and palette steps.
Mouse coordinates, screenshots and the HolyC drawing surface stay at
640 by 480. Return to the centered view to see the USB diagnostic line.

Enter `mp_cnt;` to count the running processors. Each number after CPU
on the top line shows the load on one processor. Enter `ms.has_wheel;`
to check wheel detection. Run `Dir("/Doc/*");` and turn the wheel in both
directions over the terminal.

`make test-efi-screen test-usb-hid test-multiproc` checks the framebuffer
at five sizes including 1680 by 1050, the PixArt report descriptor,
signed wheel deltas and the BIOS processor startup path. In VMware
Workstation 17.6.4 the EFI hard drive reached Adam with two vCPUs
configured. In the Q35 USB setup below, `mp_cnt;` returned 2 and
`ms.has_wheel;` returned 1.

## Diagnosing input on the iMac

The first physical USB boot reached the desktop but input failed.
`make efi-usb-debug` produces `build/EFI/BOOT/BOOTX64-USB.EFI`. Copy it
to the usual `/EFI/BOOT/BOOTX64.EFI` path for a diagnostic boot. On a
display at least 528 pixels tall it shows one line below the desktop.
For an installed hard drive, `make efi-hd-usb-debug` builds
`build/EFI/BOOT/BOOTX64-HD-USB.EFI` with the same display. Both
regular images omit the line. H marks a hub and + a duplicate HID.
On a screen at least 560 pixels tall the second line shows the
HDA codec and subsystem IDs, initialization stage, headphone sense,
last playback position, stream status and usable MiB in hexadecimal.
After `Mute(OFF);Beep(60);` check the stage. Values 00 through 03
mean the controller or rings were unavailable. Stage 04 means the
codec did not match. Stage 05 configures the codec and 06 means ready.
Stage 07 indicates a stream reset or start failure. At 08 playback
started. A high nibble of E indicates a verb timeout. The DMA value
is sampled when the note stops. A moving DMA position alone cannot
verify speaker output.

With a virtual hub on controller 1A and direct devices on 1D, the
keyboard entered `6*7;` and the mouse moved after removing the hub.
On the physical iMac both wired devices failed when hub support first
shipped for testing. Giving direct ports priority restored the keyboard
and mouse, and `Let2Drv('D')->size;` returned 134215680.

Read the two groups from left to right. Each starts with a PCI device
number (1A or 1D) and a routing result. U means EHCI released the ports.
F means firmware still owns them, H means the controller failed to halt,
E means it kept its ports, B indicates a register problem and Z indicates
a power transition failure. A dash means no matching EHCI controller.

The next three pairs show the two root ports of UHCI functions 0, 1
and 2. A dot means empty. K and M identify the keyboard and mouse. If
enumeration stops, the letter gives the last step. R is reset, D is the
device descriptor, A is the assigned address, C is the configuration
descriptor, S selects the configuration and P selects the boot protocol.
L means a long descriptor and X a transfer error.
A dash also marks unused functions and non-boot devices. Cold boot and
hotplug use the same three attempts. After a failed request, a second
reset gives the device longer to recover and assigns an address before
asking for the first eight bytes. A full-speed device can also retry
with a 64-byte request.

Move the mouse and press a few keys. The hexadecimal K and M counts
should change with the reports, and Poll should keep advancing. Include
the TD status and both controller groups in a photo if input stops.

In QEMU 8.2.2 with OVMF and no i8042, the diagnostic image booted from
a FAT16 USB stick on ICH9 EHCI 1A port 4. The UHCI companions picked up
a keyboard on 1A port 2 and a mouse on 1D port 1. The panel showed U for
both groups and recorded 32 keyboard reports and one mouse report. The
terminal printed 42. On the physical ICH8M, the second boot reached the desktop with both
devices working. The operator confirmed pointer motion and entered
`MountIDEAuto;`. It reported the expected 312,581,808 sectors and left
the GPT disk unmounted. The same session showed an empty T:/Home
listing and an error opening a file under T:/Doc. The live DVD still
needs a separate check on this machine.

## On-demand SATA access

Boot the EFI file and enter `MountIDEAuto;` in the HolyC terminal to
probe the first active SATA disk on the first AHCI controller. The EFI
path through Terry A. Davis's `Kernel/BlkDev/DskATAId.HC` entry point
uses `Kernel/BlkDev/DskAHCI.UCPP`. The standard BIOS image retains the
IDE probe. The [ThinkPad W541 BIOS build](ThinkPad.md) uses the same
AHCI driver with a primary MBR partition selected at build time.
The live EFI boot leaves the SATA disk alone until this call.

The driver reports the sector count after IDENTIFY and a read of sector
zero. On the iMac's current disk, look for `AHCI disk 312581808 sectors`
and `GPT disk left unmounted`. The return value counts newly registered
drives, including IDE optical drives.

One primary MBR partition containing RedSea or FAT32 can mount at the
first free hard-drive letter. Writes are limited to that partition, even
for raw block operations. Partitioning, GPT mounts, hotplug, port
multipliers, ATAPI over SATA and disks with 4 KiB logical sectors are
unsupported. The driver uses one command slot, 48-bit DMA commands,
512-byte sectors and a 32-bit block range. A command failure takes the
disk offline until reboot.

## Persistent EFI hard drive

`make -j12 --output-sync=target efi-hd test-ahci` builds a matched pair.
Use `build/EFI/BOOT/BOOTX64-HD.EFI` as the boot application and put
`build/unholyos-hd.img` at `/UNHOLYOS.IMG` in the root of the EFI system
partition. Keep the application in a separate boot directory if another
loader already uses the fallback path. Do not replace a used image when
updating the loader. The image contains the guest's files and changes.

This path extends `Kernel/BlkDev/DskAddDev.HC` at hard-drive startup.
The application loads the hard-drive kernel. The kernel finds the disk
image on the first SATA disk, checks the GPT header and partition array
CRCs, and follows the FAT32 root directory. It requires one EFI system
partition, 128 GPT entries of 128 bytes each, two mirrored FATs and a
contiguous disk image. The parent filesystem stays unmounted in the guest.
The driver translates sector numbers into the image and allows writes
only inside its single partition. The existing FAT32 mount opens D.
The boot drive keeps files on disk. B remains temporary.

For a disk larger than the EFI partition, the hard-drive loader also
recognizes a dedicated GPT partition with type GUID
`588ce627-f03a-4049-bcc5-d1ace01894b0`. Its contents have the same
inner MBR and FAT32 layout as the image, with the volume at sector 2048
relative to the partition. This type takes priority over the EFI file.
Use it only for a prepared UnholyOS disk. The driver rejects overlaps,
duplicate containers, bad CRCs and read-only containers. It leaves
other GPT partitions outside the boot drive.

### Read-only GPT data volumes

On a live EFI boot, `MountIDEAuto;` can read FAT32 Microsoft Basic Data
partitions on the first SATA disk. A GPT USB stick uses the same reader.
The driver checks the protective MBR, primary GPT header, partition array
and overlaps. It considers up to ten Basic Data entries and ignores EFI
system partitions, hidden volumes, platform-required volumes and volumes
marked against automatic mounting. The GPT device stays read-only. This
path does not expose Mint's ext4 volume or the EFI boot files.

In QEMU 8.2.2 a 320 MiB USB disk with an ESP, two visible FAT32 data
volumes and one hidden volume mounted the visible volumes at F and G.
Both reported the expected marker file, FileWrite returned zero and the
SHA-256 of the whole disk stayed the same.

Run `make test-efi-memory test-ahci` for fragmented maps, descriptor
limits, remapped RAM, GPT selection and partition bounds. In VMware
Workstation 17.6.4 with EFI, two processors, 4096 MiB, SATA 0:0 and an
IDE data DVD at 1:0, the kernel reported 0xffdbb000 bytes of usable RAM,
registered the ATAPI device and loaded Adam above 4 GiB. This checks
drive detection. In a separate run, a HolyC startup file selected
`Drv('T');`, read `T:/Compiler/OpCodes.DD` from `build/unholyos.iso`
and wrote a copy on D. All 26,808 bytes matched the host file. The
same read before drive selection returned no data. Reading a disc on
the physical Optiarc still needs a hardware test.

A separate Q35 test used a 64 GiB container on a sparse 160 GB disk.
`Let2Drv('D')->size;` reported 134215680 sectors. After a cold boot
`Type("LARGE.TXT");` returned the five bytes written before shutdown.

The physical iMac8,1 booted the image from its internal SATA drive with
the USB stick removed. The operator reached D:/Home and compiled snippets.
After a restart, the guest registry and a modified snippet were present
in the image. Linux's read-only FAT checker flagged the parent entry in
`/Tmp`. For a child of the root, `Kernel/BlkDev/FileSysFAT.HC` records the
root cluster in `..`, as does the guest. Keep a backup before using host
filesystem tools on a guest image.

Use a clean filesystem with a verified backup. A broken or cross-linked
parent filesystem can invalidate the allocation information. Keep exclusive
access to the image while the guest runs. If the image is fragmented, the
loader stops. The live USB can still boot independently.

For a VM check, use a disposable GPT disk with a FAT32 EFI partition.
Place the application at `/EFI/BOOT/BOOTX64.EFI` and the image at the
root. VMware Workstation 17.6.4 booted this disk on SATA 0:0 with EFI,
one CPU, 1024 MiB of RAM and 3D disabled. The serial log showed the
image mount and reached the 64-bit kernel after Adam startup.

For the QEMU check below, replace both disk definitions with
`-drive format=raw,file=persist.img` and keep the Q35 controller and
USB options. In QEMU 8.2.2 the guest opened D:/Home, listed Sup1, Sup2,
Sup3 and Supplemental, and wrote a file with
`FileWrite("OK.TXT","TEST42",6);`. After a cold boot
`Type("OK.TXT");` printed `TEST42`.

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
