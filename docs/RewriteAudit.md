# Rewrite audit

Source reference: TempleOS `c26482bb6ad3f80106d28504ec5db3c6a360732c`.
This inventory is a path comparison, not an implementation percentage. It
counts tracked `.HC` and `.HH` files in the reference, then checks for the
same path or the same basename with a `.cpp`, `.hpp`, `.asm` or `.mk` extension
in UnholyOS. It includes include-only and project-organization files.

| Directory | Reference files | Corresponding paths | Missing paths |
| --- | ---: | ---: | ---: |
| `Kernel` | 76 | 72 | 4 |
| `Compiler` | 33 | 33 | 0 |
| `Adam` | 132 | 111 | 21 |
| `Apps` | 71 | 11 | 60 |
| `Demo` | 203 | 36 | 167 |

A corresponding path can contain a partial translation. Counts do not
establish that a file builds or that an original program runs. Asset,
documentation and distribution files outside this inventory are also
part of the full rewrite.

## Remaining kernel work

- `Kernel/BlkDev/FileSysISO.HC` is present in the reference tree, but is
  not included by `MakeBlkDev.HC`; `KernelA.HH` marks `FSt_ISO9660`
  unsupported. Preserve that active-build distinction rather than
  enabling a general ISO9660 filesystem. Fixed-size contiguous read-only
  and writable RedSea file-backed devices are implemented, including
  contiguous FAT32 files, nested images, optical backing pins, and
  the mounted-image guest ISO builder.
  `DskCache.cpp` now supplies the block cache and drive and device
  locking use task ownership. `DskClus.cpp` supplies cluster traversal, allocation,
  reads and writes, and `DirNew` publishes RedSea and FAT32 directory
  entries. RedSea retains the reference free-extent queue and uses its
  best-fit selection. Drive and device deletion, enabling/disabling, and initial
  disk-change handling are implemented; complete chain ownership,
  recovery after persistent hardware I/O errors, general open-stream lifetime,
  persistent FSInfo ownership, removable-media
  behavior and multi-CPU locking still need work. ATA discovery follows
  extended partition chains, and `Fmt` can initialize mounted logical volumes.
  `DskPrt` can partition a writable ATA device and can obtain a device
  through interactive `Mount(TRUE)`. Guest build configuration and
  general ISO9660 filesystem support remain open.
  `DskCluster.HC` is present in the reference tree but not included by
  its `MakeBlkDev.HC`; the active cluster implementation is `DskClus.HC`.
- `Kernel/KCfg.inc` and `Kernel/KCfg.hpp` implement host-build configuration
  with actual memory, heap, and variable initialization; boot and home drive
  selection; primary IDE discovery; disk cache sizing; and single-CPU startup. The five focused
  boot profiles in [KernelConfiguration.md](KernelConfiguration.md) cover
  default and alternate values, separate data heaps, and text-mode startup.
  The original `KCfg.HC` runs during the
  [guest build of the HolyC kernel](Boot.md#rebuilding-the-original-holyc-kernel-and-compiler)
  and configures a bootable ATAPI DVD. An equivalent interactive build
  configuration for the C++20 kernel and complete drive discovery remain
  outstanding. The host build mirrors the three kernel
  source groups in `Kernel/BlkDev/MakeBlkDev.mk`,
  `Kernel/Mem/MakeMem.mk` and `Kernel/SerialDev/MakeSerialDev.mk`.
  These lists preserve the existing UnholyOS object order.
  The pinned `Kernel/Kernel.PRJ` includes `KMain.HC`. The alternate
  `KEnd.HC` also defines `KMain` and sits outside that project.
  `Kernel/KernelC.HH` still needs its declaration responsibilities
  integrated.
- Review existing scheduler, interrupt, device, memory and exception
  routines against the reference. Single-CPU boot and selected device
  tests do not establish SMP, driver or scheduling parity.

## Remaining compiler and Adam work

- `UAsm.cpp` supplies the last missing corresponding compiler path,
  building immutable opcode-table views at compiler initialization and
  exposing `Ui`, `U` and `Un` through the loaded compiler module. It
  decodes selected integer, control-transfer and x87 forms; complete
  instruction coverage, matching selection and formatting in every
  operand/address-size mode, source links and debugger integration
  still need work. The split backend now has
  corresponding integer and floating instruction-selection files, a
  shared emitter, register-ABI symbol resolution and NASM templates.
  Continue translating the
  intermediate-code, optimization and code-generation pipeline as
  connected work, preserving the reference's representation and ABI.
  `OptPass012.cpp` implements typed simplification and immediate lowering
  in the current indexed expression IR. `OptPass3.cpp` assigns eligible
  frame members to four preserved registers and the backend emits their
  loads, stores and updates. `OptPass4.cpp` folds eligible addresses,
  `OptPass5.cpp` selects simple right operands, and `BackLib.cpp` encodes
  their memory and arithmetic instructions. `OptPass6.cpp` selects a single
  R9 temporary for compatible expression trees; `OptPass789A.cpp` relaxes
  ordinary local branches during repeated layout. Full operand-location
  analysis, register selection, stack layout, remaining backend optimizations
  and reference code-generation parity remain outstanding. R9 is spilled
  and restored around ordinary direct and indirect calls. The new intrinsic
  probes verify selected integer and x87 instructions, their typed metadata,
  exact constant folds and JIT/AOT execution; `SYS_POW` uses the reference
  register ABI and a named module relocation. Template variants, general
  clobber analysis and other intrinsic families remain incomplete. Locked
  and unlocked bit operations, memory swaps, unsigned quotient/remainder
  updates, and port I/O now have native instruction lowering. Source-level
  `_intern` declarations work for the supported opcode and arity set in
  JIT and AOT. Remaining intrinsic opcodes and complete operand-location
  selection are still needed for the original headers and startup.
- Original `Adam/AMath.HC` is included without source changes and runs
  in both native JIT and AOT probes. Kernel floating math entries and
  `Complex` metadata supply its dependencies. This is not yet execution
  of the complete original Adam startup sequence.
- Original `Adam/AMem.HC` also runs unchanged. The non-debug heap
  metadata now includes memory blocks, used/unused allocations, block
  pools, complete heap-controller fields and the free-list arrays.
  Single- and separate-heap checks exercise its allocation accounting,
  membership traversal and lock/interrupt restoration.
- Original `Adam/TaskRep.HC` traverses live CPU and task records with
  the native allocator's counters. The shared probe checks recursive
  task ordering, rendered report contents, interrupt restoration and
  child cleanup. CPU enumeration currently covers the initialized boot
  CPU. The original report's Kill command now executes through the
  public task API. Graphical link activation remains pending.
- `Adam/DevInfo.cpp` restores the three public device reports. The
  standard DVD includes the pinned PCI database, and the memory reports
  read the kernel's live boot and page-table records.
- `Adam/CPURep.cpp` reports clock frequency and samples CPU yields and
  TSC cycles. Adam enters the server loop after terminal startup so it can
  service jobs. Application processors start their own Seth tasks and
  service explicitly assigned jobs. The kernel broadcasts interrupts and
  halts other cores before reboot. Restarting application processors
  within the same boot and routing cross-core faults into the debugger
  remain open.
- `Adam/MakeAdam.cpp` compiles the unchanged `Adam/AExts.HC` declarations
  before the math, training, memory, task-report and ODE sources during ordinary boot.
  The boot probe verifies all 88 declarations resolve to callable entries.
  Child tasks inherit the Adam namespace. Missing and malformed source
  tests verify rollback before the desktop starts.
  The first eight includes of `Adam/Gr/MakeGr.HC` supply the original
  sprite lists and packed classes, bind the five graphics declarations,
  publish the graphics state and display dimensions, and compile the
  original text-base, graphics assembly, palette, and device-context
  routines. Native device contexts and HolyC callers use the original
  standard palette array.
  Later graphics files still run through the partial native providers.
  The original `StartOS.HC`, `MakeAdam.HC`, header declarations and remaining
  startup dependencies still need native execution. `Option` and `GetOption`
  now operate on the current compiler context, including the no-register
  optimization gate, and `HashTablePurge` removes superseded entries in
  its own table. Complete option effects and source header support remain
  outstanding.
- `Adam/DolDoc/DocTree.cpp` implements nested branch lookup, creation,
  replacement, append, file persistence and execution from the actual
  document entries. `DocClipBoard.cpp` supplies inclusive range copy and
  cut and the shared clipboard used by the editor. Both native toolchains
  execute the tree fixture in JIT and AOT mode, including a caught Break
  and read-only media. Clipboard integration in the file manager and
  sprite editor remains outstanding.
- `Adam/ARegistry.cpp` initializes the registry before user startup and
  implements the original branch defaults, execution, counts, writes,
  and appends. The Once queue uses the original branch and run-level
  transitions. The first user terminal runs the home script through
  `XTalk`. The registry's one-time notice uses a modal servant and writes
  the selected suppression bit. `Adam/InsReg.cpp` runs the registration
  form and replays its saved registry branch during startup. The stock
  startup test DVD runs the install prompt and opens the original tour
  menu. The installer wizard and individual tour parts remain pending.
  Complete the window manager, DolDoc, editor, graphics, audio, terminal
  and system tools in their respective reference subsystems.
- Include the remaining applications, demos, documentation and assets,
  retaining the original HolyC sources when they can run unchanged.
  Use original programs as integration tests rather than replacing
  them with smaller demonstrations.

See [Development milestones](Development.md) for the completion criteria,
[Source layout](SourceLayout.md) for implementation details and known
deviations, and [Booting from DVD](Boot.md) for runtime evidence.
