# UnholyOS and TempleOS

UnholyOS is a freestanding C++20 and x86 assembly rewrite of Terry A. Davis's TempleOS. The familiar parts are still there. You work in a HolyC terminal on a 640 × 480 desktop, edit DolDoc files, and run classic TempleOS programs and demos. The biggest additions are in the hardware it can use, the way files and text reach the guest, and the tools available to build and inspect the system.

This comparison covers UnholyOS through [`a18b9043`](https://github.com/frankischilling/unholyos/commit/a18b90436d17a9d7ec69b12057339e44589106f0) and the [final TempleOS source snapshot](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/Features.DD). Hardware and VM results come from the linked project records.

## Boot and display

Stock TempleOS starts through BIOS and can boot from a DVD or a hard disk. UnholyOS keeps those paths and adds x86-64 UEFI boot. The live EFI loader carries the DVD image with it, mounts that image read-only, and gives you a temporary RedSea RAM disk. The persistent EFI build boots from a prepared disk image on an AHCI drive. That image can live in the EFI system partition or in a dedicated GPT partition. Files saved to the persistent boot volume survive a restart.

On EFI, UnholyOS can draw through GOP or the Apple framebuffer. The desktop still draws at 640 × 480. **Ctrl+Alt+W** switches between the centered desktop and a stretched view. Stretch fills the panel, so a widescreen display can make circles look wider. **Ctrl+Alt+Y** cycles through software dimming levels by scaling the output colors. The panel backlight stays at its current setting. [EFI boot and disk setup](https://github.com/frankischilling/unholyos/blob/main/docs/iMac.md) · [Display controls](https://github.com/frankischilling/unholyos/blob/main/Doc/MacInput.DD)

## ThinkPad W541

The [W541 BIOS build](docs/ThinkPad.md) boots directly from a 65 GiB FAT32 partition on the Intel QM87 SATA controller in AHCI mode. On the test machine, GRUB chainloaded the volume alongside Linux. All eight threads of the four-core i7-4710MQ ran work in `CPURep(TRUE);`. The desktop reported about 15.4 GiB free from 16 GiB installed.

The built-in keyboard, touchpad and TrackPoint use the i8042 controller. Both pointers work in relative PS/2 mode. The Realtek ALC3232 played sound. The built-in webcam streams through Intel xHCI. The preview uses the desktop's 16 colors while HolyC programs can read the full 320 × 240 BGR frame. [Guest hardware guide](Doc/ThinkPad.DD) · [Webcam tests](https://github.com/frankischilling/unholyos/pull/1028)

## USB keyboards and mice

Stock TempleOS relied on the machine's legacy mode for USB keyboards and mice. UnholyOS can talk to supported wired USB devices directly through Intel UHCI controllers. A supported mouse can send wheel events, a keyboard can receive LED updates, and held keys and buttons are released when a device disconnects. The guest can detect a replacement after boot.

Input devices can attach directly or through one level of full-speed hubs. Direct ports take priority if more than one device of the same kind is present. The project documents tests with emulated USB devices and with wired input on an iMac8,1. [USB input and hardware checks](https://github.com/frankischilling/unholyos/blob/main/docs/iMac.md#boot-and-driver-differences)

## USB drives, SATA and GPT

FAT32 itself was already available in TempleOS. UnholyOS extends where you can use it. Run `MountIDEAuto` to look for a supported USB stick after boot. A directly connected stick with a primary MBR FAT32 partition and 512-byte sectors can be read and written through supported Intel UHCI or EHCI controllers. A connection change invalidates stale device references, so an old file handle cannot write to a replacement stick. Storage behind a hub is outside the documented support.

On EFI, UnholyOS also probes supported AHCI disks. The GPT data-volume path can mount eligible FAT32 partitions on supported SATA and USB devices in read-only mode. It skips EFI system partitions and hidden volumes. The dedicated GPT boot container is a separate path and can hold writable UnholyOS files. [USB storage](https://github.com/frankischilling/unholyos/blob/main/docs/iMac.md#usb-storage) · [AHCI support](https://github.com/frankischilling/unholyos/pull/994) · [GPT data volumes](https://github.com/frankischilling/unholyos/pull/1008)

## DVDs and ISO images

TempleOS already supported ATAPI DVD access and could make bootable RedSea ISOs. UnholyOS adds read-only Joliet mounting for supported data discs. In the guest, `ISO9660ISO` builds an image with ISO9660 and Joliet directory trees. If you supply the appropriate boot stage, it can include an El Torito boot entry. Joliet filenames still follow the guest's single-byte filename rules. General ISO9660 mounting remains incomplete. [Joliet reader](https://github.com/frankischilling/unholyos/pull/706) · [ISO authoring](https://github.com/frankischilling/unholyos/blob/main/docs/ISO9660.md)

## Sound and microphone

Stock TempleOS uses the PC speaker. UnholyOS can also send the same `Snd` and `Beep` notes to supported Intel HDA hardware. On the documented iMac, the Realtek codec checks the headphone jack when a new note starts. HolyC programs can call `HDMicRead` to capture a bounded chunk of 48 kHz stereo PCM directly into memory.

The project's tests recorded a tone and read microphone frames in QEMU. The iMac's built-in speakers also played the test tone. Physical headphone switching and microphone levels have separate verification gaps. [Intel HDA changes and tests](https://github.com/frankischilling/unholyos/pull/1001) · [Audio guide](https://github.com/frankischilling/unholyos/blob/main/Doc/MacAudio.DD)

## Webcams, Photo Booth and hardware APIs

On the iMac8,1, the built-in iSight can show a color preview in its own resizable window. The preview keeps its 4:3 proportions as the window changes size. HolyC can start or stop capture, show or hide the preview, and read a 320 × 240 BGR frame. `WebCamSnap.HC` and `PhotoBooth.HC` save a still image as a BMP. `WebCamMeter.HC` reads brightness from the picture.

`MacInfo` reports EFI display dimensions and usable RAM, USB keyboard and mouse state, mounted drive type, audio codec and jack state, and camera status. `Mac.HC` adds helpers for finding drives, waiting for frames, sampling pixels, and saving BMPs. The project records a live preview on the iMac. Later API and image-saving checks include VM tests with synthetic frames. [Camera guide](https://github.com/frankischilling/unholyos/blob/main/Doc/WebCam.DD) · [Live preview evidence](https://github.com/frankischilling/unholyos/pull/1013) · [HolyC driver APIs](https://github.com/frankischilling/unholyos/pull/1015)

## Paste text from the host

TempleOS has a clipboard inside the guest. UnholyOS keeps those shortcuts and adds **Ctrl+Shift+V** for text from the host. The host helper talks to the guest's second serial port. VMware can connect it through a Windows named pipe, and QEMU can use a loopback socket. A Linux host can feed the helper text on standard input.

The current limit is **1 MiB** of printable ASCII, tabs, and line breaks after normalization. Dollar signs arrive as literal text, which matters when you paste HolyC or DolDoc. Text pasted at the HolyC prompt stays there for review before you run it. Use the editor when the text is longer than the terminal's scrollback can hold. [Host Paste setup](https://github.com/frankischilling/unholyos/blob/main/docs/HostPaste.md) · [1 MiB transfer limit](https://github.com/frankischilling/unholyos/pull/1019)

## DolDoc editor and source links

TempleOS already had DolDoc, embedded sprites, autocomplete, and jump-to-source. UnholyOS extends the editor to highlight C++, UnholyC++, and NASM source. It can open compressed `.UCPP.Z` and `.UHPP.Z` files, preserve literal dollar signs in source views, and include these extensions in the `+S` source filter.

The rewritten system has both native C++ and assembly files and original HolyC files. The build generates a DolDoc index so a help link or symbol lookup can reach the appropriate source. Recent checks compared the resolved line numbers of selected functions with stock TempleOS. [Source highlighting](https://github.com/frankischilling/unholyos/pull/870) · [Navigation](https://github.com/frankischilling/unholyos/pull/1017) · [Symbol line tests](https://github.com/frankischilling/unholyos/pull/1018)

## Included software

**NeoFetch** prints a color system summary in the HolyC terminal. The optional **cd**, **del**, and **ed** aliases ship in Home and take effect when you load them. The iMac utilities include a drive list, webcam preview and snapshots, Photo Booth, a brightness meter, and a display stretch shortcut.

The DVD and hard-drive images include all three original TempleOS supplemental discs. The files are available under `/Home/Supplemental` and through the original `~/Sup1`, `~/Sup2`, and `~/Sup3` paths. The change is how those original files are packaged and installed.

The operating system has its own stock-style **Ctrl+D** file manager. The separate **FileManager.HC** in `unholyos-snippets` is the two-pane add-on with compact folder tabs, drive switching, and drag-and-drop copying. [NeoFetch](https://github.com/frankischilling/unholyos/blob/main/Doc/NeoFetch.DD) · [Aliases](https://github.com/frankischilling/unholyos/blob/main/docs/Snippets.md) · [Supplemental media](https://github.com/frankischilling/unholyos/blob/main/docs/Supplemental.md) · [Two-pane File Manager](https://github.com/frankischilling/unholyos-snippets/pull/4)

## HolyC, C++ and the build tools

TempleOS has its own compiler and assembler and can rebuild itself in the guest. UnholyOS rewrites the kernel, compiler and Adam runtime in freestanding C++20 and x86 assembly. The native files use `.UCPP` and `.UHPP`. The guest still reads `.HC` and `.HH` and can compile HolyC immediately or ahead of time into TOSB modules.

On Linux or WSL, GNU Make drives GCC or Clang, NASM, and binutils. The host tools prepare boot media and can convert ELF objects into guest binaries. Make targets set up VMware Workstation or QEMU, including a persistent VMware C drive and a separate stock reference guest. The project also supplies a VS Code extension for HolyC syntax.

The guest linker and kernel packer can take prebuilt C++ and assembly objects, package a bootable DVD, and repeat the link and packaging after a cold boot. A separate compatibility test compiled the **original TempleOS HolyC compiler and kernel** inside UnholyOS and booted the resulting DVD. The remaining self-hosting milestone is to compile **UnholyOS itself** from its C++20, HolyC, and assembly sources inside the guest and repeat the full build with the result. [Development milestones](https://github.com/frankischilling/unholyos/blob/main/docs/Development.md) · [Guest linker and kernel packer](https://github.com/frankischilling/unholyos/pull/804) · [Original TempleOS build test](https://github.com/frankischilling/unholyos/blob/main/docs/Boot.md#rebuilding-the-original-holyc-kernel-and-compiler) · [VMware setup](https://github.com/frankischilling/unholyos/blob/main/docs/VMware.md) · [VS Code extension](https://github.com/frankischilling/unholyos/tree/main/tools/vscode-holyc)

## Changes you may notice only in testing

The FAT32 implementation changes how the guest reads and buffers file data, caches allocation information, handles long names across directory boundaries, and writes small or partial files. Graphics work covers VGA scanlines and byte packing, glyph drawing, line and depth rendering, and composition of overlapping windows. The project measures specific drawing operations and selected game frames, so performance depends on the workload and VM setup.

There are also changes to how windows route input, how tasks are cleaned up, and how secondary CPUs restart. Some fixes restore behavior stock TempleOS already had. A file-manager test, for example, checks that custom HolyC keyboard handlers keep receiving input in both systems. [FAT32 changes](https://github.com/frankischilling/unholyos/blob/main/docs/FAT32StreamRuns.md) · [Graphics comparisons](https://github.com/frankischilling/unholyos/blob/main/docs/GameCatalog.md) · [Task cleanup](https://github.com/frankischilling/unholyos/blob/main/docs/TaskCleanup.md) · [Secondary CPU restart](https://github.com/frankischilling/unholyos/pull/974) · [File Manager key routing](https://github.com/frankischilling/unholyos/pull/966)

## What still needs testing

The camera drivers target the built-in devices on the iMac8,1 and ThinkPad W541. Other USB cameras remain untested. The W541 still needs physical headphone and microphone checks and a driver for its SATA optical drive. Matching the full HolyC language and runtime, all tools and games, and behavior across the supported hardware remains broader than the individual tests reported here. [iMac hardware tracking](https://github.com/frankischilling/unholyos/issues/992) · [W541 limits](docs/ThinkPad.md#hardware-coverage) · [Rewrite audit](docs/RewriteAudit.md)

For source mappings and remaining differences, see the [rewrite audit](docs/RewriteAudit.md) and [source layout](docs/SourceLayout.md).
