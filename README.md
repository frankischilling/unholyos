# UnholyOS AKA BlasphemyOS

UnholyOS is a freestanding C++20 and x86 assembly rewrite of TempleOS. The goal is to reproduce its architecture, desktop, file formats, and runtime behavior, including the ability to compile and run unmodified HolyC programs in the guest.

![UnholyOS running in QEMU with two HolyC terminals. The left terminal evaluates 1+2 and displays 3.](docs/unholyos.png)

Terry A. Davis wrote TempleOS. The rewrite uses the pinned TempleOS source and matching runtime behavior as its reference. [Reference source](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c)

VMware Workstation is the default for interactive use. Run `make run` from Linux or WSL to boot the DVD, or `make run-vmware-hd` for a persistent C drive. QEMU remains available with `make run-qemu` and runs the automated boot tests.

See [VMware setup](docs/VMware.md), [DVD boot](docs/Boot.md) and [hard-drive boot](docs/HDBoot.md). The [development guide](docs/Development.md) covers UnholyC++, HolyC and the milestones through self-hosting. The [DolDoc boot guide](Doc/Boot.DD) uses the native document format.

The DVD and hard disk include [optional HolyC aliases for `cd`, `del` and `ed`](docs/Snippets.md) in `~/Snippets`.

[HolyC syntax highlighting for VS Code](tools/vscode-holyc/README.md)
