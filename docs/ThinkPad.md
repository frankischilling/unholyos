# ThinkPad W541

The legacy BIOS build uses the Intel SATA controller in AHCI mode.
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
matching 136314880-sector extent. Chainload the volume boot sector.

Terry A. Davis's `Adam/Opt/Boot/BootHD.HC` reads the kernel by absolute
disk sector. The builder sets that address and the hidden sector count
in the FAT32 boot record. Moving the volume requires rebuilding it.
The BIOS extension to `Kernel/BlkDev/DskAddDev.HC` selects the partition
at the configured address on the first active AHCI disk. It checks primary
partition bounds and overlaps, the boot signature, label, start and size
before mounting C. The driver limits writes to this partition. Extended
partitions and GPT require another boot path.

The BIOS supplies the usable RAM map. Startup reports that total and the
number of processors that joined the scheduler on the serial console.
The built-in keyboard and pointing devices use the existing i8042 path.

The W541 reserves memory below the usual 2 GiB code heap limit.
`BlkPoolsInit` in `Kernel/Mem/BlkPool.HC` assumes that the code heap
is contiguous. The AHCI build stops it at the end of the usable E820
range containing 16 MiB. Higher usable ranges go to the data heap.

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

## Camera and sound

The integrated 04f2:b39a camera uses USB 2 port 12 on the Intel 8c31
controller. `WebCamStart` takes ownership of xHCI on demand and resets
the controller. Other xHCI devices can lose their connections.
The W541 reports HCSPARAMS2 value 0x84000054. The driver supplies
sixteen 4 KiB scratchpad pages through the first entry of the device
context base address array before starting the controller. The
driver selects YUY2 format 1, frame 3 and the smallest alternate setting
that can carry the negotiated payload. `WebCamRead` returns 320 by 240
BGR frames. The BIOS preview uses a 4 by 4 dither pattern to mix
the standard colors from `Adam/Gr/GrPalette.HC` without changing
the desktop palette. Near-neutral pixels use the four gray levels.
The preview conversion in `Adam/Gr/GrScrn.UCPP` leaves the BGR
frames intact. Run `#include "WebCam.HC"`
in the Home directory to open the preview and press a key in its window
to close it.

On BIOS builds, the window manager also polls the camera inside
`WinMgrSleep` during border drags, resizing and menu navigation.
The transfer ring queues 1022 high-speed intervals, about 128 ms.
One entry stays free. The driver changes the link cycle only after
the controller has completed a transfer on the next lap.
If the ring runs dry, the driver drops the incomplete frame and
resumes at the next queued buffer. A delayed refresh checks for
completed frames before checking the frame timeout. After one second
without a new frame during streaming, the driver stops the video
endpoint, refills its ring and resumes at the first buffer. The first
frame on startup or after recovery gets four seconds. A second timeout
without a complete frame closes the stream. The terminal reports any
restarts and the reason for an unexpected stop above the frame count.

For setup errors, steps 30 through 33 cover PCI identification,
register bounds and scratchpad allocation. Steps 34 through 36 check
the capability list, BIOS ownership and USB 2 port mapping. Steps
37 through 40 stop, reset and start the controller. Steps 41 and 42
check the connection and port reset. Steps 43 and 44 enable the slot
and address the camera. Steps 4 through 9 read descriptors, negotiate
the video format and configure the stream.

## Processor activity

`CPURep(TRUE);` runs a worker on each online processor for two seconds.
Check each row for context switches and elapsed cycles. The desktop
samples idle ticks every quarter second. As in Terry A. Davis's
`Adam/WinMgr.HC` and `Adam/WallPaper.HC`, the displayed load runs
from 1% to 99%. An idle processor can show 1% for many samples.

## Audio

The extension to `Kernel/KMisc.HC` mirrors the speaker timer period to
the ALC3232 audio codec. The W541 route uses mixer 0x0C, speaker pin
0x14 and headphone pin 0x15. The microphone API selects pin 0x12 on ADC 9.

Run `make test-ahci test-hda test-usb-hid test-kernel-cfg` for the host
checks. VMware can exercise BIOS startup and the SATA disk. Camera frames,
jack detection, microphone capture and the built-in pointing devices need
physical testing.
