# UnholyOS AKA BlasphemyOS

UnholyOS is a freestanding C++20 and x86 assembly rewrite of TempleOS. The goal is to reproduce its architecture, desktop, file formats, and runtime behavior, including the ability to compile and run unmodified HolyC programs in the guest.

![UnholyOS running in QEMU with two HolyC terminals. The left terminal evaluates 1+2 and displays 3.](docs/unholyos.png)

Terry A. Davis wrote TempleOS. The rewrite uses the pinned TempleOS source and matching runtime behavior as its reference. [Reference source](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c)

See [Booting from DVD](docs/Boot.md) and [Booting from a hard drive](docs/HDBoot.md) for builds and QEMU commands. The [development milestones](docs/Development.md) cover the rewrite through self-hosting. The [DolDoc boot guide](Doc/Boot.DD) uses the native document format.

[HolyC syntax highlighting for VS Code](tools/vscode-holyc/README.md)
