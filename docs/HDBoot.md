# Booting from a hard drive

Build a standalone image with GNU Make, GCC or Clang, GNU binutils, and NASM.
Start a PC VM with a primary-master IDE disk, one vCPU, and 512 MiB of RAM.
Select **1. Drive D** in the BIOS boot menu.

```sh
make -j4 --output-sync=target hard-drive
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -boot c \
  -drive file=build/unholyos-hd.img,if=ide,index=0,format=raw,snapshot=on
```

The drive contains a FAT32 partition at sector 2048. The desktop opens at
`D:/Home>`. With QEMU's `snapshot=on`, guest disk writes go to a temporary
overlay. The image has 68,699,136 logical bytes and is sparse on the host.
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
offsets after each loader template. `Linux/MakeFAT32.cpp` uses these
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

`Kernel/BlkDev/DskAddDev.cpp::BootHDMount` registers the compiled ATA
device and selects the boot drive. That device is writable. The loader
handoff still uses zero for `SYS_BOOT_BLK`, so the compiled `Mount2`
equivalent supplies the ports, unit, and partition. `Kernel/KMain.cpp`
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

The host build prepares the image. A guest port of `BootHDIns`,
`BootMHDIns`, and the native rebuild they use remains open. The runtime
comparison covers this FAT32 partition and BIOS IDE configuration.
