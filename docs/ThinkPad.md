# ThinkPad W541

The W541 boots from its SATA SSD in legacy BIOS mode. The tested laptop
used GRUB to chainload UnholyOS alongside Arch Linux. Arch remained the
default. UnholyOS opens a HolyC terminal at `C:/Home>`. Press **F1** and
choose **ThinkPad W541**, or run `Ed("::/Doc/ThinkPad.DD");` to open the
[guest guide](../Doc/ThinkPad.DD).

## Hardware coverage

These results come from a physical W541. The camera driver checks the
controller, subsystem, port and USB IDs. Other W541 configurations may differ.

| Device | What worked on the laptop |
| --- | --- |
| Core i7-4710MQ | All four cores and eight hardware threads ran the processor test. |
| 16 GiB DDR3L | The desktop reported about 15.4 GiB free after startup. Firmware and the running system use some memory. |
| Intel QM87 AHCI and Samsung SATA SSD | Boot, reads and persistent writes worked on the 65 GiB FAT32 C drive. |
| Internal panel | The 640 × 480, 16-color VGA desktop appeared on the 1920 × 1080 panel. |
| Built-in input | Typing, touchpad movement and the TrackPoint worked through i8042. Both pointers use relative PS/2 mode. |
| Realtek ALC3232 | Audio output worked. Headphone switching and microphone capture still need physical checks. |
| Integrated USB camera | The 320 × 240 preview showed corrected colors and shadows. Video stayed live through several minutes of idle time and window moves. |

The W541 build lacks native drivers for the Intel I217-LM Ethernet adapter
and TPM 1.2. It also lacks GPU acceleration,
Wi-Fi, Bluetooth, battery reporting, fingerprint and SD reader support.
The webcam uses a dedicated xHCI path. It does not enable other USB devices.

## SATA DVD drive

Boot from the SSD. Run `ATARep;` and press **p**. The AHCI rows show the
port, drive letter and model. Run `DrvRep;` to see the registered drives.
The first SATA optical drive normally gets **T**, even with the tray empty.
If it is missing, run `MountIDEAuto; DrvRep;` to scan again. A count of
zero can mean the drive already has a letter.

Insert the disc, let it spin up and use the assigned letter.

```c
DskChg('T');
Dir;
```

Close disc files and unmount any images backed by the DVD. Return to the
SSD with `Drv('C');`. Press the tray button or run `DVDEject('T');`.
This BIOS AHCI command unlocks the tray and asks the drive to open it.
It returns true if the drive accepted the request. It refuses to eject
the current drive or a disc backing a mounted image. The letter stays
assigned. Repeat `DskChg('T');` after replacing the disc. An empty tray,
a read error and an unsupported filesystem have separate diagnostics.

The BIOS AHCI build reads RedSea, Joliet and primary ISO 9660 directories
on media with 2,048-byte sectors. A DVD with both UDF and ISO 9660 can
expose `VIDEO_TS` through its ISO directory. UDF-only discs, video playback
and burning are outside this driver.

The AHCI rows extend Terry A. Davis's `Kernel/BlkDev/DskATAId.HC` report.
Only IDE devices supply numbered I/O port hints to `ATAMount`. The optical
port has a separate command list and DMA buffer. Its ATAPI packets feed the
existing `Kernel/BlkDev/DskCDDVD.HC` volume selection logic. On this build,
`ISOInit` also accepts a primary ISO directory when there is no usable
supplementary descriptor. `FileSysISO.HC` uses Joliet pairs in the original.
The primary directory uses single-byte names.

## Build the disk image

Use legacy BIOS boot with the Intel SATA controller in AHCI mode.
Choose the first sector of the intended primary MBR partition when building.
For example, this command produces a sparse disk image with a 65 GiB FAT32
volume at sector 2048.

```sh
make -j12 --output-sync=target ahci-hd AHCI_BOOT_LBA=2048
```

The output is `build/ahci-2048/unholyos-hd.img`. A higher start sector
increases the logical image size. Use a filesystem that supports sparse
files. The image contains a standalone MBR. On a shared disk, preserve the
existing MBR and boot manager. Only the partition contents belong in the
matching 136,314,880-sector extent. Chainload the volume boot sector.

**Do not write the whole image over a shared disk.** Back up the disk
before changing partitions. For an existing layout, replace `2048` with
the actual first 512-byte sector of the reserved partition, at least
2048. The image directory name changes with that value. The target must
be a primary MBR partition of type `0x0B` or `0x0C`. Leave the other
partitions and the existing bootloader intact. The build command creates
an image file and makes no changes to the laptop.

Terry A. Davis's `Adam/Opt/Boot/BootHD.HC` reads the kernel by absolute
disk sector. The builder sets that address and the hidden sector count
in the FAT32 boot record. Moving the volume requires rebuilding it.
The BIOS extension to `Kernel/BlkDev/DskAddDev.HC` selects the partition
at the configured address on the first active AHCI disk. It checks primary
partition bounds and overlaps, the boot signature, label, start and size
before mounting C. The driver limits writes to this partition. Extended
partitions and GPT require another boot path.

On the serial console, `AHCI mounted BIOS boot partition` confirms the
mount. For `AHCI boot partition rejected`, check the start sector, size,
partition type, non-overlapping layout and `UNHOLYOS` volume label against
the image before attempting another installation.

## BIOS startup and input

The BIOS supplies the usable RAM map. Startup reports that total and the
number of processors that joined the scheduler on the serial console.
The built-in keyboard and pointing devices use the existing i8042 path.

The W541 reserves memory below the usual 2 GiB code heap limit.
`BlkPoolsInit` in `Kernel/Mem/BlkPool.HC` assumes that the code heap
is contiguous. The AHCI build stops it at the end of the usable E820
range containing 16 MiB. Higher usable ranges go to the data heap.

On systems with at most 2 GiB of RAM, the two heaps normally share
one pool. When a firmware reservation splits usable RAM, the BIOS AHCI
build caps the code pool at half the usable memory or the first hole,
whichever comes first. This leaves room for data below the hole.
VMware Workstation 17.6.4 with 1 GiB of RAM left only 1 MiB above its
ACPI reservation. With that range alone, the kernel could not allocate
the interrupt stacks. The split let the same guest mount the SATA boot
partition with one and four processors.

The AHCI version of `BHD_CODE` in `Adam/Opt/Boot/BootHD.HC` keeps
the BIOS stack below the kernel and aligns the disk address packet.
The first message is `UnholyOS reading kernel`. In `Kernel/KStart16.HC`,
`CORE0_16BIT_INIT` tries legacy VGA mode 12h if VBE rejects that mode.
It displays `UnholyOS BIOS memory map` before reading E820.
The AHCI build skips the BIOS32 service calls in `Kernel/KStart32.HC`
and uses the PCI configuration ports for `Kernel/PCIBIOS.HC` requests.
If startup stops, record the last message on the panel.

The keyboard keeps the translated scan set used by the BIOS menu.
`KbdInit` in `Kernel/SerialDev/Keyboard.HC` enables scanning without
requiring the embedded controller to accept a scan set change.
`MsHardRst` in `Kernel/SerialDev/Mouse.HC` waits up to two seconds for
the auxiliary self-test and asks for three-byte relative packets.
`KbdMsHndlr` checks both ports on each window manager pass, including
after an interrupt has arrived. This path does not use SMBus or expose
multi-finger gestures.

## Restart

Save your work, then enter `Reboot;`. The ThinkPad's ACPI FADT describes
the Intel reset register at I/O port `0xCF9` with reset value `0x06`.
On the W541 BIOS AHCI build, the driver uses that register after halting
the other CPUs. The reset should return to firmware and then GRUB.

## Camera

Opening the camera resets the xHCI controller and may disconnect other
USB devices. Finish any transfers first. At `C:/Home>`, choose one command.

| Command | Result |
| --- | --- |
| `#include "WebCam.HC"` | Opens the bordered **iSight** window. Use the X to close it while your terminal stays available. |
| `ISightPreview;` | Opens the same window. If the stream stops, the window shows the counters. |

Use `CTask *camera=WebCamWindow(OFF);` to open without a border. Run
`WinBorder(ON,camera);` to bring back the close button.

Use normal screen zoom. To check stability, leave the picture idle for
several minutes, then drag and resize the window. If it stops, record
the reason, status, frame count, USB errors and any stream restarts.
`MacInfo` returns -1 on BIOS boots. See the [camera API](../Doc/WebCam.DD)
for reading frames and saving still images.

The integrated 04f2:b39a camera uses USB 2 port 12 on the Intel 8c31
controller (PCI 8086:8c31, subsystem 17aa:2211).
The W541 reports HCSPARAMS2 value 0x84000054. The driver supplies
sixteen 4 KiB scratchpad pages through the first entry of the device
context base address array before starting the controller. The
driver selects YUY2 format 1, frame 3 and the smallest alternate setting
that can carry the negotiated payload. `WebCamRead` returns 320 by 240
BGR frames. The BIOS preview uses a 4 by 4 dither pattern to mix
the standard colors from `Adam/Gr/GrPalette.HC` without changing
the desktop palette. Near-neutral pixels use the four gray levels.
The preview conversion in `Adam/Gr/GrScrn.UCPP` leaves the BGR
frames intact.

On the BIOS AHCI build, the window manager also polls the camera inside
`WinMgrSleep` during border drags, resizing and menu navigation.
The transfer ring queues 1022 high-speed intervals, about 128 ms.
One entry stays free. The driver changes the link cycle only after
the controller has completed a transfer on the next lap.
If the ring runs dry, the driver drops the incomplete frame and
resumes at the next queued buffer. A delayed refresh checks for
completed frames before checking the frame timeout. After one second
without a new frame during streaming, the driver stops the video
endpoint, refills its ring and resumes at the first buffer. The first
frame on startup or after recovery gets four seconds. If the first
frame never arrives, the driver tries the same restart. A second timeout
without a complete frame closes the stream. The terminal reports any
restarts and the reason for an unexpected stop above the frame count.

For setup errors, steps 1 and 2 indicate an existing allocation or a
buffer allocation failure. Steps 30 through 33 cover PCI identification,
register bounds and scratchpad allocation. Steps 34 through 36 check
the capability list, BIOS ownership and USB 2 port mapping. Steps
37 through 40 stop, reset and start the controller. Steps 41 and 42
check the connection and port reset. Steps 43 and 44 enable the slot
and address the camera. Steps 4 through 9 read descriptors, negotiate
the video format and configure the stream.

At step 41, status `000002A0` means that USB 2 port 12 has power and
is waiting for a device. The controller has yet to detect a connection.
The driver samples the port every 25 ms and requires 100 ms of stable
connection before resetting the port. If the camera is missing at startup,
the driver checks for the Lenovo TP-GN firmware's embedded-controller table.
On matching hardware it enables the internal USB hub power bit used by
the firmware's `PUBS` power resource, leaving the rest of the register
intact. It also follows the firmware's `SXHC` handoff on an empty camera
port. It enables the LPC setting and routes the supported shared USB 3
ports before the USB 2 ports. The handoff can disconnect devices on the
companion USB controllers. If the port stays empty in RxDetect, the driver
tries a logical port power cycle. The ThinkPad's Intel controller reports
HCCPARAMS1 `0x200077C1`, so this cycle cannot switch off VBUS independently.
The driver confirms the logical off state before re-enabling detection.
For a port that can switch controllers, a second retry hands it to the
companion controller for 200 ms and then back to xHCI. It checks both
transitions and preserves the other routing bits. The full wait is about
six seconds. Step 41 reports the port state before controller reset, after
startup and when the logical power-off was requested. The hub power line
shows the embedded-controller byte before and after the request. A value
of -1 means the driver could not read that state. Step 45 reports a camera
port routing transition that did not take effect. Step 46 reports a failed
shared-port handoff.

To check startup, open `ISightPreview;`, confirm that
the picture moves, press a key to stop and run it again. If either
attempt fails, record the step, status and whether the machine started
from power off or restarted from another OS. In Linux,
`lsusb -d 04f2:b39a` checks whether the camera is present without
starting a video stream. Use `lsusb -t` to check its controller and port.

## Processor activity

`CPURep(TRUE);` runs a worker on each online processor for two seconds.
Check each row for context switches and elapsed cycles. The desktop
samples idle ticks every quarter second. As in Terry A. Davis's
`Adam/WinMgr.HC` and `Adam/WallPaper.HC`, the displayed load runs
from 1% to 99%. An idle processor can show 1% for many samples.

## Audio

Run `Beep(60);` for a short tone. Check `IsMute;` if it is silent.
The extension to `Kernel/KMisc.HC` mirrors the speaker timer period to
the ALC3232 audio codec. The W541 route uses mixer 0x0C, speaker pin
0x14 and headphone pin 0x15. The microphone API selects pin 0x12 on ADC 9.

## Verification

Run `make test-ahci test-hda test-usb-hid test-kernel-cfg test-efi-screen`
for the host checks. These include partition bounds, PS/2 setup, video
transfer ring wraparound, incomplete frames and the VGA preview palette.
The USB tests also simulate a late or intermittent connection, a port
that stays empty, power and routing retries, a rejected routing change,
reset and overcurrent.

VMware Workstation 17.6.4 booted the GRUB chainloader with legacy BIOS,
SATA, eight virtual CPUs and 16 GiB. USB and sound were disabled in that
VM. On the laptop, the [updated driver](https://github.com/frankischilling/unholyos/pull/1028)
ran the direct preview for about 70 seconds until manual close, followed
by the longer windowed test above. No restart count was recorded.

### Camera startup and reopen

On December 17, 2026, the same W541 reported
`Webcam setup 41 status 000002A0` after about 1.5 seconds on build
`005b68f9`. Arch Linux then
detected the integrated camera on USB 2 port 12 at 480 Mb/s. After
installing [the connection fix](https://github.com/frankischilling/unholyos/pull/1031)
(`a12d82ce`) and rebooting from Arch, the operator saw live video on
the first launch and again after closing and reopening the preview.
The test did not establish whether the power retry ran. Startup from
a cold boot remains unverified.
