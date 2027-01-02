# Building TOSB modules from host objects

`Linux/Bootstrap/MakeBIN.cpp` converts a combined x86-64 ELF relocatable object into
the TOSB format used by TempleOS. It provides a host build path for C++20
and NASM components without changing the guest loader's records. The
Makefile builds the compiler as `build/Compiler/Compiler.BIN` and
packages it at `/Compiler/Compiler.BIN`. That module also contains
parts of Adam and Home. The boot probes and the rest of the native
Adam code still link into the kernel. Both GCC and Clang builds passed the
boot and startup matrices, including execution through the separate
compiler and a cold boot of the ISO built inside the guest.

The format follows Terry A. Davis's pinned
[`Compiler/CMain.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/CMain.HC)
and [`Kernel/KLoad.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KLoad.HC).
The output has the native 32-byte `CBinFile` header, `INVALID_PTR` origin,
module alignment, export/import records, absolute-address table, entry
record, and zero padding to a 16-byte file boundary.

## Build inputs

The focused Make target builds the tools, C++/NASM fixture, and dedicated
ISO, then runs the conversion checks and native guest probe:

```sh
make -j4 test-host-modules
make -j4 BUILD=build/clang CXX=clang++ HOSTCXX=clang++ test-host-modules
```

`make test` includes this target. The fixture binary is packaged only in
`build/host-modules-test.iso`, leaving the ordinary boot tests' allocations
unchanged.

Compile module C++ with the existing freestanding flags followed by
`-fPIC -fcf-protection=none`. The kernel's compilation flags are unchanged.
NASM produces an ELF64 object. Combine the component objects before
conversion:

```sh
ld -m elf_x86_64 -r --no-relax --force-group-allocation \
  -o component.o component.cpp.o component.asm.o
build/Linux/Bootstrap/MakeBIN component.o component.bindings component.BIN
```

The input must be a little-endian ELF64 `ET_REL` object for x86-64, with
one static symbol table and RELA relocations. The partial link resolves
section groups. Disabling linker relaxation preserves the GOT references
that the producer handles explicitly. Disabling control-flow protection
avoids an allocated GNU property note whose execution requirements are
outside this format.

Allocated code, read-only data, initialized data, and zero-filled storage
retain their section order and alignment in the payload. Each GOT symbol
gets an eight-byte slot. The producer validates the headers, section
extents, symbol names and ranges, bindings, relocation widths, overlapping
patches, and complete output size before writing the destination.

TLS, constructor and destructor arrays, implicit initialization sections,
unwinding data, IFUNC symbols, unsupported allocated section semantics,
and unsupported relocations are rejected. The tool does not silently
drop runtime requirements that TOSB cannot represent.

## Explicit bindings and calling conventions

The manifest has one required entry and explicit exports and imports:

```text
entry HostModuleMain
export HostModuleResult HostModuleResult
export HostModuleAnchor HostModuleAnchor
import holyc _STRCMP _STRCMP
import data char_bmp_alpha char_bmp_alpha
```

The first name after `entry`, `export`, or the import ABI is the exact ELF
symbol. An export or import's final name is the guest hash-table name.
Blank lines and `#` comments are accepted. Missing, duplicate, conflicting,
ambiguous, or unused bindings are errors.

Import ABIs are `native`, `holyc`, and `data`. Native function imports must
use the private `__unholyos_sysv.` guest namespace. A C++ function and a
HolyC stack-call adapter can share a conceptual API while requiring
different entry points; the manifest must make that choice explicit.
The tool does not generate an ABI adapter or infer one from a symbol's
spelling.

`Kernel/KLoad.UCPP` publishes 45 native function addresses under
`__unholyos_sysv.` for the current compiler's host-built dependencies.
The suffix names the source entry point: `__unholyos_sysv.HashFind`
refers to the C++ `HashFind`, while `__unholyos_sysv.StrCmpCpp`
retains that entry point's `Cpp` suffix. The ELF import name can still
be mangled. For example, these manifest entries select native addresses
without changing the public HolyC exports:

```text
import native PutS __unholyos_sysv.PutS
import native _Z8HashFindPKcP10CHashTablejm __unholyos_sysv.HashFind
import native StrCmpCpp __unholyos_sysv.StrCmpCpp
```

Public `PutS` resolves to `PutSHC`, which receives HolyC stack
arguments. The private `__unholyos_sysv.PutS` resolves directly to
the native `PutS(const char *)`. Likewise, public `HashFind` uses
`_HASH_FIND`; its private entry uses the C++ signature. A module must
choose the entry that matches its caller, including argument types,
return convention, and stack cleanup.

The loader also exports the existing `winmgr` and
`sys_task_being_scrn_updated` storage. `sys_cur_submenu_entry`
has a public data export. Adam resolves it after graphics startup and
keeps its HolyC declaration private. The compiler module no longer
imports the pointer. `Compiler/Compiler.bindings` maps
the two lowercase ELF names to their existing uppercase guest names:

```text
import data sys_var_init_flag SYS_VAR_INIT_FLAG
import data sys_var_init_val SYS_VAR_INIT_VAL
```

`IET_MAIN` uses the HolyC calling convention. The fixture's
`HostModuleMain` assembly entry preserves the HolyC registers and aligns
the stack before calling its System V C++ body. Its two `_STRCMP` adapters
push arguments in HolyC order, let the callee remove them, preserve the
System V callee-saved `RBX`, and clear the direction flag on return.

## Public HolyC loader

HolyC programs can call the declaration from `Kernel/KernelC.HH`:

```c
U8 *Load(U8 *filename,I64 ld_flags=0,CBinFile *bfh_addr=INVALID_PTR);
```

The result points to the 32-byte `CBinFile` header. Its payload starts
32 bytes later. `Compiler/KernelRecords.UCPP` supplies the packed class members
and signed `I64` header fields. `Compiler/AsmInit.UCPP` registers the constants,
and `Compiler/RuntimeHeaders.UCPP` supplies the argument defaults. Compile-time
assertions check every native header offset. `Kernel/KLoad.asm::LoadHC`
accepts the three HolyC stack arguments, calls `LoadCpp`, returns the
header address in `RAX`, and removes 24 argument bytes. The internal C++
loader still returns its own `CLoadedModule` descriptor.

`LoadCpp` and the boot loader share the header and patch table checks in
`Kernel/KLoad.UCPP`. Public `Load` calls `ExtDft(filename,"BIN.Z")` and
`FileRead` through the HolyC stack, as in `Kernel/KLoad.HC::Load`. This
keeps task-relative file lookup, heap hooks and error handlers visible
to the caller. An omitted extension prefers `Name.BIN.Z` and
can fall back to `Name.BIN`; an explicit `Name.BIN` selects that file.
The module hash entry has `HTT_MODULE | HTF_PUBLIC` and stores the header
address in `user_data0`. Its name follows `FileExtDot`, including the
reference quirk that a qualifying dot in a directory can truncate the
module name before the final basename. Each load registers its own image.

| Flag | Loader behavior |
| --- | --- |
| `LDF_NO_ABSS` (`1`) | Skip `IET_ABS_ADDR`; other fixups still run |
| `LDF_JUST_LOAD` (`2`) | Perform the first pass without running `IET_MAIN` |
| `LDF_SILENT` (`4`) | Suppress the unresolved-import report |

`INVALID_PTR` is `I64_MAX`. A supplied header address overrides the
file's `org`; otherwise a non-sentinel `org` selects the destination.
These destinations remain caller-owned, retain the file's original
`org`, and are used without additional alignment. Automatic placement
aligns the payload according to `module_align_bits`. If the current code
and data heaps are the same and the requested alignment is at most eight
bytes, the loader retains the file-read buffer. Other automatic loads
allocate from the code heap with the header offset accounted for.

The loader checks record and file bounds before replacing caller-owned
bytes. These checks reject more malformed inputs than the original.
A missing file returns `NULL`. A rejected binary releases the file and
name in that order, then throws `BinModul`. Invalid destination addresses,
extreme alignment and allocation failure still need comparison.

Only the boot loader builds a `CLoadedModule` and an array of decoded
records. Public `Load` publishes the module and runs the two passes on the
image itself. `LoadPass1` publishes each export as it reaches it. It
resolves a group of imports with one lookup, so `CHash.use_cnt` also
counts a deferred resolution once. An unresolved name goes through
`LoadOneImport`, where `Print` and the allocation hooks see the guest
call chain. A direct request to resolve a name with no definition leaves
it pending. The original would keep adding pending records in this case.

`make test-load-api` executes the same `LoadApiProbe.HC` source and NASM
consumer/provider bytes used by the pinned guest. GCC and Clang native
builds match its path selection, header and hash identity, flags, low
32-bit absolute relocation, explicit destinations, tested errors, and
retained earlier images. The small-alignment test checks the resulting
allocation's owner and capacity; retention of the exact temporary input
pointer is established by source review. [Boot.md](Boot.md#public-holyc-load)
records the commands, hashes, full trace, and limits.

## Raw HolyC second pass

`Kernel/KLoad.HC::LoadPass2` is available through a raw export rather than
a declaration in the reference kernel headers. A HolyC program can declare
it explicitly:

```c
extern U0 LoadPass2(U8 *src,U8 *module_base,I64 flags);
```

`src` points directly to the serialized patch table. The call needs no
binary header or native descriptor. It reads a nonzero record type,
zero-extends the following unaligned `U32` value, and skips the
NUL-terminated name. Its remaining work depends on the record:

| Record | Second-pass action |
| --- | --- |
| `IET_END` | Stop immediately, before reading a value or name |
| `IET_MAIN` | Call `module_base+value` if the resulting address is nonzero |
| `IET_ABS_ADDR` | Skip `4*value` bytes |
| `IET_CODE_HEAP`, `IET_ZEROED_CODE_HEAP` | Skip the four-byte size and `4*value` offset bytes |
| `IET_DATA_HEAP`, `IET_ZEROED_DATA_HEAP` | Skip the eight-byte size and `4*value` offset bytes |
| Other nonzero types | Continue after the common value and name |

Every explicit pass runs its entries in table order. The third argument
is ignored, including `LDF_JUST_LOAD`; that flag controls whether `Load`
invokes the second pass. An entry's HolyC exception propagates to the
surrounding handler and prevents later entries from running. The null
target check preserves `Kernel/KUtils.HC::Call`.

`Kernel/KLoad.asm::LoadPass2HC` adapts the three HolyC stack arguments
and removes 24 argument bytes. Guest entries see `Call` and `LoadPass2`
as their callers. The internal descriptor overload marks its module
started and invokes the same scanner with `CallModuleMain` as its entry
point. It returns true after normal completion. The raw interface leaves
native descriptors alone.

The raw API trusts its table, as the reference does: it has no length
argument or bounded-image validation. Normal `Load` still validates
the complete image before it reaches this scanner. The compiler's
reverse-import binder keeps its separate validation and initialization
guards.

`make test-load-pass2` runs the common `LoadPass2Probe.HC` source with
the unchanged late-import consumer and provider. The pinned guest and
native GCC and Clang builds produced the same 134-byte trace and `FFFF`
check mask. The probe covers all tail kinds, unsigned offsets with their
high bit set, repeated passes, ignored flags, null targets, exceptions,
and an entry that runs while its unrelated function import remains
pending. [Boot.md](Boot.md#raw-holyc-loadpass2) records the inputs and
observed results. Malformed pointers and unterminated raw tables are
outside this comparison.

## Compiler module ownership and startup

The Makefile lists the compiler's C++ and assembly
sources separately in `COMPILER_CXX_SRC` and `COMPILER_ASM_SRC`.
Those objects form `build/Compiler/Compiler.o`; they are absent from
the kernel ELF link. `MakeBIN` converts that combined object with
`Compiler/Compiler.bindings`. Every ISO target packages the result
beside the unchanged `Compiler/OpCodes.DD` resource.

The [compiler manifest](../Compiler/Compiler.bindings) lists the public
HolyC names, native calls, data imports and exports. The loader uses
`CInitBootHC` as its sole `IET_MAIN` target. The entry records its result
in `__unholyos_compiler.CInitStatus`.

This manifest is a C++ build addition. The pinned
`Compiler/Compiler.PRJ` instead turns declarations in the kernel
headers into HolyC imports while compiling the project.

`internal_types_table` is the writable array from
`Compiler/CInit.HC`, with all 17 entries in their original order.
`CInternalType` has a 10-byte size and fields at offsets 0, 1, and 2;
compile-time assertions check that layout. The module export points
to the same array that `Compiler/AsmInit.UCPP::CmpFillHash` reads when
registering primitive types. The six integer-view classes from
`Kernel/KernelA.HH` are registered separately.
The C++ initializer zeroes unused name bytes. The reference copies
those bytes from temporary string storage; [Source layout](SourceLayout.md#compiler-primitive-types)
records that difference and the remaining registration gaps.

`AsmHashLoad` registers the primitives in `cmp.asm_hash` and populates
`cmp.internal_types`. Temporary compilation scopes also own local
type records. Both `cmp` and `uasm` are module exports, so loaded code
can inspect the same tables as the interactive compiler.

Public HolyC adapters live beside their C++ implementations.
The following files include the startup and execution routines.

| Assembly file | Adapter symbols |
| --- | --- |
| `Compiler/CMain.asm` | `CInitBootHC`, `CInitHC`, `CmpHC`, `ExePutSHC`, `ExeFileHC`, `StreamExePrintHC` |
| `Compiler/CInit.asm` | `CmpLoadDefinesHC`, `CmpFillTablesHC` |
| `Compiler/AsmInit.asm` | `AsmHashLoadHC`, `AsmPrsInsFlagsHC` |
| `Compiler/CMisc.asm` | `StreamPrintHC`, `StreamDirHC` |
| `Compiler/LexLib.asm` | `MemberMetaDataHC`, `MemberMetaFindHC`, `MemberFindHC` |

These C++ ABI additions retain their arguments, saved registers,
cleanup, and public names. `Kernel/KLoad.UCPP` no longer registers
them as kernel exports; loading the compiler publishes them.
`CInitBootHC` in `Compiler/CMain.asm` calls `CInitBootCpp` during boot.
`CInitHC` adapts the guest's `CInit` call to `CInitCpp`.
`HC_FRAME_ENTER`, `HC_FRAME_CALL`, `HOLYC_CPP`, and
`HOLYC_PRINT` are defined once in `Kernel/KernelA.inc` and used by
both the kernel and compiler adapters. Including these definitions
emits no instructions.

The fixed-argument adapters in `Kernel/KUtils.asm` share frame setup
for zero through eight arguments. The drawing loops and short string
scans keep their inline setup. `HC_ENTRY_TABLE` removes its own return
address into RAX before saving RBP. This puts the HolyC caller's return
address at `[RBP+8]` and the first argument at `[RBP+16]`. RAX is scratch
in `Kernel/KernelA.HH` (`REGG_CLOBBERED`).

The helper saves RSI, RDI, R10 and R11, loads the six System V argument
registers as needed and places any remaining words on the aligned stack.
It returns to the adapter for the direct call. This keeps the native
return address inside the named adapter. The existing epilogue restores
the saved registers and removes the HolyC arguments.

`make test-asm-calls test-uasm-aot` checks both incoming stack alignments,
the saved registers and stack cleanup. The probe clips a line twice,
changing which of the last two arguments limits its endpoint.
`make test-snd-wave` also checks the left and right gains passed on the
stack to `SndWaveAddBuf`.

The reference intentionally imports compiler routines back into the
kernel. `ExeCmdLine` belongs to
[`Kernel/KTask.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KTask.HC)
and calls `LexStmt2Bin`; `Compiler/CMain.HC` calls `ExeCmdLine`.
[`Kernel/KHashB.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Kernel/KHashB.HC)
also identifies `ClassMemberLstDel` as an import to the kernel.
Those responsibilities stay in their reference subsystems. The native
`CmpCall` helper in `Kernel/KTask.UCPP` adapts checked HolyC execution;
the reference uses `Call(machine_code)` at that point.

`Kernel/KExts.UHPP`, `KExts.UCPP`, and `KExts.asm` implement the native
calls from the kernel image into the compiler module. The 40 fields in
`CCompilerImports` hold 39 function pointers and the address of `cmp`.
Assertions check the 320-byte size and every slot offset. Each assembly
entry checks the published table and its target using `R11`, then tail-jumps without
changing arguments or the stack. An unavailable entry raises the
existing `UndefExt` exception. This is a C++ adaptation of the compiler
imports enabled by `Kernel/Kernel.PRJ`. It follows the advice to check
function pointers at the start of `Kernel/KExts.HC`.

The private `ExePutS` and `ExeFile` exports name their actual native
bodies, which return the 24-byte `CExeResult`. Its field offsets and
size are asserted. The reverse-import entries preserve the hidden
System V return-storage argument. Public HolyC calls still use
`ExePutSHC` and `ExeFileHC`, whose adapters return the reference's
integer result. Binding the private names to `ExePutSCpp` or
`ExeFileCpp` would cross incompatible return conventions.

`LoadCompilerImports` in `Kernel/KLoad.UCPP` inspects the loaded
module's own records once for all 40 targets and the initialization
status. It matches the HolyC names `ExePrint`, `Copy`, `Move`,
`KeyMapCtrlAltFamily` and `KeyMapFamily` directly. AutoComplete passes
the focus task and modifier flags through these last two adapters.
The C++ entries, including `ScrnCastCDateDelta`, use the
`__unholyos_sysv.` prefix. Each target must be a unique relative export
inside the module's payload. The binder checks the size and alignment
of the entire `cmp` record. The status export must contain
eight aligned bytes and initially hold zero. The binder rejects unknown
imports, a module that already started, heap or immediate exports under
those names, duplicate names and invalid bounds before publication.
After validation, `CompilerImportsPublish` copies the complete typed
table under `CMemLock` and publishes its pointer with a release store.
A later publication is rejected.

`test-compiler-failures-module` boots a separate DVD for each damaged
module. The binder must reject a missing `cmp` or `Copy` and an absolute
`Move` before publishing the table or running the entry point.

`Kernel/KMain.UCPP` loads the compiler after PS/2 setup and before
Adam's palette and DolDoc definitions, graphics contexts, the window
manager, or interactive tasks. The Adam task, its heaps, and all ten
kernel system definition lists already exist at this point. Those lists
are registered by `SysDefinesLoad` before interrupt setup. The loader
uses `LDF_JUST_LOAD | LDF_SILENT`,
binds the native reverse imports, and then calls `LoadPass2`.
`CInitBootCpp` records initialization in module-owned storage.

| `CInitStatus` | Meaning |
| ---: | --- |
| `0` | The module entry has not run |
| `-1` | The entry has begun; initialization has not succeeded |
| `1` | Definitions, compiler tables and opcode dictionary loaded successfully |

KMain requires both successful `LoadPass2` and status `1` before setting
`RLF_COMPILER` and continuing. Missing module, binding failure, or
initialization failure produces a display and serial diagnostic and
returns to the existing idle path. The controlled failure and status
export are native implementation additions.

The reference changes to `/Compiler` and calls `Load("Compiler")`.
The native path names `/Compiler/Compiler.BIN` on the selected boot
drive, preserving the caller's directory. `AsmHashLoad` similarly
reads `::/Compiler/OpCodes.DD` from the boot volume. These absolute
paths are explicit differences from `Kernel/KMain.HC` and
`Compiler/AsmInit.HC`.

`CInitBootCpp` loads the definitions, calls `CmpInitTables` to run
`CmpFillTables` and set up `cmp.ic_nop`, then calls `AsmHashLoad`.
The dictionary loader builds both disassembler views before making
the dictionary available. It also initializes the lexer tables on an
early successful file read. The startup-test ISO's
opcode-resource probe runs between reverse-import binding and the
module entry so it can still test a missing first read, successful
retry, and cached reuse. That probe remains in `Linux/BootProbe.cpp`.

A HolyC call to `CInit` follows Terry A. Davis's `Compiler/CMain.HC`.
It reloads the definition lists and operator tables, resets the
`cmp.ic_nop` queue, reads `OpCodes.DD` from the caller's directory and
rebuilds both disassembler tables. The queue's class pointer keeps the
previous `RT_I64` value because the assignment precedes `AsmHashLoad`.
The boot status stays unchanged.

`Compiler/CompilerB.HH` declares `CInit(Bool first)`. The definition
in `Compiler/CMain.HC` takes no arguments, so a call through the header
leaves eight bytes on the stack. `CInitHC` preserves this behavior.
[CompilerInitProbe.HC](../Linux/Fixtures/CompilerInitProbe.HC) measures
the difference, removes the argument and restores the caller's tables.
[CompilerInitModuleProbe.HC](../Linux/Fixtures/CompilerInitModuleProbe.HC)
compiles the same test with the original headers and loads it as a module.

```sh
make test-compiler-init
build/Linux/TestBoot --compiler-init-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/compiler-init-stock
```

### DolDoc imports during startup

Terry A. Davis's [Compiler/CExts.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/CExts.HC)
imports nine functions from DolDoc. The native module has ten groups of
patches because `DocWrite` has C++ and HolyC callers. The kernel image
contains the code for those functions. Its patch table omits the ten
exports so the compiler can start before Adam publishes their addresses.

`LoadPass1` saves each unresolved group in the task's hash table.
`CompilerDocImports` checks the exact names and module base before
accepting outstanding imports. After `CInit` succeeds, `KMainCpp` calls
`LoadDocExports` before either startup path can read a document with
binary data. The addresses come from [MakeDoc.UCPP](../Adam/DolDoc/MakeDoc.UCPP).
`SysSymImportsResolve` patches the sites, marks each import invalid and
counts the resolved groups for the calling module. A later export in
the same pass uses this path too. Generic `LoadPass2` still runs entries
on every explicit call.

`test-compiler-failures-module` changes `DocNewCpp` to `DocNowCpp`
in a private copy of the compiler. That name must stop the boot before
table publication. The boot tests compare the module hash before
initialization and inspect the live patch sites and import records
after success and on early failures. The tests also check that the
map writer reports the missing drive through `DocWrite` and that
`DocPutLine` preserves string and key callbacks.

Adam shares the two linked images. `StartOS.UCPP` calls `MakeAdam` in
`Compiler.BIN`. The separate `StartOSFile` path runs an installed
`StartOS.HC` through the guest compiler. `make test-original-startup`
exercises the original include sequence.

`DocImportsBind` checks all 26 addresses before publishing the table.
The native `MakeDoc` calls it before `DocInit`. When the boot volume
contains `StartOS.HC`, `KMain` binds the same table before `StartOSFile`.
The original `Adam/DolDoc/MakeDoc.HC` sets up the editor and keyboard
hooks itself. Its window manager can call the native `DocUpdateTaskDocs`
while `StartOS.HC` is still running. That call needs `DocRecalc` to draw
the first terminal.

On the native path the kernel calls the module's
`DocInit` to load the three definition lists and initialize the editor.
It registers `KDDocPutKey` after the clipboard is ready. AutoComplete
uses the native bridge to enter the same `DocPutKey` frame.

`Compiler.BIN` also carries the eight commands in
`Adam/DolDoc/DocMacro.asm`, the captured name and the repeat count.
This keeps the recorder beside its keyboard callers and leaves room
for the debug heap in the boot image. The queue and its lock stay in
the kernel. The module imports the same lock that `Job.UCPP` takes
when it records a key. Its private link opens `Kernel/KGlbls.UCPP`.

The kernel still imports `DocGoToLine`, `DocFind` and `DocAnchorFind`.
The keyboard handler calls `EdFindNext`, `EdFindPaired`, `EdFindReplace`,
`EdGoToLine` and the God commands within `Compiler.BIN`.

At the compiler-separation revision
`2e9052c46dcd99dc2fe4c45527882dc3a631db74` (PR #81), both production
compiler conversions passed with the explicit manifest. These hashes
identify that revision; later compiler metadata changes produce different
module bytes:

| Build | `Compiler.BIN` bytes | SHA256 |
| --- | ---: | --- |
| GCC | 246,208 | `19324dd7315e5625dcaffdb2bfabd0975a50371edae0d081539e6b86aa3a71fe` |
| Clang | 254,976 | `c6130db6ba6979231359b1518c08df24603eb0a4239c834d6eda35b9ddd81f67` |

Both GCC and Clang guest builds passed `TestBoot --compiler-failures`.
The seven cases cover a missing or corrupt compiler module, a missing
required export, a zero-valued immediate export in place of a native
target, an unresolved kernel import, and missing or malformed opcode
data. The driver checks relocated module bytes, retained patch records,
import targets, status, and heap ownership. Binding failures leave the
dispatch table unpublished and status at zero; opcode failures retain
the published table and leave status at `-1`. Every case stops before
`RLF_COMPILER` and later Adam initialization. Both builds also passed the
complete boot and startup matrices at 512, 3,072, and 4,608 MiB, plus
guest ISO generation and cold boot. [Boot.md](Boot.md) records the commands,
VM configuration, and observed results.

## Compiler definition lists

`Compiler/CInit.UCPP::CmpLoadDefines` translates Terry A. Davis's
`Compiler/CInit.HC::CmpLoadDefines`. It registers the same 14 lists in
the same order, preserving all 207 entries, embedded spaces, and trailing
empty strings:

| List | Entries |
| --- | ---: |
| `ST_RAW_TYPES` | 16 |
| `ST_NATURAL_TYPES` | 10 |
| `ST_INT_SIZE_TYPES` | 8 |
| `ST_TY_TYPES` | 7 |
| `ST_U8_REGS` | 16 |
| `ST_U8_REX_REGS` | 16 |
| `ST_U16_REGS` | 16 |
| `ST_U32_REGS` | 16 |
| `ST_U64_REGS` | 16 |
| `ST_MM_REGS` | 8 |
| `ST_XMM_REGS` | 8 |
| `ST_ARG_TYPES` | 56 |
| `ST_SEG_REGS` | 6 |
| `ST_FSTK_REGS` | 8 |

The compiler imports `DefineLstLoad` with its two HolyC arguments.
`HC_DEFINE_LISTS` in `Kernel/KernelA.inc` emits a separate call for
each row of `cmp_define_lists`. The kernel allocates the record, name,
copied list, index array and source link in Adam's data heap. Each
index points into the original literal in the resident compiler module,
as in `Kernel/KDefine.HC::DefineLstLoad`.

`Compiler/RuntimeHeaders.UCPP` also supplies the existing public `DefineMatch`
function's typed declaration from `Kernel/KernelC.HH`, including its
default flags value of zero. Ordinary HolyC calls use the existing
three-argument stack adapter.

The source links record 14 distinct return addresses in `CmpLoadDefines`.
Startup catches a failed call and leaves earlier entries in place.
`CInitBootCpp` retains status `-1` and skips opcode loading in that
case. If opcode loading fails, all 14 lists remain registered and the
status stays at `-1`. A direct HolyC call propagates the exception.

`make test-compiler-defines` runs the same HolyC program in native GCC
and Clang builds that was compared with the pinned guest. Its matching
109-byte trace covers all 207 entries and 946 copied bytes, indexed
pointer stability after another compilation, `DefineMatch`, and `%Z`.
Separate native failure checks verify the lists' initialization phase
and their 70 allocations totaling 5,472 bytes. [Boot.md](Boot.md#compiler-definition-lists)
records the inputs, commands, observed results, and source-link checks.

Adam's later globals and compiler metadata still need
their own registration work before Adam can be separated.

## Relocation mapping

`S` is a symbol's payload offset, `A` the ELF addend, and `P` the
relocation field's payload offset. A defined symbol must belong to an
allocated section.

| ELF relocation | Defined symbol | Imported symbol |
| --- | --- | --- |
| `R_X86_64_PC32`, `R_X86_64_PLT32` | Write `S+A-P` after a signed 32-bit range check | Require `A=-4`; emit `IET_REL_I32` |
| `R_X86_64_32` | Write a four-byte payload offset and add its site to `IET_ABS_ADDR` | Require `A=0` and emit `IET_IMM_U32` |
| `R_X86_64_64` | Write a nonnegative payload offset and add its low 32 bits to `IET_ABS_ADDR` | Require `A=0`; emit `IET_IMM_I64` |
| `R_X86_64_GOTPCREL`, `R_X86_64_GOTPCRELX`, `R_X86_64_REX_GOTPCRELX` | Resolve the instruction's displacement to an internal GOT slot; relocate that slot through `IET_ABS_ADDR` | Resolve the displacement to an internal GOT slot; patch that slot with `IET_IMM_I64` |

The reference loader adjusts only four bytes for `IET_ABS_ADDR`. The
producer writes four bytes for a 32-bit field. For an eight-byte field
it also clears the upper 32 bits. The normal code-heap load must place the complete
allocation below 2 GiB, so adding the module base to the low 32 bits preserves
the pointer. Caller-supplied fixed load addresses are outside this
producer's contract.

Native import patches replace their destination with the resolved
address or displacement; they do not preserve an existing addend.
Consequently, an external absolute pointer such as `external_data+8`
is rejected even when PIC compilation emits it. The diagnostic identifies
the object, section, field offset, symbol, relocation type, and addend.
The signed `R_X86_64_32S` form remains unsupported. For an imported
`R_X86_64_32`, both linkers use the same four-byte absolute import as
`IC_ADDR_IMPORT` in Terry A. Davis's `Compiler/OptPass789A.HC`.
`Kernel/KLoad.HC::LoadOneImport` writes the low 32 bits of the resolved
address. This keeps the sprite editor's service table at four bytes
per entry even when a group also contains relative calls or full
eight-byte pointers.

The destination is replaced only after validation and complete output
generation. The writer uses a temporary file in the destination directory
and renames it after a successful write and close.

## Verification fixture

`Linux/Fixtures/HostModuleProbe.cpp` and its assembly companion exercise
zeroed storage, initialized data, an internal pointer with an addend, a
local function pointer, GOT access to imported data, an external data
pointer, direct and indirect HolyC calls, 64-byte data alignment, and
System V entry stack alignment. The complete result is `0x1FF`.

The module exports `HostModuleResult` and five `HostModuleAnchor` words:
the anchor's own address, the initialized data address, an address 16
bytes into that data, a local function address, and the imported character
bitmap address. Loading the same file twice checks that internal pointers
move with their respective allocations while the imported pointer stays
the same.

`Linux/TestMakeBIN.cpp` invokes the actual producer, checks deterministic
output and native record bounds, and supplies malformed ELF and manifest
inputs. Rejected inputs must leave an existing destination byte for byte
intact. A crash is a test failure. GCC and Clang compile both the producer
and the freestanding fixture independently.

The focused native-import coverage uses
`Linux/Fixtures/NativeImportProbe.cpp`, its assembly entry, and its
explicit binding manifest. It checks direct and indirect calls to
`__unholyos_sysv.PutS` and `__unholyos_sysv.StrCmpCpp`, alongside a
call to the public HolyC `PutS`. Exported addresses let the harness
check that the private native entries and public HolyC entry remain
distinct. GCC and Clang builds passed the native fixture and the
pinned-guest comparison, with matching result and binding masks.

For the pinned-guest comparison,
`Linux/Fixtures/NativeImportReference.asm` supplies test-only System V
adapters around TempleOS's HolyC `PutS` and `_STRCMP`.
`NativeImportLoadProbe.HC` checks that the private names are initially
absent, loads that bridge, and checks the fixture's bindings.
The bridge is verification scaffolding; it does not establish native
C++ support in TempleOS.

The guest harness and its reproduced results are recorded in
[Booting from DVD](Boot.md). The pinned-guest module-fixture comparisons
predate the compiler load change; the separate compiler's boot results
are recorded independently. Neither establishes complete C++20 support
inside the guest or self-hosting.

## Guest native linker and rebuilt DVD

`Compiler/Native/NativeLink.UCPP` is a freestanding ELF64-to-TOSB producer.
It preserves the loader format described above and handles the current
relocations, section alignment, explicit bindings, GOT allocation and
absolute patches. Unlike the host tool, it allocates from a guest heap
and uses native filesystem calls to read and write modules. This is a
native build extension, not a translation of an ELF linker from TempleOS;
the original compiler emits TOSB directly.

The regular distribution includes `T:/Compiler/Native/NativeLink.BIN`. Load
it explicitly and declare the exported functions when using the tool:

```c
Load("T:/Compiler/Native/NativeLink.BIN");
extern U8 *NativeLink(U8 *object,I64 object_size,U8 *bindings,
    I64 bindings_size,I64 *size,I64 *error,CHeapCtrl *heap);
extern I64 NativeLinkFile(U8 *object,U8 *bindings,U8 *output,
    CHeapCtrl *heap);
class CNativeLinkObject
{
  U8 *body;
  I64 size;
};
extern U8 *NativeLinkObjects(CNativeLinkObject *objects,I64 count,
    U8 *bindings,I64 bindings_size,I64 *size,I64 *error,CHeapCtrl *heap);
extern I64 NativeLinkFiles(U8 **paths,I64 count,U8 *bindings,
    U8 *output,CHeapCtrl *heap);
```

Pass the calling task's data heap (`Fs->data_heap`). The memory
interface returns a complete image owned by that heap, or NULL with
size zero on failure. Free the returned image with `Free`. The file
interface returns zero on success, otherwise a `CNativeLinkError`:
header (1), section (2), symbol (3), binding (4), relocation (5),
overflow (6), allocation (7), read (8), or write (9). The destination
is not opened until validation and complete image generation succeed.
The guest filesystem's ordinary write semantics apply thereafter.

`NativeLinkObjects` and `NativeLinkFiles` take an ordered list of
one to 512 separate ELF64 relocatable objects. A one-object list uses
the existing converter and produces the same bytes. The multi-object
path preserves each object's local symbol and section namespace,
lays out its allocated sections with their requested alignment, and
resolves named global references against a strong definition, the first
weak definition in input order, or an explicit manifest import. A
strong undefined reference takes precedence over weak undefined
references if no definition exists. All references to one imported symbol
use the same binding and GOT entry. Object order can change the
layout; byte equality with a host `ld -r` image is not required.
The converter validates the original object-local section and symbol
indexes before rebasing them. Aggregate input and payload sizes
remain bounded by the existing 2 GiB module limit. Duplicate strong
definitions outside discarded COMDAT groups, conflicting symbol types,
non-default global visibility and unsupported ELF symbol/relocation
types are rejected.
An unbound, named, default-visibility undefined weak symbol has value
zero for `R_X86_64_64` (plus its addend) and GOT-based relocations.
The GOT entry remains zero without a load-time patch. The one-object
native converter and host MakeBIN apply the same rule. A direct
`R_X86_64_PC32` or `R_X86_64_PLT32` relocation to an unbound weak symbol
is rejected: the current TOSB format cannot encode a displacement to
absolute zero independently of the load address. An explicit manifest
import remains required at load time even when its ELF symbol is weak.

For separate objects, the linker validates COMDAT group headers,
signature symbols, member indexes, membership flags and relocation
section ownership before selecting the first group for each signature.
It accepts named global/weak signatures and GCC's local constructor and
destructor group signatures. Discarded sections do not contribute to
the payload or its relocations. References from retained sections to
discarded named definitions resolve to live definitions by name;
references to discarded local symbols or missing definitions fail.
Non-COMDAT groups, nonallocated group payload sections and malformed
group membership are rejected. The one-object converter still expects
an input with section groups already resolved, as does host MakeBIN.

`make test-host-modules test-native-link` compares the native producer
with the host producer for the valid fixture and malformed input cases.
The latter target boots a guest with host-compiled ELF objects and
binding manifests. The original probe regenerates the linker, the
fixture and Compiler.BIN from single partial-link inputs with byte
equality against the host-produced images. A second probe rebuilds
the linker from its three separate C++ and NASM objects, reloads it,
repeats the conversion with identical output, and links the actual
C++/NASM fixture in both object orders. Both fixtures produce the same
0x1FF result as the host-linked fixture. Invalid object lists and
duplicate definitions leave the existing output unchanged. The guest
installs the separate-object linker under Compiler/Native/NativeLink.BIN and
the byte-identical compiler module in a newly generated RedSea DVD,
cold-boots it and repeats both probes. A weak-symbol probe also runs
with the rebuilt linker in both guests. It compares execution against
GNU `ld -r` and MakeBIN images, checks the first weak definition in both
input orders and strong overrides in both orders, and verifies null
function/data pointers, absolute addends, GOT resolution, repeatability,
duplicate strong rejection, strong undefined references and unsupported
direct weak relocations. The rejected links preserve the prior output.
`test-native-link` also runs the host linker harness on the weak objects,
checking one-object byte equality, the explicit weak import patch table,
undefined-symbol ordering and both unsupported direct relocation types.
The COMDAT probe uses GCC/Clang-generated duplicate inline functions
and constructors, with deliberately different fixture bodies. Both
input orders execute the same results as GNU `ld -r` and MakeBIN;
the native one-object conversion matches the host image byte for byte.
The host test checks that duplicate group sections occupy no payload,
repeat linking is deterministic, and malformed groups fail even when
they would otherwise be discarded. GCC and Clang 20 pass this
workflow. The captured DVD and modules are retained under
`$(BUILD)/native-link`.

### Linking the complete compiler and kernel from separate objects

`make test-native-raw-compiler` packages every object from the same
ordered C++ and NASM compiler input lists used by the normal build.
The guest rebuilds the linker from its three separate objects, loads
that linker and links the full compiler directly from the raw objects.
No host partial-link output is supplied to that conversion. A hosted
invocation of the same converter supplies a byte comparison image;
the bootable output must contain the independently guest-produced
compiler and linker. The test also supplies every production kernel
object in normal link order. The rebuilt linker places the kernel at
its fixed addresses, resolves its relocations and writes a minimal
ELF64 executable. The guest rebuilds the kernel packer from its three
objects and converts that ELF into the bootable kernel image.

The guest static link has two interfaces in `NativeLink.BIN`:

```c
extern U8 *NativeKernelLink(CNativeLinkObject *objects,I64 count,
    I64 stamp,I64 *size,I64 *error,CHeapCtrl *heap);
extern I64 NativeKernelLinkFiles(U8 **paths,I64 count,I64 stamp,
    U8 *output,CHeapCtrl *heap);
```

The memory interface returns a heap-owned ELF image. The file interface
uses the same error codes as NativeLink and does not write the output
when linking fails. The stamp supplies the kernel build timestamp.
The static linker implements the production layout in `Kernel/Kernel.ld`,
including its absolute symbols, aligned BSS, export tables and section
garbage collection. It supports the x86-64 absolute, PC-relative and GOT
relocations used by the production objects. It discards linker-script
metadata and debug sections, selects COMDAT groups and checks bounds,
duplicate definitions, relocation overlap and unresolved symbols.
The startup symbols must reside in their expected boot sections with
enough input bytes for the entry instruction or data field. The export
metadata must end before the fixed bootstrap records at 0x100000.
The linker places `JobQue`, `SpawnQue` and `Spawn` after the plain
`.text` inputs. The end address of each function excludes the padding
before the next one. `TestRawKernelLink` checks all three ranges against
the ELF symbol sizes in the host and guest layouts.
Packed sections may reference the script's SYS_KERNEL_END symbol,
but cannot reference input symbols in the export metadata that the
packer replaces.
The fixed kernel linker shares identical strings and suffixes from live,
byte-aligned read-only sections marked `SHF_MERGE | SHF_STRINGS`. It
hashes each string backwards and stores it in the longest matching
literal, even when the shorter input comes first. For example, `-me`
can start at byte six of `repeat-me`. Absolute 32-bit and 64-bit
references through the section symbol retain their offsets within the
shorter string, including references to its terminator.
Sections with named objects, relocation sites, other reference types,
stronger alignment or an unterminated final string keep their original
layout. The module linker still lays out its inputs separately.

The linker does not implement a general linker-script interpreter,
GOT relaxation, common or TLS symbols, or complete debug tables.
The resulting addresses and image sizes can differ from GNU ld.

The hosted harness links the same raw objects twice, compares the public
and native exports with the GNU ld kernel, rejects malformed inputs,
and compares the packed bytes with the independent host MakeBIN tool.
The guest independently links and packs the kernel and compares the
results byte for byte with the hosted converter. A rejected duplicate
kernel object must leave the previous output intact. The guest installs
all four rebuilt binaries on a RedSea DVD. The driver captures the DVD,
verifies its installed files, cold-boots the rebuilt production kernel,
repeats both raw links and the packing step, checks the installed images,
and executes HolyC in both JIT and AOT modes.

The captured ELF, kernel, compiler, linker, packer and `RawBuild.ISO.C`
are retained under `$(BUILD)/native-raw-compiler`.

The pinned TempleOS `Adam/Opt/Boot/BootDVDIns.HC::MakeAll` compiles
both original projects through `Cmp`, then installs the kernel under
`/0000Boot`. This extension performs the linking and installation
steps for the C++20 and NASM rewrite. The C++ and NASM input objects
are still host-compiled, and the DVD boot loader is still copied from
the seed. Native source compilation, assembly and loader generation
remain prerequisites to a complete self-hosted build.

## Guest native kernel packing

The distribution also includes `T:/Compiler/Native/NativeKernelImage.BIN`.
It converts a fixed-address ELF64 executable produced with the kernel
linker script to the DVD kernel image, including the production boot
header and the public and native TOSB export records. It is a build
extension; the original TempleOS compiler writes its own kernel format.

```c
Load("T:/Compiler/Native/NativeKernelImage.BIN");
extern U8 *NativeKernelImage(U8 *elf,I64 elf_size,I64 *size,I64 *error,
    CHeapCtrl *heap);
extern I64 NativeKernelImageFile(U8 *elf,U8 *output,CHeapCtrl *heap);
```

The memory interface returns a heap-owned image; the file interface
uses the same error codes as NativeLink. Invalid headers, section and
symbol tables, kernel layout and export records are rejected before
writing the destination.

[`NativeKernelConfigFile`](KernelConfiguration.md) accepts a linked ELF
or an installed native kernel. It reads the 56-byte `CKCfg` from
`Kernel/KCfg.HC` and saves its `Mount2` document with `DocSave`.
The guest packer translates `Mount2` statements into device records.
For a custom document it links a HolyC function for
`Kernel/BlkDev/DskAddDev.HC::BlkDevsInitAll` on kernels marked `KMD1`.
`Kernel/KStart16.asm` puts a 16-byte `CFG5` record just
before the real-mode jump target, outside `CKernel` and the RAM and EFI
handoff data. It holds the addresses of the boot settings and the seven
initialization bytes from `KStart32.HC`, the settings size, a reserved
byte and the text switch. Both ranges must precede the export table.
The text switch skips the BIOS graphics call. `Kernel/KCfgBoot.UHPP`
describes the settings and device records used before Adam starts.

`make test-native-kernel-image` compares the production kernel image
with the host producer and rejects ten malformed ELF variants in the
host harness. Inside the guest it runs both native linker probes and
packs the production kernel. The linker rebuilt from three separate
objects also converts the partially linked compiler, linker and packer
objects, with byte equality against the host-produced files. It then
links the two kernel packer C++ objects and the NASM adapter separately.
The guest loads that packer at a new address and repeats the successful
kernel conversion and malformed-input checks. The guest builds a RedSea
DVD containing the packed kernel, byte-identical compiler, separately
linked linker and separately linked packer under `Compiler/`. The root
linker and packer retain the one-object images for the equality probes.
The driver captures all four installed binaries, verifies their bytes in
the DVD and compares the compiler and kernel with the seed media. A
second VM boots the production kernel, repeats both linker probes and
kernel packing, checks the rebuilt linker and packer against their
installed images, and runs the installed and newly linked packers. It
then executes `6*7` at the HolyC prompt. The second guest runs the original
`KCfgNew` prompts, compares the configured ELF and installed kernel outputs
byte for byte and creates `Configured.ISO.C`. A third boot checks the new
account directory, initialization bytes, RAM drive, IDE port and cache.
The test uses QEMU's PC machine with 512 MiB of RAM.

The generated `0000Kernel.BIN.C`, `Compiler.BIN`, `NativeLink.BIN`,
`NativeKernelImage.BIN` and `KernelBuild.ISO.C` are retained under
`$(BUILD)/native-kernel-image`.
This standalone packing test intentionally uses a host-linked ELF.
The raw-object workflow above additionally builds that ELF inside
the guest and cold-boots the resulting kernel.
