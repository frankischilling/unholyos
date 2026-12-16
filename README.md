# UnholyOS

UnholyOS, also called BlasphemyOS, is a freestanding C++20 and x86-64 assembly rewrite of Terry A. Davis's TempleOS. It boots into the familiar 640 × 480 desktop with a native HolyC compiler and DolDoc editor. On supported hardware, you can boot with UEFI, plug in a FAT32 USB stick, and open a live preview from an iMac's built-in camera.

![UnholyOS desktop running in QEMU, with a HolyC terminal evaluating 1+2](docs/unholyos.png)

[What changed from TempleOS](UnholyOS-features.md) · [Run UnholyOS](#run-unholyos) · [Development](docs/Development.md)

## What UnholyOS adds

### Boot and hardware

- **UEFI and BIOS.** Boot a live DVD or use a persistent disk. On EFI, switch between a centered desktop and full-panel stretch with **Ctrl+Alt+W**. Use **Ctrl+Alt+Y** to dim the output. The drawing surface stays at 640 × 480. [EFI and iMac guide](docs/iMac.md)
- **USB and SATA.** Supported Intel controllers can handle wired USB keyboards and mice, including wheel input and reconnects. Read and write supported directly attached MBR FAT32 sticks. EFI builds add AHCI disk access and read-only mounting for eligible GPT FAT32 data partitions. [Storage and device limits](Doc/MacStorage.DD)
- **Data discs.** Read supported Joliet discs and create ISO9660/Joliet images inside the guest, with optional El Torito boot data. The stock RedSea ISO workflow is still available. [ISO authoring](docs/ISO9660.md)
- **Sound and camera.** On supported Intel HDA hardware, `Snd` and `Beep` can play through speakers, and `HDMicRead` captures audio into memory. The built-in iSight on the iMac8,1 has a resizable color preview, 320 × 240 frame access from HolyC, and BMP snapshots through Photo Booth. [Audio](Doc/MacAudio.DD) · [Camera](Doc/WebCam.DD)

### Working in the guest

- **Paste from the host.** With the host helper connected, **Ctrl+Shift+V** pastes up to 1 MiB of supported text into the HolyC terminal or DolDoc editor. The guest uses a serial connection over a VMware named pipe or a QEMU loopback socket. [Host Paste setup](docs/HostPaste.md)
- **Browse and edit source.** DolDoc highlights HolyC, C++, UnholyC++, and NASM. Its source links can open both the rewritten code and the bundled original HolyC. [DolDoc source navigation](UnholyOS-features.md#doldoc-editor-and-source-links)
- **Programs on the boot media.** Run NeoFetch for a system summary, load the optional `cd`, `del`, and `ed` aliases from Home, or browse all three original TempleOS supplemental discs. [NeoFetch](Doc/NeoFetch.DD) · [Aliases](docs/Snippets.md) · [Supplemental discs](docs/Supplemental.md)

## Run UnholyOS

Build on Linux or Ubuntu under WSL with GNU Make, GCC or Clang with an x86-64 ELF target, GNU binutils, and NASM. Install VMware Workstation for the default interactive setup, or use QEMU.

```sh
make -j4 --output-sync=target all
make run
```

| Task | Command |
| --- | --- |
| Live DVD in VMware Workstation | `make run` |
| Persistent `C:` drive in VMware | `make run-vmware-hd` |
| Live DVD in QEMU | `make run-qemu` |
| Build EFI media for supported hardware | `make efi` or `make efi-hd` |

[VMware setup](docs/VMware.md) · [QEMU and DVD boot](docs/Boot.md) · [Hard-drive boot](docs/HDBoot.md) · [EFI setup](docs/iMac.md) · [DolDoc boot guide](Doc/Boot.DD)

## Build tools and compatibility

The rewritten kernel, compiler, and Adam runtime use `.UCPP`, `.UHPP`, and assembly sources. UnholyOS compiles HolyC in the guest and has tools for linking ELF objects and packing bootable kernel images. The repository also includes [HolyC syntax highlighting for VS Code](tools/vscode-holyc/README.md).

UnholyOS has compiled the original TempleOS HolyC compiler and kernel inside the guest and booted the resulting DVD. Full compatibility with stock TempleOS remains a goal. Building UnholyOS itself entirely inside the guest still requires native compilation of its C++20 and assembly sources. [Original TempleOS build test](docs/Boot.md#rebuilding-the-original-holyc-kernel-and-compiler) · [Development milestones](docs/Development.md) · [Rewrite audit](docs/RewriteAudit.md)

## Credits

Terry A. Davis wrote TempleOS. UnholyOS uses the pinned final TempleOS source and its runtime behavior as the compatibility reference. [TempleOS source](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c)
