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

## Camera and sound

The integrated 04f2:b39a camera uses USB 2 port 12 on the Intel 8c31
controller. `WebCamStart` takes ownership of xHCI on demand and resets
the controller. Other xHCI devices can lose their connections. The
driver selects YUY2 format 1, frame 3 and the smallest alternate setting
that can carry the negotiated payload. `WebCamRead` returns 320 by 240
BGR frames. Preview uses the VGA palette. Run `#include "WebCam.HC"`
in the Home directory to open the preview and press a key in its window
to close it.

The extension to `Kernel/KMisc.HC` mirrors the speaker timer period to
the ALC3232 audio codec. The W541 route uses mixer 0x0C, speaker pin
0x14 and headphone pin 0x15. The microphone API selects pin 0x12 on ADC 9.

Run `make test-ahci test-hda test-usb-hid test-kernel-cfg` for the host
checks. VMware can exercise BIOS startup and the SATA disk. Camera frames,
jack detection, microphone capture and the built-in pointing devices need
physical testing.
