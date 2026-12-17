# IDE addressing

In TempleOS, `Kernel/BlkDev/DskATA.HC` checks IDENTIFY word 86 in
`ATAReadNativeMax`. `ATABlkSel` sends the high count and address bytes
first when `BDF_EXT_SIZE` is set. `ATAReadBlks` and `ATAWriteBlks` then
use the extended multiple-sector commands.

UnholyOS uses the accessible sector count from IDENTIFY words 100 through
103 when words 83 and 86 report 48-bit addressing. The 28-bit path uses
words 60 and 61. The driver leaves the device's address limit alone.
Unlike `ATAInit` in the reference, it never issues SET MAX to expose
sectors hidden by the drive. Both paths require 512-byte logical sectors.

`BlkDevAdd` uses the same IDENTIFY response for capacity and the model
and serial number. It keeps the whole drive size in 64 bits, including
when a drive starts at a nonzero offset. MBR entries retain their
32-bit offsets and lengths. The AHCI and USB drivers keep their own
address limits.

The PIO driver uses READ MULTIPLE and WRITE MULTIPLE when IDENTIFY
word 59 reports an active setting. Before the record is available, with
multiple mode disabled, or on retry after a possible controller reset,
it uses READ SECTORS and WRITE SECTORS with the same address width.

## Reproduce the checks

`make -j4 test-ata-whole-device` runs two HolyC programs on private
raw IDE disks. `AtaWholeProbe.HC` checks a 12,000-sector disk twice,
including a cold boot. `AtaLBA48Probe.HC` uses a sparse file in
`/tmp` with 4,294,967,552 sectors. The host filesystem must support
files slightly larger than 2 TiB. The test writes 130 sectors starting
at LBA 0x0FFFFFFF, writes the last sector, catches a two-sector write
past the end and remounts the drive. The host checks the data, adjacent
sectors and low addresses that a truncated transfer would overwrite.
`make -j4 test-ata-recovery` injects separate read and write errors.

The large-disk test printed `ATA LBA48 3F` on VMware Workstation 17.6.4
with BIOS, one CPU, 1 GiB of RAM, the disk on IDE 0:0 and
`build/ata-lba48-test.iso` on IDE 1:0. QEMU 8.2.2 gave the same result.
For a QEMU command trace, use a fresh scratch disk with the marker bytes
from `Linux/TestATAWhole.hpp` and stop after the serial result.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -rtc clock=rt \
  -boot d -cdrom build/ata-lba48-test.iso \
  -drive file=owned.img,if=ide,index=0,format=raw,snapshot=off \
  -display none -monitor none -serial file:serial.log \
  -trace enable=ide_bus_exec_cmd,file=ata.log -no-reboot
```

The trace showed commands 0x29 and 0x39. On the small image, both
stock TempleOS and UnholyOS printed `Whole ATA device 0F` on each boot
in the same QEMU configuration. The large-disk result covers UnholyOS
in the two VMs. Physical IDE hardware and stock TempleOS on the large
image remain unverified.
