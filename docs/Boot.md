# Booting from DVD

Build on Linux with GNU Make, a C++20 compiler with an x86-64 ELF target, GNU binutils, and NASM. VMware Workstation is the default for interactive boots. On Windows, build from a Windows drive in Ubuntu under WSL. See [VMware setup](VMware.md) for the desktop, a persistent C drive and the stock DVD.

[Host paste](HostPaste.md) covers VMware Workstation and QEMU.

```sh
make -j4 --output-sync=target all
make run
```

For an Intel iMac, see [live EFI boot and USB input](iMac.md).
For the ThinkPad W541, use the [BIOS and AHCI disk build](ThinkPad.md).
The W541 boots from the SATA SSD. After startup, follow the
[SATA DVD instructions](ThinkPad.md#sata-dvd-drive) to read a disc.

## Running the DVD in QEMU

On the live DVD, answer **No** to installation. Choose **Yes** at
**Take Tour** to open the tour, or **No** to use the terminal.
[Install on a blank VMware disk](VMware.md#install-to-a-blank-virtual-disk)
to keep changes across reboots.

On Linux, `make run-qemu` tries KVM when `/dev/kvm` exists. QEMU can fall back
to software emulation if the device is unavailable. Use
`make run-qemu QEMU_ACCEL=kvm` to require acceleration or
`make run-qemu QEMU_ACCEL=tcg` to reproduce a software run.

In WSL, `make run-qemu` prefers native Windows QEMU with Windows Hypervisor
Platform (WHPX) when the project is on a Windows drive under `/mnt`
and the executable is on PATH. Use `make run-windows` to request it
explicitly. Setting `QEMU_ACCEL=kvm` selects Linux QEMU instead.
Both QEMU targets accept `RUN_ISO=path/to/disc.iso` to boot another DVD.
To start the same Windows VM from PowerShell after building in WSL, run

```powershell
qemu-system-x86_64.exe -machine pc,pcspk-audiodev=spk -accel whpx,kernel-irqchip=off -display sdl -audiodev sdl,id=spk -cpu qemu64 -smp 1 -m 512 -rtc clock=rt -boot d -cdrom build/unholyos.iso -serial stdio
```

The Windows command requires WHPX. If it is unavailable, replace
`-accel whpx,kernel-irqchip=off` with `-accel tcg`. See the
[VM comparison](ScheduledFrames.md#comparing-vm-accelerators) for the
interrupt setting and how to check frame timing against the host clock.
The [game and graphics catalog](GameCatalog.md) covers both DVDs.

Both commands send the emulated PC speaker to SDL. Adjust QEMU's app volume
in the Windows Volume Mixer if the tone is too loud. To run without audio,
use `make run-qemu QEMU_AUDIODEV=none,id=spk`. To capture audio for troubleshooting,
use `make run-qemu QEMU_AUDIODEV=wav,id=spk,path=speaker.wav`.

The distribution DVD boots a kernel without the guest test probes.
`make test-distro-boot` starts the distribution DVD and hard-drive image
in fresh PC VMs, runs an expression at the HolyC prompt, and checks
the temporary directory layout on both media. Startup creates `/Tmp`
on the writable boot drive. The DVD ships `/Tmp/ScrnShots` as in
`Misc/DoDistro.HC`. The test saves
serial logs and terminal captures in `build/distro-dvd-boot/` and
`build/distro-hd-boot/`.

The same test reads drive B's RedSea boot sector, checks the cache
allocation and writes six bytes to `B:/DriveProbe.TXT`. Reading the
file back and deleting it must restore the original free space after
one 512-byte allocation. At 512 MiB, the distribution DVD, installed
disk and stock DVD all report 130,985 sectors starting at block 88,
67,046,912 free bytes and 61,357,568 bytes of usable disk cache.
`boot-storage.txt` records these values. When comparing the three
`ram-boot.bin` sectors, skip the eight-byte volume ID at offset 40.

The standard DVD and hard-drive image also include all three
[TempleOS supplemental discs](Supplemental.md).
Use the same PC settings and terminal command on the stock TempleOS
DVD with the reference runner.

```sh
build/Linux/TestBoot --distro-boot-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/distro-dvd-reference
```

## Boot from StartOS

The production kernel looks for `::/StartOS.HC.Z` or `::/StartOS.HC` on
the boot drive. When present, the script runs in Adam's task. The
standard DVD and hard-drive images omit
this root file and use the native Adam startup sequence. The instrumented
test kernel always starts native Adam so its file probes can read the
standalone `StartOS.HC.Z` fixture.

In that test kernel [BootProbe.cpp](../Linux/BootProbe.cpp) checks
source directives and document lexing during startup. Adam then serves
CPU 0 jobs for command tests, including inputs that deliberately fail
in `Cmp` or `Lex`. The harness sets `RLF_ADAM_SERVER` for those commands
and restores its previous state before Home starts. The production
kernel sets the bit in `KMain` after startup returns.

### Startup exceptions

`make test-startos-exceptions` boots five DVDs with the production
kernel. `Break` stops the script. When a script throws `BootTest` or
a zero tag, the kernel restores raw output,
turns off silent mode, closes any unfinished dollar command and prints
the exception. Type `G;` at the debugger prompt to continue into
Adam's server. The failed script ends there.

In [StartupLex.HC](../Linux/Fixtures/StartupLex.HC), the compiler finds
an undefined name before Adam starts serving jobs. Following Terry A.
Davis's `Compiler/CExcept.HC`, `LexExcept` prints the boot warning,
records the source position, flushes input and enters the debugger
with `Type "Fix;"`. The compiler throws only after `G;`. The report
starts with `LexExcept`, `PrsStmt`, `LexStmt2Bin` and `ExeCmdLine`.

The test checks the console flags, run level and six caller slots.
Adam prints the `Compiler` and `Break` reports after their serial
traces. The tagged and zero cases use `no_log=TRUE` and print only
through the kernel catch handler.

Another DVD runs [StartupPanic.HC](../Linux/Fixtures/StartupPanic.HC).
Adam waits for a child task that throws `'Child'` without a handler.
At the child's `T:/Home>` debugger prompt, `G;` returns to the instruction
after `throw`. The child checks its raw output and debugger flags before
exiting. Adam then finishes the script and starts the server.
None of these scripts reaches Home startup. Their serial logs
are under `build/invalid-startup-global/` and `build/startup-exceptions/`.

The startup prompts and debugger accept batches of up to 14 PS/2 scan
codes. The driver waits for the keyboard FIFO to record each batch before
pressing Enter. When Adam rejects a source file, it measures both heaps
before starting the job server. The driver holds Enter until the rollback
report or the next debugger stop. Otherwise the queued key release can
leave a 128-byte message on Adam's heap during that measurement.

### Original Adam startup

`make -j4 test-original-startup` uses the original Adam sources in the
distribution and the source archive. To build from a separate checkout,
set `TEMPLEOS_STARTUP_ROOT` to Terry A. Davis's TempleOS at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. Changing the source directory
rebuilds the startup images. Both include the original `StartOS.HC`,
its headers, the Adam sources, and the Home startup files. The kernel loads
the UnholyOS compiler, then executes `StartOS.HC` in Adam's task. This
follows the source handoff in `Kernel/KMain.HC`. [Pinned TempleOS source](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c) · [TempleOS boot guide](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/Boot.DD)

```sh
make -j4 TEMPLEOS_STARTUP_ROOT=/path/to/pinned/TempleOS test-original-startup
build/Linux/TestBoot --original-startup-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/original-startup-reference
```

`make original-startup-iso original-startup-hd` with the same source
setting builds `build/unholyos-original-startup.iso` and
`build/unholyos-original-startup-hd.img` for interactive use. The boot
test uses QEMU PC with a `qemu64` CPU, one vCPU and 512 MiB of RAM. It
checks that Home and AutoComplete start and evaluates `40+2` at the
active terminal. It checks that `Option` takes two arguments and has
both extern bits clear. The global records for `gr` and `doldoc` must
point to the variables in the guest and report sizes of 10,507 and
588 bytes. The UnholyOS runs also compare those addresses against the
kernel exports and check that `StartOS.HC` returned to the kernel.
`HomeSys.HC` sends the first terminal a command to include `Once`.
`test-startos-dvd` declines installation. `test-startos-hd` checks for
Tip of the Day. Both decline the tour and save `once.txt` in the test
directory. A missing `Once.HC.Z` used to leave a working prompt after
a file error. The prompt alone could hide that failure.

The terminal also allocates 24 bytes and compares `MSize2` with `MSize`.
The difference must equal `sizeof(CMemUsed)`, 16 on a normal boot and
48 with `HEAP_DEBUG=1`. The unused header is 16 and 40 bytes respectively.
For debug builds, `MakeHeapHeader` sets `_CFG_HEAP_DBG` in a build copy
of the selected `Kernel/KernelA.HH`. The stock DVD uses the normal layout.

On all three boots the test looks up the window manager's
terminal button and checks its bounds from (599, 455) to (639, 479).
`Adam/WallPaper.HC` uses the same 55-byte embedded sprite in
`DrawTermBttn` and `TermBttnNew`. The hard-drive test also checks that
startup created `/Tmp`. A separate test DVD loads `InvalidStartupGlobal.HC`
in place of `StartOS.HC`. The compiler rejects its one-byte declaration
of `gr` before the first kernel header. At this point `G;` prints the
export address. The test declares the two arguments with the built-in
integer types and calls `G(0x7FFFFFFFFFFFFFFF,0);`. It checks that the
debugger exits before the symbolic compiler error and that Adam then
starts its server without running Home.

### Supplemental debug startup

`make debug-distro` builds `build/debug-distro.iso`. Attach the ISO as
the secondary IDE master in a diskless VMware BIOS VM with one CPU and
1 GiB of RAM. The DVD starts in text mode with a 2 MiB RedSea drive at
16 MiB. The kernel mounts only A and B. It executes Terry A. Davis's
`DbgStartOS.HC` from Supplemental 1 as `A:/StartOS.HC.Z`. Look for
`!!! Welcome to the Debug Distro !!!` and the `A:/>` prompt.
Enter `6*7;` to see 42, then `G;` to resume.

`make test-debug-distro` boots that image and `build/debug-distro-test.iso`
on QEMU PC with one `qemu64` CPU and 512 MiB of RAM. The second DVD
formats A at 64 MiB, copies the compiler and debug sources from T and
calls `BootRAM`. Both tests check the boot source, drive addresses,
fault and stack pointers, answer and return from StartOS.
`make test-native-kernel-image` also boots RedSea and ISO 9660 DVDs
written in the guest with `MemInit` enabled. See
[Kernel configuration](KernelConfiguration.md#embed-a-debug-distribution)
for the placement rules.

## Kernel startup messages

After `IntInit1`, the kernel prints the version, date and time in the
raw console. The timestamp comes from `SYS_COMPILE_TIME` in the kernel
header. On a 480 MiB PC, `make test-boot-case-480` checks for this line
before drive discovery and follows the boot through `Loading Compiler`.

```text
!!! Requires 512Meg of RAM Memory !!!Enable IRQ's
```

The warning has no final newline. At 512 MiB the same row starts with
`Enable IRQ's`. The [Workstation check](VMware.md#compare-the-raw-boot-screen)
reads the saved pixels after Adam starts. The PC tests check the serial
output, including the RAM drive, DVD unit and home directory.

## Boot tests

`make -j4 --output-sync=target test` runs the full suite. Detailed boot
checks use `build/unholyos-test.iso` and its instrumented kernel. The C++20
host tools build the RedSea image and check it against the kernel built
by Make. The test starts fresh PC VMs with 512 MiB, 3 GiB, and 4.5 GiB of
RAM. It checks the RedSea boot records, the BIOS handoff, the long-mode
registers, the native BSS and initial page tables, the code and data pools,
the bootstrap CPU record, Adam's heap
and stack, the 32-bit device ranges, the 4 GiB uncached alias, the
second-stage interrupt gates, PIT ticks, and the 640×480 framebuffer.
It checks PCI reads and boot clock setup on PC, Q35, and PC with HPET
disabled. On PC, the guest mounts the DVD, locates
`/0000Boot/0000Kernel.BIN.C`, and reports the file's checksum. The test checks
that checksum against the build and runs with the DVD attached to either
unit on the secondary IDE channel. When Q35 boots from its default AHCI
controller, the kernel cannot mount the DVD. Select Clang with
`CXX=clang++ HOSTCXX=clang++`.

`make test` also builds `build/unholyos-startup-test.iso` with the original `StartOS.HC.Z`, compiler fixtures, and eleven TOSB module fixtures. The guest asks for `/StartOS.HC` through `FileRead` and reports the length and checksum of the expanded bytes. At 512 MiB, 3 GiB, and 4.5 GiB, the test scans the lexer fixtures, compiles and runs scalar HolyC expressions and functions, compiles and runs the original `Demo/Print.HC` from source, and runs the compiled modules from the RedSea DVD. `build/unholyos.iso` is the standard boot image.

To rebuild the boot test driver, run `make build/Linux/TestBoot`.
Use `make -j4 build/Linux/TestBoot` to compile four parts at once.
`TestBoot.cpp` handles the command line, desktop sessions and boot cases.
`TestDistroBoot.cpp` drives the distribution tests. `TestBootChecks.cpp`
checks the guest heap, help links, programs and graphics demos. The heap
and help checks share the tables of kernel and Adam declarations.
Changes to `TestBootDriver.hpp` rebuild all three parts.

Make compiles the expected output in `Linux/TestProbeCatalog.cpp` separately
from the driver. When adding a probe or a group that the driver calls by
name, list it in `Linux/TestProbeDefinitions.inc`. Editing the strings in
an existing group only rebuilds the catalog and relinks the driver.

Most test DVDs contain only a few programs from the shared probe lists.
With the small disk cache used by the IDE tests, looking up each absent
file can reread both sectors of the root directory. The test kernel
reads the read-only RedSea DVD root once and records a bit for each
name. A clear bit rules out an exact name in the root. A set bit,
a nested path or an incomplete index still calls `RedSeaFileLookup`.
Writable drives and the standard kernel keep their usual lookup path.

On one local run with GCC and 512 MiB, `test-kernel-cfg-ide` and
`test-kernel-cfg-explicit-ide` took 15.2 and 14.5 seconds under KVM,
down from 25.4 and 25.7. Under TCG the same tests took 22.3 and 22.4
seconds, down from 31.5 and 31.3. Each pair printed the same program
names and completion flags, including `/Linux/ProbeProject.HC`.

The GCC and Clang workflows each request 20 parallel jobs. A shard
runs `TestPlan --queue 4` on the Make database. It queues the files for
the first eight tests and groups the inputs for the first four under
`ci-first`. Tests that share those files wait until the group is ready.
Sharing the TestBoot executable alone doesn't count. Independent disk
and host checks can still run while Make builds the DVDs.

In nine of the ten PR runs for #1686, #1690, #1691, #1694 and #1695,
the Titanium prefix test finished last on shard 15. It took about
40 seconds, but often started over 50 seconds after the first guest.
A few milliseconds between the two DVD builds let a queue of shorter
tests take the four Make slots. The same runs supplied 21 updated
time estimates. The planner still charges for the first boot of each
desktop separately.

In runs 52836475276 and 52836475230, the partition installer and FAT32
tests finished last on their runners. The storage target now lists the
FAT32 reader as a direct input and runs its checks before starting the
guests. On a cache miss,
APT downloads the packages missing from the runner image. Each job
unpacks them under `$RUNNER_TEMP/qemu-tools`. The cache key includes the runner image version
and a hash of the package inventory. Runners with the same image version
can have different QEMU libraries installed. Ubuntu's QEMU
looks for firmware under absolute system paths, so `Linux/RunQemu.cpp`
passes the unpacked QEMU, SeaBIOS and iPXE directories with `-L` before
forwarding the test arguments. Local Make targets still use `$(QEMU)`
directly.

The workflows reuse C++ compilation results with ccache. On the main
branch the shard that runs `test-native-kernel-image` saves the cache
for its toolchain after a successful run. This keeps the DVD tools in
the cache when the test moves to another shard.
The sound declarations live in `Adam/ASnd.UHPP`. Including them from
their callers instead of `Kernel/KernelB.UHPP` reduced the number of
guest objects that depend on that file from 271 to 11 in a build of
276 objects with each compiler.
Each shard restores the most recent matching compiler cache. The planner
and media tools compile to individual host objects and share the host
compression object with the boot test driver. Compiler-generated dependency
files track changes to their headers. Each shard runs up to four Make jobs
while guests boot or wait for input. Make runs both Bling tests and
`test-cpu-rep` one at a time after the other guests on their runners finish.
The original Bling program discards a frame if its first 20 rows take
more than 100 ms. The profiler checks for an idle interrupt during a
60 ms sleep.

Before typing a command, `TypeTerminalCommand` waits for the guest to
release Ctrl, Alt and Shift.
This keeps Ctrl+Alt+Shift+Z from turning the next command into a break
in the clipboard test. The stock DVD keeps its original input timing.
`enter_setup` checks the full line before pressing Enter.
For RAM disk setup, the command echo only confirms that the line arrived.
The driver also waits for `BlkDevAdd` to return one mounted drive before
typing the next line. In Clang run 49520104708 the mount took 90 ms and
the statement test received `Drv('BI64 dsz;U8 *dout;` in place of
`Drv('B');I64 dsz;U8 *dout;`.

The December 15 comparison used warm GCC builds on one host under QEMU 8.2.2.
Each run had four host CPUs and the same `build/unholyos.iso`. All 15
captured BIN files matched byte for byte. The table shows each TestBoot
invocation in seconds. The four tests ran in parallel.

| Test | Before | After |
| --- | ---: | ---: |
| Assembler label chains | 77.86 | 58.08 |
| Assembler label products | 70.57 | 53.40 |
| Typed assembler imports | 52.53 | 40.73 |
| Module order | 49.19 | 38.42 |

```sh
make -rR -j4 --output-sync=target test-asm-label-chains test-asm-label-products \
  test-aot-typed-asm-import test-aot-module-order
```

The sprite, spline, file manager, terminal file menu and several DolDoc
tests read the mouse packet timestamp every 15 ms while moving. They
check the final position twice. Between checks the driver looks for
the same coordinates in `ms_last`. In `Adam/WinMgr.HC`, `WinQueIPMsgs`
copies the mouse state there after posting the messages. The driver
checks the button release there too. It keeps the original time limits
when a menu stops the updates. Drags still wait for a full refresh,
measured by two changes to `winmgr.updates`. The release check follows
`ms.left_dbl_time` or `ms.right_dbl_time` through the double-click
interval. The stock DVD keeps its original timing.

The terminal file menu, document search, assembler renumbering and
Run key tests send Enter and its release together once the terminal
echoes a setup command. The editor shortcuts keep their original timing.
In the Code Tools test, the driver checks that the error popup owns
focus and is waiting for input before clicking OKAY. It also checks
that the editor regains focus at the error line.

These December 15 runs used GCC and QEMU 8.2.2 with four parallel tests
on four host CPUs. Both drivers used identical ISO files. All 17 saved
sprite payloads matched byte for byte. The table gives seconds per test.

| Test | Before | After |
| --- | ---: | ---: |
| Sprite code | 114.78 | 99.53 |
| Sprite drawing | 81.01 | 67.12 |
| Sprite bitmap | 47.51 | 41.10 |
| DolDoc graphics | 66.29 | 63.04 |

```sh
make -rR -j4 --output-sync=target test-sprite-code test-sprite-drawing \
  test-sprite-bitmap test-doc-graphics
```

`Linux/TestPlan.cpp` assigns every prerequisite of `make test` to one
shard. The scheduler starts the longest tests first. Estimates include
all TestBoot commands in a recipe. Bling and CPURep run alone, so their
weights cover all four Make slots. New targets default to 20 seconds.

Four-CPU guests compete with installation tests and the repeated boots
in the Adam failure tests. The planner tracks the estimated time for
these targets separately and assigns each to the runner with the least
such work so far.
In runs 52772362486 and 52774281630, PredatorPrey and the multicore OS
suite started together. The partition test reached the editor menu
but missed the 30-second kernel deadline. The two RAM boot targets and
the packed kernel drive check also boot four CPUs. The transform demo,
task report, heap log and memory report each boot one CPU and then four.

The 509 targets issue 574 TestBoot commands. CPURep runs its four-CPU
worker check after the other guests exit. The installer gets the first
runner. The other 19 runners each get 276 to 281 seconds of estimated
work across four Make slots, excluding setup and queue time.

The planner uses timings from twelve GCC and Clang runs for #1675
through #1677. The logs gave separate totals for 486 targets. The other
23 either ran host tools or shared a command name on the same runner.
For each desktop the planner counts the cost of the first boot once.
For example, restoring the desktop let the sprite codec check finish in
about three seconds. The old estimate allowed 15 seconds on every run.
The new weights leave extra time for the installer, the 512 MiB startup
check, the dictionary retry and the packed kernel tests.

The IDE checks took 15 to 28 seconds on the PRs for #1683 and #1684.
The planner now allows 20 seconds for the default IDE setup and 25 for
explicit ports. It also accounts for desktop restores within a recipe.
With four Make jobs, the twelve recipes below took 32 seconds locally
on both compilers. Starting every guest from power on took 39 seconds
on GCC and 47 on Clang. Each run made the same 41 TestBoot calls.

Runs 52921737763 and 52921737772 tried six Make jobs per runner.
Five jobs failed across both compilers, including both keyboard shortcut
runs. The slowest successful jobs took 204 and 210 seconds. We kept four
Make jobs per runner. The shortcut driver now checks for key release
after a VGA flush. The startup test waits for the window to reach column
78 before checking a full line from `Tips.DD`. The catalog gives
AutoComplete 30 seconds from the start of its own check.

Two local groups of 29 and 32 TestBoot commands ran on four cores per
compiler with QEMU 8.2.2. The table gives elapsed seconds after building
the initial inputs. For each group, one compiler ran four jobs first
while the other started with six.

| Group | GCC, four jobs | GCC, six jobs | Clang, four jobs | Clang, six jobs |
| --- | ---: | ---: | ---: | ---: |
| 29 boots including keyboard callbacks and tour masks | 112 | 106 | 122 | 82 |
| 32 boots including sprite drawing and assembler labels | 120 | 112 | 135 | 91 |

Runs 52899036304 and 52899036285 tried 28 jobs per compiler. Only 40
jobs started in the first wave. GCC took 281 seconds and Clang took
241 seconds, including the wait for the other 16 jobs. Keeping both
workflows at 20 jobs lets them start together when 40 runners are free.

Eight GCC and Clang runs for #1606 and #1607 measured the Adam failure tests.
The supplemental installation took up to 112 seconds on a runner that
also booted the RAM disk on four CPUs. The Adam failure tests took up
to 113 seconds together. `test-compiler-failures-adam-core` handles the
three edited images and four failures before graphics initialization.
`test-compiler-failures-adam-graphics` covers the other 15 cases in
three groups of five. The `-init`, `-sprites` and `-editor` targets each
modify a private DVD. Make can run the groups in parallel. For a local
run on one image, `make test-compiler-failures-adam` still exercises
all 22 cases and `TestBoot --compiler-failures` still accepts
`adam-graphics` for just the graphics cases.

The first December 30 estimates came from 14 GCC and Clang runs.
They covered the PRs for #1568 through #1572 and the main builds of #1569
and #1570. Each run had 500 targets and 565 TestBoot commands. We
rounded the median for each test to five seconds and changed estimates
that moved by at least 20 seconds. The first estimates allowed 190 seconds
each for the installer and the packed kernel.

After the editor input changes in #1580, six runs of #1580 and #1582
showed a drop of at least 20 seconds in seven DolDoc medians. The planner
uses the new times for both editors, both file and manual groups and the
hard-drive source check. In each run, two or three tests fell back to
software emulation. Each shared a runner with another KVM test.

Twelve runs of #1583 through #1585 supplied the next estimates. The
planner uses the new medians for changes of at least 15 seconds. It
keeps the extra allowance for the 512 MiB startup test. The fixed-point
lecture starts early in case the runner needs software emulation. Its
share of the total is now the measured 20 seconds.

The next table compares the test drivers using the same GCC images
on one host, four guests at a time. The estimates for the two new KVM
tests and five desktop tests include these measurements.

| Test | Previous driver (s) | Updated driver (s) |
| --- | ---: | ---: |
| Source maps | 75.88 | 34.93 |
| OS suite to Titanium entry | 84.03 | 43.89 |
| Sprite code | 104.01 | 79.90 |
| Sprite drawing | 69.28 | 53.95 |
| File manager | 91.20 | 72.25 |
| DolDoc graphics | 79.93 | 56.42 |
| Terminal file menu | 72.01 | 46.80 |
| Clipboard | 88.48 | 83.38 |

The eight PR and main runs for #1588 and #1589 supplied the next
medians. The 512 MiB startup test used KVM for both boots in every
run and took about 80 seconds. The planner allows 85 seconds for it.
It starts the fixed-point lecture, processor services and four-CPU
PredatorPrey early in case the runner needs software emulation.

The two PR runs and two main runs for #1591 put the median for the
single- and four-CPU reboot pair at 77 seconds. Its weight was 75.
The database, mount and storage weights use local runs with batched
keyboard input. The cold database test still boots twice and compares
both saved records with their expected contents.

The four runs for #1600 and the first GCC and Clang runs for #1601
put the installer's median at 170 seconds. The fastest run took 93
seconds and the slowest took 208. The planner uses those six runs
to update estimates that moved by at least ten seconds after rounding.
It allows 50 seconds for the two dictionary write failures. Those tests
trace every data sector and check both FAT copies after a permanent
failure.

Across eight GCC and Clang runs for #1602 and #1603, six rounded
medians differed from their weights by at least 15 seconds. The planner
allows 120 seconds for installation, 110 for the packed kernel, 65 for
storage, 50 for reboot and 30 each for the RAM boot from disk and the
clipboard. Installation still starts first. The search chapter also
starts early in case its runner falls back to software emulation.

The two workflows on the merge of #1614 and the four PR and main
workflows for #1615 recorded 566 TestBoot commands each. For each target,
we took the median of its six timings and rounded it to five seconds.
This changed 53 estimates by at least ten seconds, including disk cache
checks, the two installers and the packed kernel. Bling and CPURep keep
their four-slot estimates.

In the GCC and Clang runs for #1616, VMInstallWiz spent 119 and 114
seconds on the first partition while other tests ran. The second took
41 and 46 seconds. The installer writes one sector per IDE command.
On a local host the GCC check took 244 seconds alongside other guests
and 130 seconds alone. Clang took 182 and 155 seconds.

The planner gives the installer a runner when its estimate reaches
the average time per Make slot. With fewer runners, the installer
still starts first and shares its runner.

The eight GCC and Clang runs on the PRs and merges for #1624 and #1625
each recorded 566 TestBoot calls across 484 timed targets. The planner updates
29 estimates whose rounded medians moved by at least ten seconds.
The hard disk editor took 64 seconds and the two reboot checks took
68.5 seconds together. The ISO storage test took 2.8 seconds. The
installer keeps its own runner at 20 shards. The planner also keeps
the previous allowances for the 512 MiB startup, supplemental install,
dictionary install and four-CPU boot because their times varied widely.

The GCC and Clang PR and merge runs for #1639 through #1641 contributed
ten measurements per target, starting with the merge of #1639. Each
run logged 568 TestBoot commands for 486 targets. The planner uses the
sum of the commands in each recipe and adjusts 28 estimates whose
rounded medians moved by ten seconds or more. Bling and CPURep still
reserve all four Make slots while they run. The installer, startup and
dictionary tests keep their allowances for slower runners.

The GCC and Clang PR and merge runs for #1643 through #1645 supplied
twelve timings per target. Fourteen estimates changed by at least ten
seconds. The median time for both reboot checks fell from 66 to 46
seconds. Home snippets and the program tour each took longer under
KVM than in the preceding fourteen runs under TCG, so they use TCG
again. Both tests still run on every shard plan.

Eleven GCC and Clang runs for #1646 through #1648 supplied the next
set of timings. The median for the two dictionary error cases together
was 63 seconds. The planner now assigns 35 seconds to the retry and
30 to the permanent error. The 15 graphics failures took 43 seconds
on the median run. The planner allows 15 seconds for each group and
updates 24 other estimates whose rounded medians moved by at least
ten seconds. The installer keeps its own runner.

The storage tests can use four Make slots. One recipe formats a
disk while another checks valid and invalid FAT32 volumes and ATA
writes. The third tests streams and directory trees. The fourth checks
file writes and attributes. Each writer makes its own disk copy.
Reboot checks read the same copy that the first boot wrote.

The test driver moves the pointer up to 120 pixels per axis between
targets on the native desktop. It normally uses 40-pixel steps for drags
and waits for the packet timestamp from `WinMsUpdate`. Before a click,
it checks the position that `WinQueIPMsgs` copied to `ms_last`. On
release it checks the double-click timer and waits up to two refreshes.
The stock DVD keeps its original timing.

MouseDemo plots once per refresh. The test waits for the exact pixel
under the pointer to change, then checks that the click clears it.
Life can swap cell buffers while the button is down. The test draws
back and forth along a 68-pixel row until a frame shows at least 35
green pixels. It waits for the release, checks that cells disappear
and verifies that Escape restores the previous task and draw callback.

Standalone runs count window updates for two seconds in ScrnCodes,
Elephant, Collision, Lattice, Life, WaterFowl and BMPView. MassSpring
uses three seconds. In a native `CI_SHARD=1` run, those samples end
early after six updates. A stalled counter fails the test. The
screen, input and task checks still run in full.

A local comparison ran twelve mouse tests with four Make jobs and
the same DVD and saved desktops for each pair. LightTable booted a
fresh two-CPU guest each time. The tests covered CircleTrace, LightTable,
MassSpring, Span, ToTheFront, SpriteMain, FillTri, WaitCursor, SpeedLine,
both picking demos and the scroll bars. Times in seconds cover the
whole group.

| Build | TCG before | TCG after | KVM before | KVM after |
| --- | ---: | ---: | ---: | ---: |
| GCC | 23.5 | 17.6 | 22.8 | 17.2 |
| Clang | 23.1 | 17.7 | 23.7 | 16.8 |

The sprite editor and DolDoc graphics tests also send text in batches.
On one host, `test-sprite-code` took 57
seconds with both compilers, `test-sprite-drawing` took 43 seconds
and `test-doc-graphics` took 45 to 48 seconds. Each Elephant Walk
pose prints a distinct marker after drawing. The previous pose can
still be on screen when the test starts reading the shared bitmap.
Escape retains its normal press and release timing. Sending both events
in one packet lost the mesh editor's last rotation on both compilers.

The sprite resource editor now types the field values in small groups.
The driver waits for the keyboard FIFO to drain on Tab, Enter, End and
Down. It still checks the saved text, resource names, links and editor
results. In two local GCC runs with four Make jobs the resource test
took 26.0 seconds with individual keys and 18.0 seconds with grouped
input. Clipboard selection, File Manager shortcuts and the stock DVD
keep their existing key timing.

The remaining text fields use the command driver's PS/2 batches. The local
comparison ran Budget, FontEd, PanText and the window pump together
twice per configuration. Each run started four new VMs from the same
DVD for that compiler, with one CPU and 512 MiB per VM. The table gives
the average elapsed seconds for the whole group, including the boots.

| Build | Individual keys on TCG | Batches on TCG | Batches on KVM |
| --- | ---: | ---: | ---: |
| GCC | 20.0 | 16.2 | 13.2 |
| Clang | 19.6 | 16.3 | 13.7 |

The terminal driver sends the Enter press and release together after
a native command. Held keys and reference DVD input keep their own timing.
The monitor remembers the address of the kernel's `kbd` global until reset.
It reads the current FIFO and modifiers from guest RAM. The shortcut
test waits for the guest to register Ctrl+Alt+Q and to run `Mute(0)`
before sending the corresponding keys.

A Down key in the button form sends four bytes, including two E0 prefixes.
In run 53124283165 the cursor stopped on Escape and `42` landed three rows
above Left Click Expression. The driver now checks that `KbdHndlr` drained
the FIFO after each step. Each document dump prints a new number with its
address. Before reading the bytes, the driver checks that `dout` still
points at that copy.

The user terminal check gives the guest a separate startup interval
after it reports the text buffer. During keyboard menu navigation the
driver waits for the pointer to reach the first heading. It checks
each arrow in the guest's key bitmap, holds it across two refreshes
and verifies where the pointer moves on release.

The PR and main runs for #1663 and #1664 each timed 572 TestBoot commands
per compiler. The planner uses all eight runs to update 142 estimates.
It groups guests that use the same DVD, accelerator and debug console.
The first four Make slots start different desktops when possible. A
cold boot adds ten seconds for software emulation or eight for KVM.
The planner can split a software group if keeping it together would
add 80 seconds of work across four slots. It moves desktop starts up
by eight seconds in the queue and uses short independent tests to
fill the last slots.

The KVM estimates use the PR and main runs for #1665 and #1666.
The #1668 PR and main runs each saved ten KVM desktops, restored
33 and ran all 572 guest sessions per compiler. A target can also boot
a separate guest. The task and memory reports each check four CPUs
as well as one.

The terminal estimates use the main runs for #1666, the PR runs for
#1667 and both sets for #1668. On 20 runners the planner groups 37 terminal
targets around one software boot and three KVM boots. The distribution
and probe DVDs have eight KVM groups between them. The installer
keeps its own runner.

Each hosted shard gives `CI_DESKTOP_DIR` a new, empty directory in
the runner's temporary storage. With one CPU and 512 MiB, the first
eligible test saves its VM at the kernel marker before sending any
input. The distribution DVD, the copy with extra probes
(`unholyos-probes.iso`) and the terminal DVD (`unholyos-test.iso`)
have separate saves. The window grab and depth checks use the distribution
DVD, so they can restore the same desktop as the tour. Only the default
qemu64 CPU can share a terminal boot. Tests with extra drives or serial
sockets start from power on.

Twelve more Make recipes use a single read-only DVD for several
terminal checks. In CI each recipe exports its first prerequisite as
`CI_TERMINAL_DVD`. Only interactive tests on that image can share the
saved desktop. For example, `test-backend` runs the two compiler
checks from cold boots, then saves the source DVD desktop for the two
`StreamDoc` runs. The separate AOT DVD cannot use that save.
The startup probes that read the live serial log always boot afresh.

Other tests that start during the save boot normally. Later tests start
a new QEMU process and load a private copy of the saved desktop. Each
still checks the prompt and runs its own guest commands. The saved boot
log supplies the startup messages. The new serial log begins at resume.

When QEMU reports a completed migration, the sender can still be in
`finish-migrate`. This happened in Boot run 53265028776. The driver
waits for `postmigrate` on the sender and `paused` on the receiver
before continuing either guest. The 15-second limit still applies.

The snapshot key includes the DVD's file identity and timestamps, the
machine setting and the presence of the debug console. Each KVM guest
checks the active accelerator through the QEMU monitor. If `kvm:tcg`
falls back to software, it boots from the DVD and leaves the KVM save
alone. A failed restore fails the test.

Startup, disk fault, installation, OS suite, reference and multiprocessor
checks keep their own boots. So do both Bling checks. The original
program skips a frame if it spends more than 100 ms on the first
20 rows. On TCG the slider release sometimes produced the next frame
instead, even with the original input timing. Both DVDs now use
`-icount shift=2,sleep=off` for Bling under TCG. The guest clock
advances four nanoseconds per instruction while the CPU runs. This
keeps a pause on the host from using up the drawing time. Both entry
points check all three bitmaps.

KVM uses its usual clock. For Bling, the launcher tries KVM separately
when asked for `kvm:tcg`. Only a KVM startup failure before the monitor
greeting allows another launch with TCG. A bitmap mismatch fails the
test. To run any check from power on, leave `CI_DESKTOP_DIR` unset.

The Lines and Exceptions checks wait for the full result
line, including its CR and LF. In Clang run 52863802270 the reader
had the last digit before the line ending arrived.

The boot and module checks map each DVD read-only. A module check reads
the directory entries and compares every byte of the requested file.
The compiler failure tests still compare the entire edited image.

`CI_KVM_TESTS` in `Linux/MakeDistroTests.mk` lists 259 targets. These
include both Adam startup tests, the account example, all thirteen disc 1
game checks, module loads, disk boots, Budget, FontEd, PanText, the
window pump, both Bling checks and the drawing demos. With twenty runners,
eleven get fourteen accelerated targets each and eight get thirteen.
The installer runs alone. Its two full disk copies
use TCG. The cold boots from C and D can use KVM.
`TestPlan --kvm` tells the workflow when to allow access to `/dev/kvm`.
The list includes the DolDoc links,
fixed-point lecture, startup and desktop checks at three memory sizes,
tour macros, search, Type and debugging, source maps, task reports, statement
diagnostics and four OS suite tests. It also includes processor services,
function records, Progress, the database, supplemental runtime and memory,
the supplemental theme, GrModels, the compiler lectures, TimeIns and
the one- and four-CPU runs of the multicore and range demos, PredatorPrey
and PoleZeros. The memory check runs all 900,000 allocation
and free pairs on either accelerator.

The two IDE configuration checks, twelve sprite and mouse tests and
desktop fallbacks can use KVM. So can the Adam source edits and the window
setup failure. Early compiler failures, q35, secondary-slave and no-HPET
cases keep their machine settings.

`AOTBlocksProbe.HC` saves the flags and disables interrupts for its
single-CPU heap check. The assembler prints into a private document.
`DocPrintPartial` can yield even with interrupts disabled, so the probe
sets `DOCF_DONT_SWAP_OUT` on that document. The final check requires
both Adam's heap use and the task's swap counter to stay unchanged.
The probe restores the flags before printing the mask.

The distribution tests boot the live DVD and installed disk once for
startup and once for the tour. On each startup, a short HolyC command
reads each of eight supplemental files and three build tools. The host
checks the pointer and length, then copies and compares every byte
before the guest frees the buffer. On DVD the test also runs both
versions of `KCfgNew` with `STD_DISTRO_DVD_CFG`. A long drive prompt can
scroll the start of the result out of view. The test returns the
document to column zero, checks the boot letter and compares the two
packed kernels byte for byte.

The native BootRAM checks use the selected accelerator for both CPU
counts on DVD and hard disk. They maximize each new terminal before
reading back the files so the left edge of the result stays visible.
The same accelerator setting covers the eight window input and depth
checks, the sprite menu and both supplemental hymn tests.
The stock BootRAM checks still use the original PC settings.

The kernel multiprocessing, staff-mode and processor startup checks use
the selected accelerator on the native DVD. They start a new VM for
each boot configuration and verify the active accelerator with QEMU.
The task cleanup, heap log and debugger demos can also use KVM.

The 78 targets in `CI_TEXT_TESTS` run 117 TestBoot commands per compiler.
They include task output, task waits and shortcuts, the user terminal,
both reboot checks, the debugger,
unhandled exceptions, both dictionary generators, native source maps,
popup menus, document borders, Bible searches, sound effects and waveform
checks. The planner includes those tests in `CI_KVM_TESTS` and spreads
them across the same runners. The test driver reads
`TEXT_PROBE_ACCEL` only for native test programs. The Make recipe passes
through `FRAME_ACCEL` for these targets on CI. Reference boots keep the
original machine settings.

The editor, save and file comparison checks pass `FRAME_ACCEL` directly
to their own VMs. Each save check still starts with a fresh writable
disk. The mixer check keeps software emulation because its timing
samples can change under KVM.

The assembly label and module checks wait for each command to appear
on the terminal. Then the driver sends the Enter press and release
together. The checks still read back the emitted modules and run the
guest code. On one host, four guests at a time ran all 11 tests in
65.48 seconds with the previous driver and TCG, then 51.19 seconds
with the new driver and KVM. Both runs used the same GCC ISO. With
the Clang ISO, the new driver ran first and took 50.86 seconds.
The previous driver took 66.51 seconds.

FontEd waits for the selection colors on the letter
`a` before painting. The first pixel of both glyph zero and `a` is
blank, so the background color alone cannot identify the selected
letter. Both file search forms must show the expected name beside
FIND while FILE MASK is visible. The native test waits for all six
Ctrl-Shift-F keyboard events before cancelling the form. It waits for
the cursor at the Adam prompt before starting FindWiz again. The widget
tests wait for the release of Ctrl-L and count both events for each
Down key in the menu. They still check the saved DolDoc bytes.

The disk formatter and dictionary installer keep software emulation.
In a local Clang trial the FAT32 format reached its 180-second limit
under KVM. The dictionary retry took 118 seconds under KVM.

Before either installer runs, the workflow asks QEMU to open an empty
scratch file with `aio=io_uring`. If QEMU accepts it, the workflow sets
`CI_INSTALL_IO_URING=1` for that shard. Only the native and supplemental
installers use this setting, and only for the writable IDE disk. The
DVD, snapshot boots and disk error tests keep their usual settings.
If the probe fails or times out, QEMU selects its default backend.
Once the installer starts, any disk error still fails the test.

On a local Linux host with QEMU 8.2.2, the native installer and its two
cold boots averaged 142.6 seconds with `io_uring` and 168.7 seconds with
the default backend. The supplemental installer averaged 48.8 and
52.1 seconds respectively. Each average covers two TestBoot runs on
the same DVD image with fresh disks. The host checked the copied files
and all 692 supplemental paths on each partition after each run.

The supplemental installer and the floating-point branch tests keep
software emulation. In two local KVM trials the installer ran out of
time before the copy finished. Both TCG runs copied all 692 files.
On one x86 host both guests agreed on expressions 12 and 15 in VMware
and KVM. TCG rounded those two results differently. The
[floating-point test](SourceLayout.md#backend-instruction-selection-and-templates)
checks the last four expressions against a separate sequence of x87
instructions. TCG must also match all 16 recorded DVD results.

On four cores with QEMU 8.2.2, 17 groups ran 35 boots per compiler.
After building their inputs, `make -rR -j4 CI_SHARD=1` took 55 seconds
under TCG and 40 under KVM for GCC. Clang took 51 and 39 seconds.
Both modes passed every check. Each boot reported its accelerator.
The two graphics completion messages took different numbers of polls.

The storage ISO test uses the same accelerator selection. It runs
`ISOCommands.HC` and `ISOLayout.HC` through all 66 levels of the
deep directory case. Each `DirMk` walks the full path again. The test
enables the RAM drive's read cache during setup and cleanup and checks
that the original setting is back before `RedSeaISO` and after `DelTree`.
On QEMU 8.2.2, `make CI_SHARD=1 FRAME_ACCEL=kvm:tcg test-storage-iso`
took 2.5 seconds with GCC and 2.9 with Clang, down from 14.1 and 16.2
on the same machine. The four TCG runs took 20.5 to 21.6 seconds.

Each successful program renews the 30-second wait,
with a one-minute limit for the full boot. The storage I/O and native
text program tests use the same rule. A six-job TCG run reached
`CopyCalls.HC` after 24 successful checks at the old limit. A KVM run
finished 22 checks on the shared assembler DVD just as the wait expired.
A stalled program still times out after 30 seconds. The terminal reader
waits for the current probe's first line before matching its final line
and prompt. The previous result can stay on screen until the next redraw.

The database boot allows a minute to report kernel entry. In Clang
run 52876740688 the guest was still loading Adam after 30 seconds. With
KVM, local database runs took 16 to 18 seconds including the form edits.
The supplemental key help test waits for a result after `PressKeyHelp`
returns. The source window can disappear while the editor still has
keyboard focus.

The native kernel image test requests acceleration for packing, account
and configuration checks, debugging, RAM drives and memory sizes.
Once the guest has written the images, Make can boot Distro, Numbers
and Mount in parallel. Each recipe checks both 512 and 1024 MiB in
separate directories. On one GCC build the six boots took 50 seconds
in sequence and 21 in parallel with KVM, or 45 and 22 seconds with
TCG. Running `--packed-kernel-sizes` without an image name still
checks all six combinations. Splitting these boots and the graphics
failures adds four TestBoot commands without changing the guest count.

Nine desktop targets use the same accelerator selection. The clipboard
test boots twice, for the editor and the original `Rev.HC`. The Once
test still boots separately for the live terminal, the tour and the
installer. The other seven targets cover tour basics and links, the
file manager, the personal menu, sprite resources and two widget tests.
The reference DVD keeps its original machine settings.

`ProcessorServices.HC` checks the three words returned by `CPUId(0)`.
KVM can expose the host vendor. The processor probe requests
`qemu64,vendor=AuthenticAMD` to keep the vendor seen under TCG.
The guest checks and the boot deadlines are the same for both modes.

Each boot that requests an accelerator reports the result of
`query-kvm`. The 512 MiB startup test checks it again when booting
the rebuilt DVD. In runs 52816349392 and 52816349394, the first QEMU
used KVM and the second reported permission denied on `/dev/kvm`.
For accelerated shards the workflow sets `CI_KVM_ACL=1`. The CI
launcher checks access before each accelerated boot and requests a
per-user ACL for the runner if needed. In Clang run 53029346064,
shard 15 still lost access. The source map check took 110 seconds.

With a KVM device and that setting, a `kvm:tcg` request first tries KVM
alone. If QEMU closes the monitor before sending any bytes, reports a
KVM initialization error and exits with status 1, the driver launches
it once more with the original request. This gives the launcher another
chance to restore access. If KVM still fails, QEMU can select TCG.
The driver reports device access and the start of the log on fallback.
It never retries after the monitor greeting. Explicit requests for
KVM alone or TCG alone keep their original meaning.

`make test-qemu-start` checks the launch sequence without booting a guest.
The supplemental theme and GrModels checks use `query-kvm` to select the
original guest's color, depth and mesh hashes for the active accelerator.
On QEMU 8.2.2, the 13 graphics and desktop tests added to the KVM list
ran with four Make jobs in 51 seconds under KVM and 58 under TCG with
GCC. Clang took 49 and 57 seconds. Each run checked the same 14
TicTacToe boards.

Both KVM and TCG run the lecture's original billion-iteration integer
and floating-point loops, check both sums and inspect the subinteger
fields. To compare locally, run `make test-fixed-point-lecture
test-boot-startup-512 FRAME_ACCEL=tcg` and repeat with `FRAME_ACCEL=kvm`
on a KVM host.

The manual and file checks take alternate names from sorted lists of
DVD links. Each guest checks its own links with the editor. The first
file test also checks both registry spellings. The second opens the
native code and address links. Run `make test-doldoc-manuals` or
`make test-doldoc-files` for a whole list in one guest. Append `-1`
or `-2` to run either half on its own.

`TypeTerminalCommand` sends up to 14 scan codes per QMP request.
A shifted character includes both Shift events in the same request.
Before sending the next group, the driver checks that `IRQKbd` put the
expected bytes in `kbd.fifo2`. The Digits test uses this helper for setup
and launch commands. It keeps the original delays for the game's controls.

The terminal editing tests also wait for the guest to drain the FIFO
and check the change in `kbd.cnt`. For example, pressing and releasing
Left sends four bytes. `KbdHndlr` consumes each `E0` prefix with its
following byte and counts two events. The startup keyboard check waits
for each key separately, including the two LED replies for Caps Lock.
It still compares every message in the original loop. The serial reader
checks the log length between reads so an early reply can wake the next
step without copying an unchanged log on every poll.

The editor probes check the command echo and read the document or
prompt after an editor switch.
The source checks fill each transfer to about 60 KiB and compare the
running total of correct paths and line numbers after each batch.

The serial 512 MiB startup and guest-built DVD
checks start ahead of shorter cases. RAM boot, PoleZeros, function-record,
assembler, and multicore checks can run in parallel. Compiler failure tests
run in separate groups for module loading, opcodes, Adam startup, and desktop
fallbacks. Each workflow reports its shard results directly.

After QEMU stops at idle, the boot checks read 64 KiB blocks of usable
E820 RAM above the first MiB with `pmemsave`. The test keeps up to 64 MiB
per stopped guest and discards the blocks before resuming. A 64-bit read
can span adjacent blocks. When a block is unavailable, the monitor reads
the whole request with `xp`. Narrower reads and device accesses use `xp`
directly. The 3072 MiB test compares three words starting three bytes
before a block boundary with 24 separate bytes from `xp`. It checks
that the cache rejects addresses below a megabyte and ranges that wrap.

The Adam source check sorts each heap's blocks, rejects overlaps and
uses a binary search to find each allocation. It checks the entire
allocation against that block and reads the header from the same stopped
guest. This saves a second dump of each heap block. An earlier instrumented
run compared every cached result with a second read through `xp` on the
same stopped guest. The 3072 MiB, 4608 MiB, secondary-slave and q35 cases
all matched.

Live guest tests look up individual exports using `SYS_HASH_STR` from
`Kernel/KHashA.HC`. They read the matching bucket in each table and
compare the export type and full name without touching the guest's use
counts. The stopped boot checks still walk every table, including imports,
modules and duplicate names. The 3072 MiB case also compares each export
address from the full walk with the result of a lookup by name.

On December 15 the GCC 3072 MiB boot case ran three times with each
reader against the same `build/unholyos-test.iso` in QEMU 8.2.2.
The median fell from 14.95 to 4.47 seconds. The planner uses local
Clang timings with four Make jobs for the boot and compiler failure
targets. The Adam failures took 22.78 seconds, the desktop fallback
50.91 seconds, the module cases 4.30 seconds and the opcode cases 1.72
seconds. These times include the guest boot and all host checks.

The December 15 terminal comparison used GCC, QEMU 8.2.2 and four host
CPUs. The table gives seconds per Make target with the driver from
`c4068bc6` and two runs with shorter command intervals. The four targets
ran together. The distribution boot target runs DVD and disk in sequence.
The distribution and source map ISOs and the four guest-built files
for the compiler, linker, kernel and packer matched byte for byte.

| Test | Previous | Run 1 | Run 2 |
| --- | ---: | ---: | ---: |
| Distribution boot | 92.29 | 72.33 | 75.12 |
| Source map | 48.46 | 37.59 | 38.62 |
| Raw compiler | 44.89 | 39.76 | 44.40 |
| Supplemental runtime | 45.92 | 40.16 | 42.07 |

```sh
make -rR -j4 --output-sync=target CI_SHARD=1 test-native-raw-compiler \
  test-source-map test-distro-boot test-supplemental-runtime
```

The stock DVD runners use a private Unix socket for each QEMU GDB
connection. Reference tests can run together when their capture
directories differ. Earlier test records below list the TCP port
used for those runs.

The test runner uses `-rtc clock=rt` for both guests. QEMU sets the RTC
at startup and advances it with a monotonic clock, so host wall-clock
corrections cannot reverse TimeClock punch times during a run.

The six standard boot configurations and
three startup memory sizes run as separate Make targets so a long boot
can overlap other tests. To rerun the 512 MiB startup and guest-built ISO
checks on their own, use `make test-boot-startup-512`.

The [kernel source structure verification](SourceStructureVerification.md)
records the build and boot checks for the extraction of guest probes from
`Kernel/KMain.UCPP` into `Linux/BootProbe.cpp`.

The freestanding kernel uses `-Os`; the host tools retain `-O2`. The DVD
loader relocates to physical address `0x96600`, as in the pinned TempleOS
loader. The file-backed kernel must fit below that address.
The native BSS starts after the fixed bootstrap records at `0x102000`,
and the page tables follow it on a 4 KiB boundary. The DVD and hard-drive
RAM boot tests check that this storage is cleared again on warm entry.
On GCC 13.3.0 the
file-stream baseline's kernel shrank from 522,512 to 407,568 bytes without
changing the loader layout. All nine local QEMU cases passed with `-Os`.
`Kernel/SerialDev/Mouse.HC:KbdMsInit` allocates the five PS/2 FIFO records
and their buffers through `FifoU8New` and `FifoI64New` in `Kernel/KDataTypes.HC`.
UnholyOS now follows that allocation order before installing the device
handlers. The buffers take 40,976 bytes out of the boot BSS. The boot
test checks their heap allocation, capacities and the existing input probes.
Clang may emit a System V `memcpy` call for aggregate copies. Its assembly
entry returns the original destination; the HolyC `_MEMCPY` entry retains
the reference calling convention and return value.

## Lattice drawing and controls

`make test-lattice` boots the distribution DVD and runs the original
Lattice demo. It compares the preview, drawn trail, mouse placement and
mouse aiming with stock TempleOS. Before the demo starts, a callback checks
the context size, owner, heap, bitmap alias and the five callers between
the callback and `WinMgrTask`. The standalone test counts window updates
for two seconds with the trail and preview visible.

```sh
build/Linux/TestBoot --lattice-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/lattice-reference
```

Both runs use PC, qemu64, one vCPU and 512 MiB with QEMU 8.2.2.

## Optical descriptor rejection and disc changes

`make test-dvd-volume-descriptor` changes the five-byte primary descriptor
identifier to `BEA01` on a copy of the DVD. It checks the startup diagnostic,
then boots the original image and changes media through QEMU. The guest calls
`DskChg`, checks that rejection clears the old drive geometry, and reinserts
the original DVD. It verifies that the restored drive can enter `/Home`.

The reference command below checks rejection on the stock TempleOS DVD and
also works with the DVD rebuilt from the pinned original HolyC projects.
The test uses QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB.

```sh
build/Linux/TestBoot --dvd-volume-descriptor-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/dvd-volume-descriptor-reference
```

## DolDoc callbacks

`make test-doc-callbacks` runs the probe from source and from a TOSB
module on UnholyOS. It checks the installed slots, calls with omitted
arguments, replacing and restoring both callbacks, the `GetStr`
default, and leaving dollar mode in both document and raw output.
The source run uses the same HolyC fixture on the pinned TempleOS DVD
with PC, `qemu64`, one vCPU, and 512 MiB on QEMU 8.2.2.

```sh
build/Linux/TestBoot --doc-callbacks-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/doc-callbacks-reference
```

The same make target runs `DocKeySwapProbe.HC`. It reads
`Fs->swap_cnter` with interrupts disabled around the calls so timer
interrupts cannot add a task switch. It checks a consumed key, a caller
that already holds the document lock, suppressed yields, an unhandled
command and partial output with a newline. It also sends raw and mapped
scan codes directly to `DocPutKey`. The expected line is
`Key swaps 7F 0 2 codes FF DONE`.

```sh
build/Linux/TestBoot --doc-key-swap-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/doc-key-swap-reference
```

`make test-task-output` boots the same test ISO and checks `AdamLog`
and `AdamErr` from a user task and from Adam. A HolyC keyboard output
hook verifies the formatted text and the executing task. The test
also checks suppression in single-user mode. The job frame probe checks
52 paths. Its eight logging and exception cases follow the format
buffers, the job sent to Adam, both frees in `JobDel`, a quiet throw,
`PutExcept` and the callers of direct and pending breaks.

```sh
build/Linux/TestBoot --task-output-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/task-output-reference
```

## Task birth, death, and job waits

`make test-task-wait` runs the HolyC calls from Terry A. Davis's
`Kernel/KTask.HC`. A child publishes itself in a shared slot, replaces
itself with its parent, then clears the slot while it is still alive.
The caller checks both task numbers, waits for the child to exit, and
uses `DeathWait(&term,TRUE)` to close a separate HolyC terminal.
Autocomplete uses the same death wait when switched off.

The same test starts two waiters while a target task is busy. One waits
in `TaskWait` and the other waits for a `TaskExe` result in `JobResGet`.
It checks that both suspended tasks have valid frame pointers and return
addresses, then releases the target and checks that both waiters finish
and the queued HolyC expression returns 42.

GCC and Clang builds and the stock TempleOS V5.03 DVD printed
`Task waits FF DONE` on QEMU 8.2.2 with a PC machine, one `qemu64`
CPU and 512 MiB. The reference runner reads the installation and tour
questions from the VGA display before answering them.

```sh
build/Linux/TestBoot --task-wait-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/task-wait-reference
```

## File comparison and merge

`make test-file-diff` builds `build/file-diff-test.iso` and drives the
guest's popup menus with PS/2 input. The test checks both separate and
remaining changes, verifies that aborting a file discards accepted
changes, and checks that aborting all files suppresses the next menu.
It verifies the written bytes, binary-only differences, `Merge`
reports, the `NewFiles` cutoff, and `ZipRep` percentages and order.
The test calls `FileDiffMerge` through two short HolyC functions, `DF1`
and `DF2`. The four caller names and the entire warning then fit on one
78-cell line. An anonymous command can resolve to a different preceding
function on each boot.

To run the same HolyC fixture on pinned TempleOS, use the original DVD
with QEMU 8.2.2, PC, `qemu64`, one vCPU, and 512 MiB.

```sh
build/Linux/TestBoot --file-diff-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/file-diff-reference
```

## Windows bitmap files

`make test-file-bmp` boots `build/file-bmp-test.iso` and runs the HolyC
bitmap probe. It checks the packed header, the indexed and truecolor
encoders, RLE row termination and raw fallback, `.BMP.Z` file I/O, palette
mapping, padded 24-bit reads, DolDoc sprite insertion, screen capture
dimensions, and GR frame conversion with source deletion on a RAM drive.

On QEMU 8.2.2, both guests use `pc`, `qemu64`, one vCPU, and 512 MiB.
The reference run loads the unchanged `FileBMP.HC` from the pinned
checkout, then runs the same probe.
The probe also protects the RAM disk during `BMPWrite`, `BMPScrnCapture`
and `GR2BMPLst`, checks for three `BlkDev` exceptions, then retries
the conversion using the original frames.
Both guests report `BMP checks 3FFFF DONE` and the encoder hashes
`6CB671F2`, `BA18A194`, and `B90246C7` for raw 4-bit, RLE4, and
32-bit output, respectively.

`MediaDefaults.HC` installs temporary flag lists in the caller's symbol
table. It checks the exceptions from `GR2MV` and `Who`, restores the
original list and asks `BMPRead` to open a negative-height image.
`PhotoDefaults.HC` checks the native ISO writer's default flag and
opens the same image as a DolDoc sprite through `DocPhoto`.

```sh
build/Linux/TestBoot --file-bmp-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO /path/to/TempleOS/Adam/Opt/Utils/FileBMP.HC \
  /tmp/file-bmp-reference
```

`make test-bmp-codecs` boots the normal distribution ISO and calls the
native bitmap functions from HolyC. The test checks the encoded bytes,
decoded rows including padding, and final drawing color. It changes and
restores a palette entry, checks clipping across RLE runs and repeats
four 320 by 200 reads three times. Each timing covers `BMPRead` from a
RedSea RAM drive. The checks compare output independently of timing.

For the stock run, use the pinned checkout and original supplemental
discs. The driver transfers Terry A. Davis's `Adam/Opt/Utils/FileBMP.HC`
unchanged, verifies the upload and runs the same probe. It mounts disc 1
to read the five BMP files in `Sup1Graphics` and its `VanGogh` directory.
UnholyOS reads the installed copies under `/Home/Supplemental`.

```sh
export UNHOLYOS_TEMPLEOS_SOURCE=/path/to/TempleOS
export UNHOLYOS_SUPPLEMENTAL_MEDIA=/path/to/discs
build/Linux/TestBoot --bmp-codecs-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/stock-bmp-codecs
```

## HolyC terminal

Startup opens two DolDoc terminals side by side and focuses the left
one. Each terminal reads `::/Doc/Start.DD` from the boot disc and lists
`T:/Home` before its first prompt. The empty RedSea home directory
shows `.` and `..`. `Dir("::/Doc/St?rt.DD*");` lists the startup
document, and `Cd("::/Doc");` changes the current directory. Run
`Cd;` to return home. `Type("::/Doc/Start.DD");` inserts another copy
at the cursor. Type `6*7;` and press Enter to see `ans=0x0000002A=42`. Open statements
continue on the next line. The cursor keys, Backspace, and Delete edit
the document before the compiler reads the command. `WinMax;` expands
the current window. `WinTileHorz;` stacks the terminals by row, while
`WinTileVert;` puts them side by side. Shift+Escape closes the focused
terminal and returns focus to the other one.

The boot suite checks the title, subtitle, links, and home listing in
both terminals. It sends PS/2 keyboard events to test line editing,
multiline expressions, syntax error recovery, `GetStr`, tiling, and
focus. After closing the right terminal, it types `Type` in the left
terminal and checks that the document appears again. It also runs `Dir`
at the prompt and checks the return count. The suite repeats these checks
on the ISO built in the guest. `DirectoryProbe.HC` checks the native
`CDirEntry` layout, wildcard and exclusion masks, single and recursive
searches, flattening, and directory changes on the DVD and on a writable
RedSea RAM drive.

`make test-user-terminal` also checks cursor movement through earlier
terminal lines. It opens `GetStr` with two lines of text, presses Up
twice, and checks that typing changes the earlier output.

To compare redraws, boot each ISO with the same QEMU settings. In a
maximized terminal with AutoComplete off, clear the document and fill
it with 58 lines of text. The timed call forces 350 window manager
updates. The desktop normally runs at about 30 FPS.

```c
WinMax;AutoComplete(0);DocClear(,1);
U8 *s="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghi";
I64 i;for(i=0;i<58;i++)"%s%s%X\n",s,s,i;
F64 bench=tS;Refresh(350,1);"Redraw microseconds %d\n",ToI64(1000000*(tS-bench));
```

With QEMU 10.2.1, PC, `qemu64`, one vCPU, and 512 MiB, the 350
updates took 2.03 seconds on UnholyOS `13582cd`, 1.38 seconds with the
glyph mask routine, and 1.90 seconds on the TempleOS release at the
pinned revision. Normal desktop refresh stayed near 30 FPS in all
three runs. [TempleOS release](https://github.com/cia-foundation/TempleOS/releases/tag/final)

With native Windows QEMU 10.2.50, PC, `qemu64`, eight vCPUs, and 8 GiB,
the original desktop completed 18.9 to 23.6 frames per second in two
samples of about six seconds. With the elapsed-time schedule and glyph
masks, it completed 29.9 FPS in both samples. The pinned TempleOS release
completed 30.1 FPS after maximizing the terminal and disabling
AutoComplete to read the counter. UnholyOS received 635 PIT ticks per
second in the 18.9 FPS run and 618 in the first 29.9 FPS run.
`make test-user-terminal` checks that the refresh deadline advances.

```sh
make -j8 --output-sync=target all
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 8 -m 8192 -boot d -cdrom build/unholyos.iso -serial stdio
```

`DirContextProbe.HC` checks the native record layout, nested contexts,
mask splitting, directory creation, and restore behavior. The DolDoc
probe reads the external attachment from `SpritePutExt.HC` and
checks that a saved document retains its `BP` link. A separate fixture
resolves links by number and tag from its own directory while the caller
stays in `/Home`. It also includes a cycle.
With the DolDoc lexer enabled, `$IS` reads the referenced attachment's
size in a native HolyC expression.

`Demo/Graphics/SpritePut.HC` and `SpritePutExt.HC` are Terry A. Davis's
public-domain programs. The test disc includes both byte for byte at
their original paths. `SpriteProbe.HC` compiles the external map as a
native `$IB` literal and checks its 12,546-byte size. It compares every
pixel against the packed bitmap after drawing onto a filled canvas and
after clipping the bitmap to a smaller canvas. The suite repeats the
probe on the ISO built in the guest.

With QEMU 9.2.0, PC, `qemu64`, and 512 MiB, both UnholyOS and the
pinned TempleOS disc ran `ExeFile("::/Demo/Graphics/SpritePutExt.HC");`
from a maximized terminal after `DocClear(,1);`. Three map regions of
142×87 pixels each matched, including the background through transparent
pixels. The terminal frames and the printed `ExeFile` result differ.
[Pinned TempleOS graphics demos](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Graphics)

[`Doc/Start.DD`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/Start.DD)
is Terry A. Davis's public-domain startup document, copied byte for
byte from the pinned source. Its SHA-256 is
`0f5f7dc1ebd091d2acee39b81b4211a8ffcd0febc423e6b8d5075e9854017530`.
The title uses the runtime `DD_OS_NAME_VERSION` definition. With
`sys_os_version` set to 5.03, both terminals show `TempleOS V5.03`
at column 13 of their respective panes. Help navigation, the directory chooser, border controls,
menus, autocomplete, and the full editor remain pending.

## Copying RedSea files

`FileCopyProbe.HC` runs with a 2,048-block RAM drive. It checks the
filename attributes, self-copy rejection, a 65,573-byte copy across the
64 KiB buffer boundary, compression and expansion on extension changes,
contiguous files, the exact stored blocks of the DVD's `StartOS.HC.Z`,
and an empty file. The probe also checks logical sizes and timestamps.
Both guests printed the same six copy messages and `File copy probe FF`.
The fixture SHA-256 is
`29a53bb7019d46f1d6b1c84652b68e1e494005c2d906cf6c18f6c9497388ffed`.

The focused UnholyOS build used `make -j4 BUILD=build/copy-check all
build/copy-check/unholyos-startup-test.iso`. The focused disc was built with
the existing `MakeISO` tool, the normal loader and kernel, `StartOS.HC.Z`,
`FileWriteProbe.BIN`, and `FileCopyProbe.HC`.
Both `build/copy-check/file-copy-focused.iso` and the pinned TempleOS live
disc ran under QEMU 8.2.2 with `-machine pc -cpu qemu64 -m 512`.
The reference ran the exact fixture through `ExePutS` after a debugger
transfer to an allocated buffer; the native boot ran it from the disc.
The boot suite checks the full output on startup and on the disc built
in the guest.

## RedSea file and directory operations

`FileOperationsProbe.HC` checks preallocated directories, masked copy and
move, nested tree copies, masked recursive deletion, complete tree removal,
and preservation of file bytes and timestamps. It checks both the first
and last allocated blocks of a deleted file in the RedSea bitmap and
verifies that a read-only RAM drive retains the original file. The driver
requires one caught `BlkDev` from the attempt to delete `Guard.BIN` while
the drive is protected. It checks the printed text separately. The two
tree copies return 9 and 7, including the directories, and the final
result is `File operations probe FFF`.

The focused build used `make -j4 BUILD=build/ops-check`; the ISO at
`build/ops-check/file-operations.iso` used the normal loader and kernel,
`StartOS.HC.Z`, `FileWriteProbe.BIN`, and the exact source fixture
(SHA-256 `505323d9de4face5e0c6a6bac2c237a4b1d8242aaf4861b34a0da2c271d6d52d`).
Both this image and the pinned TempleOS distribution ran with QEMU 8.2.2,
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso> -display none`.
The pinned guest ran the same source through `ExePutS` after GDB restored
it into an allocated guest buffer. All 1,102 output bytes, including
copy and deletion messages, matched. The startup and guest-built disc
tests check this exact trace. The original account and distribution
scripts that use these functions also require additional account setup,
applications, and writable drives; they were not run.

## Reading a FAT32 disk

`Linux/Bootstrap/MakeFAT32.cpp` generates a deterministic 68,699,136-byte raw disk
with one primary MBR partition, 512-byte sectors, two mirrored FATs,
two sectors per cluster, and 65,536 data clusters. The root directory
and a 2,501-byte file are fragmented. A two-record VFAT long name crosses
the root directory's cluster boundary. The image also includes a nested
directory, an empty file, a contiguous-name file, and malformed file
chains for rejection tests. A second image has an invalid cluster size.

The native guest discovers the partition at `C:` while booting from DVD.
`Fat32ReadProbe.HC` checks geometry, DOS dates and times, exact file bytes,
the long name, recursive masks and parent links, directory context,
parent file lookup, and explicit/next-block stream reads. Both guests
printed these exact 165 bytes:

```text
fat geometry 2 2048 132130 2 2 2080 3102
fat metadata FRAG.BIN 5 2501 20 02/29/24 12:34:56
fat entry SUB 1024
fat entry LongNameExample.txt 333
FAT32 read probe FFF
```

The probe SHA-256 is
`93501ef88a21a3a7387456686745e079a275d52e69ee1a0275211fda22573cc1`.
The shared disk SHA-256 is
`9c63ff36c1dac69265ad59539fda0777e2a01ab182555064cc807ab6ac57e31a`.
Both guests ran on QEMU 8.2.2 with `-machine pc -cpu qemu64 -m 512`
and `-drive file=build/fat-check/fat32.img,if=ide,index=0,format=raw,snapshot=on`.
The reference used the pinned live distribution DVD. It did not mount
the ATA disk automatically, so the reference wrapper called
`ATAMount('C',BDT_ATA,0x1F0,0x3F4,0)`, marked the device read-only, and
executed the unchanged source through `ExePutS` from a GDB-restored
guest allocation. The image hash remained unchanged after both runs.

`Fat32RejectProbe.HC` checks the HolyC reader on the generated ATA
volume. `LOOP.BIN` repeats the first cluster, and `SHORT.BIN` raises
`Drv` when its link ends the chain too soon. The 100 bytes of `BAD.BIN`
fit in the first cluster, so its unused link to 1 does not prevent the
read. The probe catches `BlkDev` on replacement, file write, deletion
and directory creation. It checks that the original file survives and
the new directory is absent. It reports `FAT32 reject probe 3F` on the
valid volume and `FAT32 invalid geometry rejected` on the invalid volume.
[WholeReads.HC](../Linux/Fixtures/WholeReads.HC) compares these link
values on disposable RAM drives in both guests. The internal byte
reader has a separate [chain validation test](../Linux/TestFAT32Reads.cpp).

The focused and full-suite commands use generated images and QEMU snapshots.

```sh
make -j4 BUILD=build/fat-check test
build/fat-check/Linux/TestBoot --fat32 qemu-system-x86_64 \
  build/fat-check/fat32-test.iso build/fat-check/fat32.img valid
build/fat-check/Linux/TestBoot --fat32 qemu-system-x86_64 \
  build/fat-check/fat32-test.iso build/fat-check/fat32-invalid.img invalid
```

This fixture retains read-only mounts and malformed-image rejection even
when writable FAT32 is enabled on a different test disk. No physical
drive was used for these tests.

## Persistent ATA block writes

`AtaWriteProbe.HC` writes 130 sectors in the unused tail of a disposable
copy of the FAT32 fixture. It enables the reference's read-only override
only for the block writes, then restores the device flags. The probe
checks the complete pattern, a separately addressed sector, both adjacent
guard sectors, and a zero-length write. Both guests reported:

```text
ATA wrote pattern
ATA write probe 3F
```

After shutting down QEMU and booting again with the same writable raw disk,
both guests reported:

```text
ATA persisted pattern
ATA write probe 3F
```

The reference ran on the pinned distribution DVD in QEMU 8.2.2 with
`-machine pc -cpu qemu64 -m 512` and the raw disk attached as IDE index 0.
As in the read test, the wrapper explicitly mounted C: and executed the
unchanged probe via `ExePutS`. The source SHA-256 is
`b9e5da59568ae263833e331d98088268dcf132457ad165f5a6c40badfc2da489`.
The full 68,699,136-byte reference disk matched the expected image after
both boots, SHA-256
`42fc1e42e394c132e02e0dff386094c7210a41cbcfe6630d86b2672588980162`.
The native test compares every byte of the disk to that same expected
pattern after each shutdown. It also runs `AtaWriteRejectProbe.HC` (1F),
checking read-only protection, partition boundaries, and DVD write refusal,
and preserves the existing FAT32 rejection probe. The original input disk
is never opened for writing by these tests.

```sh
make -j4 BUILD=build/ata-check test
build/ata-check/Linux/TestBoot --ata-write qemu-system-x86_64 \
  build/ata-check/ata-test.iso build/ata-check/fat32.img
```

The IDE driver uses LBA28 or LBA48 PIO. It follows `DskATA.HC` and
waits for BSY to clear after writing the last sector. The controller
can still have cached writes. [IDE write tests](ATA.md#persistent-pio-errors)
cover command counts, errors, the drive cache and cold boots.

`test-ata-recovery` injects a single IDE read or write error 70 sectors
into the same 130-sector test. It compares the entire disk after each
boot. `AtaRecoveryProbe.HC` also leaves a two-sector read pending and checks
that an ordinary `BlkRead` of a guard sector succeeds afterward. These
UnholyOS runs use QEMU 8.2.2, `pc`, `qemu64`, 512 MiB, one CPU, and a
private writable copy of the raw IDE image attached at index 0.

```sh
make -j4 BUILD=build/ata-check test-ata-recovery
```

`test-atapi-retry-read` injects one read error into an optical data sector and
compares the returned bytes with the DVD image. `Kernel/BlkDev/DskATA.UCPP`
retries the packet from the same sector and buffer, following
`DskATA.HC::ATAPIReadBlks`. Each retry has a deadline. If a failed transfer
leaves the channel occupied, the driver resets it before issuing another packet.

## FAT32 file and directory mutations

The separate `writable` image from `Linux/Bootstrap/MakeFAT32.cpp` has valid chains,
two FATs and the same partition geometry as the read fixture. Its SHA-256 is
`9e458aed28c8cddcada016e182a64135a07b086bdd351de9ddf91a60bc55568e`.
The driver copies this image into a private temporary file before starting
QEMU. `Fat32WriteProbe.HC` explicitly clears the device's read-only flag
for the duration of the probe and restores it before returning.

Both guests create nested directories, replace a three-cluster long-name
file with a shorter file, check reclamation in both FATs, round-trip
compressed and contiguous files, write an empty file, force directory
growth with 36 entries, and delete a file and an empty directory. They
verify the exact contents, DOS modification dates, both directory-chain
links, and the unchanged original fragmented file. Both print:

```text
Make Directory:C:/Work
Make Directory:C:/Work/Grow
Make Directory:C:/Work/Empty
FAT32 mutation 3F
FAT32 file probe FF
```

On a cold reboot with the same disk, both print:

```text
FAT32 persisted files
FAT32 file probe FF
```

The reference uses the pinned live distribution DVD and explicit `ATAMount`
with QEMU 8.2.2, `-machine pc -cpu qemu64 -m 512`, and a writable raw IDE
index-0 image. The unchanged source SHA-256 is
`3525e241f3b43172d0ca349879cac7fdc2fe28be0c433bed5701670e871d370b`.
The reference disk SHA-256 after the first boot and after the second boot
is `51bdd22f8a92d8641ab781b9d452aa8b195fc1b482c5d563299ff82214eb9c03`.
The native driver compares the entire image after reboot to its first-boot
result, checks both complete FAT copies, verifies the original MBR and boot
sector, and checks the original input image was not modified. Allocation
order and directory timestamps can differ; the images are not asserted
to be byte-identical across the two systems.

```sh
make -j4 BUILD=build/fat-write test
build/fat-write/Linux/TestBoot --fat32-write qemu-system-x86_64 \
  build/fat-write/fat32-write-test.iso build/fat-write/fat32-writable.img
```

FAT32 mounting is still read-only by default. General FAT
cache behavior, cross-linked chain repair, and crash recovery remain
pending.

## FAT32 buffered streams

`Fat32StreamProbe.HC` exercises unbounded growth, preallocation, buffered
updates, seeks, reopening, contiguous streams, and raw compressed-file
copy. The unchanged probe SHA-256 is
`41bcff4d80e16aabd99a53ece93d1891650f3b64427da2ecf71e9cdd8e527932`.
The native and pinned reference guests both report:

```text
Copying C:/ZIP.BIN.Z to C:/ZIP2.BIN.Z
FAT32 stream mutation 3F
FAT32 stream probe 3F
```

On a cold reboot of each guest's own disk:

```text
FAT32 persisted streams
FAT32 stream probe 3F
```

The reference uses QEMU 8.2.2 with `-machine pc -cpu qemu64 -m 512`
and a writable raw IDE index-0 disk. Its disk SHA-256 after both boots is
`260f34c49e2f9d5f3add8d0712fbd6939e7bad0f2b942a6cc7a89ad6c634632b`.
The native test checks complete FAT mirror equality, persistence of the
entire mutated disk across reboot, and preservation of the input image.
The two systems' allocation order and timestamps need not be identical.

`Fat32LongStreamProbe.HC` adds a 300-block stream that crosses FAT sector
boundaries. It checks the complete contents and a backward seek before
and after cold reboot. Native copies can batch adjacent clusters. On an
IDE disk the HolyC stream keeps the write for each displaced cluster
separate, as in `FSetClus`. The final cluster stays in the `CFile`
buffer until the next change of cluster or close.

```sh
make -j4 BUILD=build/fat-stream test
build/fat-stream/Linux/TestBoot --fat32-stream qemu-system-x86_64 \
  build/fat-stream/fat32-stream-test.iso build/fat-stream/fat32-writable.img
```

## FAT32 fragmented streams and recursive file trees

`Fat32TreeProbe.HC` forces a fragmented stream by allocating a separate
file between two writes. It checks the complete file, random block seeks,
the blocker, nested directories, masked copy and move, recursive copy,
rejection of a destination inside the source, masked deletion, and
restoration of the current directory. The native and pinned TempleOS
guests produce identical operation traces ending in:

```text
FAT32 tree mutation FF
FAT32 tree probe 3F
```

After a cold reboot both report `FAT32 persisted tree` and
`FAT32 tree probe 3F`. The two FAT mirrors are compared in their entirety;
the first native and reference FAT tables also match byte for byte.
Only the four expected new cluster allocations survive the deletion of
the copied trees. The original fixture and the post-mutation image are
unchanged by the second boot. The reference disk SHA-256 after both
boots is `2a08f393a723838485047df0c2ed2d6c9061ce4dbd7fb692a21fc09ea4d4136f`.

```sh
make -j4 BUILD=build/fat-tree test
```

## FAT32 formatting

`Fat32FormatProbe.HC` writes a sentinel at the partition's final sector,
quick-formats the volume, checks its empty root and FATs, and confirms
that the sentinel survived. It writes a file, full-formats the volume,
checks that the old file and sentinel are gone, and saves a new file.
The native and pinned reference guests both report:

```text
FAT32 format mutation 3F
FAT32 format probe 0F
```

After a cold reboot of each guest's own disk:

```text
FAT32 persisted format
FAT32 format probe 0F
```

The probe SHA-256 is
`fc860a08d86c5732346a442b7a43931b50574303cfbe48725ff1e143e9a362a6`.
The pinned live DVD ran under QEMU 8.2.2 with `-machine pc -cpu qemu64
-m 512`, explicit `ATAMount`, and a writable raw IDE index-0 fixture copy.
The reference disk SHA-256 after formatting and after reboot was
`149fe048dbe1454a446e707524a9428523bfbdd6429d967ad8b4cd159b409959`.
The native test checks both complete FAT copies, the boot record,
preservation of all sectors outside the formatted partition except the
expected MBR partition type and active flag, zeroes throughout the
remaining data sectors, and persistence of the complete image on reboot.
On the second native boot the driver also attempts a read-only format
and declines the default confirmation on a writable volume using actual
keyboard input. The image must remain unchanged after both refusals.
Volume serial numbers and file timestamps need not match the reference.

```sh
make -j4 BUILD=build/fat-format test
build/fat-format/Linux/TestBoot --fat32-format qemu-system-x86_64 \
  build/fat-format/fat32-format-test.iso build/fat-format/fat32-writable.img
```

## Building a RedSea ISO in the guest

`RedSeaISO` takes an output filename, a source directory, and an optional
stage-two filename inside that directory. It writes an `.ISO.C` file to a
mounted writable RedSea RAM drive. For example, once `B:` is mounted:

```c
RedSeaISO("B:/GuestBuild.ISO.C","::/","::/0000Boot/0000Kernel.BIN.C");
```

The source can be the mounted DVD or a RedSea RAM directory. The guest sizes
the source tree, sorts each directory, copies file bytes and dates, and
patches the included `BootDVD` loader to the copied stage-two extent. The
host builder uses the same descriptor and loader patch code.
`Linux/Bootstrap/MakeISO` uses `--compress-at Doc/Start.DD.Z Doc/Start.DD` to
encode the source using the same routine as the guest. The 200-byte
archive matches `/Doc/Start.DD.Z` on the pinned live CD, and the guest
expands it when opening `::/Doc/Start.DD`. `--dir Home` adds an empty
directory. The boot suite checks both directory records and the
archive checksum. The dates shown by `Dir` come from the image read by
the guest.

The QEMU boot suite runs `RedSeaISOProbe.HC` through `ExeFile` at 512,
3,072, and 4,608 MiB. The boot harness mounts a separate RAM drive `A:`
sized for both source volumes and ISO overhead, leaving the fixed-size
file-operation test drive `B:` intact. It reads the two output files from guest RAM, checks
the boot image against every source file, and checks that the data image
contains the selected nested directory. The probe also checks that missing
and out-of-tree stage-two files and an output path inside the source tree
return zero. The suite cold boots the 512 MiB result and saves it as
`build/unholyos-guest-built.iso` with the default `BUILD` setting.

The local build used GCC 13.3.0, NASM 2.16.01, and QEMU 8.2.2 for
`make -j4 test BUILD=build/gcc`. The resulting image reached
`UnholyOS kernel entered in 64-bit mode` in a new QEMU 9.2.0 window:

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/gcc/unholyos-guest-built.iso -display gtk -serial stdio
```

The guest copies files already present in the source tree. Rebuilding the
kernel and loader from source inside the guest still requires the guest
toolchain. File-backed devices are covered separately below; this builder
still uses a temporary RAM volume.

## Reference

The source reference is [TempleOS at c26482bb6ad3f80106d28504ec5db3c6a360732c](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c). Keep the checkout outside UnholyOS and verify the revision before comparing source. The reference ISO used for the VM comparison contained the same `0000Boot/0000Kernel.BIN.C` bytes as that checkout.

- `Adam/Opt/Boot/DskISORedSea.HC` writes the descriptors, El Torito catalog, and stage-one boot image. The host builder and guest writer share the descriptor and loader code.
  A conventional kernel can occupy up to 584,192 bytes. A shifted
  kernel normally gets one extra sector as in TempleOS. When that would
  require 287 sectors, the builders use the exact count if it fits.
  The loader copies the full boot sector to `0x96600`. Up to 285 sectors
  use the 465-byte TempleOS loader with zero padding. Larger images
  select an extra loop after `BDVD_END`. Both paths read the first
  sectors directly into memory starting at `0x7C00`. Only 512 bytes
  remain below the loader, so it reads sector 286, when needed, at
  `0x7400`. After removing the RedSea prefix, it appends the 512 to 2,048
  bytes that fit. `make test-dvd-loader-boundary` checks the complete
  final 2 KiB of the kernel at all four alignments. It also checks the
  version marker, address, count and truncated reads for the extended
  debug DVD described above.

  The native `MakeBoot` publishes the five `DD_BOOT_HIGH_LOC_*` strings
  that Terry A. Davis's `BootDVD.HC`, `BootHD.HC`, `BootMHD.HC` and
  `BootMHD2.HC` create at include time. DolDoc reads the DVD range in
  `Doc/MemOverview.DD` from these definitions. `BootLabels.HC` checks
  the four live templates before installation. The BIOS partition
  loader has 159 bytes of code and data after the 90-byte volume
  header. The master boot record uses 201 bytes and its menu occupies
  574 bytes in `BootMHD2.BIN.C`. The guest installer updates the live
  addresses, block count and menu before it writes the two stages.
  The separate AHCI build keeps its BIOS stack and read checks.
- `Adam/Opt/Boot/BootDVD.HC` starts at `BDVD_START`, relocates to low memory above the kernel area, reads the kernel one DVD block at a time, and shifts it down to `BOOT_RAM_BASE`. The high half of EAX carries the RedSea shift and EBX carries the DVD block.
- `Kernel/KernelA.HH` defines `CBinFile`, `CKernel`, and `CGDT`. The disk image uses their startup layout. The linker fixes the kernel at the DVD address. `MakeBIN --kernel-image` packs the ELF sections and appends TOSB exports for `LoadKernel`. The reference applies its relocation records during startup, while the native image contains its final addresses from the link.
- `Kernel/KStart16.HC`, `Kernel/KStart32.HC`, and `Kernel/KStart64.HC` describe the real-mode firmware calls, the change to flat 32-bit segments, and the change to 64-bit mode.
- `SYS_FIND_PCIBIOS_SERVICE_DIR` and `SYS_FIND_PCI_SERVICES` in `Kernel/PCIBIOS.HC` validate the BIOS32 directory checksum and resolve the PCI service before paging. Both guests found the same SeaBIOS entries. `FarCall32` switches to protected mode for a PCI read and restores long mode, Adam's stack, FS, and GS before returning.
- `Kernel/Mem/PageTables.HC` sets up 2 MiB identity mappings in ascending PML2, PML3, and PML4 order and reserves another 4 GiB of address space for device aliases.
- `SysGlblsInit` in `Kernel/KMain.HC` reads the cache-line width, sets the focus task, initializes the macro and PCI queues, and allocates the bit tables, extension slots, and decimal powers. The x87 sequence in `Kernel/KMathA.HC` produces the same 618 binary64 slots in QEMU, including the unused zero slot. The native routine sets up keyboard devices and disk cache before the decimal table. It then initializes screen capture, resets the progress bars and allocates the debugger cache and fault stubs.
- `Mem32DevInit` in `Kernel/Mem/MemPhysical.HC` starts with the device window at 0xE0000000 and inserts firmware ranges contained in a free span. It returns rejected descriptors and empty tails through `Free`. The boot allocator uses the reference's debug-off heap headers and separate caches for small allocations and page blocks.
- `UncachedAliasAlloc` in `Kernel/Mem/MemPhysical.HC` remaps the reserved top 4 GiB onto the lowest 4 GiB of physical memory with the same uncached page flags. The boot display uses the alias for VGA memory, following `SysGrInit` in `Kernel/KMain.HC`.
- `SYS_INIT_16MEG_SYS_CODE_BP` in `Kernel/Mem/PageTables.HC` records the E801 RAM above the page tables as the first free code block. The block pool uses 512-byte allocation units.
- `Kernel/KStart64.HC` saves the initial FPU state, initializes the bootstrap CPU through `CPUStructInit` in `Kernel/MultiProc.HC`, and sets its address as the GS base with `SET_GS_BASE` from `Kernel/KUtils.HC`. UnholyOS uses the reference stack argument order and callee cleanup for the assembly-to-C++ call. After CPU setup, startup initializes Adam's fixed heap and calls `TaskInit` from `Kernel/KTask.HC`. The task receives the initial FPU image, a 1,024-bucket hash table, a heap-backed stack, and the working directory `/Home`. Startup sets FS and switches to Adam's saved RSP before it jumps to `KMain`. The assembly entry then aligns the stack for the diagnostic C++ function.
- `MemPagTaskAlloc` in `Kernel/Mem/MemPag.HC` takes 512-byte pages from the low-memory code pool. `MAlloc` in `Kernel/Mem/MAllocFree.HC` supplies the small and page-backed allocations used by Adam.
- `BlkPoolsInit` in `Kernel/Mem/BlkPool.HC` extends the code pool after entry. `BIOSTotalMem` in `Kernel/Mem/MemPhysical.HC` determines whether Adam needs a separate data heap. For larger guests, `HeapCtrlInit` links the heap to the data pool, whose free list includes usable E820 RAM above the code limit.

- `IntInit1` in `Kernel/KInts.HC` builds and loads 256 ring-0 interrupt gates. Each points to `IntNop`, which acknowledges both 8259 controllers and the local APIC. A debugger-injected NMI reached that handler and returned to the same instruction and stack in both guests. Interrupts from maskable hardware stay disabled at this stage.
- `TimersInit` in `Kernel/KMain.HC` programs PIT channel 0 with mode byte `0x34` and divisor 1192. It enables HPET through the Intel LPC bridge when present, then checks the timer period and enables the main counter through the uncached alias. In both guests, QEMU's PC and Q35 machines reported a 100 MHz HPET. With `-machine pc,hpet=off`, both used the PIT for the initial `TimeCal` sample. A second call from GDB verified that UnholyOS updates the TSC frequency and kHz values on either clock source. The normal second call belongs to the compiler-loading stage.
- `IntsInit` and `IntInit2` in `Kernel/KInts.HC` program the PIC and install dedicated gates. Both guests have PIC offsets `0x20` and `0x28`, masks `0xFA` and `0xFF`, and the same gate roles after `IntInit2`. UnholyOS enables maskable interrupts after installing those gates. TempleOS enables them before that step.
- `IRQ_TIMER` and the context save and restore in `Kernel/Sched.HC` record Adam's interrupted state. `IntCore0TimerHndlr` in `Kernel/KMisc.HC` increments jiffies, adds 1193 to the timer count, and acknowledges IRQ0. UnholyOS resumes Adam after each tick. The boot test checks the timer and context-restore counters while the guest is halted between interrupts.
- `IntFaultHndlrsNew` in `Kernel/KInts.HC` builds seven-byte exception stubs. `INT_FAULT` saves the vector, error code, and interrupted state. Early boot faults print a serial diagnostic and halt. Once the compiler is available, `Fault2` dispatches to an attached debugger or enters the raw debugger. The earlier GDB checks triggered an invalid opcode and a general-protection fault. Both diagnostics matched the expected instruction address and error code.
- `BootDVDProbeAll` and `BootDVDProbe` in `Kernel/BlkDev/DskATAId.HC` try PCI IDE ports and the legacy channels. The probe rereads the BIOS-supplied DVD block and compares the kernel compile timestamp at the supplied shift. QEMU traces for both guests show `START STOP UNIT` and `READ(12)` on the secondary IDE device. `ATAPIReadBlks2` in `Kernel/BlkDev/DskATA.HC` supplies the native 2,048-byte sectors for the 512-byte RedSea view.
- `ISOInit` in `Kernel/BlkDev/DskCDDVD.HC` looks for the RedSea publisher in the supplementary descriptor and advances the volume offset for a bootable disc. `RedSeaInit` and `RedSeaFileFind` in `Kernel/BlkDev/FileSysRedSea.HC` read the boot record and the 64-byte directory records. UnholyOS attaches the read-only boot volume to Adam after mounting it. Its file reader can read a byte range from a contiguous file. In a separate test, GDB set the DVD handoff to the pinned TempleOS disc on the second IDE unit, and the guest checksum matched the full 189,760-byte kernel file on that disc. Disk caching remains pending; the read-only ATA/FAT32 path is described above.
- `FileRead` in `Kernel/BlkDev/DskFile.HC` checks Adam's resident file table, tries the requested and alternate names in the target directory, then searches its parents. The native RedSea entry point follows that order and returns the file size and attributes with a zero-terminated buffer. `ArcExpandBuf`, `ArcCompressBuf`, and `ArcEntryGet` in `Kernel/Compress.HC` define the stored, 7-bit, and 8-bit streams, width changes, and dictionary reuse at 12 bits. The host test reproduces both pinned compressed archive streams byte for byte.
- `Cmp` in `Compiler/CMain.HC` emits the `CBinFile` header and patch records read by `LoadPass1` and `LoadPass2` in `Kernel/KLoad.HC`. UnholyOS validates the records, aligns the executable body, and installs symbols in Adam's hash table using the bucket order from `Kernel/KHashA.HC`. It resolves relative imports when a later module publishes an export. `LDF_JUST_LOAD` defers entry execution; ordinary loading runs entries even with pending imports, and each explicit `LoadPass2` runs them again. Existing caller probes defer their entries until the providers they call are present. The full kernel symbol set remains pending.
- Kernel exports use HolyC stack arguments and callee cleanup. `Kernel/Mem/MAllocFree.HC` supplies the heap and string allocation contracts, including the negative offset before an aligned pointer. `Kernel/KHashA.HC` and `Kernel/KHashB.HC` supply the hash lookup and insertion rules, including matching across parent tables. `Kernel/StrA.HC`, `Kernel/KUtils.HC`, and `Kernel/KMathB.HC` supply the string, bit, memory, and numeric calls. Allocation exceptions and configurable variable initialization at boot are pending.
- The pinned TempleOS compiler built `Linux/Fixtures/LoadProbe.BIN` and `LoadCaller.BIN` from the adjacent HolyC source files using `Cmp`. The two guests produced 40 and 28, preserved a relocated function address, and loaded the probe at its requested 128-byte alignment. The probe also imported `SYS_COMPILE_TIME` and called `_MEMCPY` with HolyC stack arguments. The copy returned the address just past its destination, as implemented in `Kernel/KUtils.HC`. The 4.5 GiB test checks that a data-heap relocation reaches an allocation above 4 GiB.
- The pinned compiler also built `RuntimeProbe.BIN` from `RuntimeProbe.HC`. Both guests reported `0xff` with QEMU PC, `qemu64`, and 512 MiB. The probe checks allocation and aligned heap headers, string calls, hash instances and use counts, numeric and bit calls, and imported globals. It checks the exact `Pow10I64(2)` return bits (`0x4058fffffffffffe`).
- The same probe checks all 512 bits in each character map from `Kernel/StrA.HC`, including the high bytes and the special whitespace used by DolDoc. It checks `LstMatch` aliases and ambiguous prefixes, list sizing and queue cleanup from `Kernel/KDataTypes.HC`, and zero-filled gaps across 512-byte queue-vector nodes. It also checks the callback arguments, call count, and equal-key order from `Kernel/QSort.HC`. A separate link-only run of the pinned `Compiler.BIN.Z` left 49 unresolved import groups, down from 68 before these routines and maps were exported. Initializers stayed disabled.
- The pinned compiler built `FileReadProbe.BIN` from `FileReadProbe.HC`. Both guests reported `0x7f` under QEMU PC with `qemu64` and 512 MiB. It checks `DirNameAbs`, `FileNameAbs`, `DirFile`, `ExtChg`, and `ExtDft` from `Kernel/BlkDev/DskStrA.HC`, including the first-dot extension rule. It reads the expanded `StartOS.HC` by relative name, by its archive name, and through parent search. It also checks the plain kernel file attributes, a missing file, and a resident file table hit. The path helpers use the current task directory and the boot and home aliases for the mounted DVD.
- The same compiler built `FileWriteProbe.BIN`, which mounts a fresh `B:` RAM drive in each guest. `BlkDevInit` in `Kernel/BlkDev/DskBlkDev.HC` supplies the allocation and formatting rules. The probe checks the packed `CBlkDev` layout, disk geometry, bitmap, and root entries. It tests `RedSeaFileWrite` and `RedSeaDirNew` in `Kernel/BlkDev/FileSysRedSea.HC` through block reads and writes, nested directory creation and growth, file replacement, empty files, and resident cache updates. The resulting `StartOS.HC.Z` stream has the pinned 889-byte size and checksum. Hard-disk and FAT32 writes remain pending.
- The pinned compiler built `ExceptProbe.BIN` from HolyC `try`, `catch`, and `throw` statements. `PrsTryBlk` in `Compiler/PrsStmt.HC` emits separate catch and cleanup labels. `SysTry`, `TestExcept`, and `TakeExcept` in `Kernel/KExcept.HC` define the two stack transitions. A catch runs on the throw stack with the handler's saved registers, then resumes at its cleanup label on the saved stack if it accepts the exception. The probe covers early return, nested catches, propagation, caller addresses, interrupt flag restoration, and heap and queue cleanup. UnholyOS reports exceptions on serial. Adam's log, symbolic exception output, and the interactive debugger remain pending.
- The pinned compiler built `FormatProbe.BIN` from `FormatProbe.HC`. Both guests reported `0x1ff` with QEMU PC, `qemu64`, and 512 MiB. `PrsExp.HC` supplies the caller-cleaned stack layout for variadic arguments. `StrPrintJoin` in `Kernel/StrPrint.HC`, the math routines in `Kernel/KMathA.HC`, and `DefineLstLoad` in `Kernel/KDefine.HC` supply the formatting and list behavior. The probe checks all four string entry points, buffer growth, integer and floating-point conversions, quoting, define lists, date and time, raw and linked pointers, file text, and exceptions. Boot tests also check ordinary output, diagnostics, and silent mode on serial. A link-only load of the pinned `Compiler.BIN.Z` at this stage left 26 unresolved import groups, down from 38.
- The pinned compiler also built `HashCaller.BIN` and `HashProbe.BIN`. Both guests reported `0x3f` with QEMU PC, `qemu64`, and 512 MiB. `HashSrcFileSet` and `HashDel` in `Kernel/KHashB.HC` and `ClassMemberLstDel` in `Compiler/LexLib.HC` supply source links and ownership rules for compiler records. The probe checks help indexes, private flags, child tables, members, function pointer records, and owned and borrowed data. `SysSymImportsResolve` in `Kernel/KLoad.HC` patches the caller's function and global imports when the corresponding typed entries appear. The probe checks function names and offsets from `Kernel/FunSeg.HC` and confirms that the relocated call still works after the exports are removed from the table. The boot tests verify that kernel exports and their names belong to Adam's heap. A link-only load of the pinned compiler now leaves 22 unresolved import groups. The compiler initializers and debugger-backed symbol lookup remain pending.
- The pinned compiler built `DocProbe.BIN`. Both guests reported `0x7f` with QEMU PC, `qemu64`, and 512 MiB. `DocNew.HC`, `DocPutS.HC`, `DocPlain.HC`, `DocRecalc.HC`, `DocBin.HC`, and `DocFile.HC` under `Adam/DolDoc` define the document records and storage rules. The probe checks the native ABI, allocation and deletion, text and cursor records, literal markup formatting, binary attachment renumbering, and a write to a RedSea RAM drive. It also reads the unmodified `StartOS.HC` into 86 document entries and saves the original 1,158 bytes unchanged. `%$F` now uses the document serializer. Editor input, prompt dialogs, external binary links, and HolyC expressions in markup need further work. A link-only load of the pinned compiler now leaves 13 unresolved import groups. The compiler initializers remain pending.
- The pinned compiler built `CompilerRuntimeProbe.BIN`. Both guests reported `0x3f` with QEMU PC, `qemu64`, and 512 MiB. `Kernel/BlkDev/DskAddDev.HC` and `DskDrv.HC` define the shared device and drive tables, including the boot and home aliases. The probe changes the home path and scratch document name and checks that path lookup and `DocNew` read both values. It also checks the boot DVD read counter, previous-state returns from `Raw` and `DbgMode` in `Kernel/KMisc.HC`, file and address links from `Kernel/BlkDev/DskDirA.HC`, sparse source maps from `Kernel/FunSeg.HC`, the fix link from `Kernel/EdLite.HC`, and the error message written to Adam's document by `AdamErr` from `Kernel/Job.HC`. Drive registry persistence, the debugger display, and cross-core jobs remain pending.

In a separate QEMU run, GDB loaded the pinned `Compiler.BIN.Z` and called its `CmpCtrlNew` and `CmpCtrlDel` routines. The first call set up the supplied lexer buffer at line 1 and selected `~/Tmp.DD.Z` as the default file. The second restored heap usage, and both restored the caller's stack. Six import groups remained unresolved. Initialization of the pinned compiler module remained pending in that run.

`LexGetChar`, `LexInStr`, and `Lex` in `Compiler/Lex.HC`, and `CmpFillTables` in `Compiler/CInit.HC`, define how plain source becomes tokens. The C++ scanner preserves the token IDs, source line and lookahead fields, and literal encodings. In QEMU 8.2.2 with PC, `qemu64`, and 512 MiB, the pinned compiler and the C++ scanner produced the same FNV-1a signatures over token IDs, lexer positions, and payload bytes. `LexProbe.HC` produced `0x8676a65fcd40fc3d`. A second input with newline, dot, at-sign, and character-constant flags produced `0xbf6dea4d260e4444`. The inputs cover nested comments, dollar markup, long strings, embedded NULs, packed character constants, and the reference's treatment of `5e+2`. The large decimal literals verify that the lexer multiplies the integer mantissa by the power of ten in x87 before storing the binary64 result.

`LexIncludeStr` in `Compiler/Lex.HC` and `LexBackupLastChar` in `Compiler/LexLib.HC` preserve the parent stream's lookahead across includes and define expansions. The keyword records use the IDs in `Compiler/OpCodes.DD` and the hash layout from `Compiler/AsmInit.HC`. In QEMU 8.2.2 with PC, `qemu64`, and 512 MiB, the two guests produced the same signatures for `LexDirectives.HC` in JIT and AOT modes. The signatures include token values, source lines, lookahead, include depth, and define-frame flags. The fixture checks nested includes, a missing include, the default `.HC.Z` extension, define continuation and redefinition, `#ifdef`, `#ifndef`, `#ifjit`, `#ifaot`, `#else`, and `#endif`. Both guests also find the same macro values, the nested header's source link, and the help-file record with its joined index. Tests verify that deleting the lexer and its temporary tables returns heap usage to its starting value.

`LexAttachDoc`, `LexGetChar`, and `LexDollar` in `Compiler/Lex.HC` feed DolDoc entries into the token stream. With the DolDoc run-level bit set, `#include` loads a document and expands defines through plain-text frames. Under the same QEMU configuration, both guests produced `0x5bdc53a30085a3c4` for a root document with tabs, shifted text, and quoted markup. The original `Demo/DolDoc/TextDemo.HC` and `Demo/Graphics/SpritePlot.HC` from the pinned checkout produced `0x22cc259f6558ab8f` and `0xc37e51fd8b8a58ba`. The sprite signature covers the inserted bytes, binary size, and the graphics macros from `Kernel/KernelA.HH`. The last attachment in the pinned `SpritePlot.HC` lacks one byte. TempleOS reads the zero appended by `FileRead`, and UnholyOS supplies that byte when it loads the attachment. Both demo files are Terry A. Davis's public-domain source. The tests check that the document and lexer allocations are released after scanning.

`PrsExpression2` and `LexExpression2Bin` in `Compiler/PrsExp.HC` parse an expression into intermediate code and compile it to a callable routine. The C++ parser uses the precedence from `Compiler/CInit.HC`. The emitter writes x86-64 code into the guest code heap and returns the result in RAX. It handles signed and unsigned 64-bit integers, binary64 values, packed character constants, `defined`, and reads of globals of those numeric types. Operators include comparison chains, bitwise shifts of binary64 representations, and x87 power from `SYS_POW` in `Kernel/KMathA.HC`. Logical operators evaluate both operands when the expression returns a value. `#if` and `#assert` use the same expression path for these forms.

Under the same QEMU configuration, both guests ran the 42 expressions selected by `ExpressionProbe.HC`. Each routine ran twice with a different value of one global. The hash of the returned type IDs and result bits was `0x452a7a6d75541fd2` in both guests. In separate runs, both guests reached a divide error when evaluating `0 && (1 / 0)` as a value. The UnholyOS boot suite also checks the failed-assertion warning, rejection of an incomplete expression, and restoration of both heaps.

`LexStmt2Bin` in `Compiler/CMain.HC` and `ExeCmdLine` in `Kernel/KTask.HC` drive statement compilation and execution. The native compiler handles scalar globals, assignments, and fixed-arity scalar functions. It follows `PrsFunCall` in `Compiler/PrsExp.HC` for default arguments and right-to-left evaluation. The emitter uses the parameter offsets and callee cleanup rules from `PrsFunJoin` and `PrsFun` in `Compiler/PrsStmt.HC` and the x87 conversions from `ICFCvt` in `Compiler/BackFA.HC`.

`PrsIf`, `PrsFor`, `PrsWhile`, and `PrsDoWhile` in `Compiler/PrsStmt.HC` lay out the statement stream with branch targets. Scalar locals use negative RBP offsets as in `PrsVarLst` in `Compiler/PrsVar.HC`. A return branches to the function epilogue and a break branches to the innermost loop exit. The branch rules in `OptBrZero` and `OptBrNotZero` in `Compiler/OptLib.HC` make `&&` and `||` short-circuit in conditions. Prefix and postfix increment and decrement update scalar locals and globals.

In QEMU 8.2.2 with PC, `qemu64`, and 512 MiB, both guests compiled the same `FunctionProbe.HC` source. Its 27 result types and values produced `0x6ebe7d79f6232350`. The fixture covers defaults, nested calls, parameter cleanup, conversions, assignments, short-circuit side effects, local variables, loops, recursion, and calls that retain the earlier definition of a function. It includes Terry A. Davis's unmodified `Recurse2` and `Recurse3` functions from the pinned `Demo/StkGrow.HC`. The boot test also runs a top-level branch, calls a newly compiled function through the kernel's HolyC stack adapter, and checks that invalid definitions leave no symbol and both heaps return to their starting usage.

`LexExtStr` in `Compiler/LexLib.HC` joins adjacent string tokens and includes the trailing zero. The compiler puts string bytes after the generated instructions and keeps the block alive when a command may leave pointers to those bytes. `PrsFunCall` in `Compiler/PrsExp.HC` lowers a leading string or packed character statement into a call to `Print` or `PutChars`. The runtime headers follow `Kernel/KExts.HC`. Variadic calls put the fixed parameters first on the stack, then `argc`, then the inline `argv` slots. The caller removes the arguments and evaluates them from right to left.

The complete, unmodified `Demo/Print.HC` by Terry A. Davis produced the same 230 output bytes in both guests under the same QEMU configuration. The boot test now runs it through `ExeFile`. `PrintSourceProbe.HC` produced another 58 matching bytes. It checks ordinary calls, arguments with side effects, adjacent strings, the packed character shortcut, and a call to `PutS`. The reference test captured bytes at its keyboard device output handler. UnholyOS sent the same bytes to serial.

`ExeFile` and `ExePutS` in `Compiler/CMain.HC` drive source execution through the normal lexer and command loop. `ExeFile` supplies the default `.HC.Z` extension and uses the include path, which can read `.HC` when the compressed file is absent. The first source command installs compiler keywords and types in a table linked from Adam's symbol table, following `AsmHashLoad` in `Compiler/AsmInit.HC`. The task owns the declarations published by source commands. `CCF_JUST_LOAD` compiles the file and skips execution of its emitted top-level statements.

`PrsStreamBlk` in `Compiler/PrsStmt.HC` runs each `#exe` block in the task's symbol context. `StreamPrint` in `Compiler/CMisc.HC` appends generated text, which the lexer reads before resuming the enclosing source. `StreamExePrint` in `Compiler/CMain.HC` evaluates generated code in the saved context and returns its answer. With matching QEMU PC, `qemu64`, and 512 MiB settings, both guests ran `StreamProbe.HC` through `ExeFile` and returned 164. The output matched for load-only execution, nested file execution, a generated function and define, and a local declaration generated inside a function.

The indexed boot checks nest two `#exe` blocks around a failing
`StreamPrint`. They verify both queues, the next command's result and
the retained formatting buffer. In the public HolyC entry a propagated
exception keeps the compiler on the queue. A separate child task tests
that behavior without leaving an interrupted compiler in Adam.

`PrsClassNew` in `Compiler/PrsLib.HC` stores each pointer level next to its base type. `PrsArrayDims` in `Compiler/PrsVar.HC` records the trailing element counts used by multidimensional indexing. The compiler uses these layouts for 8-, 16-, 32-, and 64-bit integers, `F64`, typed pointers, and fixed-size local and global arrays. It follows `PrsUnaryModifier` and `PrsAddOp` in `Compiler/PrsExp.HC` for postfix casts, member access, and scaled pointer arithmetic. Integer unions from `Kernel/KernelA.HH` expose the little-endian subfields of wider integers. The emitter uses the pointed-to type for load and store widths, following `ICDeref` in `Compiler/BackLib.HC` and `ICAssign` in `Compiler/BackC.HC`.

`MemoryProbe.HC` produced 144 matching output bytes in both guests under the same QEMU configuration. It checks multidimensional indexing, pointer arguments and returns, increments, postfix casts, and narrow loads and stores. In the tested calling convention, a function declared `I8` can return the full register value 255 after evaluating a wide expression. Reading that same byte from memory produces -1. The boot suite also verifies the configurable global fill byte and checks that invalid dimensions leave no symbols or live allocations. The complete, unmodified `Demo/SubIntAccess.HC` by Terry A. Davis produced 141 matching output bytes through the native compiler.

`PrsClass` in `Compiler/PrsStmt.HC` and `PrsVarLst` in `Compiler/PrsVar.HC` define packed member offsets, single inheritance, overlapping union members, and the lifetime of static locals. UnholyOS completes a forward declaration in place so existing pointer types refer to the completed class. It supports named unions, anonymous unions inside classes, and scalar-backed unions. `PrsVarInit` and `PrsVarInit2` in `Compiler/PrsVar.HC` define positional initialization of global and static storage, including fixed-size arrays, nested objects, and strings in byte arrays.

`AggregateProbe.HC` produced 145 identical output bytes in the two QEMU guests. It checks packed offsets, pointer links through a forward declaration, inherited fields, union overlays, evaluation order, and persistent static values. The pinned compiler treats an omitted first array dimension as zero, so a nonempty initializer for that dimension fails. It writes the derived class's own initializer fields starting at byte zero. The boot suite checks both cases, completion after a failed class definition, and release of uncommitted storage after a failed initializer. Whole-object assignment and value arguments, metadata declarations, initializers that would write beyond overlapping union storage, `goto`, `switch`, native variadic function definitions, indirect calls, and full ahead-of-time compilation remain pending.

`Compiler/CInit.HC` gives the ten compound assignment operators the same right associativity as `=`. `PrsAddOp` in `Compiler/PrsExp.HC` scales pointer offsets for `+=` and `-=`. The emitter saves the destination address once, evaluates the right operand, then reads and updates the destination. It applies the immediate power-of-two substitutions from `Compiler/OptPass012.HC` when it emits the update. Integer division uses the destination's signedness as in `ICDivEqu` in `Compiler/BackA.HC`. Narrow results can differ from the value read back after the store.

`CompoundProbe.HC` produced 297 identical output bytes in QEMU 8.2.2 with PC, `qemu64`, and 512 MiB in both guests. The pinned guest ran the fixture through `ExePutS` and captured the output through `KeyDevAdd`. The UnholyOS boot suite runs it through `ExeFile` at 512, 3,072, and 4,608 MiB and checks the entire output. The fixture covers all ten operators, a right operand that changes the destination after its address is computed, chained assignments, pointer offsets, narrow results and stores, and floating-point operations. The boot suite also checks that assigning to a constant inside a function publishes no function and leaves both heaps at their starting usage.

A separate QEMU run loaded the probe through the `.BIN.Z` fallback. In another run, the loader rejected a probe with an out-of-range `IET_MAIN` offset. GDB confirmed that the caller's import stayed pending and the rejected module had no hash table entry.

The test archives in `Linux/Fixtures` are Terry A. Davis's public-domain files from the pinned distribution. `StartOS.HC.Z` is the original 889-byte root file. `KDbg.HC.Z` is the original 7,295-byte file in `/Kernel`. The 8-bit test uses the 14,463 bytes returned by `FileRead` in the pinned guest, including the original `0x1F` spacing bytes. In a separate test, GDB selected the pinned DVD in UnholyOS and invoked `FileRead` for `/Kernel/KDbg.HC`. The returned bytes matched the pinned guest. [TempleOS credits](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/Credits.DD)

With matching QEMU 9.2.0 PC and `qemu64` settings and 512 MiB of RAM, both guests reported `CS=0040`, `CR0=80000031`, `CR3=509000`, `CR4=b0`, and `EFER=500`. TempleOS reached the windowed terminal. UnholyOS displayed its kernel entry line.

Debugger stops in both guests matched the boot CPU fields, initial FPU control word, and free code block after `SET_GS_BASE`. At `KMain` entry, the Adam record, heap accounting, FS base, and stack pointer matched. The random seed comes from each boot's timestamp counter. After block-pool initialization, the sampled heap and pool records matched at 512 MiB, 3 GiB, and 4.5 GiB. Injected E820 records matched the reference on range splitting, overlap rejection, and empty-tail removal.

## Compiling a HolyC module in the guest

`Cmp` reads HolyC source or a `.PRJ` file and writes a relocatable TOSB
module. With a writable RAM drive mounted as `B:`:

```c
Cmp("::/CmpProbe","B:/CmpOutput","B:/CmpOutput.BIN.Z",':');
```

The boot test uses the source files from the startup-test DVD. It checks
that the compiler writes the requested DolDoc source map and leaves the
caller's symbol table alone. An invalid source compile returns one error
and preserves the previous output file. Loading the valid module runs
its top-level statements and reports `cmp module 32 ready`. The module
uses recursion, static storage, a constant array initializer, and an
import of the guest's `Print` function.

The tests also compile and load Terry A. Davis's unmodified
`Demo/Print.HC`. Its 230 output bytes match the original guest's output.
With QEMU 9.2.0 PC, `qemu64`, and 512 MiB, pinned TempleOS's `Load`
executed the `CmpProbe` module produced by UnholyOS and printed the same
`cmp module 32 ready` line. The GCC boot suite saves that module as
`CmpOutput.BIN.Z` under `BUILD`.

The linker test builds `ImportCaller.HC` and `ImportProvider.HC` inside
the guest. It loads the caller first and holds its entry points until
the provider exports its function and data. The caller also imports
`_MEMCPY` and `SYS_COMPILE_TIME` under local names and checks the copied
timestamp. Both guests printed `native link 34` from the same two
guest-built modules in QEMU 9.2.0 with PC, `qemu64`, and 512 MiB.

The boot suite also resolves imports against later JIT definitions,
checks JIT calls through forward declarations, and binds typed `extern`
and `_extern` declarations to loaded symbols. The suite checks that an
unresolved function raises `UndefExt` and that JIT `import` is rejected.

Relocatable HolyC initializers, binary debug line tables, and native
kernel compilation remain pending.

## HolyC assembly blocks

The guest now assembles top-level `asm { }` blocks during both source
execution and `Cmp`. The assembler supports `USE16`, `USE32`, and
`USE64`, integer operations and branches, scoped `@@` labels,
`DU8` through `DU64`, `DUP`, `ALIGN`, and named imports. Typed
`_extern` declarations can bind to assembly labels in AOT modules.

Terry A. Davis's `Demo/Asm/DivByHand.HC` and
`Demo/Asm/AsmHelloWorld.HC` fixtures are copied byte for byte from
the pinned TempleOS tree. Both guests printed `123456/10=12345` and
the ten lines from `0A Hello World` through `01 Hello World` in
QEMU 9.2.0 with PC, `qemu64`, and 512 MiB. The boot suite also checks
DivByHand after guest-side `Cmp` and `Load`, inspects the mixed-mode
opcode bytes and loaded alignment, exercises relative imports and
image-base fixups, and checks that an unresolved local label leaves
no exported symbol. The test saves `DivByHand.BIN.Z` and
`AsmProbe.BIN.Z` under `BUILD`.

```sh
make -j4 test BUILD=build/gcc
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/gcc/unholyos-startup-test.iso -display none -serial file:build/gcc/windows-pc512.log -monitor none -no-reboot -no-shutdown
```

The Windows QEMU run reached the kernel entry line after the startup
tests. The TempleOS comparison used the pinned `TOS_Distro.ISO` with
the same machine, CPU, RAM, and DVD boot settings.

The boot suite also runs the original `Demo/Asm/MulByHand.HC` and
`Demo/Asm/PutDec.HC`, both by Terry A. Davis. MulByHand exercises the
typed assembly calls, the packed 128-bit product record, and the
narrow register operands. PutDec prints `122333221` through the raw
text entry point and uses the original `PUSH_C_REGS` and `POP_C_REGS`
macro expansions.

Inside functions, the compiler emits both `asm { }` blocks and
assembly instructions written directly in the function body. The
byte-for-byte copy of Terry A. Davis's `Demo/Asm/AsmAndC3.HC` printed
`Meaning of life:42` three times in both guests with QEMU 9.2.0, PC,
`qemu64`, and 512 MiB. The demo uses carry arithmetic, a kernel
register-call routine, and the compile-time value of
`cnts.time_stamp_freq`.

The startup suite runs `InlineAsmProbe.HC` and `GotoProbe.HC` directly.
It checks jumps across assembly blocks, jumps between assembly and HolyC
in both directions, frame offsets, an imported routine and a counter field.
A missing or duplicate label must prevent publication of the function.

The same sources exercise two different AOT diagnostics. Guest `Cmp`
reports an unresolved reference to `INLINE_ASM_ADD` with zero counted
errors and an undefined HolyC goto label `from_asm` with one error.
The suite checks `asm scope 0 1` and leaves those binaries unloaded.
`InlineAsmAOT.HC` keeps both ends of the branch in one block.
`GotoAOT.HC` jumps from assembly to a HolyC label. The suite runs both
guest-built modules, checks `inline asm 42` and `goto 42 5` and saves
`InlineAsmAOT.BIN.Z` and `GotoAOT.BIN.Z` under `BUILD`.

The assembler reads the pinned `Compiler/OpCodes.DD` for instruction
forms and aliases. `OpcodeProbe.HC` covers integer bit operations,
conditional moves, x87 stack arithmetic, a local loop, and a scaled
stack address. The startup suite expects `opcode table 42 2 2 42` from
the source and `OpcodeProbe.BIN.Z`, which it saves under `BUILD`.
It also compares the emitted operand-size and segment prefixes and the
memory encoding for `MOV AX,[BX]` under `USE16` and `USE32`. In
`USE64`, a 32-bit register spelling in the tested memory operand leaves
the address-size prefix clear, as it does in pinned TempleOS.

Pinned TempleOS printed `opcode table 42 2 2 42` from the same source
and the UnholyOS-built module. Its source-assembled bytes matched the
UnholyOS checks for both address modes and the FS and GS prefixes.
The comparison used QEMU 9.2.0 with PC, `qemu64`, and 512 MiB. The
UnholyOS startup image is built and run with the following commands.

```sh
make -j4 test BUILD=build/opcode-table
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/opcode-table/unholyos-startup-test.iso -display none -serial file:build/opcode-table/windows-pc512.log -monitor none -no-reboot -no-shutdown
```

`FixedAsm.HC` places JIT code in a HolyC array with `ORG`, inserts
machine code from a `BINFILE` path without an extension, and calls the
result. The test expects `fixed jit 1 42`. A guest-built
`FixedImage.BIN` places the TOSB header at the requested address. The
suite checks the relocated `DU64` pointer and calls the relocated
code to verify that it returns 42. It also checks that an invalid `ORG` or malformed fixed image
leaves its destination intact. A missing `BINFILE` prints the file
diagnostic and contributes zero bytes.

In QEMU 9.2.0 with PC, `qemu64`, and 512 MiB, pinned TempleOS
printed `fixed jit 1 42` from the same source. It compiled
`FixedImage.HC` with its own allocated origin and loaded it with
the header and relocated pointer at the expected addresses. The
loaded entry returned 42.

```sh
make -j4 test BUILD=build/fixed-image
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/fixed-image/unholyos-startup-test.iso -display none -serial file:build/fixed-image/windows-pc512.log -monitor none -no-reboot -no-shutdown
```

`AsmBranchProbe.HC` checks literal targets, forward and backward
short displacements at the signed limits, conditional jumps, and
explicit `I16` and `I32` encodings. The suite checks bytes and return
values before and after `Cmp` and `Load`. It rejects short branches
one byte beyond either limit. `AsmBranchImport.HC` defers a target
until after loading and verifies the byte, word, and dword patches.
The fixed-origin test also checks the `EB 08` jump and 16-byte payload.
Pinned TempleOS matched the sampled bytes and returned 41 through 45
from the branch probe and the UnholyOS-built module. It also applied
the same three patches to the UnholyOS-built import module. The
comparison used QEMU 9.2.0 with PC, `qemu64`, and 512 MiB.

The startup suite also checks all 100 lines from Terry A. Davis's
unmodified `Demo/Asm/BuzzFizz.HC`. It uses short branches in a loop
with calls to the kernel text routines. [Pinned BuzzFizz source](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Asm/BuzzFizz.HC)

```sh
make -j4 test BUILD=build/asm-branches
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/asm-branches/unholyos-startup-test.iso -display none -serial file:build/asm-branches/windows-pc512.log -monitor none -no-reboot -no-shutdown
```

`AsmListingProbe.HC` checks `LIST` and `NOLIST` with tabs, blank
lines, comments, wrapped byte rows, and a forward branch before its
displacement is fixed up. The raw JIT listing and the DolDoc listing
during `Cmp` match the pinned guest's 798 bytes. Both guests load the
UnholyOS-built module and get 42 from its exported entry. `AsmListingScope.HC` checks byte formatting at a 64 KiB
boundary, the end of an assembly block, and a listing inside a HolyC
function. Its 308 output bytes also match the pinned guest.

```sh
make -j4 test BUILD=build/asm-listings
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/asm-listings/unholyos-startup-test.iso -display none -serial file:build/asm-listings/windows-pc512.log -monitor none -no-reboot -no-shutdown
```

The TempleOS comparison uses QEMU 9.2.0 with PC, `qemu64`, and
512 MiB. Full opcode, operand, and directive coverage is pending.

## HolyC switch statements

The startup suite runs Terry A. Davis's original `Demo/NullCase.HC` and
`Demo/SubSwitch.HC` from byte-for-byte copies. They exercise implicit
case values and the shared code before and after a `start`/`end`
group. Their output matches pinned TempleOS in QEMU 9.2.0 with PC,
`qemu64`, and 512 MiB.

`SwitchProbe.HC` checks forward and reversed case ranges, fallthrough,
default dispatch, and two levels of `start`/`end` inside an unchecked
`switch []`. The suite expects `switch 12 2 -1 99 17 34` from the
source and the guest-built `SwitchProbe.BIN.Z`. Pinned TempleOS
produced the same line from the source and the UnholyOS-built module.
The suite rejects overlapping cases and saves the module under `BUILD`.

## Cooperative task scheduling

`make -j4 test BUILD=build/scheduler` builds
`build/scheduler/unholyos-startup-test.iso` and runs
`SchedulerProbe.HC` from source and as a guest-built `.BIN.Z` module.
The probe checks the child task pointer, suspended tasks, single-user
mode, stack arguments, PIT wakeups, and x87 state across a switch.
It checks termination by return and by `Exit`. The suite also checks
that the dying queue drains and accounts for the idle task's pages in
the code and data pools.

Pinned TempleOS and UnholyOS printed `sched 1234 1 1 1 1` from both
the same source and the UnholyOS-built module. Both guests ran under
QEMU 9.2.0 with the PC machine, `qemu64`, and 512 MiB.

The timer rechecks the local runnable queue when it interrupts the
idle task. `Sleep` and `SleepUntil` use this path on Core 0 and on
secondary CPUs.

## Multicore startup and jobs

`MultiProcProbe.HC` checks the CPU count, the Seth and idle records,
the task-state segment, and the timers with 1, 2, and 4 vCPUs. It runs
a HolyC job on each Seth task, collects the results, and starts a
task that sleeps, wakes on its assigned CPU, and returns. The probe
checks a task with a parent on another CPU, the invalid-CPU exception,
and locked memory updates.

The dying queue test holds CPU 1's queue lock while its child exits.
`Kernel/KTask.HC::TaskEnd` clears the task signature before writing
`wake_jiffy`. A fixed 10 ms sleep left the timing of the second read
to the scheduler. GCC run 49532035387 reported `MP dying queue 0 1`.
Yielding while holding the lock could also miss the observation window.
In a four-CPU stress run, a busy peer on CPU 0 delayed the observer
until 61 ticks after the child's deadline. That reproduces one way
to get the same result. The earlier log lacks timestamps.

CPU 0 now polls with `PAUSE` for up to 2,000 ticks while CPU 1 writes
both fields. The deadline must still be in the future. Subtracting
`DYING_JIFFIES` from it must give a tick between the exit signal and
the time CPU 0 read the deadline. The probe
checks that the task stays out of the queue while locked and appears
after release. The busy-peer run passed with this loop.

The two- and four-CPU runs also execute Terry A. Davis's unmodified
`Demo/MultiCore/Lock.HC` and require all 33,554,432 locked increments
to be counted. The unlocked count varies with scheduling. The demo's
SHA-256 is `02b3029b9a9b0084877f8d241364f0b9826eb9236dd81fa316d897acdb2e27b7`.

`MultiProcIPIProbe.HC` checks fixed interrupt broadcasts from core 0
and from a secondary core. It replaces the NMI handler temporarily to
count NMI delivery, restores it, then checks that `MPHalt` drops the CPU
count to one and stops secondary tasks that have interrupts disabled.
It then calls `MPInt(I_WAKE,1)` with only CPU 0 active. Like the
original, the public entry raises `MultCore` once `RLf_MP` is set.
The expected mask is `MP IPI checks 3F`. The reboot test runs the
`Reboot` command and Ctrl-Alt-Delete with both one and four vCPUs, and
checks that each reset returns to the terminal.

`MultiProcRestartProbe.HC` follows the halt test. It starts the secondary
CPUs again, then restarts them with interrupts disabled on Core 0. On
CPU 1 it leaves one completed job and one waiting behind a busy worker.
The probe checks that both queues empty, the waiting job never runs,
and each new Seth accepts work on its own CPU. It also checks Core 0's
table and task pointers, the caller's interrupt flag and every CPU's
timer. The expected result is `MP restart 4 FF DONE` with four vCPUs.

The two-CPU run then divides by zero on CPU 1. The four-CPU run
calls `Panic("AP probe",42)` on CPU 1. Both runs check the saved
instruction, CPU and Seth task, then look for the crash report and
reason in CPU 0's debugger. On a timeout the driver decodes the raw
screen with the guest font and prints it in the test log.

In VMware Workstation with four vCPUs, BIOS and 1 GiB of RAM, both
DVDs reported one CPU after `MPHalt` and four after each of two calls
to `Core0StartMP`. Both kept the original CPU table address. A job
returning `Gs->num*100+n` returned 307 on CPU 3 after the first call,
then 101, 202 and 303 on CPUs 1 through 3 after the second.

```sh
make -j4 test-multiproc test-reboot
build/Linux/TestBoot --multiproc-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO 4 build/multiproc-reference
build/Linux/TestBoot --reboot-smp-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/reboot-smp-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, 512 MiB, and the
explicit CPU count. The driver compares the guest CPU count with the
requested count. The GCC build also passed the probe and the original
demo with eight vCPUs. Physical machines remain unverified.

The distribution also includes Terry A. Davis's unmodified
`Demo/MultiCore/MPAdd.HC` and `Demo/MultiCore/Palindrome.HC`.
With one and four vCPUs, both guests reported all ten expected sums,
and the addition demo drew its benchmark grid and returned to the prompt.
Each worker in the palindrome demo reported the same sequence of records
while searching the original Bible. The test checks each worker's sequence
independently because their output can interleave.

In two paired GCC runs on the same host CPU set, the four-vCPU
`MPAdd` run at `N=1,000` averaged 345–366 microseconds per sum before
the job-posting change and 133–193 microseconds after it. The averages
cover 100 sums per run.

```sh
make -j4 test-multicore-demos-1 test-multicore-demos-4
build/Linux/TestBoot --multicore-demos-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/multicore-demos-reference-4 4
```

### Multicore ranges and factor pairs

The DVD includes Terry A. Davis's original `Demo/Templates/MultiCore1.HC`
and `Demo/MagicPairs.HC`. The test checks the ranges and partial sums
for all workers, their total of 4,950, and all 16 factor pairs below
one million. It compares the pair list independently of worker order.

```sh
make -j4 test-range-demos-1 test-range-demos-4
build/Linux/TestBoot --range-demos-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/range-demos-reference-4 4
```

## Ring 3 lecture

The distribution includes Terry A. Davis's unmodified
`Demo/Lectures/Ring3.HC` from the pinned TempleOS tree. Its SHA-256 is
`a88bf5152d3023e9a40fb78dc033f2999a257fd725f374d7d699f95e2ff35fe5`.

The test sets the ring-3 task-state descriptor's busy bit and clears it
with the default `TSSBusy` argument. It then runs the lecture twice. Each
call increments `progress1` twice, once in ring 3 and once in the
general-protection handler. The test checks that the original interrupt
vector is restored after both calls.

```sh
make -j4 test-ring3-demo
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-ring3-demo
build/Linux/TestBoot --ring3-demo-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/ring3-reference
```

The test uses QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Ordinary differential equations

`ODEProbe.HC` checks the HolyC record sizes and fields, defaults,
pause and resume, and an adaptive integration with a known derivative.
It verifies mass and spring lookup, force and acceleration limits,
per-CPU callbacks, and callbacks from the running window manager. It
also includes Terry A. Davis's unmodified `Demo/Templates/ODE1.HC`
and runs `Init` and `CleanUp` to check the original queue lifecycle.
The probe runs `ODECallDerivative`, `ODEOneStep`, `ODERK4OneStep`,
and `ODERK5OneStep` on initialized records. It gives RK4 different
values in `tmp3` and `DstateDt` to check which slope it uses.
GCC, Clang, and pinned TempleOS reported `ODE checks 1FFF`
with 1, 2, and 4 vCPUs.

```sh
make -j8 BUILD=build/gcc all test-boot test-storage-services test-multiproc test-fat32-image
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  all test-boot test-storage-services test-multiproc test-fat32-image
build/gcc/Linux/TestBoot --storage-services-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/ode-reference
build/gcc/Linux/TestBoot --multiproc-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO 2 build/ode-multiproc-reference
build/gcc/Linux/TestBoot --multiproc-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO 4 build/ode-multiproc-reference-4
```

The native test images are `storage-services-test.iso` and
`multiproc-test.iso` in each build directory. The tests use QEMU
8.2.2, `pc`, `qemu64`, and 512 MiB. The storage services probe
uses one vCPU. The multiprocessor target runs with 1, 2, and 4 vCPUs.
The driver launches each ISO with the corresponding CPU count:

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp <cpus> -m 512 \
  -boot d -cdrom <iso> -display none -monitor none \
  -serial file:<log> -qmp stdio -no-reboot
```

The reference runs also use the GDB stub to upload the probe.

### Desktop solver and supplemental graph

`test-ode-steps` records all twelve working arrays, time, step size,
tolerance and derivative calls for Euler, RK4, fixed RK5 and adaptive
RK5. The last case takes 11 calls including the initial derivative and
one retry. `window.bin` records the scaling vector, state and slope at
the first intermediate stage of `ODEsUpdate`. The test checks that Adam
passes the window manager's native entry to HolyC tasks. Its timing
samples cover 32 fixed RK5 steps on 256 variables with no user callback.

`Linux/Fixtures/ODEWindowProbe.HC` checks function metadata and calls
`GrUpdateTaskODEs` with an empty queue and with an inhibited, paused or
active equation. The derivative records which task the screen is updating.
Compare the 16 results in `update.bin` on both systems.

`Linux/Fixtures/ODEFindProbe.HC` saves 384 selections in `find.bin`.
Each of 128 cases perturbs nearly coincident coordinates by a few units
in the last place. The probe queries the closest mass, spring midpoint
and either kind of object. Each of five timing samples then covers 64
combined searches over 48 masses and 48 springs.

`Linux/Fixtures/ODEStateProbe.HC` saves 32 cases in `state.bin`. They
cover allocation, pause and resume, queue searches, force limits and
state transfer as masses enter and leave the system. Half the cases pass
one array as both state and derivative. `ring.bin` holds all 384 derivative
values from a ring of 64 masses and springs. The probe times five batches
of 32 derivative calls and checks that a pending callback finishes before
the worker goes to sleep.

`Linux/Fixtures/ODEForceProbe.HC` connects 128 masses with 256 springs.
It includes fixed masses, zero stiffness, coincident endpoints and a
spring that connects a mass to itself. `forces.bin` records the six
derivatives of each mass and both the force and displacement of every
spring. The driver checks the sign of zero on seven springs, the full
10,240-byte result, and the x87 stack position and control word. Each
of five timing samples covers 128 derivative calls.

The HD Audio test loads the original supplemental sources with
`CCF_JUST_LOAD`. It compares the state and derivative at 12 steps of
the configuration graph. It leaves codec initialization and playback
untested.

```sh
make -j6 test-ode-steps test-supplemental-hd-compile test-assignment-address test-float-branches
build/Linux/TestBoot --ode-steps-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/ode-stock
build/Linux/TestBoot --supplemental-hd-compile-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/hd-stock
cmp build/ode-stock/steps.bin build/ode-steps/steps.bin
cmp build/ode-stock/window.bin build/ode-steps/window.bin
cmp build/ode-stock/state.bin build/ode-steps/state.bin
cmp build/ode-stock/ring.bin build/ode-steps/ring.bin
cmp build/ode-stock/forces.bin build/ode-steps/forces.bin
cmp build/ode-stock/update.bin build/ode-steps/update.bin
cmp build/ode-stock/find.bin build/ode-steps/find.bin
cmp build/hd-stock/hd-graph.bin build/supplemental-hd-compile/hd-graph.bin
```

The driver boots `build/unholyos.iso` or the pinned DVD under QEMU 8.2.2
with one CPU. The solver returns to the prompt and evaluates `6*7` to
42. The captures matched the stock DVD byte for byte. The driver creates
the log paths and a temporary Unix socket for each run.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -rtc clock=rt \
  -boot d -cdrom build/unholyos.iso -display none -monitor none \
  -serial file:serial.log -qmp stdio -debugcon file:debugcon.bin \
  -gdb unix:gdb.sock,server=on,wait=off -no-reboot
```

## File search and replacement

`FindProbe.HC` checks wildcard recursion, case and label boundaries,
and overlapping matches. It replaces matches in plain and compressed
text files, verifies the saved bytes, and checks that the default mask
excludes binary files. It also checks the `FUF` exception and the
silent mode used by `FileOcc`.

GCC, Clang, and pinned TempleOS reported `File find checks 7F`
with one vCPU. The test uses the same QEMU 8.2.2, `pc`, `qemu64`,
and 512 MiB configuration as the storage services run above.
The popup test clicks REPLACE, clicks SKIP FILE at the next match,
then cancels a second search with Shift-Esc. Both native builds and
pinned TempleOS saved exactly one replacement.

```sh
make -j8 BUILD=build/gcc test-storage-services test-popup-menus
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  test-storage-services test-popup-menus
build/gcc/Linux/TestBoot --storage-services-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/find-reference
build/gcc/Linux/TestBoot --popup-menus-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/find-menu-reference
```

### Original file utility templates

`test-file-templates` runs Terry A. Davis's unmodified `Util1.HC` and
`Util2.HC` from the distribution DVD. It checks the recursive file
listing, verifies the two DolDoc entry counts, and reads back all three
files to check their contents, including the decompressed document.

```sh
make -j4 test-file-templates
build/Linux/TestBoot --file-templates-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/file-templates-reference
```

Both guests use QEMU 8.2.2, `pc`, `qemu64`, one vCPU and 512 MiB.
Two paired GCC runs pinned to the same host CPU timed 8,192 mask
checks on a 51-byte path at 167–168 ms before the retry change and
27–28 ms after it. The 128 checks on a synthetic 970-byte path
took 1.05–1.07 seconds before the change and 2.5–2.9 ms after it.

### Original search demos

`test-search-demos` runs Terry A. Davis's original `PhoneNumWords.HC`
and `UnusedDefine.HC`. The phone demo returns four expected matches
from a fixed dictionary. The define scan reports the single
case-sensitive whole-label match on a RedSea RAM drive, links to its
line, and omits the label that occurs twice. The reference run reads
`PhoneNumWords.HC.Z` from the stock DVD and uploads the exact pinned
`UnusedDefine.HC` source. The DVD copy uses a shift-space where the
pinned Git copy uses a normal space.

```sh
make -j4 test-search-demos
build/Linux/TestBoot --search-demos-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/search-demos-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU and 512 MiB.
A separate loop checks 196,608 matches across 64 scans of a 1,024-line
RAM-drive file. Two paired GCC runs on the same host CPU took
5.32–5.78 seconds before the change and 0.70–0.80 seconds after it.

The same test runs the original `WordSearch.HC` with a fixed seed and
three dictionary entries. It checks the generated grid and verifies
that both search algorithms find all three entries. It also loads the
original `Apps/Vocabulary/Load.HC`, checks the seeded word sequence,
then restores the 95,293-word dictionary and checks that seed 12345
selects Brachioganoid. On the UnholyOS DVD it verifies a nonempty
definition and runs `Run.HC` through the first question. The test
answers correctly, closes the definition window, exits at the next
question and repeats the seeded quiz with a wrong answer. The sound
queue must contain note 74 or 46 respectively, followed by a rest.
On stock media without uncompressed definitions, the original quiz's
missing-dictionary diagnostic is accepted instead.

### Original lexer and registry templates

`test-language-templates` runs Terry A. Davis's unmodified `Lex1.HC`
and `Registry1.HC` from the distribution DVD. It checks the eight
tokens from a plain source file and its compressed include, then
checks that the registry template reads and saves the same
floating-point score on a RedSea RAM drive. A separate lexer loop
checks the token count and checksum for 8,192 lines of identifiers,
integers and comments.

```sh
make -j4 test-language-templates
build/Linux/TestBoot --language-templates-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/language-templates-reference
```

The test uses QEMU 8.2.2 with `pc`, `qemu64`, one vCPU and 512 MiB.
Two paired GCC runs on one host CPU lexed 49,152 tokens in
1.25–1.28 seconds before the buffered scan and 0.43–0.47 seconds after.
All four runs produced checksum `59D297C04133E325`.

## Compiler traces and internal functions

Run `make test-compiler-pass-trace test-backend test-function-records-source test-function-records`.
Use the same `TestBoot` binary with `--compiler-pass-trace-reference`
and `--backend-reference` on TempleOS to compare the first two tests.

[ICClassTraceProbe.HC](../Linux/Fixtures/ICClassTraceProbe.HC) starts
a separate task for each invalid class. The first mask checks the full
diagnostic including the caller names. The second checks that the task
stayed alive until the test stopped it. Each mask has 36 bits.

[CompilerBuiltins.HC](../Linux/Fixtures/CompilerBuiltins.HC) checks
the opcodes and signatures in `Kernel/KernelB.HH`, then compiles a pair
of wrappers for each function. The byte count and checksums cover the
original wrappers. The alias mask records exact code and register mask
matches within the guest. Mode 1 sets `OPTf_NO_REG_VAR`.

```text
Class traces FFFFFFFFF FFFFFFFFF DONE
Intrinsic types 0 FFFFFFFFFFFFFFF FFFFFFFFFFFFFFF
Intrinsic aliases 0 60 FFFFFFFFFFFFFFF
Intrinsic bytes 0 1439 5F5B1BCFF8EA2EFD 92EA9052FE15FA39 DONE
Intrinsic types 1 FFFFFFFFFFFFFFF FFFFFFFFFFFFFFF
Intrinsic aliases 1 60 FFFFFFFFFFFFFFF
Intrinsic bytes 1 1218 66F3222DC8ED1514 4F50E5F1F77D9879 DONE
```

## DolDoc text and delimiters

`make test-doc-print` runs [DocDelimiters.HC](../Linux/Fixtures/DocDelimiters.HC)
at the prompt. [DocDelimitersBuild.HC](../Linux/Fixtures/DocDelimitersBuild.HC)
then compiles that file on the guest RAM drive and loads the module.
The test reads a tab on the last line of a file without a trailing
newline, edits the first line and compares the saved bytes. It also
moves the cursor inside a key callback to check which characters
reach the callback.

Run the same test on the original DVD with the host driver built by
the target.

```sh
build/Linux/TestBoot --doc-print-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/doc-print-reference
```

The expected lines on both systems are

```text
Doc print variants 7F DONE
Doc delimiters FFFF FFFF FFF FFF DONE
Delimiters compile 0
Doc delimiters FFFF FFFF FFF FFF DONE
```

The four masks cover default delimiters, edited character tables,
stored text and files, and partial or atomic output.

## DolDoc file utilities

`DocUtilsProbe.HC` removes the cursor from a compressed text file
and collapses and expands a compressed DolDoc tree. It checks the
original timestamps after each rewrite. It also checks duplicate
formatting, redundant link targets, the removal of valid `.Z`
suffixes, and the aggressive `+R` option for unresolved links.

GCC, Clang, and pinned TempleOS reported `Doc utilities 7F` using
`test-storage-services` and `--storage-services-reference` under
QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB. The native
`test-boot` profiles also passed with both compilers.

## String file utilities

`StrUtilsProbe.HC` checks unique sorting, grouped lines and the
incomplete final group, default and explicit word bitmaps, and long
line counts. It verifies `SU` and `S2T` with plain and compressed
files and checks positive and negative indentation scaling.
`ScaleIndentAllocationProbe.HC` checks that a negative tab count
leaves room for the entire suffix and terminator in the native guest.

GCC, Clang, and pinned TempleOS reported `String utilities 7F` using
`test-storage-services` and `--storage-services-reference`. The tests
use the QEMU configuration listed above. Both native builds passed
`test-boot`. The kernel ends at `0x8f7c0` with GCC and `0x931e0`
with Clang, below the DVD loader boundary at `0x96600`.

## Task frame pointers

`FramePtrProbe.HC` checks missing names, duplicate entries, default
arguments, prior values on update and removal, and name ownership.
A spawned task looks up an inherited value, updates it, creates a
local entry with the same name, and removes the local entry. The
parent verifies the value left in its own table.

Run `make test-doc-tree` or `make run-vmware-doc` for
[`HashFrames.HC`](../Linux/Fixtures/HashFrames.HC). It records the
allocation sizes, freed addresses and callers in 13 cases. The checks
include a one-bucket collision, a line offset below one, deletion of a
class with a string default, and function pointers on members and globals.
They also cover a file entry that owns its data, a dictionary entry that
borrows its name and an alias that borrows its storage. The expected
result is `Hash frames 1FFF DONE`.

GCC 13.3.0, Clang 20.1.2, and pinned TempleOS reported
`Frame pointers 3FF` in QEMU 8.2.2 with PC, `qemu64`, one vCPU,
and 512 MiB. The UnholyOS tests boot `frame-ptr-test.iso` and
exercise both source execution and the loaded TOSB module.

```sh
make -j6 BUILD=build/gcc test-frame-ptr
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-frame-ptr
build/gcc/Linux/TestBoot --frame-ptr-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/frame-ptr-reference
```

## Processor services

`make test-processor-services` boots `processor-services-test.iso`, executes
`ProcessorServices.HC`, compiles it in the guest, and loads the compiled
module. The probe reads CPUID leaves 0 and 1 on QEMU's `qemu64` CPU and
compares the cache line width with the value recorded during kernel startup.
It checks exchange return values and the surrounding bytes at all four
operand widths. It also changes and restores IA32_SYSENTER_CS, exercises
unsigned clamping, and uses repeated port I/O on the PC's serial scratch
register, VGA extension index, and PCI configuration address.

The same DVD runs `DefineEntryProbe.HC` from source and as a compiled
module. Both calls to `SysDefinesLoad` populate a private table. The probe
checks the first and last lists, distinct caller links, duplicate lookup
order, the diagnostic and exception from `UndefinedDefine`, and stack
cleanup. A successful run prints `Define entries 1F DONE`.

`InterruptEntryProbe.HC` checks all 256 vector stubs in a new allocation.
It decodes each jump relative to the end of the instruction and compares
the target with the boot table's first handler. It then reinstalls the
gates, checks a timer tick, and calls `Fault2` with a 64-bit error code
while a temporary debugger is attached. A software interrupt on vector
`0x42` changes `0x123456780000005A` to `0x1234567800000042` in the
saved task and the callback. The result is `Interrupt entries 1FF DONE`.
The separate `DebugExtensionProbe.HC` takes a real breakpoint through
the interrupt entry.

`TimerProfilerProbe.HC` points `CCPU.addr` at a copy for one software
tick. Only that copy should receive the two counter updates and the
callback. A second tick interrupts a task with a future wake time.
A child must run and clear that time before the parent returns from
the interrupt. A third tick handles a queued Ctrl-Alt-C on a locked
task. It clears the lock and sets the pending flag. The probe also
checks the task's interrupt flag, samples active and idle time and
verifies the saved caller. It prints `Timer profiler FFFF DONE`.

`CPUInitProbe.HC` calls `CPUStructInit` on a record filled with `0xA5`.
It checks that the initializer returns the same record, clears the old
fields, links the dying queue and creates an idle task owned by the
caller. The test inspects all 8,192 I/O bitmap bytes, the three stack
tops and both TSS selectors. It saves the last unused descriptor pair
before the call and restores it before freeing the test allocations.
The probe also gives `TSSNew` a private pool that holds just the task
state segment. The first stack request must throw `OutMem` after the
I/O bitmap is initialized and before either descriptor changes. Both
the source and compiled module print `CPU init FF DONE`.

`MemInitProbe.HC` compares `BIOSTotalMem` with the larger of the E801
estimate and the sum of usable E820 ranges. With interrupts disabled
it saves the device list, runs `Mem32DevInit` and checks both ends of
the window. It then uses a private range to check splitting, overlap
rejection and exact removal of a free tail. It restores the original
list and flags before printing `Memory init 7F DONE`. Pool setup and
the uncached alias run during boot, before this probe.

`MainInitProbe.HC` takes the addresses of `SysGlblsInit`, `SysGrInit`,
`TimersInit` and `KMain`. It inspects the default filenames, idle
drive, directory, fonts, VGA aliases, border characters and timer
state after the normal boot sequence. It prints `Main init 7F DONE`
when all seven checks pass. It does not call the startup routines a
second time on a running desktop.

`LoadEntryProbe.HC` installs a temporary hash table and calls
`LoadOneImport`, `LoadPass1` and `LoadKernel`. It checks the caller's
cursor, late binding, relative and immediate patch widths, heap
relocations, suppression of absolute patches and the kernel module
address. It restores the original table and checks the stack pointer
before printing `Load entries FF DONE`.

`KernelLabelProbe.HC` loads the kernel exports into a private table.
It compares 33 data aliases with their assembly labels and checks the
interrupt gates, fault bitmap, fonts, powers of ten and SI prefixes.
It calls the three assembly routines in `Kernel/KExcept.HC` and checks
the saved registers, catch and cleanup paths, stack pointer and task's
exception chain. A passing run prints `Kernel labels FF DONE`.

`CompilerDataProbe.HC` checks that each pair of template names points
to the same address table and that the first instruction immediately
follows its 20 U32 entries. It hashes the metadata and name of each
of the 185 intermediate instructions. It also checks the source entry
mask and attaches a document starting with a tab to the lexer. The
original DVD prints `Compiler data FF DONE`.

The test DVDs store the short HolyC inputs and fixture paths from
`ProbeSources.inc` in `/Linux/ProbeSources.BIN`. The test kernel checks
the file size and hash before running the probes. Keeping those strings
on the DVD leaves room for the kernel exports below the boot loader.

The TempleOS 5.03 DVD has one exception. In its `_REP_OUT_U8` routine,
the byte after the count load is `00`, followed by the register pops and
return. Calling `RepOutU8` with a two-byte buffer raised a general
protection fault. UnholyOS assembles the `REP OUTSB` specified by
Terry A. Davis's `Kernel/KUtils.HC`. Its separate `RepOutByte.HC`
test writes one, two, and zero bytes to the serial scratch register.
The stock comparison runs the shared probe, including byte input and
16- and 32-bit transfers in both directions. On QEMU 8.2.2 with the PC
machine, one CPU and 512 MiB, the stock DVD and both the GCC and Clang
builds printed `Processor services 1FFF`. The same probe reads the two
bytes after the count load in each live entry. The stock DVD has
`00 5E` there and UnholyOS has `F3 6E`. Both UnholyOS builds also
printed `RepOutU8 51 82 DONE` from source and the loaded module.

In the HolyC assembler the leading comma in the `REP_OUTSB` definition
creates an empty instruction form. Both guests select that form and emit
`00 C3` for `REP_OUTSB` followed by `RET`. They emit `F3 48 6C C3`
for `REP_INSB` followed by `RET`. The probe reads the assembled bytes
for both operations and the word and doubleword output forms.

The probe checks the address of `SysHlt` so the same guest can finish the
test. In separate single-CPU VMs, invoking `SysHlt;` at the desktop
halted both systems with interrupts disabled. QEMU showed the same four
bytes at the halt loop in each guest, `FA F4 EB FD`.

```sh
make -j8 test-processor-services
build/Linux/TestBoot --processor-services-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/processor-services-reference
```

The same test boots `PublicCallProbe.HC` and loads its compiled module.
The probe calls through a name, an address and a numbered slot. It saves
and restores the debugger slot while it tests fixed and variadic callees.
It reads the `argc` and `argv` records for `CallInd`, its callback
argument and the `ext` table. It also checks the two window entries,
the class sizes and the overlapping fields of `CHashGlblVar`. The stock
DVD printed `Public calls 3FF` and `Call record visibility 1 0 0 DONE`.
The three values are the public bits for `CHashGlblVar`, `CAOTHeapGlbl`
and `CAOTHeapGlblRef`, in that order.

## Task jobs and messages

`make test-task-cleanup-1 test-task-cleanup-2` runs
[`JobDispatchProbe.HC`](../Linux/Fixtures/JobDispatchProbe.HC) on one and
two CPUs. The probe sets up a private queue and checks that a message
blocks dispatch. It calls through `CJob.addr`, checks both interrupt
states and reads completed jobs out of order. It also sends a result
to the master, requests automatic cleanup and frees a queue of waiting jobs.
The expected line is `Job dispatch 1FF DONE`.

Use `TestBoot --task-cleanup-reference qemu-system-x86_64 TempleOS.ISO capture 2`
to run the same checks on the original DVD with two CPUs.
`make test-processor-services` checks the source and the compiled module.
The module imports the three private queue routines by address.

`make -j4 test BUILD=build/jobs` runs `JobProbe.HC` from
`build/jobs/unholyos-startup-test.iso` and builds and runs
`JobProbe.BIN.Z` in the guest. The probe checks message masks, paired
key-down and key-up events, and zeroed output arguments on an empty
scan. It checks source evaluation in another task, completion results,
an input-filter task, and a servant exiting after completing a job.
Pinned TempleOS and UnholyOS printed the same three result lines from
the same source and from the UnholyOS-built module under QEMU 9.2.0 with
the PC machine, `qemu64`, and 512 MiB.

## PS/2 keyboard

`make -j4 test BUILD=build/keyboard` boots
`build/keyboard/unholyos-startup-test.iso` and sends keys through the
QEMU monitor. `KeyboardProbe.HC` checks the conversion tables, an empty
scan, and IRQ1 waking Adam while `GetKey` waits. It checks an extended
cursor key and a shifted character.

The suite runs a byte-for-byte copy of Terry A. Davis's
`Demo/MsgLoop.HC` with the DolDoc lexer enabled. Pinned TempleOS and
UnholyOS produced the same tested message records for normal, shifted,
extended, and Caps Lock keys. The trace includes the two LED command
acknowledgements that TempleOS reports as key-up records after a lock
change. Both guests used QEMU 9.2.0 with the PC machine, `qemu64`,
and 512 MiB. UnholyOS sends text output to serial during the boot probe.

## PS/2 mouse

`make -j4 test BUILD=build/mouse` sends relative motion, button
transitions, and wheel events to the PS/2 device in QEMU.
`MouseProbe.HC` checks the negotiated packet size, IRQ12, both button
bits in `kbd.scan_code`, and window-relative message arguments.
It checks that `MsSet` preserves the unsnapped position alongside the
snapped one, and that a second click in the configured time window
produces double-click messages.
Pinned TempleOS and UnholyOS produced the same 14-line probe trace under
QEMU 9.2.0 with the PC machine, `qemu64`, and 512 MiB.

The bootstrap input service drains the shared controller queues.
The full graphics desktop and interactive window controls remain
pending.

## VGA palette

`CellsNativeProbe.HC` records 32,768 bytes of text and palette results
on each guest. It scrolls a window, replaces the writable border characters,
draws clipped and reversed spans, and mixes formatted labels with attribute
runs. It reverses the VGA attribute indices and calls the private
`GrPaletteIndicesSet` entry to restore them. With the VGA run-level flag
clear, reads return zero and writes leave the index and DAC unchanged.
The driver checks all 16
indices and all 64 levels of each DAC channel against the raw registers.
It times separate batches of 4,096 borders, rectangle fills and formatted
labels drawn in memory.

```sh
make -j6 test-cells-native test-palette-demo test-bmp-codecs
build/Linux/TestBoot --cells-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/cells-stock
cmp build/cells-stock/cells.bin build/cells-native/cells.bin
```

`make -j4 test BUILD=build/palette` runs `PaletteProbe.HC` in QEMU.
The same probe produced matching traces on pinned TempleOS and
UnholyOS under QEMU 9.2.0 with the PC machine, `qemu64`, and 512 MiB.
It checks palette tables, color names, packed color arguments, VGA DAC
rounding, and restoring a palette read from the device. The boot test
captures the displayed pixels while white is remapped to yellow and
again after the original palette is restored. It repeats the input
and display checks after rebooting the guest-built ISO.

## Graphics device contexts

`DCNativeProbe.HC` captures 17 groups of 32 cases in a 34,816-byte
buffer. It checks lighting, dither probabilities, palettes, callback
addresses, resets, aliases, copies, depth buffers, GR serialization
and color changes. Four large triangle normals distinguish the x87
square root of a signed integer from the root of a rounded binary64
value. The driver times 8,192 lighting callbacks and four 640 by 480
color passes separately from the display refresh.
It then sets up a RAM drive and runs the unchanged `BitmapDiffProbe.HC`
and `CaptureProbe.HC` in the same terminal. They check GR file I/O,
DolDoc insertion, zoomed capture and the return from a missing file.

Run both guests with the QEMU 8.2.2 settings in the matrix comparison
below. Each boots a DVD on the PC machine with one `qemu64` CPU and
512 MiB of memory.

```sh
make -j6 test-dc-native
build/Linux/TestBoot --dc-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/dc-stock
cmp build/dc-stock/dc.bin build/dc-native/dc.bin
```

`make -j4 test BUILD=build/gr-dc` runs `DCProbe.HC` at startup and after
booting from the guest-built ISO. It checks the record offsets,
screen contexts, row padding, alias and copy behavior, depth,
fixed-point transforms, lighting, and compressed and raw GR data.
Pinned TempleOS and UnholyOS produced the same 15-line trace with
QEMU 9.2.0, the PC machine, `qemu64`, and 512 MiB. The 118-byte
`DCProbe.GR.Z` file matched byte for byte.

`BitmapDiffProbe.HC` checks equal images, a changed rectangle, reversed
and clipped extraction, the padded-width difference-scan behavior,
bitmap sprite bytes, transparent replay, and document insertion through
`DocGR`. The focused boot in UnholyOS and the identical source executed
in pinned TempleOS both produced `bitmap diff 7F E76D01B74919B2D4`.
The comparison used QEMU 8.2.2, PC, `qemu64`, and 512 MiB. The boot
suite checks the same trace at startup and after the guest-built ISO
boots. This does not verify the remaining sprite editor or movie APIs.

## Bitmap expansion, blits and movie frames

`BitmapNativeProbe.HC` calls the two plane converters and both fill
rays through Adam's private function entries. The host checks the
least-significant bit first for every input byte and compares 4,096
expanded pixels. The 768 cases in `bitmap.bin` cover overlapping buffers,
partial planes, background replacement, return pointers, fill boundaries
with raster flags, depth writes, window clipping, padded differences and
four raster operations on transparent and opaque images. The timings
cover batches of eight 640 by 480 draws in memory.

The movie test compares the installed `Sup1Utils/FileBMP.HC` with the
source from Terry A. Davis's first supplemental disc. Its first run
checks filename timestamps and deletion of the input files. A separate
fixture keeps the inputs and writes a full image, a 21 by 9 difference
and two patches clipped at opposite corners. The host checks each
packed pixel in all four BMPs, including transparent pixels that leave
an earlier frame visible.

```sh
make -j6 test-bitmap-native test-supplemental-movie-bmp test-dc-native
build/Linux/TestBoot --bitmap-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/bitmap-stock
build/Linux/TestBoot --supplemental-movie-bmp-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/movie-stock
cmp build/bitmap-stock/planes.bin build/bitmap-native/planes.bin
cmp build/bitmap-stock/bitmap.bin build/bitmap-native/bitmap.bin
cmp build/movie-stock/FileBMP.HC build/supplemental-movie-bmp/FileBMP.HC
for n in 0 1 2 3
do
  cmp "build/movie-stock/frame-$n.bmp" "build/supplemental-movie-bmp/frame-$n.bmp"
done
```

Use QEMU 8.2.2 with the PC machine, one `qemu64` CPU and 512 MiB for
both guests. Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing
`TOS_Supplemental1.ISO.C` for the reference movie run.

## Curves, clipping and flood fills

`ShapeNativeProbe.HC` captures 1,088 cases in 87,040 bytes. The records
include the return value, color and depth hashes, random seed, collision
count, closest distance, flags and transform order. A HolyC callback
changes the mirror flags while transforming a control point or a fill
seed. Two more groups exercise constant positive, zero and negative
depths. The test calls all seven private helpers through the original
function entries in Adam's hash table.

`AwakeDrawProbe.HC` loads the unchanged `Sup1Hymns/awake.HC` from the
first supplemental disc or its installed copy. The driver compares the
decompressed file with the packaged source. The fixture uses
`CCF_JUST_LOAD` to call `DrawIt` at six fixed beats before any live
preview can advance its static angle. The last two frames cross beat 16.
The separate hymn preview tests run the song with its normal entry point.

```sh
make -j6 test-shape-native test-supplemental-awake test-flood-spans
build/Linux/TestBoot --shape-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/shape-stock
build/Linux/TestBoot --supplemental-awake-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/awake-stock
cmp build/shape-stock/shape.bin build/shape-native/shape.bin
cmp build/awake-stock/awake.HC build/supplemental-awake/awake.HC
cmp build/awake-stock/awake.raw build/supplemental-awake/awake.raw
```

## 3D bitmap drawing

`FaceNativeProbe.HC` draws triangles in both sweep directions, including
edges whose depths differ by 2^31. It checks counts, pixel and depth
hashes, dither seeds, collision counts, clipping, extent tracking and
callback order. The mesh cases include a lighting callback that changes
the triangle before drawing. Other groups cover thick lines, round pens,
borders and direct and packed bitmap draws with a depth buffer. The
window tests include fractional row offsets and alternating covered cells.
Each guest writes 34 groups of 32 records to `faces.bin`. Timing samples
for 512 triangles and 128 four-face meshes stay outside the comparison.

```sh
make -j6 test-face-native test-supplemental-theme
build/Linux/TestBoot --face-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/face-stock
cmp build/face-stock/faces.bin build/face-native/faces.bin
```

`Blot3Probe.HC` checks the bitmap contents and context state after
matrix transforms, depth rejection, planar reflection, a custom HolyC
transform callback, and a packed sprite stream that toggles transforms.
The same source produced five matching trace lines on pinned TempleOS
and UnholyOS with QEMU 9.2.0, PC, `qemu64`, and 512 MiB. The boot suite
checks those lines at each tested RAM size and after booting the ISO
built in the guest.

## Round pens and 3D lines

`PenProbe.HC` checks all pen masks and circle span tables, clipped
circles, dither, collision counts, and depth-buffered thick lines.
It also exercises reflected and stepped strokes, custom brushes,
and packed sprite shapes under a scaled transform. The same HolyC
source produced nine matching trace lines on pinned TempleOS and
UnholyOS with QEMU 9.2.0, PC, `qemu64`, and 512 MiB. The boot suite
checks them on the startup-test ISO and on the ISO rebuilt from it
inside the guest.

## Rotating polygons

Both boot discs include Terry A. Davis's unchanged
`Demo/Graphics/3DPoly.HC` from the pinned TempleOS source. Run
`ExeFile("::/Demo/Graphics/3DPoly.HC");` in a maximized HolyC
terminal and press Q to exit. The boot suite starts the original
source and checks that VGA polygon pixels change across frames. It
sends Q, checks that the prompt returns, and checks that the pixels
clear. The guest-built ISO goes through the same check.

`MatrixProbe.HC` compares rotation and matrix multiplication,
a sequence of 64 rotation updates, planar symmetry, and the
refresh counter and flags. Both guests produced the same six
trace lines under QEMU 9.2.0 with PC, `qemu64`, and 512 MiB.

`MatrixNativeProbe.HC` records 32 cases in each of 16 groups. They
include large fixed-point products, exact and partial overlap with
both operands, axis rotations, callback coordinates, symmetry planes,
reflected points and integer distances. One squared norm is exactly
one below `(2^29+1)^2`. The scaled result truncates to 35184372154367.
Rounding the square root to binary64 first would add one.

The following commands compare the full 65,536 bytes. Both guests
returned to the HolyC prompt and evaluated `6*7` to 42. The driver
also checks allocation and return values. It prints three guest times
for 1,024 products and three for 256 sequences of identity, X, Y and Z
rotations and scaling. Timing does not affect the result.

```sh
make -j6 test-matrix-native
build/Linux/TestBoot --matrix-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/matrix-stock
cmp build/matrix-stock/matrix.bin build/matrix-native/matrix.bin
```

The driver used QEMU 8.2.2 with the following settings, substituting
the pinned DVD for the reference run and separate output paths for
each guest.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -rtc clock=rt \
  -boot d -cdrom build/unholyos.iso -display none -monitor none \
  -serial file:serial.log -qmp stdio -debugcon file:debugcon.bin \
  -gdb unix:gdb.sock,server=on,wait=off -no-reboot
```

## Task settings and the rotating box

Both boot discs include Terry A. Davis's unchanged
`Demo/Graphics/Box.HC`. Run `ExeFile("::/Demo/Graphics/Box.HC");` in
a maximized HolyC terminal. The task's draw callback renders the box
as it rotates and scales. Press a key to exit. The boot suite checks
for moving VGA pixels, return to the prompt, and removal of the box
on the standard ISO and on the ISO rebuilt in the guest.

`TaskSettingsProbe.HC` checks the native record layout, nested settings,
window borders, callback restoration, animation and song task state,
and restoration of the directory, document flags, and palette. The same
fixture produced six matching trace lines in both guests under QEMU
9.2.0 with PC, `qemu64`, and 512 MiB. Under those settings both guests
also ran the same 1,273 bytes of `Box.HC`, animated the box, and returned
to the prompt on Q.

## Mouse symmetry demo

Both boot discs include Terry A. Davis's unchanged
`Demo/Graphics/Symmetry.HC`. Run `ExeFile("::/Demo/Graphics/Symmetry.HC");`
in the HolyC terminal. Left-drag draws a stroke and its reflection.
Right-drag changes the axis and leaves it visible in red. A stationary
right-click disables reflection. Escape erases the drawing and restores
the terminal window.

On pinned TempleOS and UnholyOS, a sequence of PS/2 mouse events produced
the same strokes and axis pixels under QEMU 9.2.0 with PC, `qemu64`,
and 512 MiB. The boot suite checks the default axis, a user-drawn axis,
the single stroke after disabling reflection, and cleanup on Escape
on the standard ISO and the one built in the guest.

## Window border gestures

Drag the title row or left edge of a bordered window to move it. The
right edge resizes the width, the bottom edge resizes the height, and
the bottom-right corner resizes both. The window comes to the front
when the drag begins. The geometry follows the pointer in 8-pixel
text cells and stays where you release it.

The terminal border shows `MENU` and `[X]`. Clicking `[X]` sends
Shift+Escape to a document-backed task. A task without a put document
is marked for termination. The `MENU` area posts the reference Ctrl+M
key message. Run `make test-personal-menu` to open the Personal Menu
from the keyboard and the title bar, then run its `Cd;Dir;` macro.

Run `make test-window-pointer` to exercise the two move handles and
three resize handles. The test changes a window's pixel bounds from
inside a control hit callback and checks that the title bar still
receives the press. It also clears focus during the message pump,
captures a right click over the menu bar and enables Ctrl-drag on
the desktop. Both guests should scroll 48 pixels across and 24 down
and return to the origin on Ctrl-right. The runner also checks three VGA
snapshots. Without Ctrl, the next window manager pass clears a synthetic
grab and draws the normal 5 by 4 cursor. The open grab draws a 3 by 3
box. The held grab draws a 3 by 4 box at (396,52) because the desktop
scroll offsets apply to the drawing context at (348,28).

During a native border drag, the driver waits for `WinQueIPMsgs` to copy
the pointer position and button into `ms_last` before moving or releasing
the mouse. A desktop grab skips this copy, so the grab tests still wait
for the visible cursor and scroll offset. `make test-webcam-window` waits
for the new border to show `[X]` and clicks its center on each close.

For the same input on the stock DVD, run

```sh
build/Linux/TestBoot --window-pointer-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/stock-window-pointer
```

## Terminal scrollbars

Drag the thumb on the right to scroll through lines and the thumb
along the bottom to scroll across columns. The wheel moves the
document in the focused window under the pointer. A thumb takes
the mouse gesture before the window border can resize.

The boot test uses a document of 60 wide lines, checks a wheel notch
and both thumb drags, and verifies that the window bounds stay
fixed. TempleOS can draw a horizontal offset during the drag and
return to the start of a plain text entry after release. The test
checks both frames. `ScrollControlsProbe.HC` checks the control
layouts, inclusive hit bounds, visibility flags, and HolyC callbacks.

`DocRefreshProbe.HC` checks that a partial pass leaves a pending
scroll request in place and skips a live tag below the viewport. It
also checks a scheduled full pass, a forced refresh, and a document
with a backward cursor movement.

## View angles and shading

Run `ExeFile("::/Demo/Graphics/Shading.HC");` to open Terry A. Davis's
unchanged demo. Move the pointer to change the light source and drag
the X, Y, and Z sliders to rotate the sphere. Press a key to leave
the demo and restore the terminal.

The boot suite checks the shaded hemispheres, scale ticks, X slider
capture, and cleanup. `ViewAnglesProbe.HC` checks the record layout,
angle snapping and clamping, the three slider callbacks, and the math
calls used by the demo.

## Pulldown menus

Run `ExeFile("::/Demo/PullDownMenu.HC");` to open Terry A. Davis's
original demo. Move the pointer to the top of the screen, hold the
left button, then drag to a menu item and release. For keyboard
selection, hold the Windows key, use the arrow keys, and release
the Windows key on the highlighted item.

The boot suite selects two commands and exits the demo on the
standard and guest-built discs. `MenuProbe.HC` loads a menu from a
file and checks the public records, nested lookup, command arguments,
and stack restoration. Pinned TempleOS and UnholyOS drew the same
menu bar, selected and checked entries, and shortcut callout under
QEMU 9.2.0 with PC, `qemu64`, and 512 MiB.

## Digits

Both boot discs include Terry A. Davis's unchanged
[Demo/Games/Digits.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Games/Digits.HC)
(1,853 bytes, SHA-256
`5b70efe66853685bce9a8b108781b96e53b5ed520ce386be8da473649f4ddcd9`).
Run `ExeFile("::/Demo/Games/Digits.HC");` in the HolyC terminal.
Press a key to start, memorize the colored digits, and enter them after
the next prompt. A wrong answer reveals the pattern and score. Escape
or Shift-Escape returns to the terminal.

With `Seed(12345)` and the same QEMU 8.2.2 PC, `qemu64`, and 512 MiB
settings, both guests displayed `4`, advanced to `40` after a correct
answer, showed score 2 and the correct pattern after entering `41`, and
restarted with `9`. The introduction wraps at the same word boundary.
All 328 compared nonblank character and color-attribute cells matched
across the introduction, patterns, guesses, score, restart, and restored
prompt. The comparison excludes timing-dependent output, cursors, and
the reference's separate autocomplete window. UnholyOS also passed
Shift-Escape at the introduction. The two beeps run through the existing
speaker implementation; their audio was not compared in this test.

The text check accounts for the cursor in the legend, pattern and score.
In `Adam/DolDoc/DocRecalc.HC`, `DocRecalc` sets `DOCET_BLINK` and
inverts both color nibbles at one position. For example, a captured
`4` had cell value `0x10007134` instead of `0x8E34`. A second inversion,
a missing blink flag or a different color still fails the check.

The focused check boots the standard DVD. That kernel omits the
`text base` trace, so the driver reads `gr.text_base` through the
kernel's export table. It answers No to installation and the tour and
waits for the terminal to finish `Once.HC` before typing. Use these
commands from the source root.

```sh
make -j4 BUILD=build/digits-check
make BUILD=build/digits-check build/digits-check/Linux/TestBoot
build/digits-check/Linux/TestBoot --digits qemu-system-x86_64 \
  build/digits-check/unholyos.iso build/digits-check/native
```

The QEMU driver sends keyboard input and captures the 80×60 text layer
at each game phase. The same check runs in the startup and guest-built
ISO suite. The reference run used the pinned distribution disc and
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <reference.iso> -display
none`; QEMU's monitor captured the corresponding text layer after the
same input sequence.

## RotateTank

The Demo Index opens Terry A. Davis's original `Demo/Graphics/RotateTank.HC`.
The pinned checkout has the same 884 bytes of source text as the TempleOS
5.03 DVD. Its binary record declares a 1,970-byte mesh but supplies 1,941
bytes. The distribution includes the complete 2,871-byte DVD file.
Its SHA-256 is
`1584c91ae756f1759d58ec7765f51791480eb747cd1d7ae22ecfc40c6c53d6a6`.

`make test-rotate-tank` verifies the source read back from the guest,
opens the demo from the DVD, samples changes to its VGA mesh, and
checks that Escape returns to the HolyC terminal. The driver separately
draws the embedded mesh at two fixed poses and captures all color and
depth pixels. A task-local forwarding wrapper counts each completed
demo frame after its original `Refresh` returns, independently of the
window-manager update counter. The demo file remains unchanged. The
driver also times 64 repeated seeded draws at the second pose and
verifies the resulting color and depth buffers. It times 256 color fills
and depth resets of a 637-by-480 bitmap with a physical stride of 640
pixels, checking every byte and depth word. The byte-fill probe checks
lengths 0 through 69 at an unaligned address, including the returned
end pointer, value truncation and guard bytes.

Under QEMU 8.2.2 with a PC machine, one `qemu64` vCPU, and 512 MiB,
the GCC reset probe took 319 ms with paired stores and 457 ms with the
scalar loop. The timed interval covers the depth clears. In the live
animation probe, both guests showed a moving mesh and reached about 30
window-manager updates per second in the matched runs.
The two seeded poses matched the stock guest byte for byte in both
color and depth with GCC and Clang builds.

With `TANK_PROFILE=1`, the driver also samples the guest instruction
pointer at 1 kHz during 1,024 repeated seeded draws. It saves the raw
sample addresses and the profiler report in the capture directory.
On base `eb019eef`, 2,643 of 8,069 samples (32.8%) fell in the kernel
`RandU16` adapter, its C++ entry, or the shared random step. The source
triangle walker still called the original loaded HolyC span bodies.
The leaf `RandU16` entry removes the two nested calls while retaining
the reference seed update and timer sample. One sequential, CPU-pinned
GCC comparison reduced 64 seeded renders from 549,640 to 391,926 us;
both complete color and depth buffers matched the stock poses. The
original animation remained near its 30 Hz refresh limit. These times
are observations for that VM and host load, not a test threshold.

```sh
make -j4 test-rotate-tank
build/Linux/TestBoot --rotate-tank-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/rotate-tank-reference
```

On revision `21e78657`, guest timer sampling of 1,024 seeded draws
found 2,806 of 5,994 samples in the loaded HolyC horizontal and vertical
span bodies. Staging the existing native span adapters before compiling
the triangle walker reduced their share to 271 of 5,787 samples, with
native span code visible in the trace. The CPU-pinned GCC runs measured
440,170 and 374,378 us for 64 seeded draws, with identical full color
and depth fingerprints. Live animation remained near 30 frames/s.
The timing is an observation, not a test threshold. A malformed
`GrPrimatives.HC` boot image now tests rollback after staging the span
entries.

On base `177057058`, 1,297 of 4,887 instruction samples (26.55%)
fell in `MemSetU8`. The kernel's `_MEMSET` entry now processes 16 byte
stores per loop and uses `REP STOSB` for the tail. It retains the
reference store width and address order, restores the arithmetic flags,
clears DF, and returns the advanced destination pointer.
Sequential GCC runs pinned to host CPU 8 took 816,386 us before the
change and 456,148 us afterward for 256 padded color fills. A subsequent
baseline/candidate/baseline sequence measured the following guest times:

| Probe (us) | Baseline | Candidate | Baseline |
| --- | ---: | ---: | ---: |
| 64 seeded mesh frames | 698,103 | 231,078 | 238,533 |
| 256 padded color fills | 848,260 | 437,706 | 578,429 |
| 256 padded depth resets | 460,991 | 459,848 | 374,239 |

The fill took 48% and 24% less time than the adjacent baselines. Mesh
timings vary with host load: the earlier pair took 331,758 and 345,038
us, so these runs do not establish a whole-frame speedup. All runs
retained the seeded color and depth fingerprints. A Clang build also
passed the complete probe. The pinned stock DVD matched the seeded
poses and the repeated mesh result (759,004 us on host CPU 8). A second
stock run without single-CPU affinity passed the byte-fill boundary
and padded color checks, taking 707,246 us for the mesh and 560,703 us
for the color fills. These measurements apply to QEMU 8.2.2 under the
observed host load; the latter stock timings are not affinity-matched.

## Character graphics and Maze

Both boot discs include the unchanged originals by Terry A. Davis:

- [Demo/Games/CharDemo.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Games/CharDemo.HC),
  SHA-256 `dc3a215308c8f20680529a946503369139383274d94891e7cbe23dcd681e6c84`.
- [Demo/Games/Maze.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Games/Maze.HC),
  SHA-256 `ad1bd837425bc882faa617b405b410b00f041e606c32008aa7e55d738d6aa555`.

`MemSetProbe.HC` exercises typed fills of 8-, 16-, 32- and 64-bit
elements. It checks the end-pointer return value, zero counts, guard
elements, truncation, the packed text attributes and the previous-state
return values of `DocCursor`, `DocHighlightCursor` and `DocScroll`.
The startup test expects `Memory set probe 3FF`.

The focused C++ driver runs the original game sources in a user task.
With `Seed(12345)`, CharDemo cycles the four water glyphs, pans by one
pixel at a time, moves 32 pixels in each direction, returns to its
initial viewport, and regenerates its map on Enter. The test compares
2,925 packed character/attribute cells per phase with fingerprints
recorded from the pinned guest. It checks the original font pointer,
task draw and animation callbacks, cursor and scroll flags, window
geometry, and panning state after Escape.

For Maze, the driver moves the mouse to pixel (240,416), holds the
left button while moving across seven cells, and releases it. The
wall occupies text cells (30,52) through (36,52). Right-click at
pixel (264,392) starts the solver at (33,49). The path goes down
to (33,51), around the right end of the wall, and down to the lower
boundary without overwriting the wall. Enter clears the board and
Escape restores the terminal. The driver verifies the wall and the
first eight path cells; the captures also include the VGA framebuffer.

Run the native regression with QEMU 8.2.2, PC, `qemu64` and 512 MiB:

```sh
make -j4 BUILD=build/character-check build/character-check/character-graphics-test.iso \
  build/character-check/Linux/TestBoot
build/character-check/Linux/TestBoot --character-graphics qemu-system-x86_64 \
  build/character-check/character-graphics-test.iso build/character-check/native
```

To replay against the pinned distribution, invoke the same driver from
the repository root with `--character-graphics-reference` and the
reference ISO. It declines installation and the tour, obtains the text
layer address from the guest's debug port, and uses GDB on local port
45362 to copy the exact memory-set and CharDemo observer probe bytes into
guest allocations. The native test ISO packages the same observer, and
the driver checks its source bytes before booting. The observer records
subcell pan transitions during guest refreshes independently of host
sampling latency. The original demos run unmodified; the production ISO
does not include the observer. The normal test uses QMP over a private
socket pair and does not require GDB.

This covers the tested keyboard, mouse, text-layer and cleanup paths,
not every map boundary, maze shape, menu action, animation timing, or
speaker output. No complete framebuffer or audio parity is claimed.

## Circle and ellipse drawing, TicTacToe, and breaks

`ArcProbe.HC` exercises the fixed-point walkers from
`Adam/Gr/GrMath.HC` and the drawing calls in `GrPrimatives.HC`. The
same source ran on the pinned TempleOS and UnholyOS guests with QEMU
8.2.2, PC, `qemu64`, and 512 MiB. Both printed:

```text
arc circle 1 83 8522C8530877871E
arc callback 0 5 409AA16A15CF98DD
arc ellipse 1 78 A59227EF9C0EA666
arc empty 1 1 1 0
arc flat 1 1 1 D7FD42D28F7CAFEC 0F40B14DF3F0EAC5
arc depth 1 1 1 5A41603FA1357905 0CFDDB2F46FF60E4
arc transform 1 1 100 648DEC773C30296A 1535EAD7BE9572E3
```

The probe SHA-256 is
`fe1e9b2833d7251ecb528ab2c795bd0134472752b74befcedee151cd266e7ef9`.
It checks callback order and early termination, reverse stepping,
clipping, depth-buffer preservation, thick pens and transformed
ellipses. The eleven-argument `Ellipse` call also exposed a missing
stack argument in the HolyC-to-C++ adapter. It now forwards every
argument beyond the six System V registers on an aligned stack.

Both boot discs include Terry A. Davis's unchanged
[Demo/Games/TicTacToe.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Games/TicTacToe.HC),
SHA-256 `b2a63ed99cc4a2dfb886a014f66baf55e4420bb334cadc85de2221679342df2d`.
The driver uses real mouse movement and button events. It reads the
compiled board through its guest hash entry, waits for the guest's
refresh count, and checks that invalid clicks leave the board unchanged.
On the native guest it waits for the mouse packet timestamp to change
before sending another relative move. It checks the exact coordinates
and keeps the same refresh counts for each button press and release.
It plays a win for each player, checks the resets, sends Ctrl-Alt-C,
checks the caught exception tag and cleared board, then executes
another terminal command.

All 14 captured 640×480 drawing buffers were byte-identical between the
two guests. The regression checks the pinned fingerprints of the
307×307 board region at each phase. Audio output, frame timing,
extreme arc parameters, and other sprite shapes are outside this
comparison.

`BreakProbe.HC` separately tests direct breaks, previous-state returns
from `BreakLock` and `BreakUnlock`, actual Ctrl-Alt-C while locked,
pending exception delivery, Shift-Esc conversion and cleanup of the
exception queue. Both guests reported `Break probe 7F`. Its SHA-256 is
`f2bddabc37572a13d5988c17aaa2326568a6ad448b0f056827daae3fb9d915c3`.
The scheduler delivers a break at a saved task context. Arbitrary busy
user code still depends on a scheduling point to receive it.

```sh
make -j4 BUILD=build/gr-arcs
make BUILD=build/gr-arcs build/gr-arcs/Linux/TestBoot build/gr-arcs/break-test.iso
build/gr-arcs/Linux/TestBoot --tic-tac-toe qemu-system-x86_64 \
  build/gr-arcs/unholyos.iso build/gr-arcs/tic-native
build/gr-arcs/Linux/TestBoot --break qemu-system-x86_64 \
  build/gr-arcs/break-test.iso build/gr-arcs/break-native
```

The same driver accepts `--tic-tac-toe-reference` and
`--break-reference` with the pinned distribution ISO. The latter
copies the exact probe into allocated guest memory with GDB and
checks the uploaded bytes before executing it. Native regression
runs do not require GDB.

## Task shortcuts

The task-shortcut test starts three HolyC tasks in scheduler queue order.
Ctrl-Alt-N skips the self-focus task and raises the next eligible task.
Ctrl-Alt-X closes the raised task and transfers focus to its successor.
Ctrl-Alt-Tab then advances through the queue. The driver uses PS/2
keystrokes and reads the focus pointer, task queue, and task signatures
from QEMU.

```sh
make -j4 test-task-shortcuts
build/Linux/TestBoot --task-shortcuts qemu-system-x86_64 \
  build/unholyos.iso build/task-shortcuts-native
build/Linux/TestBoot --task-shortcuts-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/task-shortcuts-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Keyboard interrupt shortcuts

The QEMU probe checks Ctrl-Alt-M in both directions, then runs two HolyC
loops without `Yield`. Ctrl-Alt-V releases the first loop by setting the
VGA flush semaphore. Ctrl-Alt-D stops inside the second loop with an
INT3 breakpoint. The driver checks the saved instruction pointer and
resumes with `G2`. The probe also checks the callback counts for an
unshifted and shifted Ctrl-Alt chord.

```sh
make -j4 test-keyboard-shortcuts
build/Linux/TestBoot --keyboard-shortcuts qemu-system-x86_64 \
  build/unholyos.iso build/keyboard-shortcuts-native
build/Linux/TestBoot --keyboard-shortcuts-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/keyboard-shortcuts-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Keyboard callbacks in the window manager

The QEMU probe registers a HolyC Ctrl-Alt-Q callback, sends the physical
chord, and reads the task pointer, interrupt flag, and elapsed guest
jiffies across a 220 ms `Sleep`. It also checks that the terminal accepts
another command after the callback returns.

```sh
make -j4 test-keyboard-callbacks
build/Linux/TestBoot --keyboard-callbacks qemu-system-x86_64 \
  build/unholyos.iso build/keyboard-callbacks-native
build/Linux/TestBoot --keyboard-callbacks-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/keyboard-callbacks-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## User terminals

The terminal test opens a task with `User` and passes a formatted HolyC
command through `XTalk`. It checks the return pointer and the resulting
terminal output, then opens fresh terminals with plain `User;`,
Ctrl-Alt-T, and Ctrl-Alt-Escape. A final launch calls a `UserStartUp`
function defined in Adam. Each terminal accepts a command and reports
its own `Fs`. The last terminal also defines its own `SrvStartUp` and
checks that `PopUpPrint` inherits the hook and returns its job result.

```sh
make -j4 test-user-terminal
build/Linux/TestBoot --user-terminal qemu-system-x86_64 \
  build/unholyos.iso build/user-terminal-native
build/Linux/TestBoot --user-terminal-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/user-terminal-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

`make test-home-startup` boots three test discs. The first places
`HomeLocalize`, `HomeWrappers`, `HomeKeyPlugIns`, and `HomeSys` in Home
and at the drive root. The second supplies only the compressed root
copies. Both check the selected directory, hook order, user and server
hook calls, and the server's job result. The third supplies an entire
`Home/MakeHome.HC` override and checks that it controls startup.
All three check Adam's working directory after startup returns.

`make test-account-home` puts the unchanged `Demo/AcctExample` files in
Home on a distribution test DVD. It cold-boots the original `MakeHome.HC`
override, declines installation, and checks that it starts two user tasks,
loads `TOSBootHDIns` and `TOSRegen`, and evaluates `6*7` to `42`. The
reference mode checks that startup on a TempleOS DVD rebuilt with the
same account files in Home.

The native test then loads the five optional sources from
[`Demo/AcctExample/TOS`](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/AcctExample/TOS).
They expect site settings that `MakeTOS.HC` leaves to the user.
[AccountTools.HC](../Linux/Fixtures/AccountTools.HC) supplies local paths
on a RAM disk and an example address. It checks date conversions, blog
filenames, BMP pixels, index sorting and HTML links. It reads no network
data and leaves boot and regeneration commands uninvoked. Use the
[paired VMware test](VMware.md#check-the-first-x-caliber-tip-and-supplemental-drafts)
to run the same checks on the stock DVD.

[AccountPrograms.HC](../Linux/Fixtures/AccountPrograms.HC) runs the
Span and ToTheFront installers twice in an empty RAM disk home.
Each creates its directory on the first call and returns zero on the
second. The test then opens `Demo/AcctExample/LightTable.HC`. It draws
a red line, checks that the temporary line disappeared, presses Enter
to clear the canvas and draws a three-point spline. Escape clears
the drawing and restores the task settings and menu. The expected
result is `Account programs FFF DONE`. The separate `test-light-table`
target opens the ray-tracing example in `Demo/Graphics`.

`make test-home-default-tools` boots the distribution kernel and uses a RAM
disk to check `F`, `R`, `FD` and `RD`, including the default replacement flags
and the bytes written to each file. It checks the default keyboard device's
priority and shortcut descriptions, then sends key events through `PutKey`
to exercise DolDoc color, characters, indentation, timestamps and clipboard
links. QEMU sends the Alt shortcuts that open and close AutoComplete and
maximize or tile the terminals. The reference runner uploads the same probe
into a running TempleOS guest.

```sh
make test-home-default-tools
build/Linux/TestBoot --home-default-tools-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/home-default-tools-reference
```

## Extended ASCII chooser

The Ctrl-Alt-A probe checks all 256 positions in the character chooser,
including the blank control-code entries and the escaped DolDoc
characters. It waits for the VGA frame to show the glyphs before saving
the capture. It selects byte `0x9A` with the mouse and checks that the
terminal that opened the chooser receives key-down and key-up messages
for that byte.

```sh
make -j4 test-extended-ascii
build/Linux/TestBoot --extended-ascii qemu-system-x86_64 \
  build/unholyos.iso build/extended-ascii-native
build/Linux/TestBoot --extended-ascii-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/extended-ascii-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Mouse grid

The QEMU probe opens the grid form with Ctrl-Alt-G, checks its labels,
and tests both cancel and apply. It checks vertical and horizontal
lines and pointer snapping at fractional spacings and offsets. It checks
the rendered coordinates and mouse prescaling after a speed edit and
after resetting all three axes with Ctrl-Alt-Shift-G.

```sh
make -j4 test-mouse-grid
build/Linux/TestBoot --mouse-grid qemu-system-x86_64 \
  build/unholyos.iso build/mouse-grid-native
build/Linux/TestBoot --mouse-grid-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/mouse-grid-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Hardware reset

The reboot test runs the HolyC `Reboot;` command and then sends
Ctrl-Alt-Delete after the guest boots again. QEMU records two
guest-initiated hardware resets. Between resets the driver verifies
that Ctrl-Alt-Shift-Delete leaves the terminal responsive. After the
second reset the driver enters another HolyC command at the prompt.

```sh
make -j4 test-reboot
build/Linux/TestBoot --reboot qemu-system-x86_64 \
  build/unholyos.iso build/reboot-native
build/Linux/TestBoot --reboot-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/reboot-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.
The capture directory contains the QMP reset events and a screenshot
of the final terminal. The key-map regression also checks the Ctrl-Alt
Delete, Escape, and Tab descriptions.

## Flood filling

`FloodFillProbe.HC` compares region fills, boundary-color fills, dither
and XOR pixels, depth rejection and boundary depth updates, symmetry,
and transformed coordinates. It checks restoration of the brush,
secondary color, flags and recorded extents. Both the pinned reference
and native PC guests report `flood fill 1FF`; all seven printed counts
and pixel/depth fingerprints agree. The startup and guest-built ISO
tests require those exact lines. Run the reference fixture with
`build/Linux/TestBoot --flood-fill-reference qemu-system-x86_64
<reference.iso> build/flood-reference`. The driver verifies the uploaded
source bytes before executing it in a 512 MiB QEMU PC guest. Native
verification uses the regular startup test ISO. The fixed ray stack's
exhaustion behavior is not yet covered.

`make test-flood-spans` runs `FloodSpanBench.HC` from the distribution ISO.
The probe fills a 637-by-128 offscreen bitmap 40 times in each of four
modes: solid, checkerboard, seeded probability dither and mixed-color
boundary fill. Each mode changes 2,950,000 pixels. The complete raster
fingerprints and final random states must match the pinned reference.
The benchmark prints guest elapsed times but does not impose a timing
threshold. Five additional fills use a 59-by-24 screen context with a
nonzero aligned window origin, scroll, clipping and two covered text
cells. The checks cover solid, checkerboard, probability dither and
mixed-color boundary fills, the on-top override, rejected seeds, and
restoration of the flags, secondary color and brush. These use a
controlled coverage map rather than live overlapping windows.
The driver then uploads `Linux/Fixtures/FloodRayProbe.HC` on each guest.
The 65 records in `rays.bin` include row padding, depth values, extents,
nearest distance, collision count, random seed and restored drawing
settings. The final case passes the raster itself as the depth buffer.
TempleOS draws the first pixel and reports one change. A depth write
before the pixel read would give zero.

`DitherRaysProbe.HC` checks 8,192 two-direction scans with alternating
colors. It varies both span endpoints, every possible seed in the row,
row parity and the boundary comparison. The test compares the returned
counts, final positions and every byte of both rows, including padding.
Eight more cases pass 0, 1, 0x80 and 0xFF to `GrFloodFill` and
`GrFloodFill3` as the HolyC `Bool` boundary flag.

Run the comparisons with one and four CPUs under the same QEMU settings.

```sh
make -j2 test-flood-spans test-flood-spans-4
build/Linux/TestBoot --flood-spans-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/flood-spans-reference
build/Linux/TestBoot --flood-spans-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/flood-spans-reference-4 4
cmp build/flood-spans-reference/rays.bin build/flood-spans/rays.bin
cmp build/flood-spans-reference-4/rays.bin build/flood-spans-4/rays.bin
```

`SpriteFloodProbe.HC` exercises both sprite flood-fill elements in a packed
stream. The boundary-color element uses only the primary color, then restores
the dither color for the next point. The probe also checks transformed,
depth-buffered single-element drawing, including restoration of the caller's
color, flags and brush. The native guest reported `sprite flood 0` before
dispatch was enabled. Both guests now report `sprite flood F`, with matching
stream (`95BB364C84E33F56`), single-element bitmap (`026661834AEEFF05`)
and depth (`66901F20C6B79EE1`) fingerprints. The reference driver uploads
and verifies all 1,840 source bytes and runs the fixture on the pinned DVD:

```sh
build/Linux/TestBoot --sprite-flood-reference qemu-system-x86_64 \
  <reference.iso> build/sprite-flood-reference
```

Both focused guests use QEMU 8.2.2, PC, `qemu64` and 512 MiB. The regular
startup and guest-built ISO tests check the same three output lines.

The original [Demo/Graphics/Blot.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Graphics/Blot.HC)
by Terry A. Davis is included without changes. The source file
contains 694 bytes (SHA-256
`c168f733da82b1f8f0aee9c83237a56acf4e1a2771f1e20c47321bb300c424a7`).
The interactive test runs the animated brush and bitmap composition,
waits for the key prompt, records the graphics layer, and presses Space.
The two guests' complete drawing buffers match byte for byte (SHA-256
`897974d37f94c5224c05da2064c18684626a779738c013d8b8125bd14b7f40f4`).
The cleared buffers also match. Both guests then evaluate another terminal
expression successfully. The native test is part of `make test`; the
reference run uses `build/Linux/TestBoot --blot-reference qemu-system-x86_64
<reference.iso> build/blot-reference`. Both use QEMU 8.2.2, PC,
`qemu64`, 512 MiB and a private QMP socket.

## Regular polygons, Bezier curves, and B-splines

`make -j6 test-curve-native` boots `build/unholyos.iso` and runs
`CurveNativeProbe.HC`. Its 45,056-byte capture covers 22 groups of
32 cases. It checks ordered coordinate hashes, counts,
endpoints and return values for lines, clipping, arcs, polygons,
Bezier curves and splines. It also checks cancellation, nested line
callbacks, heap usage and coordinates near the signed 32-bit limits.
The timing loops issue 340,608 callbacks over three runs. The first
loop draws 128 line and ellipse pairs per run. The second draws 32
closed cubic splines. The timings exclude display refresh.

Use the same QEMU 8.2.2 settings as the matrix comparison above
with one `qemu64` CPU, the PC machine and 512 MiB.

```sh
build/Linux/TestBoot --curve-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/curve-stock
cmp build/curve-stock/curve.bin build/curve-native/curve.bin
```

`SplineProbe.HC` exercises the typed callbacks, distance helpers,
partial and complete polygons, early callback refusal, open and closed
splines, short control arrays, and flat, depth-buffered and transformed
drawing. Its SHA-256 is
`67317368378ec3a1d943573ab2fa8c1410126f0cd7fb58c6c08b87f443e868b8`.
All 15 output lines from the pinned guest and the native boot probe
matched. The reference memory capture contains the exact fixture bytes
at offset 4096 of the uploaded 16 KiB buffer. The startup and guest-built
ISO checks require the recorded callback counts, coordinates and bitmap
and depth fingerprints.

Both native discs include Terry A. Davis's unchanged
[Demo/Graphics/BSpline.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Graphics/BSpline.HC),
SHA-256 `27f82b6c82dc66e7d5d75c8828690bb0541a5c41ba8c9655bf45979134a15e83`
for the 698-byte pinned Git blob.
The interactive driver uses five left-button releases at window-relative
pixels (130,130), (360,100), (400,290), (200,320) and (110,230), followed
by a right-button release at (300,380). The original program marks the
control points in green, then draws closed quadratic and cubic curves
in red and blue. All eight drawing buffers (initial, after each control
point, after drawing the curves, and after exit) were identical across
the two guests. The completed 640×480 curve drawing has SHA-256
`02f9a0f7f46b19ece113744ae9f5cd210e0ad26c3129ff2ae54a31577a2a038f`.
The regression compares the complete buffer fingerprints at each phase.
The demo draws each circle after receiving a button release. The test
checks the pointer position on both button transitions, then allows up
to 30 samples on successive refreshes for the expected drawing to appear.
It sends each click once and reports both hashes if the drawing differs.
On Enter, both guests clear the drawing to transparent, preserve their
previous window-inhibit mask and three scroll offsets, and execute
another terminal expression returning 63.

Run the focused native and reference tests using QEMU 8.2.2:

```sh
make -j4 BUILD=build/gr-splines build/gr-splines/unholyos-test.iso \
  build/gr-splines/Linux/TestBoot
build/gr-splines/Linux/TestBoot --spline qemu-system-x86_64 \
  build/gr-splines/unholyos-test.iso build/gr-splines/spline-native
build/gr-splines/Linux/TestBoot --spline-reference qemu-system-x86_64 \
  <reference.iso> build/gr-splines/spline-reference
make -j4 BUILD=build/gr-splines test
```

Both interactive guests use PC, `qemu64`, 512 MiB, CD boot, no display
window, a private QMP socket pair and a separate serial log. The reference
ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
The native ISO SHA-256 for this run is
`2b7ad4a7b723c647732efb2612678230042fb56186211b286f6380a8ad58874e`.
The checks cover the tested curve and input paths; extreme coordinates,
allocation failure, all mirror modes and full VGA frame parity remain
outside this comparison.

## Arrows, raster text, and the common ancestor demo

Both boot discs include Terry A. Davis's unchanged
`Demo/Graphics/CommonAncestor.HC`. Run
`ExeFile("::/Demo/Graphics/CommonAncestor.HC");` in the HolyC terminal.
The demo draws the tree with arrowheads and numeric labels while it
builds the tree. Hold Ctrl and drag with the left mouse button to pan
the tree. Release the left button to leave it in place. Ctrl-right
resets the pan. Release Ctrl and press a key to return to the terminal.

With seed 12345, QEMU 9.2.0, PC, `qemu64`, and 512 MiB, both
guests matched the tree at panned offsets of (48, 32) and (-16, -8),
and kept it in place after the first button release. The pixel
comparison excludes the terminal caret cell. The UnholyOS boot suite
also checks the right-button reset and that the tree clears on exit.
`WinScrollProbe.HC` checks all three saved, cleared, and restored
offsets through the native HolyC calls.

For a focused window-panning run, use the distribution ISO and the
pinned stock ISO with the same VM settings.

```sh
build/Linux/TestBoot --common-ancestor qemu-system-x86_64 \
  build/unholyos.iso build/tree-native
build/Linux/TestBoot --common-ancestor-reference qemu-system-x86_64 \
  <reference.iso> build/tree-reference
```

This run checks that the window pans and the drawing changes. It reports
guest window-manager updates per second and counts how often it sampled
the refresh semaphore while the manager was drawing.

`ArrowProbe.HC` produced seven matching traces on pinned TempleOS
and UnholyOS with QEMU 9.2.0, PC, `qemu64`, and 512 MiB. It checks
arrow and glyph pixels, depth, transforms, reflection, the packed
arrow element, cursor clipping, and glyph raster operations. Both guests
also ran the original tree demo with seed 12345 and drew the same
tree pixels. The comparison excludes the terminal caret cell. The boot
suite checks the probe on the startup-test and guest-built discs and
runs the demo on the standard and guest-built discs.

## Mutable fonts and text cells

Both discs include Terry A. Davis's unchanged
[`Demo/ExtChars.HC`](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/ExtChars.HC)
(SHA-256 `25d8a0b382277e73814ed28845631b78b28dc6cdc036e7f5d07d47438b364012`).
It modifies glyph 255 and uses extended characters in both a string and
a HolyC identifier. Ctrl+Alt+F swaps the standard and Cyrillic fonts.

With QEMU 8.2.2, PC, `qemu64`, and 512 MiB, the pinned guest ran
`FontTextProbe.HC` through `ExePutS` after the source was copied into
guest memory using the debugger. The reference returned a size of 88
for `CTextGlbls`, both full-font hashes, clipped attribute cells
`2F42 3043 4144`, formatted cells `1E42 1E37 4144`, all 64 custom-glyph
pixels, and two successful keyboard-driven font swaps. Running the
original demo from its disc produced glyph `3C42BDC381A5423C`.
The boot suite checks these results in UnholyOS, including the
original demo's extended-character output, and restores the glyph.

## Depth-buffered spans and polygons

`DepthSpansProbe.HC` checks span counts, depth interpolation, window
clipping, extents, collision counts, and dither RNG state. It also
compares the color and depth buffers for 64 triangles that exercise
clipping, a transformed polygon, its reflection, and a rectangular
sprite.
The same source printed 11 matching lines on pinned TempleOS and
UnholyOS under QEMU 9.2.0 with PC, `qemu64`, and 512 MiB. The boot
suite checks those lines at each tested RAM size and on the ISO
built in the guest.

## Packed sprite records

`SpriteRecordsProbe.HC` checks all 30 element types, including text,
bitmap rows with padding, meshes and packed three-bit points. The 512
cases include changes to Adam's element size table, signed counts, type
masks, selection and queued sizes. The probe saves and restores the table
with interrupts disabled. It records the complete summary strings in
`summaries.bin` and times 64 passes over 1,024 point elements.

The supplemental test reads `Sup1Utils/CvtSprite300.HC` from the first
disc or the installed copy and compares its bytes before loading it.
The original three-element check runs first. `SpriteConvertProbe.HC`
adds 16 streams with selected elements, text and bitmaps. The host
checks every byte against the expected coordinate swaps. In particular,
the converter finds the ellipse using the bitmap's original dimensions.

```sh
make -j6 test-sprite-records test-supplemental-sprite-conversion test-compiler-failures-adam
build/Linux/TestBoot --sprite-records-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/records-stock
build/Linux/TestBoot --supplemental-sprite-conversion-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/convert-stock
cmp build/records-stock/records.bin build/sprite-records/records.bin
cmp build/records-stock/summaries.bin build/sprite-records/summaries.bin
for f in CvtSprite300.HC original.bin converted.bin
do
  cmp "build/convert-stock/$f" "build/supplemental-sprite-conversion/$f"
done
```

Use the same PC machine, one `qemu64` CPU and 512 MiB for both guests.
Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory with the three discs.
The startup test checks Adam's live size table address. A separate
failure test damages `GrSpritePlot.HC` in a temporary DVD copy and
checks that the kernel drops the discarded table.

## Sprite drawing and interpolation

`SpriteNativeProbe.HC` draws all 30 element types and checks the five
translation and rotation wrappers. Its 768 cases include a callback
that ends a stream early and one that clears the transform flag while
drawing a shiftable mesh. The probe saves color and depth hashes,
callback order, pen width, symmetry, cursor distance and translation.
It also checks extents, conversion to a device context, interpolation
and the document's copy of an attachment. The timing samples cover
32,768 individual points, 2,048 packed paths and 512 rotated sprites
in memory. They measure drawing time without screen refresh.

`SpritePathProbe.HC` adds 256 cases for Terry A. Davis's
`Adam/Gr/GrSpritePlot.HC`. The 29×24 bitmap has three padding bytes
per row. The probe saves all 768 bytes per case along with the pen,
depth hash, extents, collision count, nearest distance and callback
order. It covers every tail length for three-bit steps, coordinates
near `I64_MAX`, depth near `I64_MIN`, thick pens, dither,
changing a polyline during a transform and drawing over the sprite
itself. The last two cases exposed differences in the number of
segments drawn and which letters appeared after the first glyph.

On the stock DVD with SHA-256 starting `3c68ca39`, `paths.bin` has
229,376 bytes and SHA-256
`58b11c618c5ef032bce935177ee3f30f52582a172515c21dbd2c8ca18b857d5c`.
The five samples for each 32,768-step path time XOR drawing and
extent recording separately. The test checks the results without
setting a time limit on either operation.

`HymnInterpolateProbe.HC` loads Terry A. Davis's `Sup1Hymns/worship.HC`
and `Sup2Hymns/deemed.HC` from the original discs in TempleOS and from
`/Home/Supplemental` in UnholyOS. The host checks both source files
before the guest runs their original `DrawIt` functions. The probe
sets the beat and seeds the random number generator before each frame
so the lighting callbacks use the same dither sequence. It captures
eight 640×480 frames per hymn and all eight 32-bit depth buffers for
`worship.HC`.

```sh
make -j6 test-sprite-native test-supplemental-hymn-interpolation
build/Linux/TestBoot --sprite-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/draw-stock
build/Linux/TestBoot --supplemental-hymn-interpolation-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/hymn-blend-stock
cmp build/draw-stock/draw.bin build/sprite-native/draw.bin
cmp build/draw-stock/paths.bin build/sprite-native/paths.bin
for f in worship.HC worship.raw worship.depth deemed.HC deemed.raw
do
  cmp "build/hymn-blend-stock/$f" "build/supplemental-hymn-interpolation/$f"
done
```

## Sprite text and packed records

`Linux/Fixtures/SpriteCodecProbe.HC` calls the two element functions in
Terry A. Davis's `Adam/Gr/SpriteCode.HC` through Adam's function table.
It checks all 29 nonterminal types with eight inputs each. The other 24
cases cover short documents, exceptions from the element reader and
errors caught by `Code2Sprite`. Each short document also has a separate
bitmap input. The probe reads only the bytes supplied, even when the
dimensions specify a larger bitmap. It checks the next token, queue
links, element size, packed contents, DolDoc entries and saved text.
It measures task memory around a marked input buffer to check when the
lexer releases a document. The timing samples cover a 64×32 bitmap and
a 3,000-step path in memory.

The guest then loads the original `Sup1Games/AfterEgypt/WaterRock.HC`
with `CCF_JUST_LOAD`. The host compares the installed source with the
first supplemental disc. The probe converts all four frames from the
original `imgs` table to text and parses them back into packed records.
Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing the discs.

```sh
make -j6 test-sprite-codec
build/Linux/TestBoot --sprite-codec-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/codec-stock
for f in codec.bin source.bin WaterRock.HC rock-source.bin rock.bin
do
  cmp "build/codec-stock/$f" "build/sprite-codec/$f"
done
```

## Sprite drawing tools

`Linux/Fixtures/SpriteMainProbe.HC` looks up the private drawing functions
in Adam's hash table. The host checks the guest copy of Terry A. Davis's
`Adam/Gr/SpriteMain.HC` before running the probe. UnholyOS carries the
pinned Git bytes. The stock DVD has 22 shifted spaces at known positions.
Both lexers read `CH_SHIFT_SPACE` as a space in `Compiler/Lex.HC` and
`Compiler/Lex.UCPP`. The test checks each version and saves the raw file.

It records the pen, symmetry flag, allocation size, packed bytes and 64×48
canvas after each of 64 gestures. The cases cover lines, arrows, rectangles,
circles, planar symmetry, ellipse and polygon rotation, polylines, all four
B-spline tools and freehand strokes. One line uses a larger entry in
`sprite_elem_base_sizes`. The last freehand case times five 32,768-step
strokes. The timer includes drawing and packing the path.

The same session calls `SMBitMap` with explicit bounds and with a reverse
drag. The bitmap contains a red point at (2,2) in both cases. With a
preceding shift of (4,3), Continue saves (12,13) and Abort saves (8,10).
The final call inserts `a%b` between the color and the shift with
`SMTextFamily`. It checks the insertion index, attachment and entry flags.

```sh
make -j12 BUILD=build/gcc all build/gcc/Linux/TestBoot
build/gcc/Linux/TestBoot --sprite-main-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/gcc/main-stock
make BUILD=build/gcc test-sprite-main
for f in strokes.bin strokes.raw
do
  cmp "build/gcc/main-stock/$f" "build/gcc/sprite-main/$f"
done
```

The driver starts each DVD from a clean VM with QEMU 8.2.2. It supplies
the ISO path, capture directory and a temporary GDB socket for each run.
The UnholyOS image is `build/gcc/unholyos.iso`.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -rtc clock=rt \
  -boot d -cdrom "$iso" -display none -monitor none \
  -serial "file:$dir/serial.log" -qmp stdio -debugcon "file:$dir/debugcon.bin" \
  -gdb "unix:$socket,server=on,wait=off" -no-reboot
```

The GCC 13.3 build reached `UnholyOS: kernel entered in 64-bit mode`,
ran the probe and returned 42 for `6*7` at the prompt. The packed records
and state occupied 1,048,576 bytes and the canvases occupied 196,608 bytes.
Both files matched the TempleOS captures byte for byte. With the guests
run separately, the median of five long strokes was 3.77 ms on UnholyOS
and 76.45 ms on the TempleOS DVD with SHA-256
`5d0fc944e5d89c155c0fc17c148646715bc1db6fa5750c0b913772cfec19ba26`.
This measures a single drawing operation on a small canvas. The desktop
still uses the original 1001/30000-second refresh period.

## Sprite control points

`Linux/Fixtures/SpriteControlProbe.HC` calls the editor functions from
Terry A. Davis's `Adam/Gr/SpriteEd.HC` through Adam's symbol table. It
checks the menu pointers after `GrInit3` and catches the `DivZero` that
HolyC raises when subtracting a byte pointer from a `U0 *` marker.

The probe records the parent and coordinate offsets, list order, selection
bits and packed bytes for 512 inputs. Another 16 cases cover point and
rectangle gestures, switching modes, accepting, canceling and empty lists.
It captures both blink phases and checks 24 identity transforms, including
three-bit directions that cross a buffer boundary. It times three runs of
building, moving and freeing 4,096 control points. Each run makes 32 moves.

The last four records use the original sprites in
`Sup1Games/AfterEgypt/WaterRock.HC`. Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to
the directory containing the original discs. The reference run loads the
first disc. UnholyOS reads its installed copy under `/Home/Supplemental`.

```sh
make -j6 test-sprite-control test-sprite-code
build/Linux/TestBoot --sprite-control-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/control-stock
for f in control.bin handles.raw WaterRock.HC control-rock.bin
do
  cmp "build/control-stock/$f" "build/sprite-control/$f"
done
```

## Sprite transforms

`Linux/Fixtures/SpriteTransformProbe.HC` uses the record builder from
`SpriteNativeProbe.HC` to exercise Terry A. Davis's `Adam/Gr/SpriteEd.HC`.
Sixteen matrices cover all 29 nonterminal record types, an empty stream,
a longer PolyPt and a mixed sprite. The probe captures the packed results
and checks the original input, selection, queue links, origin changes,
direct shape conversions and caller-supplied direction table entries.
Each timing sample measures four transforms of an 8,192-step path,
256 splines or 128 ellipses. The probe saves a result from each batch.

For the drawing comparison, the probe reads both embedded sprites in
`Sup2Hymns/deemed.HC`. It interpolates, rotates and draws eight frames
at 640×480. Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing
the original discs. The host checks the file from the second disc against
the installed source before comparing the transformed sprites and pixels.

```sh
make -j6 test-sprite-transform test-sprite-code
build/Linux/TestBoot --sprite-transform-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/transform-stock
for f in transform.bin transform.raw deemed.HC deemed.bin deemed.raw
do
  cmp "build/transform-stock/$f" "build/sprite-transform/$f"
done
```

## Sprite sidebar and queue editing

`Linux/Fixtures/SpriteSidebarProbe.HC` calls Terry A. Davis's
`Adam/Gr/SpriteSideBar.HC` and `Adam/Gr/SpriteEd.HC` entry points through
Adam's function table. The 256 cases check menu text and selection bits,
current rows, drawing settings, point insertion, queued records, and the
updated DolDoc attachment. They include repeated, reversed, missing and
out-of-range rows. Sixteen cases also change the color, point and END
record sizes with interrupts disabled, then restore the table.

The guest compiles the unchanged `Sup1Games/AfterEgypt/WaterRock.HC`
and edits all four frames. TempleOS reads the first supplemental disc.
UnholyOS reads the installed copy. Set `UNHOLYOS_SUPPLEMENTAL_MEDIA`
to the directory containing the discs. The two runs print separate
timings for creating a 1,024-row menu and rebuilding its queue in
forward and reverse order. The timings measure individual edits.

```sh
make -j6 test-sprite-sidebar test-sprite-code
build/Linux/TestBoot --sprite-sidebar-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/sidebar-stock
for f in sidebar.bin sidebar.raw sidebar-rock.bin sidebar-rock.raw WaterRock.HC
do
  cmp "build/sidebar-stock/$f" "build/sprite-sidebar/$f"
done
```

## Sprite bitmap editor

`Linux/Fixtures/BitmapEditorProbe.HC` calls the editor functions from
Terry A. Davis's `Adam/Gr/SpriteBitMap.HC`. It checks the menu string
addresses after a second `GrInit4` call. The 256 image cases cover
clipping, transparency, changed neighbor offsets, brushes, raster
operations, dithering, extents and nearest-point tracking. The guest
also tests every 3×3 binary neighborhood at three pairs of color indices.
The host captures the state records and all 256 persistent canvases.

For the full-image test, TempleOS reads `Sup1Games/Pilgrims/NewEngland.GR`
on the first supplemental disc. UnholyOS reads the installed copy.
The host checks the original file, then compares all 1,449,832 bytes of
the outlined and etched map, including five padding bytes per row.
Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing the discs.

```sh
make -j6 test-bitmap-editor test-sprite-bitmap
build/Linux/TestBoot --bitmap-editor-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/paint-stock
for f in paint.bin paint.raw NewEngland.GR NewEngland.raw
do
  cmp "build/paint-stock/$f" "build/bitmap-editor/$f"
done
build/Linux/TestBoot --sprite-bitmap-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/menu-stock
build/Linux/TestBoot --sprite-bitmap qemu-system-x86_64 \
  build/sprite-code-test.iso build/menu-native
for f in sprite-bitmap.bin sprite-bitmap-abort.bin
do
  cmp "build/menu-stock/$f" "build/menu-native/$f"
done
```

## Mesh sprites

The stock DVD tests for sprite meshes, curves, text, geometry, interpolation,
DolDoc meshes and sprite hits wait for the installation and tour questions
in the first terminal. They answer no to both and wait for AutoComplete
to finish before sending the HolyC fixture. This keeps the commands in
the terminal that ran `Once.HC`, even when the DVD boots slowly.

`make -j4 test-sprite-mesh` boots the mesh test ISO and runs
`Linux/Fixtures/SpriteMeshProbe.HC` through the guest compiler. The
probe checks the packed record layout, the pixel count from `Gr3Mesh`,
the HolyC lighting callback order, and the restored color and
translation. It draws a direct mesh, a mirror-only mesh, a packed mesh
sprite, and a shiftable mesh sprite with and without transformation.

```sh
build/Linux/TestBoot --sprite-mesh-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/sprite-mesh-reference
build/Linux/TestBoot --sprite-mesh qemu-system-x86_64 \
  build/sprite-mesh-test.iso build/sprite-mesh-native
cmp build/sprite-mesh-reference/sprite-mesh.bin build/sprite-mesh-native/sprite-mesh.bin
```

With QEMU 8.2.2, PC, `qemu64`, one vCPU and 512 MiB, the GCC and Clang
builds matched pinned TempleOS's output and all 12,800 canvas bytes.
The capture SHA-256 was
`2b87c55e03f3616a09bd1bbfa4ceefbf8f084e1c6f2f939552585822af867b07`.
The mesh editor and GrModels application remain outside this test.

### Mesh editor

`Linux/Fixtures/MeshNativeProbe.HC` runs 256 cases against the mesh
functions in Terry A. Davis's `Adam/Gr/SpriteMesh.HC`. It checks vertex
and triangle selection, fences, prisms, polygons, transforms, deletion,
clipboard operations, cursor positions and packed records. Eight prism
views include the worker's color output, depth checksum and completion
word. Sixteen viewing angles check both transform matrices, zoom,
scroll positions and grid snapping. A direct call to the mesh editor's
`DrawIt` checks job completion and a guard word after the HolyC frame.
The probe also times loading 1,024 vertices and 2,048 triangles,
eight saves and 128 cursor projections. It compares each save with the
original 45,064 bytes.

The same guest opens `Sup1Hymns/doing.HC` and `Sup2Hymns/internal.HC`
as DolDocs, saves each embedded mesh unchanged, swaps X and Z, inverts Y,
reverses the triangles and saves again. It loads the unmodified programs
with `CCF_JUST_LOAD` and calls each original `DrawIt` at beats 0, 15.875,
16 and 24.5. Each frame contains 640×480 color bytes followed by the
32-bit depth buffer. This exercises the drawing callbacks without playing
the songs. Set `UNHOLYOS_SUPPLEMENTAL_MEDIA` to the directory containing
the original supplemental discs for the reference run.

```sh
make -j6 test-mesh-native test-sprite-mesh-editor
build/Linux/TestBoot --mesh-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/mesh-stock
for f in mesh.bin mesh.raw mesh-view.bin doing.HC doing.bin doing.raw \
         internal.HC internal.bin internal.raw
do
  cmp "build/mesh-stock/$f" "build/mesh-native/$f"
done
build/Linux/TestBoot --sprite-mesh-editor-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/editor-stock 2
build/Linux/TestBoot --sprite-mesh-editor qemu-system-x86_64 \
  build/sprite-code-test.iso build/editor-native 2
for f in sprite-mesh.bin sprite-mesh-created.bin
do
  cmp "build/editor-stock/$f" "build/editor-native/$f"
done
```

Omit the final `2` on both editor commands to compare single-CPU guests.
The two-second update count measures the window manager. Consecutive
updates can display the same frame.

## Sprite curves and rotated rectangles

`make -j4 test-sprite-curves` runs the same HolyC probe on nine canvases.
It checks both rotated rectangle transform modes, the circle, ellipse,
regular polygon, and four B-spline element types. It also checks that
the original matrix, flags, and color are restored.

[KernelImageEntry.HC](../Linux/Fixtures/KernelImageEntry.HC) reads the
original `Sprite3` entry from the kernel patch table. After startup the
HolyC function points to that entry. `SpriteCurveSourceProbe.HC` finds
the compiled HolyC body in Adam's line table. It runs eleven comparisons
against that distinct address, including transformed text and clipped
splines. The callback tests compare native and retained HolyC calls to
`Bezier2`, `Bezier3`, `BSpline2` and `BSpline3`.

`TestBoot --sprite-curves-reference` runs the unchanged probe on the
pinned TempleOS ISO. Compare its `sprite-curves.bin` with the capture
from `--sprite-curves`. Under QEMU 8.2.2 with PC, `qemu64`, one vCPU,
and 512 MiB, the GCC and Clang builds matched all 46,080 canvas bytes.
The capture SHA-256 was
`02ea8ea2495f71fac4a959d6d53cb4e20d3ea18a5796d061d1086a88efbeb2c5`.

## Sprite text

`make -j4 test-sprite-text` checks the HolyC calling convention and the
raster output for horizontal and vertical text, transformed glyphs,
boxes, and diamonds. The probe also renders all three packed text
elements through `Sprite3` and checks the null and empty label cases.

`TestBoot --sprite-text-reference` runs the same HolyC probe on the
pinned TempleOS ISO. Under QEMU 8.2.2 with PC, `qemu64`, one vCPU, and
512 MiB, the GCC and Clang builds matched the TempleOS return values
and all 163,840 canvas bytes. The capture SHA-256 was
`269eaca2455d78cbf3492dcf7ba3b417a833485193afcc005e6c7e0c682789a2`.

## Sprite rotation and bounds

`make -j4 test-sprite-geometry` checks matrix composition, each axis
rotation, the default angle, context restoration, and conversion from
sprite bounds to a device context. It also checks the null bitmap at
`I32_MAX`, optional extent outputs, and flood fill exclusion.
`TestBoot --sprite-geometry-reference` runs the same HolyC probe on
the TempleOS distribution ISO. GCC and Clang matched all 86,016 canvas
bytes under QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB.
The capture SHA-256 was
`a78ccc38b56a6daf717a676479f5d25da8d6cdb84491e9beca03222a32f3e841`.

Terry A. Davis's unmodified `Demo/Graphics/Extents.HC` comes from
`FileRead` inside the reference `TOS_Distro.ISO` guest. The ISO SHA-256
is `3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
The pinned Git copy has two spaces in place of comment control bytes
and omits a coordinate byte from the packed sprite. The distribution
file preserves those bytes and has SHA-256
`1e97f94d1b1cc30781d66aa863f4d38b20a81a2abd51d1f3e1e9706a7e761a52`.
Both guests run the demo and report `X: -11 to 49` and `Y: -12 to 23`.
The reference test also compares the loaded file to the packaged copy.

## Sprite interpolation

`make -j4 test-sprite-interpolation` runs a HolyC probe for six packed
poses, including both endpoints and the halfway transition. It checks
changes to coordinates and a rotated rectangle angle, selection of
discrete text and color, and the `Graphics` exception for incompatible
elements.

`TestBoot --sprite-interpolation-reference` runs the same probe on
pinned TempleOS. The GCC and Clang builds matched all 3,072 captured
bytes under QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB. The
captures include each packed pose in a 512-byte slot with zero padding.
Their SHA-256 was
`0ce78cb189edd6f43cf1040ccae95cef410471f511df9f8919881c5344f52899`.

## DolDoc sprite cursor search

`make -j4 test-doc-sprite-hit` builds the probe ISO and calls the guest's
native `DocRecalc` with `RECALCt_FIND_CURSOR`. It checks cursor selection,
the reported squared distance, hidden and non-clickable entries, and
the tagged origin with and without `DOCEF_FROM_START`.

`TestBoot --doc-sprite-hit-reference` runs the same HolyC source on pinned
TempleOS. Both guests reported `Sprite hit 0 49 0 -1 0 -1 0` under QEMU
8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB.

## DolDoc sprite mesh previews

`make -j4 test-doc-sprite-mesh` renders packed mesh and shiftable mesh
entries through the native DolDoc screen refresh. The HolyC probe
captures two rotation phases, draws a farther mesh alone, then draws it
behind the first mesh on two successive refreshes. It controls the HPET
time ratio and the lighting seed for the captures.

`TestBoot --doc-sprite-mesh-reference` runs the same probe on pinned
TempleOS under QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB. The
five 64×64 canvases matched byte for byte. Their SHA-256 was
`a4fda33f240c019180698ab22c8602c63664a56650ea879d7b5c789475017624`.

## Grab-scroll sprites

`make -j4 test-grab-mouse` calls `DrawGrabMs` and the installed HolyC
callback, then refreshes a DolDoc entry with valid and invalid sprite
data. `TestBoot --grab-mouse-reference` runs the same source on pinned
TempleOS with QEMU 8.2.2, PC, `qemu64`, one vCPU, and 512 MiB. All four
32×32 canvases matched byte for byte. Their SHA-256 was
`634e38bd85a8cfb51a42230df65fc4c03cdb5fcedf7f3e5208a5d324f63bd746`.

The reference test also reads the original `Adam/AMouse.HC` from the
ISO. Its 948 bytes have SHA-256
`2fd65fee7a23ba1c74bb8f2b7a275e4a51ee32af960616b2dd4b72dcc22fb02b`.
The three arrays use the full attachments from this file. The checked-out
file omits byte `05` at offset 926, inside the invalid-sprite placeholder.

## Sprite text export

`make -j4 test-sprite-code` runs Terry A. Davis's original
`Demo/Graphics/SpriteText.HC` and a separate probe for queued sprite
records, summaries, and text export. `TestBoot --sprite-code-reference`
runs both on pinned TempleOS under QEMU 8.2.2 with PC, `qemu64`, one
vCPU, and 512 MiB. The 281 summary bytes and 538 source bytes matched.
The two captured buffers include zero padding and have SHA-256
`ee74bf0fac860425c1a18aee5d0694c01246c350c1d1c852f19b07c632b28cd8`.

The 961-byte demo comes from the pinned TempleOS ISO. Its SHA-256 is
`471b3559bcb82175f6479cf31731ac93e863f2486717c3626ac81e899635a6a7`.
## 2D raster drawing

`make -j4 test BUILD=build/raster` exercises clipping, extents, depth,
window coverage, masks, seeded dithering, and line stepping.
`RasterProbe.HC` produced the same 15 output lines and the same 137-byte
`RasterProbe.GR.Z` file on pinned TempleOS and UnholyOS under QEMU 9.2.0
with the PC machine, `qemu64`, and 512 MiB.

`Linux/Fixtures/Lines.HC` is Terry A. Davis's unchanged
`Demo/Graphics/Lines.HC` from the pinned TempleOS tree. The boot test
checks that it draws into `gr.dc` and clears the bitmap after QEMU
sends a key. Both programs run again after rebooting the guest-built
ISO. The screen test also checks that the demo reaches VGA.

`test-horizontal-lines` checks reversed endpoints, clipping, row
padding, the preserved depth buffer, extents, draw suppression and
dither. It also measures 32,768 clipped horizontal lines and checks
the resulting offscreen bitmap. The depth cases check both lanes of
a depth comparison, equal and negative values, clipped endpoints,
interpolation, and dither. A second 32,768-line workload measures
offscreen depth-tested drawing at a constant depth.

```sh
make -j4 test-horizontal-lines
build/Linux/TestBoot --horizontal-lines-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/horizontal-lines-reference
```

With QEMU 8.2.2, `pc`, `qemu64`, one vCPU and 512 MiB, the two GCC
builds ran on the same host CPU. The workload took 8.13 seconds before
the change and 0.121 seconds after it. Both builds and stock TempleOS
produced bitmap checksum `6A14D004C93F7AA5`.

The axis-line cases also check vertical clipping, both endpoint orders,
single pixels, row padding, XOR cancellation, depth preservation,
extents and dither. For 8,192 clipped vertical lines and 8,192 mixed
horizontal/vertical XOR lines, the checksums are respectively
`411B8D7ACBC50BA5` and `BFF773B20ECF6325`. The native GCC and Clang 20
builds and the pinned stock ISO all match these checksums and pass all
seven axis-line checks. The fast path applies only to offscreen lines
with unit step, zero start, no brush, no dither and no recording flags;
other calls retain the reference line walker.

Single runs pinned to the same host CPU (QEMU 8.2.2, `pc`, `qemu64`, one
vCPU, 512 MiB), with the expanded fixture on the preceding main revision
`b1927f28`, the GCC candidate and the pinned TempleOS ISO:

| Workload | Previous main | GCC candidate | Stock TempleOS |
| --- | ---: | ---: | ---: |
| Vertical lines | 1,863 ms | 100 ms | 2,199 ms |
| Axis XOR lines | 1,065 ms | 37 ms | 831 ms |

These are guest drawing times under concurrent host activity, not frame
rates or guarantees for other applications.

The depth-span cases exercise clipped and reversed vertical spans, signed
and fractional 32.32 interpolation, negative and equal depth comparisons,
row padding, XOR, dither, and suppressed drawing with extent recording.
For ordinary solid offscreen spans on one CPU, the native adapter retains
the reference interpolation from the unclipped endpoint and the signed
depth test. Screen spans, dither, XOR, overlapping buffers and recording
flags retain the source implementation.

Both native builds and the pinned stock ISO pass all seven depth-span
checks and match the color/depth digests for 4,096 spans per direction.
Single runs with GCC and the reference pinned to the same host CPU (QEMU
8.2.2, `pc`, `qemu64`, one vCPU, 512 MiB):

| Workload | Color/depth digest | GCC candidate | Stock TempleOS |
| --- | --- | ---: | ---: |
| Horizontal gradient spans | `3D72FD39F1490325` | 22.2 ms | 58.0 ms |
| Reversed vertical gradient spans | `94F3B7CD19817325` | 18.3 ms | 69.4 ms |

## VGA screen presentation

`make -j4 test BUILD=build/vga-screen` captures 640×480 QEMU frames
from `ScreenProbe.HC`. The test checks all 16 colors, bits on opposite
sides of a byte boundary, the boot glyph, a one-row change, 2× zoom,
and clearing the overlay. It also looks for live drawing from the
unchanged `Lines.HC` demo. The frame checks run again after rebooting
the guest-built ISO.

Pinned TempleOS and UnholyOS use the same four-plane bit order. In
QEMU 9.2.0 with the PC machine, `qemu64`, and 512 MiB, the probe matched
all 3,168 pixels in each of the normal and changed color strips and
all 12,672 pixels in the 2× region.
The reference's desktop remains visible around the probe.

## Cursor and zoom

`make -j4 test BUILD=build/cursor` drives `CursorProbe.HC` and checks
the 640×480 VGA frame at each stop. It checks the default arrow, XOR
colors for left and right mouse buttons, hiding the cursor, a custom
HolyC drawing callback, and dispatch to the grab-cursor callback.
The probe sends Ctrl+Alt+Z, moves the pointer outside the zoomed view,
and checks recentering and fractional zoom. A separate probe throws
from a HolyC cursor callback and checks that the refresh task recovers.
Both probes run again after booting the guest-built ISO.

On matching QEMU 9.2.0 PC guests, 900 pixels matched pinned TempleOS
across the normal, left, right, hidden, custom, and 2× regions. The
recentered 2× cursor matched its shape and location across 400 pixels
on the two desktops' backgrounds. The bootstrap tests grab-cursor
dispatch by setting the grab flags directly. TempleOS resets those
flags in its interactive window loop.

## HolyC function pointers and Grid

`make -j4 test BUILD=build/fptr` runs `FunctionPtrProbe.HC` from
source and as a guest-compiled `.BIN.Z`. The probe checks local, global,
member and parameter declarations, default arguments, pointer arrays,
nested calls, and both stack cleanup conventions. The pinned guest
faulted while running this stress probe.

`VariadicProbe.HC` and `VariadicPtrProbe.HC` exercise native variadic
definitions, default arguments, empty and nonempty argument lists, raw
floating-point and pointer values, writable `argc` and `argv`, recursion,
right-to-left evaluation, and repeated direct and indirect calls. Both
fixtures ran from source and guest-compiled `.BIN.Z` files in QEMU 8.2.2
with PC, `qemu64`, and 512 MiB. All six result lines matched the pinned
TempleOS guest running the same source. TempleOS also warned that `argc`
was unused in `VaRaw`; UnholyOS did not emit that warning.

The focused build used `BUILD=build/variadic-check` and the ISO
`build/variadic-check/variadic-aot.iso`, containing the two fixtures,
`StartOS.HC.Z`, and `FileWriteProbe.BIN` to mount the RAM drive. The VM
command was `qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d
-cdrom build/variadic-check/variadic-aot.iso -display none -serial
file:build/variadic-check/aot.log -monitor none -no-reboot`. The startup
and guest-built ISO tests also check the six lines in both execution modes.

`ForwardArgs.HC` checks calls compiled before and after a function
definition. The startup compiler used to replace the calling convention
from the first declaration and set the element count of `argc` to one.
In the initial two-call test the source printed `0 81042` and the
compiled module printed `3 1042`. Both stack checks failed in the source
run. The extra 80,000 came from multiplying `sizeof(argc)` by 10,000.

The expanded test also calls an assembly routine that drops a variable
number of arguments. It expects `Forward arguments 7 3 1042` from both
paths and after booting the guest-built DVD. The startup DVD names the
file `BootForwardArgs.HC`. The source-map DVD keeps `ForwardArgs.HC`
so the startup list skips it. Otherwise the prompt would find an
already loaded export when it reads the first declaration.

In a separate run, loading a module that exported `FaSpread` before
reading those declarations produced `7 2 1042` on both TempleOS and
the GCC build. The first `extern` bound to that export. The later
definition had flags `0x4000` and the direct caller removed five words
that the assembly routine had already removed. The probe records the
discrepancy and restores the stack pointer before continuing.

In `ExternFrameProbe.HC`, the first two masks cover JIT and AOT calls.
The third checks the
function flags and the dimension records of `argc` and `argv`.

```sh
make test-source-map test-boot-startup-512
build/Linux/TestBoot --extern-frames qemu-system-x86_64 build/source-map-test.iso build/frames
build/Linux/TestBoot --extern-frames-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/stock-frames
```

`Linux/Fixtures/Grid.HC` contains the original 672 bytes of Terry A.
Davis's [Grid demo](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Graphics/Grid.HC).
QEMU sends PS/2 motion to move the 5×5 cursor to a new grid cell. A
left click ends the demo, and the test checks that the prior callback
and grid settings are restored. The first and moved cursor patches
matched pinned TempleOS across 162 RGB pixels with the same VM settings
and black background. The boot driver runs the probes again from the
guest-built ISO.

## Class member metadata

`MemberMetaProbe.HC` checks the ABI sizes and offsets, inherited member
lookup, array dimensions, adjacent format strings, duplicate metadata,
zero versus missing values, floating-point bits, and a callable metadata
address. Both guests reported `Member metadata 7F`.

The original 2,089-byte [ClassMeta.HC by Terry A. Davis](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/ClassMeta.HC)
is stored unchanged at `Demo/ClassMeta.HC`. Its SHA-256 is
`be318d9ee4d65bf850946b7caf26f4a7461fc965a36e3debb583db7b503948e2`.
Both guests produced these six lines:

```text
age:44 default:38
color: default:4
rank:3 default:3 Admiral
age:22 default:38 percentile: 54.20
rank:2 default:5
serial_num: 55555 default:123456
```

`LastClassProbe.HC` checks inferred names for class pointers, scalar
aliases, literals, explicit overrides, omitted arguments, and ordinary
string defaults. Source execution and guest-compiled `.BIN.Z` execution
both produced these lines in both guests:

```text
Lastclass names I64i I64i I64i F64
Lastclass probe 0F
```

The reference JIT ran the fixture and original demo with `ExePutS`.
For the reference AOT run, the fixture body was unchanged and preceded
by the normal `KernelA.HH` and `CompilerA.HH` includes and these imports:

```hc
_intern IC_FS CTask *Fs();
_import _STRCMP I64 StrCmp(U8 *a,U8 *b);
import U0 Print(U8 *fmt,...);
```

The pinned AOT compiler starts without those headers. The UnholyOS AOT
compiler seeds its native declarations directly. The reference also
issued unused-parameter warnings that the native compiler does not emit.
Both loaded the resulting module and ran its initializer successfully.

The focused UnholyOS build used the default `-O2` flags and
`make -j2 build/unholyos.iso build/unholyos-startup-test.iso build/Linux/TestBoot`.
The test ISO was made with `build/Linux/Bootstrap/MakeISO`, the built DVD loader
and kernel, `Linux/Fixtures/StartOS.HC.Z`, compressed `Doc/Start.DD`,
the Home directory, `FileWriteProbe.BIN`, and the three sources above.
It ran under QEMU 8.2.2 using:

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d \
  -cdrom build/member-focused.iso -display none \
  -serial file:build/member-focused.log -monitor none -no-reboot
```

The pinned `TOS_Distro.ISO` ran with the same machine, CPU, memory and
boot order, using an allocated guest buffer for the exact source bytes
and port `0xE9` for output. The startup and guest-built ISO test driver
also checks all four program outputs. The focused kernel ended its BSS
at `0x9300b`, below the relocated DVD loader limit of `0x96600`.

`make test-word-defaults` also checks the inferred class of pointer
arithmetic in JIT and AOT. In the order `rec+1`, `1+rec`,
`1+rec+1`, `2-rec`, `2+(1+rec)`, `2-(1+rec)`, `1+bp`,
and `2-bp` (where `bp` is a byte pointer), the pinned guest reports:

```text
WD pointer classes WDRecord WDRecord
WD chained classes I64i WDRecord
WD nested classes WDRecord WDRecord
WD byte classes U8 U8
```

[WordDefaultProbe.HC](../Linux/Fixtures/WordDefaultProbe.HC) also calls
`WDComputed` with all eight arguments omitted, then supplies alternate
arguments on two calls. The original DVD and both builds print
`WD computed FF AA 55 DONE` in JIT and AOT mode. The mask checks
integer and floating-point calculations, bit scans, string offsets
and conversion to an integer.

The GCC and Clang guests must match each line. The integer-word string
default check must also report `F`. The reference mode compiles the
same fixture with its project headers.

```sh
make -j4 test-word-defaults
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-word-defaults
build/Linux/TestBoot --word-defaults-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/word-defaults-reference
```

## Class reports

The original 594-byte [LastClass.HC by Terry A. Davis](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/LastClass.HC)
is stored unchanged at `Demo/LastClass.HC`, SHA-256
`d951d46ff7e302f8d31aaae20ad6ead4f7fdacd5bee2171de2700e1b6ec38b1c`.

`ClassReportProbe.HC` checks inherited and nested reports, static scalar
formatting, bound scalar entries, refresh and write-back, keyboard editing,
tree expansion, failed lookups, depth limits, and the `CCPU` ABI. Both
guests produced the same static report, including the field offsets and
signed hexadecimal values, followed by `Class report 7FF data 20`.

The pinned guest ran the exact source bytes with `ExePutS`, using the
same PC, qemu64 CPU, and 512 MiB configuration as the native focused ISO.
The original LastClass demo ran to completion after two actual keypresses
in both guests. The inferred names were `CTask`, `Student`, `School`, and
`I64i`. The native interactive driver executes `LastClassRun.HC`, which
loads the original file and checks the CPU and task report headings and
live data entries. It observes `LastClass reports 7` before returning to
the prompt. Report counts and pointer addresses are not expected to match
because native task reflection and runtime records are still partial.

## Document forms and database

The original demos by Terry A. Davis are copied without changes from the
pinned TempleOS checkout:

- [Demo/Dsk/DataBase.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/Dsk/DataBase.HC), SHA-256
  `1376f33b605dc2933eae1c75bfe5a358cc8048c50116a19677b4d5149203d2fa`.
- [Demo/DolDoc/Form.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Demo/DolDoc/Form.HC), SHA-256
  `8b070762a26b102c76781dc401bd5ded5fec1db9bf438c46db23822f59b7cf1f`.

The native driver sends at most eight scan codes at once and waits for
the guest keyboard FIFO to receive each batch. Once WinMax fills the
screen, the driver checks the terminal echo before submitting each
command. Form fields and mount responses use the same keyboard path.
On the stock DVD, `WaitDesktop` answers the startup questions when they
appear and waits for the terminal to regain focus after autocomplete
starts. It still uses timed keypresses for text. The format refusal test
also checks each command before pressing Enter.

The interactive regression mounts a temporary 2,048-block RedSea RAM drive
as `B:`, sets the home directory to `B:/`, and runs the original database
from the boot DVD. It enters two accounts, saves an edit to account 7,
cancels a second overwrite, reads account 7 through the demo, then opens
the resulting `DataBaseDemo.BIN` using `FOpen` and verifies its 51,200-byte
size and both records with `FBlkRead`. It checks `Ada / 13 Pine` and
`Bob / 45 Elm`, including backspace editing of the input fields. No host
disk is attached to the VM. The database persists in the guest RAM drive
for this session, not across a reboot.

The original form demo displays four numeric values, a list, a fixed-length
name, two allocated address strings, a date and a checkbox. The test
selects Adult, changes the name to Jane, enters `Unit 2` in the empty
address field, unchecks Check and saves. It compares the reported values
with the pinned guest, including the unchanged numeric defaults and the
first address. The list chooser and field content are tested with QEMU
keyboard events and text-layer captures; full editor chrome and mouse
behavior are not compared.

Run the native regression with QEMU 8.2.2, `pc`, `qemu64`, 512 MiB:

```sh
make -j4 BUILD=build/docform
make BUILD=build/docform build/docform/Linux/TestBoot
build/docform/Linux/TestBoot --database qemu-system-x86_64 \
  build/docform/unholyos.iso build/docform/database-native
```

For the reference replay, use the same driver with `--database-reference`
and the pinned `TOS_Distro.ISO`. It obtains the reference text-layer address
from the guest through the QEMU debug port. `make test` runs the native
regression after the normal boot suite.

The persistent variant runs the same original database from the DVD with
the generated writable FAT32 ATA fixture mounted as `C:`. It sets the
home directory to `C:/`, creates and edits both accounts, cancels the
overwrite, and checks both accounts in the original UI. A second VM boots
from the same disk with writes disabled and reads both saved accounts
again. The host traverses the actual directory and allocation chain and
compares all 51,200 record bytes, including the unused and cancelled
records, with the expected record layout. It also checks the mirrored
FATs, boot sector, unchanged source fixture, and byte-for-byte preservation
of the mutated image across the read-only reboot.

Both the native and pinned TempleOS guests passed the persistent replay
under QEMU 8.2.2 (`pc`, `qemu64`, 512 MiB). The source is the unchanged
`DataBase.HC` identified above. The file data agrees exactly; directory
timestamps and unused FAT directory fields need not match.

```sh
make -j4 BUILD=build/database-disk
make BUILD=build/database-disk build/database-disk/Linux/TestBoot \
  build/database-disk/fat32-writable.img
build/database-disk/Linux/TestBoot --database-persistent qemu-system-x86_64 \
  build/database-disk/unholyos.iso build/database-disk/fat32-writable.img
```

For the reference, substitute `--database-persistent-reference` and the
pinned `TOS_Distro.ISO`. An optional final directory retains the disk and
screen captures. `make test` runs both the native RAM-drive and persistent
ATA-drive regressions.

## Numeric and date prompts

`Demo/Prompt.HC` retains Terry A. Davis's original bytes. The prompt
driver enters an out-of-range integer, floating-point value and date,
then supplies valid values. It runs the original demo and checks its
integer, float, name default and date results.

`DateOffsetProbe.HC` checks the native calendar ABI, fractional-day
round trip, RTC offset, local midnight with positive and negative
offsets, month/year boundaries, relative dates, omitted year, and the
reference's numeric field narrowing. Both guests produced:

```text
date fraction EE4120D
date local 02/29/24 00:00:00 utc B47ECC0000000
date negative 02/29/24 00:00:00 utc B47ED40000000
Date offset 3FF
```

The final bit records the pinned December behavior: `EM(12/1/24)`
returns December 31, 2024, but `EM(12/1/23)` returns November 29, 2024.
The reference `LastDayOfMon` uses month zero when advancing the year.
The native implementation reproduces those observed results without
indexing outside the calendar arrays.

The focused build used `BUILD=build/date-offset`. The ISO contained
`StartOS.HC.Z`, compressed `Doc/Start.DD`, Home, and the exact
`DateOffsetProbe.HC` bytes. The reference executed the same bytes from
an allocated guest buffer using `ExePutS`, with output captured at
port `0xE9`. Both guests used QEMU 8.2.2, PC, `qemu64`, 512 MiB, and
DVD boot. The startup and guest-built ISO tests check the same four
lines and retain the existing prompt driver.

## DolDoc windows

`make -j4 test BUILD=build/doldoc-display` runs `DocFrame.HC` in
the startup guest and again from the guest-built ISO. Two HolyC tasks
open overlapping document windows. QEMU screenshots check the frame,
text palette, tab stop, underline, invert, glyph shift, and border
document. The probe checks depth before and during overlap and after
the upper window closes. Both guests reported depth tests of 0, 1,
and 0. With the same QEMU 9.2.0 PC, `qemu64`, and 512 MiB settings,
the three 144×96 window regions matched pinned TempleOS across
41,472 RGB pixels. The boot driver also checks the cleared region
against the UnholyOS background.

## DolDoc buttons

`make -j4 test BUILD=build/buttons-gcc` drives `DocButton.HC` with
PS/2 left-button transitions. It checks the single and double CP437
outlines while the button is released and pressed. The fixture observes
a Space key followed by `MSG_CMD` with value 73 for `BT-X`. The default
`BT` entry sends Escape. Both sequences also ran on pinned TempleOS.
The boot suite repeats the fixture after booting the guest-built ISO.

Terry A. Davis's original `Demo/DolDoc/TextDemo.HC` ran in a separate
test window with the DolDoc lexer enabled. On QEMU 9.2.0 with PC,
`qemu64`, and 512 MiB in both guests, all 136,832 compared RGB pixels
matched pinned TempleOS, including both button outlines. The capture
comparison covers the text window interior with the pointer area excluded.

### Sprite menus and numbered documents

`make -j4 test-doldoc-sprite-menu` runs Terry A. Davis's unmodified
`MenuSprite.HC` and `NumBible.HC` from the distribution DVD. The test compares
the sprite's 17×19 pixel crop, clicks the sprite and a text menu item, and
checks that cancel stops the PC speaker. It runs the numbering demo with
a private RedSea RAM drive as its home and reads back its 4,920,719-byte
document. The output matched the pinned TempleOS DVD byte for byte on
QEMU 8.2.2 with `pc`, `qemu64`, 512 MiB, and one vCPU. The test also
reopens the result through DolDoc and checks that saving preserves it.
Across two paired GCC runs pinned to the same host CPU, four `DocSave`
calls on that document took 3.13–3.60 seconds before the change and
1.26–1.28 seconds with the bulk text copies.

```sh
build/Linux/TestBoot --doldoc-sprite-menu-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doldoc-sprite-menu-reference
```

## DolDoc callbacks

`make -j4 test BUILD=build/callbacks-gcc` runs `DocCallback.HC` on
startup and from the guest-built ISO. It checks both mouse activation
keys, callback arguments and return values, live tag updates and heap
ownership, hold-aware clearing, and recovery after a callback throws.

Terry A. Davis's original `Demo/DolDoc/CallBack.HC` runs in a separate
test window with the DolDoc lexer enabled. Both live clock tags update,
and the demo's `UndoIt` clears the lower clock.

## HolyC exception statements

`make -j4 test BUILD=build/try-gcc` compiles and runs `TryProbe.HC`
from source and as a guest-built `.BIN.Z`. The probe checks normal and
early returns, accepting or declining an exception, throwing again in a
handler, top-level handlers, and restoration of the task's exception
queue and interrupt flag. The suite rejects a `try` without a `catch`.

Terry A. Davis's original `Demo/Exceptions.HC` is included unchanged.
The boot driver answers `n` and `y` to produce `Point2`. The inner handler
reports the tag, then the outer handler accepts it.

The unhandled test starts a separate HolyC task with no installed
handler. The task throws `'Uncaught'`, the host checks the raw exception
report and debugger prompt, and then sends `G`. The test reads a flag
written by the task after `throw` to verify that execution continued and
that the raw display and debugger settings returned to their prior
values.

```sh
make -j6 test-debugger
build/Linux/TestBoot --unhandled-exception qemu-system-x86_64 \
  build/unholyos.iso build/unhandled-native
build/Linux/TestBoot --unhandled-exception-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/unhandled-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

### Original debugger demos

`test-debugger-demos` runs Terry A. Davis's unmodified `Spy.HC` and
`DbgDemo.HC`. It selects a sleeping HolyC task in Spy, checks the
32-word stack window and the caller report, then exits to the prompt.
The driver transfers `DebugInputProbe.HC` over the VM's GDB socket and
checks the bytes before execution. `Debug input 3F DONE` covers raw line
input, editor cursor positions, help output height and stack cleanup.
In DbgDemo it uses Ctrl+Alt+C to break out of the loop and Ctrl+Alt+D
to stop inside it. It runs `Dr` and `Uf` in the debugger and uses
`G2` to resume. The Ctrl+Alt+D probe calls the original IRQ handler
when the interrupted instruction is in DbgDemo. Pressing the key
during idle time can send the reference debugger into the Window Manager.

In GCC run 52917207160, the terminal still saw a held modifier before
a command. The UnholyOS test now sends each debugger shortcut's three
presses and three releases in one QMP request. Before typing again it
checks that all six scan codes reached the keyboard FIFO, the handler
drained it and Shift, Ctrl and Alt are clear. The reference test keeps
the timed key presses.

The test also starts a worker to complete a simulated mouse installation
attempt and checks that the debugger yields to it, enters the prompt in
single-user mode, and displays the original fault message.

```sh
make -j4 test-debugger-demos
build/Linux/TestBoot --debugger-demos-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/debugger-demos-reference
```

The reference test boots the original compressed copies from the DVD.
Both expand to the same bytes as the pinned Git checkout. Both guests
use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## PC speaker and recorded sound events

`make -j4 test BUILD=build/pc-speaker` builds
`build/pc-speaker/unholyos.iso` and runs the HolyC sound probes.
`SoundProbe.HC` checks note conversion, the default `Beep` and busy
`Beep`, speaker shutoff, mute, and reset. Pinned TempleOS printed the
same four frequency bit patterns and five note numbers from the same
probe.

The QEMU 9.2.0 comparison used `qemu-system-x86_64 -machine
pc,pcspk-audiodev=spk -cpu qemu64 -m 512 -boot d -cdrom <iso>
-display none -audiodev wav,id=spk,path=<wave>`. The recordings
showed pitches of about 490.6 Hz and 327.4 Hz in both guests.
The captured tone durations differed. The UnholyOS test separately
checks the combined beep wait against PIT ticks and HPET elapsed time
when HPET is available.

The suite compiles `SoundRecord.HC` in the guest and saves
`SoundRecord.BIN.Z` under `BUILD`. Loading that module in both systems
produced the event sequence `0, 60, 60, 0` and the default path
`B:/Tmp/%X.GR` in audio-only mode.

`AUProbe.HC` (SHA-256
`b3e29b6624f09455e3e04a78f720df1b82138ce9ce63f6fdaa403ecf1c875606`)
checks the packed sound structures, zero and negative shifts, removal
of expired events, equal timestamps, default and explicit extensions,
and export of a queue recorded through `Snd` and `ScrnCast`. Both
guests on QEMU PC with qemu64 and 512 MiB returned `AU probe 7F`.
The expected timestamps include the one-ULP rounding of the original
decimal lexer. The host test reads the complete 45-byte deterministic
AU file and checks each nine-byte record against the pinned output.
Video capture and desktop playback remain pending.

## RedSea descriptor verification

The source layout and coding rules are recorded in [SourceLayout.md](SourceLayout.md).
The ISO writer uses the packed `CPalindromeU16`, `CPalindromeU32`,
`CISODirEntry`, and `CISOPriDesc` records from `Kernel/KernelA.HH`, along with
the `FillU16Palindrome`, `FillU32Palindrome`, and `CElTorito` definitions in
`Adam/Opt/Boot/DskISORedSea.HC`. The reference compiler places class members
consecutively in `PrsVarLst`, so the root record starts at byte 152. The
writer stores the root-cluster palindrome at that address. The 2,044-byte
descriptor occupies a zeroed 2,048-byte sector.

On 2026-11-25, the media check rejected an ISO from baseline
`76b6f73e7ae901b8939b8e69333a2a9f2eb32dc4` with
`The ISO descriptor root differs from TempleOS`. With the corrected writer,
the standard and startup-test ISOs each differed from the baseline at exactly
eight bytes, all within the primary and supplementary root records. The
kernel binary was byte-for-byte identical. This comparison checks the
format correction against the pinned source; it does not establish complete
ISO construction parity.

The build and boot checks used GCC 13.3.0, NASM 2.16.01, and QEMU 8.2.2:

```sh
make -s -j4 test BUILD=build/current
```

All nine existing VM cases passed: the standard PC image at 512, 3,072,
and 4,608 MiB; PC with HPET disabled; the secondary IDE slave; Q35; and the
startup-test image at all three RAM sizes. The Q35 test retains the documented
AHCI mount limitation. The source-program, runtime-module, archive, and
allocator checks also passed.

The standard ISO at `build/current/unholyos.iso` had SHA-256
`4e1f783bf668313dda9bd4dbde5efe28b047f635eec65874d40acdee83dcc427`.
The startup-test ISO had SHA-256
`84ff91fc5864cf89c4544e699164ab2dd1f644d80e9bf92a3b437435d76ed33c`.
A fresh interactive Windows QEMU 9.2.0 process used:

```sh
qemu-system-x86_64 -name UnholyOS-boot-layout -machine pc -cpu qemu64 -m 512 -boot d -cdrom build/current/unholyos.iso -display gtk -serial file:build/interactive-serial.log -monitor none -qmp tcp:127.0.0.1:4129,server=on,wait=off -no-reboot -no-shutdown
```

The 640×480 display showed `UnholyOS kernel entered in 64-bit mode`.
Serial output reported the mounted RedSea DVD, root cluster `0x5a`, kernel
cluster `0x5d`, and `UnholyOS: kernel entered in 64-bit mode`. QMP reported
the VM running. The screenshot and serial log were captured under `build/`.
This verifies the clean boot to the current kernel; the desktop is pending.

## Native FIFO operations

`Kernel/KDataTypes.HC` defines the byte and signed 64-bit FIFO operations.
Both records have a typed buffer pointer followed by `mask`, `in_ptr`,
and `out_ptr`, at offsets 0, 8, 16, and 24. The ring reserves one slot.
The native insert, remove, peek, flush and count operations preserve the
interrupt flag. Flush advances the read pointer to the write pointer.
Count uses the reference's conditional subtraction, including its
non-power-of-two mask behavior. Allocation retains UnholyOS's existing
failure checks and deletion accepts a null record; those cases differ
from the unchecked reference routines.

The new `Linux/Fixtures/FifoProbe.HC` checks both typed layouts,
empty operations (including null output pointers), capacity, byte and
signed I64 values, peek, wraparound, flush, interrupt state and the
size-six ring quirk. Both guests printed `FIFO probe 1FF`. A second
direct call returned the same value without changing the task's
data-heap usage.

The focused native image was built using GCC 13.3.0:

```sh
make -j4 build/unholyos-startup-test.iso build/Linux/TestBoot
build/Linux/Bootstrap/MakeISO build/Adam/Opt/Boot/BootDVD.BIN \
  build/0000Boot/0000Kernel.BIN.C build/fifo-focused.iso \
  --compress-at Doc/Start.DD.Z Doc/Start.DD --dir Home \
  --file Linux/Fixtures/FifoProbe.HC
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d \
  -cdrom build/fifo-focused.iso -display none \
  -serial file:build/fifo-focused.log -monitor none -no-reboot -no-shutdown
```

QEMU 8.2.2 booted the focused image and reported the FIFO result, heap
cleanup and entry into 64-bit mode. The 512,176-byte kernel's BSS ended
at `0x88DAB`, below the relocated DVD loader at `0x96600`.
The pinned distribution DVD ran with the same PC, qemu64 and 512 MiB
settings. Its kernel matches the 189,760-byte kernel file in the pinned
checkout at DVD byte offset 52,224. GDB copied the 3,704-byte fixture into
a zeroed guest buffer and read it back; the SHA-256 of both copies was
`28e776de0d4d84d99cb1f1c6dbf68cac8bcaaf6f12b7542588c492dadff75f1e`.
`ExePutS` ran that buffer, and a separate `KeyDevAdd` hook captured the
output through QEMU's debug console. The reference heap check emitted 1.

## Digital Logic

The distribution DVD includes Terry A. Davis's original `Apps/Logic/Run.HC`,
`Load.HC` and `Logic.HC`. The first two match the pinned Git blobs. The
distribution copy of `Logic.HC` has one additional byte, `0x05` at offset
17292, in its DolDoc binary records. The pinned Git copy loses the record
boundary there and reports missing gate images. The packaged file comes
from the stock DVD and has SHA-256
`57006674862cef221ea00c72fdcb7e32d0d57584974132466cd27f1dc98a507a`.

Run `make -j8 test-digital-logic` to boot `build/unholyos.iso` and launch
the original `Run.HC` from the terminal. The test enters lowercase `not`,
sets the table size to `0x10` and requests output 5 for input A = 0xA.
It checks the resulting circuit pixels against the stock DVD and reads the
output, pass counter and selected gate count after the application exits.
Both guests returned `Logic result 5 2 1` under QEMU 8.2.2 with one qemu64
CPU and 512 MiB. The reference command is
`build/Linux/TestBoot --digital-logic-reference qemu-system-x86_64
/path/to/TOS_Distro.ISO build/digital-logic-reference`.

## TimeClock and queue operations

The original `Apps/TimeClock/Load.HC`, `Install.HC`, and `TimeClk.HC`
are shipped at their original paths without edits. Their SHA-256 hashes
match the pinned source: respectively
`c075ba921d2fa92f2ebfe4171362d32e3629d73480140af5236d00b020510606`,
`93a6eaa93c12c52ce8bb378725092355c36c77770029acedfb6f1d05570ea5ec`, and
`ea0574db2d51cc57b3b5197cb0d3fdf3c4179a65bd142838b2381c5e6764e599`.

`QueueProbe.HC` returned `FF` in both guests and in the native guest's
compiled `.BIN.Z`. It checks the 16-byte queue layout, forward and reverse
insertion, removal, string copy and length, and `__DIR__` inside a nested
source file. The reference ran the exact probe through `ExePutS` with its
source name set to `::/Doc/QueueProbe.HC`.

`TimeClockProbe.HC` loads the original application through `Load.HC`,
using a fresh writable RedSea RAM drive as the home directory. It checks
the 33-byte entry layout, exact expanded record bytes and timestamps,
reloading the queue, and a complete 90-minute session's report. Both
guests returned `1F` and reported `Week Total:01:30:00` and
`Already Punched-Out`. The reference reports a missing-file diagnostic on
the first read of the absent data file; UnholyOS currently returns null
silently. The native setup also prints its directory creation message.
These initial setup traces are not identical.

`TimeClockInputProbe.HC` then exercises the original `PunchIn` and
`PunchOut`. Actual PS/2 keyboard input enters `start`, Enter, `work`,
Escape, followed by `done`, Escape. Both guests reload four records,
verify that the last two are an ordered punch-in/punch-out pair with
timestamps between the before/after readings, and recover the exact
multiline and single-line descriptions. Both report `TimeClock input 07`.
The full boot suite checks the deterministic report in the startup
cases and the rebooted guest-built ISO; the latter also drives the
interactive prompts. The clock times themselves are not fixed.

For focused verification, build with `make -j4 BUILD=build/time-clock all`.
Use `Linux/Bootstrap/MakeISO` with the built loader and kernel, `--dir Home`,
`--file Linux/Fixtures/FileWriteProbe.BIN`, both TimeClock fixtures, and
`--file-at` for each original TimeClock source. The focused image was
`build/time-clock/app-input-focused.iso`. Both guests ran under QEMU
8.2.2, PC, `qemu64`, 512 MiB. The native boot log, reference debugcon
trace, and before/after keyboard screenshots were captured in
`build/time-clock/`. Persistent hard-disk writes and the complete
reference file-error diagnostics remain pending.

## Budget

`make test-budget` starts Terry A. Davis's original `Run.HC.Z`
from the standard DVD with a fresh RedSea RAM home. The driver waits for
`BlkDevAdd` to return success before typing the address query. It checks
the echoed command before pressing Enter. QEMU enters a
dated transfer from BANK to CASH through the original forms. The driver
looks for the blinking edit cursor on the date, amount, credit, debit
and description rows before typing into each field. It checks the date
and amount on screen before leaving those fields. An earlier run sent
BANK while the cursor was still on the amount row.

The test uses Ctrl+Left, Ctrl+Right and Tab in the amount form, saves with
Escape, and reopens the ledger. GCC, Clang, and pinned TempleOS
produced the same 48-byte record from `Bgt.DATA.Z` and showed the
saved description after reopening.

```sh
make -j8 test-budget
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-budget
build/Linux/TestBoot --budget-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/budget-reference
```

The replay uses QEMU 8.2.2, a PC machine, one `qemu64` CPU,
512 MiB, and CD boot. The output includes the decompressed ledger
record and screenshots of the form and reopened ledger.

## Psalmody

`make test-psalmody` installs Terry A. Davis's original Psalmody from the
distribution DVD into a RedSea RAM home directory. The test drags a note
from the palette onto the staff, saves with Ctrl+A, then reads the
decompressed `~/Psalmody/Tmp.HC.Z`. The test checks the full 228-byte
HolyC payload, including `Play("4stG");` and the final DolDoc cursor
byte. The saved score has SHA-256
`37cb1b3af6b67292a120e43f330ec7c3c081001da754e02e74a8e43bcc294492`.

```sh
make -j8 test-psalmody
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-psalmody
build/Linux/TestBoot --psalmody-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/psalmody-reference
```

The native and TempleOS 5.03 runs use QEMU 8.2.2 with `pc`, one
`qemu64` CPU, 512 MiB, and CD boot. The harness captures the empty and
edited staff and writes the decompressed score to `psalmody-song.hc`.
After the edit, VGA rows 104 through 223 match the stock controls and
help text pixel for pixel.

The replay then starts a fresh editor session and opens the saved song
with Ctrl+O. Space previews it in a separate jukebox task, and Shift+Esc
loads it into the editor. The test checks the loaded tempo and staccato,
uses Set Word to add `test note`, and plays the reopened note in the
editor. `psalmody-notes.bin` records G4 (TempleOS note 58) and the
following silence. `psalmody-lyric.hc` is the resaved 244-byte HolyC
score, with the reference shift-space byte in the lyric. Its SHA-256 is
`67760b32fce40d9cd85b76cda28ee3f0067455cb628d67b9a3c1df67f323a695`.

## Music notation and playback

`MusicProbe.HC` (SHA-256
`d75c1504452d0b9a7f825e111e338f800f9f81a81a77af61867f341eefadeb24`)
checks the packed music state, note-number conversions, meter and note
length modifiers, lyrics, rests, ties, mute, and beat progression.
Both guests returned `Music probe 7F`. The 117-byte AU file contains
13 events; the native regression checks each note and nondecreasing
timestamps. Both guests reported the fractional jiffy correction as
`0x401800000000000A`. The reference probe was executed from a guest
buffer whose bytes were checked against the fixture, using a RAM disk
for the AU file and the debug port to retrieve the output and file.

Terry A. Davis's `Demo/Snd/OhGreat.HC` is copied byte for byte from the
pinned Git blob `19771968474ab35d0d91c2e64872631bdebf7388` (SHA-256
`b6b703f97d48ceffe8d4e3e235472bc173cf8b1468ad6e4d7a6ac71d3e88ed56`).
The reference distribution's expanded `OhGreat.HC.Z` is 1,086 bytes
(SHA-256 `b73ecbac7b7d25588ddb7cda10816b58da029cd73abc9e1a9d198471aa19bd77`);
it differs from the pinned LF source only at 62 lyric spaces, encoded as
`0x1F` in the distribution and `0x20` in Git. Both versions produce the
same recorded notes.
The QEMU driver starts it through the terminal, sends a real key during
the song, waits for the complete verse and the next terminal prompt,
and walks the recorded sound queue. Both guests produced the same
171-byte note sequence (SHA-256
`96735c04fad3b8acd8dfabca345278e856974e3dc295688348d79c9ba5bb5080`).
The test checks monotonic event times, a silent speaker on exit, and a
subsequent terminal command. The comparison used QEMU 8.2.2, `pc`,
`qemu64`, one CPU, 512 MiB and CD boot. The driver starts QEMU with
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso> -display none
-monitor none -serial file:<log> -qmp stdio -no-reboot`; the reference
run also captures the debug port. The tested reference ISO was
`TOS_Distro.ISO` (SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`).

The full native suite passed. Repeat it with
`make -j4 BUILD=build/music-play test`. To repeat just the song comparison,
use the following commands and
substitute the path to the pinned distribution ISO:

```sh
make -j4 BUILD=build/music-play all build/music-play/Linux/TestBoot
build/music-play/Linux/TestBoot --music qemu-system-x86_64 \
  build/music-play/unholyos.iso build/music-play/song-native
build/music-play/Linux/TestBoot --music-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/music-play/song-reference
```

The capture directories retain the text layer, screenshots and
`music-notes.bin`. Compare the latter directly between guests.
The separate probe captures are `music-native-final.log` and
`music-reference-final.log` in `build/music-play/`.

`MusicPrecision.HC` checks 29 note-length modifier sequences, initial
and reset settings, and the `0.25`, `2.5`, and `0.9` literal bits. Its
SHA-256 is
`ef763c725ad9c64b6a6df6d92ac577f2cc4449760a11a61f421a6184f6206f10`.
The pinned runtime assigns `0x3FD0000000000001` for the sixteenth-note
length; that value and its six tested dotted or triplet variants differ
from calculations starting with C++'s exact `0.25`. All 32 data rows
match when executing the corrected native source and its guest-compiled
TOSB module. The startup and guest-built ISO checks enforce the complete
trace. The reference replay checks the uploaded source and terminating
NUL before execution and verifies every expected line.

```sh
make -j6 build/music-precision-test.iso build/Linux/TestBoot
build/Linux/TestBoot --music-precision qemu-system-x86_64 \
  build/music-precision-test.iso build/music-precision-native
build/Linux/TestBoot --music-precision-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/music-precision-reference
```

Playback uses the actual PIT speaker and task sleep. It is tested on
one CPU. Exact wall-clock durations, SMP music semaphores, and the
remaining sound and media APIs still need verification.

## Music waveform math

`WaveformProbe.HC` calls all six functions through typed HolyC
function pointers, then calls `Saw` directly. It compares binary64
results at fractional periods and waveform boundaries, including
negative periods, signed zero, subnormals, very large exponents,
infinities, and quiet NaNs. The probe covers 517 calls.

In QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB, the pinned
TempleOS guest and builds made with GCC 13.3.0 and Clang 20.1.2
produced the same 48 digests and direct-call result. Both UnholyOS
runs executed the source and then compiled, loaded, and ran the
same source as a TOSB module. NASM 2.16.01 assembled both images.
The reference run uploaded the fixture, verified the bytes in guest
memory, and ran it from the terminal.

```sh
make -j6 BUILD=build/gcc test-waveform
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-waveform
build/gcc/Linux/TestBoot --waveform-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/waveform-reference
```

The native test images are `build/gcc/waveform-test.iso` and
`build/clang/waveform-test.iso`. For the exact arithmetic boundaries,
see [Source layout](SourceLayout.md#music-waveform-functions).

## DolDoc songs

`DocSongProbe.HC` exercises the `$SO` command from the guest terminal.
An off-screen recalculation marks the document as containing a song.
Focusing a score starts a `Song` task and sends the first note to the
speaker. Updating the score keeps the task and changes the note.
Moving focus to a blank window stops playback. Returning focus starts a
new task for the existing score. Clearing the document stops playback
and resets both song flags.

The same HolyC fixture reports `Doc songs FF` on the pinned TempleOS
guest and on UnholyOS with GCC 13.3.0 or Clang 20.1.2 and NASM 2.16.01.
The runner checks the packaged fixture on UnholyOS and reads back the
uploaded fixture on TempleOS before executing it. All runs use QEMU
8.2.2 with PC, `qemu64`, one vCPU, 512 MiB, and CD boot. The probe
reads the speaker note from `scrncast.ona`.

```sh
make -j6 BUILD=build/gcc test-doc-song
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-doc-song
build/gcc/Linux/TestBoot --doc-song-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doc-song-reference
```

The native images are `build/gcc/doc-song-test.iso` and
`build/clang/doc-song-test.iso`. The runner launches
`qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`
with a QMP monitor, a serial log, and VGA capture. The reference runner
also uses GDB to upload the fixture.

## Speaker sound effects

`SoundEffectsProbe.HC` checks that `Noise` and `Sweep` start
named child tasks for positive durations, hold a count of active
effects, and turn the speaker off when the tasks finish. It exercises
both a kill after the effect starts and a natural timeout. The
probe observes the note in the speaker driver and the task's frame.

GCC 13.3.0, Clang 20.1.2, and pinned TempleOS reported
`Sound effects 3F` in QEMU 8.2.2 with PC, `qemu64`, one vCPU,
and 512 MiB. The UnholyOS tests also run the fixture as a
guest-compiled TOSB module. NASM 2.16.01 assembled both images.

```sh
make -j6 BUILD=build/gcc test-sound-effects
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-sound-effects
build/gcc/Linux/TestBoot --sound-effects-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/sound-effects-reference
```

The probe covers a single CPU and observes the programmed notes.
Audio output and timing over a range of VM and host configurations
remain unverified.

## Wallpaper progress bars

The boot and startup-test ISOs include Terry A. Davis's original
`Demo/Progress.HC`. Its pinned source has SHA-256
`416986ef1bb29e81b5da753ab5fc27b42f01404c10d7eb092fdef02dd93e142e`.
The test verifies that the first named progress fields address the
`CProgress` record, presses a key for each of the four display phases,
and samples the rendered VGA bar. It checks that the counter and its
maximum clear after each phase. The final assembly loop must update
the same counter and return it to zero.

```sh
make -j4 test-progress
build/Linux/TestBoot --progress-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/progress-reference
```

## Screen capture

`Demo/Graphics/ScrnCapture.HC` is the original Terry A. Davis source from
the pinned TempleOS tree. Its SHA-256 is
`3c2ecf75bdbbbaa151f6928814ba0e30bfa502e37903d3ae2a8a5f31a0350eab`.
The demo is included in the boot and startup-test ISOs.

`CaptureProbe.HC` draws a 32-by-8 pattern containing all 16 indexed
colors. It checks dimensions and ownership of the captured bitmap, the
original pattern, each doubled pixel at 2x zoom, the unzoomed capture
while zoomed, a GR file with a changed VGA palette, and clipped playback
into a 32-by-8 device context. It stores the playback return in an `I64`
and requires exactly TRUE for an existing image and FALSE for a missing
file. Both guests returned `capture probe 7F`.
The fixture is also checked by the native startup and guest-built ISO
tests. Screen content outside the deterministic pattern differs between
the guests; the full screenshot is not claimed to be byte-identical.

The playback adapter widens the C++ Boolean return before returning to
HolyC. Without that step, the native GCC build returned
`capture probe 5F`: the low byte held TRUE, but the upper return bits
retained the heap lock address from image cleanup. The reference fixture
returned `7F`.
The reference interactive test uploads and verifies the fixture bytes
before running it through `ExePutS`.

The original demo was also driven from the guest terminal in both
systems. A fresh RedSea RAM drive serves as `Home`. The test places a
16-by-8 red rectangle on the screen, presses Space at each of the three
prompts, checks that the image is replayed into the graphics overlay and
that the rectangle survived, and verifies that the overlay is entirely
transparent on exit. Reading `B:/DemoScrnShot.GR.Z` returns a 640-by-480
image with the expected red pixel. Both interactive runs passed.

From the repository root, the interactive tests can be run with:

```sh
build/capture-check/Linux/TestBoot --screen-capture qemu-system-x86_64 \
  build/capture-check/unholyos.iso build/capture-check/demo-native
build/capture-check/Linux/TestBoot --screen-capture-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/capture-check/demo-reference
```

The focused native image was built with
`make -j4 BUILD=build/capture-check all` and `Linux/Bootstrap/MakeISO`, adding
`Linux/Fixtures/CaptureProbe.HC`, `Linux/Fixtures/FileWriteProbe.BIN`,
the startup document and a `Home` directory. The reference ran the same
fixture via `ExePutS` after creating a RAM drive. Both ran under QEMU
8.2.2, PC, `qemu64`, 512 MiB. Logs are in `build/capture-check/`.

### Video recording

`ScreenCastVideoProbe.HC` supplies two deterministic frames through the
window manager's final draw hook. It checks that `ScrnCast` records one
full frame, skips unchanged frames, and saves the changed rectangle. It
also checks that stopping clears `scrncast.dc` and that audio-only
mode writes no video. `GR2MV` combines the frames and removes the input
files when requested. A larger fixture fills the first movie file with
26 frames. The next file starts with a reconstructed 640-by-480 frame
that includes the incoming delta.

[ScreenCastCalls.HC](../Linux/Fixtures/ScreenCastCalls.HC) checks 75
heap events against Terry A. Davis's `Adam/Gr/ScrnCast.HC` and
`Adam/Gr/GrDC.HC`. It follows the callers of `MAlloc` and `Free` through
the file and image helpers, checks the requested sizes and distinguishes
`Free(NULL)` from a release of live storage. Directory scans can take
more allocations on a populated disk. The fixture checks the capture
and compression calls that both disk layouts share. A 16-by-4 bitmap
produced a 60-byte GR record and a 60-byte movie. On VMware Workstation
17.6.4 with one CPU and 1,024 MiB, both V5.03 and the native build
printed `SC callers F 75 0 DONE`.

`ScreenCastClockProbe.HC` delays the final draw hook and checks that the
first saved frame is dated at or after that draw. It also times 300
comparisons of identical 640-by-480 frames and 100 comparisons of frames
that differ at two distant pixels. The probe checks the resulting
rectangle and the pinned behavior for a difference in row padding.
The reported timings are in microseconds.

`ScreenCastDiffProbe.HC` checks 729 comparisons across nine packed
bitmap widths. It checks the bounds and pixels for every column as a
single changed pixel and as one of two changes on opposite rows. It
also checks that each restored pair has no difference.

Both guests replace a file at the recording path with a directory.
They write the full frame there, then the two-by-two change. A failed
movie export to the read-only DVD leaves both GR files in place. With
`+d`, the guest deletes the disposable input even when the last write
fails.

After Adam starts its server, `SCVDenied` makes the RAM disk read-only
for the first frame and restores writes before changing two pixels.
The only file saved is a two-by-two rectangle at (41, 31).

[WinCastFrames.HC](../Linux/Fixtures/WinCastFrames.HC) follows the
capture and sound allocations on both VMware guests. It checks the
lifetime of the saved bitmap and compares byte ranges in both directions
across word, block and page boundaries.

The QEMU runs use a private 64 MiB RedSea RAM disk in QEMU 8.2.2
with `pc`, `qemu64`, 512 MiB, and
one CPU. The driver saves the movie bytes and zeros the two
wall-clock timestamps for comparison. The split keyframe has a fixed
timestamp and is saved unchanged.

GCC and Clang matched the pinned TempleOS run byte for byte over the
1,026-byte normalized movie and the 307,249-byte split keyframe. Their
respective SHA-256 values are
`b8ecf4ad668dade43ddaa570c60329e170aba46fa26f654cb120822e37fb5e00` and
`22219c55912f01aad6a1dbdef64292889e4e80b4b9db8e88ca3b56c91412aa5f`.

```sh
make -j4 test-screencast-video
build/Linux/TestBoot --screencast-video qemu-system-x86_64 \
  build/screencast-video-test.iso build/video-native
build/Linux/TestBoot --screencast-video-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/video-reference
cmp build/video-native/screencast-normalized.mv build/video-reference/screencast-normalized.mv
cmp build/video-native/screencast-keyframe.mv build/video-reference/screencast-keyframe.mv
```

## Kernel math helpers

`MathHelpersProbe.HC` compares the native helpers with
`Kernel/KMathB.HC` from the pinned TempleOS checkout. Its SHA-256 is
`b6e6d2c0a6a9e23438beb99448123339accc2f0e31fb7e474c0a3b5d43fac41a`.
The reference driver verifies the complete uploaded source and trailing
NUL before executing it. The native guest runs the same source, compiles
it with `Cmp`, and executes the resulting `MathHelpersProbe.BIN.Z`.

All 25 trace lines matched across the reference and native source and
module runs. The reference fingerprints are:

| Inputs | Helper calls | Fingerprint |
| --- | ---: | --- |
| Signed values -47 through 47 and both integer limits, with eight positive and negative divisors | 2,376 | `903D605CF130C49A` |
| Six unsigned values and five divisors, including the high bit and maximum value | 60 | `65978B3FBB23DE21` |
| Twelve binary64 inputs, including signed zero, subnormals, infinities, and quiet and signaling NaNs | 2,016 | `023263F76EC7DF9A` |

Additional trace lines check reversed clamp limits, selected NaN payloads,
decimal-power bounds, and indirect calls to floating and integer helpers.
The comparison preserves the reference's `CeilI64(-1,10)==-10` result
and unordered floating-point branches. For example, `Max(NaN,1.0)`
returns its first operand and `Clamp(NaN,-2.0,3.0)` returns 3.0.

Build and run the focused image from the repository root:

```sh
make -j6 build/math-test.iso build/Linux/TestBoot
build/Linux/TestBoot --math-helpers qemu-system-x86_64 \
  build/math-test.iso build/math-native
build/Linux/TestBoot --math-helpers-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/math-reference
```

Both guests use QEMU 8.2.2 with `-machine pc -cpu qemu64 -m 512
-boot d -cdrom <image.iso> -display none -monitor none -serial
file:<serial.log> -qmp stdio -no-reboot`. The reference also uses
`-debugcon file:<debugcon.bin> -gdb tcp:127.0.0.1:45362` to transfer
the fixture. Each guest starts from a clean VM. The native startup and
guest-built ISO regressions check the same source and module output.
This evidence covers the listed values and default x87 environment;
zero-divisor faults, signed division overflow, and unmasked floating-point
exceptions are not part of the comparison.

## Kernel memory dumps

`MemoryDumpProbe.HC` checks both rows of an 18-byte dump, the absolute
address printed by `Dm`, and the pointer address and symbol printed by
`Da`. The keyboard-driven test also reads the rendered character column
and verifies the control-byte substitution and the single dollar glyph.
GCC, Clang, and pinned TempleOS report `Memory dump probe F` in QEMU
8.2.2 with `pc`, `qemu64`, one CPU and 512 MiB.

```sh
make -j4 test-memory-dump
build/Linux/TestBoot --memory-dump-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/memory-dump-reference
```

## String scanning and transformations

Five separate HolyC fixtures exercise the translated routines in
`Kernel/StrA.UCPP`, `StrB.UCPP`, and `StrScan.UCPP`, the original comparison
entry in `StrA.asm`, and `DocDataScan` in `Adam/DolDoc/DocForm.UCPP`.
The native guest executes each source, compiles it with `Cmp`, and loads
the resulting TOSB module. All ten native traces match the corresponding
fresh TempleOS trace byte for byte, including the month-zero date cases
in the extended date scanner fixture.

| Fixture | Compared output | Covered behavior |
| --- | --- | --- |
| `StrScanProbe.HC` | 14 lines, `StrScan probe 3FFFF` | Integer, float, date, string, character, list and define conversions, widths, precision, null and unaligned string destinations, overlapping buffers, narrow stores, 16 caught errors and indirect calls |
| `DocScanProbe.HC` | 1 line; `DocScan probe 3FFF` | Adjacent-byte preservation, list and define fields, floating fields, string pointers, reallocation and `MSize`, terminator restoration, exception propagation, and lists and checkboxes with null tags |
| `StringUtilitiesProbe.HC` | 5 lines; `String utilities 7FFF` | All 2,048 flag combinations on two `StrUtil` inputs and one `MStrUtil` input; 400 space/tab cases; 40 growing tab expansions; 120 indentation cases; marker removal, null and high-byte markers, overlapping buffers, label boundaries, indirect calls, and heap accounting |
| `FloatScanProbe.HC` | 44 data lines and `FS DONE` | Binary64 results and end-pointer offsets for whitespace, signs, decimal fractions, infinity lookahead, signed zero, overflowing integers and exponents, and x87 rounding |
| `DateScanProbe.HC` | 7 lines; `Date scan 7F` | Leap-year boundaries, whitespace and case normalization, suffix arithmetic, positive and negative local-time offsets, a clock-bracketed relative-date expression, and direct and parsed month-zero dates |

Fixture SHA-256 values are:

| Fixture | Bytes | SHA-256 |
| --- | ---: | --- |
| `StrScanProbe.HC` | 4,447 | `c6812ec950717996dc340a378e3c8ea4a56b1f311e13bc4b1948bc218496583c` |
| `DocScanProbe.HC` | 3,153 | `4f403181c729562466686ac95d5a725e70b48ceb5889737c995169bf34d0f961` |
| `StringUtilitiesProbe.HC` | 3,492 | `ae112f4d36a98faba88f448e2a34b1a679d3df239b92878b3060b061bd36bfa0` |
| `FloatScanProbe.HC` | 1,762 | `0f8baca7578760e49afe0e04e17c5c70e5d6f1bb98f4c586257030fdcb808458` |
| `DateScanProbe.HC` | 2,794 | `34fe0cbe90b98c38ff0479891c7e8ea7ecd6ab61eb3d953d1c51dc4e2b474338` |

The five complete reference traces, including their final newline, have
these SHA-256 values:

| Trace | Bytes | SHA-256 |
| --- | ---: | --- |
| String scanner | 466 | `d43947b011d53ed71e4b772567edac217f8533a1f15e4cd00935dd297c2443a3` |
| Document scanner | 19 | `9b7a0c9eb5cf80c0e330572a2cfbde72dceb2aa18756da611769848961e99352` |
| String utilities | 182 | `a9b05f449eea96a7de4b5279f6441a51bb80bbeeb83ccd96f0ee72a028a7c2fa` |
| Floating scanner | 1,204 | `d3ca3067b33c56ab8f5a2678852aa0c710fb0633435a5ee5c5500163dcd47048` |
| Date scanner | 392 | `60193093855dd6233205558b806c5f48e57b67eff7f00a3f9c2ed06bc9b951bc` |

`Linux/TestStrings.hpp` contains the full expected traces. Native
exception diagnostics include task-dependent caller addresses. The
driver validates their exact tag, count, order, and address format before
removing those diagnostic lines from the comparison; the original serial
log is retained. The undefined-define error text remains in the compared
output. The reference driver checks the source and its terminating NUL
after upload, captures the text cells and screenshot, and requires a
return to the empty terminal prompt. Only blank lines and the reference
elapsed-time line may appear after a fixture's final marker.

The floating comparison exposed 15 differing cases in the previous
native converter: six infinity-lookahead/end-pointer cases, five
overflowing-exponent cases, and four cases requiring the signed integer
to remain exact in x87 until after decimal scaling. For example,
`9007199254740993e-1` produces `0x430999999999999B`; rounding the integer
to binary64 before multiplication instead produces
`0x430999999999999A`. The revised converter matches all 44 cases.

Rebuild and compare the focused image from the repository root:

```sh
make -j6 build/strings-test.iso build/Linux/TestBoot
build/Linux/TestBoot --strings qemu-system-x86_64 \
  build/strings-test.iso build/strings-native
build/Linux/TestBoot --strings-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/strings-reference
```

Both guests use QEMU 8.2.2, `pc`, `qemu64`, one CPU, 512 MiB, and a clean
CD boot. The QEMU arguments are `-machine pc -cpu qemu64 -m 512 -boot d
-cdrom <image.iso> -display none -monitor none -serial file:<serial.log>
-qmp stdio -no-reboot`. The reference also uses
`-debugcon file:<debugcon.bin> -gdb tcp:127.0.0.1:45362` for the fixture
transfer. Its `TOS_Distro.ISO` SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
The source comparison uses the separate, clean checkout at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`.

The startup and guest-built ISO tests enforce the same source and module
traces. The fixture comparison covers the listed inputs under the
default x87 environment. Allocation exhaustion, invalid pointers,
malformed widths, nonfinite indentation factors, altered x87 exception
masks, and complete editor behavior remain outside this evidence.

## String comparison entries

`StringCompareProbe.HC` adds a sixth fixture to the focused strings
image and the startup and guest-built ISO checks. Its 1,894 source bytes
have SHA-256
`56f178a2ab9593f2417ecd5abb8632d7a66c7bc05bd7a75fbcf6d4652d06988a`.
The reference upload, including the terminating NUL, has SHA-256
`8da433b7530380f778ee15ee12cebfd0c856c16060ef5b1b6c708ad3afeb57ff`.
The complete 24-line, 489-byte reference trace has SHA-256
`118f7dc8bcf3dc896cc9fcd6528055d643a94486d03a683f915346e677bbe08e`.

The fixture checks 19 direct and function-pointer cases for `StrICmp`,
`StrNCmp`, and `StrNICmp`: empty strings, ASCII case boundaries,
prefixes, NUL termination, negative and minimum counts, overlapping
strings, and high bytes. It also checks zero-count null pointers and
the public `StrOcc` declaration. All 65,536 pairs of byte values feed
a fingerprint for each comparison routine. Every possible `AL` value
passes through the raw `TO_UPPER` entry with a fixed high-`RAX` sentinel.

| Operation | Reference fingerprint |
| --- | --- |
| `StrICmp` byte pairs | `562AF89B93749399` |
| `StrNCmp` byte pairs | `E94E7B76B0C5E825` |
| `StrNICmp` byte pairs | `562AF89B93749399` |
| Raw `TO_UPPER`, including preserved high bits | `ED25B86AE3E78265` |

Native source and guest-compiled module output match all 24 reference
lines. The previous five traces remain unchanged after replacing the
float and date scanners' manual prefix checks with `StrNCmp`. Together,
the six fixtures compare 95 lines in each execution mode. The reference
uses the same source verification, terminal capture, ISO, and QEMU
configuration described above.

`Linux/TestStrCompare.cpp` separately checks the C++ adapters by linking
the actual NASM `StrA` object into a host C++20 test. Its 589,932 calls
check stack restoration, the registers each entry must preserve and the
raw `_STRIMATCH` change to `BL`. All byte pairs run through the first
and subsequent positions of the case-insensitive search. The test also
checks the full `RAX` result for all 256 uppercase inputs, edge cases
and the four reference fingerprints. The unrelated output
entries have explicit test-only link stubs. `make test` builds and runs
this check with the selected host compiler.

`FunctionPtrProbe` uses the shared source/module executor with its
existing paths and compile command. Removing that duplicate test code
keeps the image within the unchanged reference loader boundary at
`0x96600`. At comparison commit `6fa73f3`, Clang 20.1.2 links
`__bss_end` at `0x9652B`, leaving 213 bytes; GCC 13.3.0 links it at
`0x8F36B`, leaving 29,333 bytes. The
separate compiler and Adam load path remains incomplete, as recorded
in [Source layout](SourceLayout.md#remaining-structural-work).

```sh
make -j4 build/strings-test.iso build/Linux/TestBoot build/Linux/TestStrCompare
build/Linux/TestStrCompare
build/Linux/TestBoot --strings qemu-system-x86_64 \
  build/strings-test.iso build/string-compare-native
build/Linux/TestBoot --strings-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/string-compare-reference
```

The guest probes cover valid terminated strings and the reference's
zero-count null-pointer case. They do not establish fault behavior for
other invalid pointers or strings extending beyond accessible memory.

## Opcode dictionary on disk

Every Makefile ISO target now includes Terry A. Davis's unchanged
`Compiler/OpCodes.DD` at that path. The 26,808-byte source matches the
pinned reference with SHA-256
`b814c439af73b080e7584dd32734241724d95f072b6ca7c805759fbd870f635d`.
`AsmHashLoad` reads `::/Compiler/OpCodes.DD` through the native file
reader and frees the input after parsing. The former `INCBIN` object
and `CompilerOpCodes` symbol are removed.

`VerifyMedia` checks the canonical directory and filename, raw
contiguous attributes, logical size, bounded file extent, and exact
bytes against the checked-in dictionary. Existing recursive-copy
checks also cover the compiler directory in the guest-produced ISO.

The startup image runs a separate test in `Linux/BootProbe.cpp` before
the first HolyC program. A temporary, unregistered RedSea RAM drive
provides an empty filesystem and a different caller drive and `/Home`
directory. The test first redirects the boot path there: loading must
fail without publishing representative entries or increasing Adam's
heap usage. Restoring the real boot volume must permit a successful
retry while leaving the caller's drive and directory intact. Redirecting
the boot path to the empty drive again must reuse the same cached
entries without allocating. The probe restores all task and boot-drive
fields before releasing its temporary disk. The host requires all
three result bits in `opcode resource checks 0x0000000000000007`.

At opcode-resource commit `02736c1`, the loader guard required
`__bss_end <= 0x96600`. Local builds including the startup
checks have these limits:

| Compiler | `__bss_end` | Bytes below the loader | Bytes recovered from `6fa73f3` |
| --- | --- | ---: | ---: |
| GCC 13.3.0 | `0x889CB` | 56,373 | 27,040 |
| Clang 20.1.2 | `0x8FBBB` | 27,205 | 26,992 |

The GCC build and startup driver commands are:

```sh
make -j4 build/unholyos.iso build/unholyos-startup-test.iso \
  build/strings-test.iso build/Linux/TestBoot build/Linux/TestStrCompare
build/Linux/TestBoot qemu-system-x86_64 build/unholyos.iso \
  build/0000Boot/0000Kernel.BIN.C build/unholyos-startup-test.iso
```

`KMain` now requires the dictionary before starting interactive tasks.
The Q35 case has no supported guest IDE boot drive, so its expected
outcome is `Could not load compiler opcode dictionary`, followed by
the existing idle path without a normal startup-completion marker or
terminal tasks. The test retains the CPU, FPU, stack, hash, heap,
interrupt, clock, and device checks with the appropriate state before
terminal startup. Normal PC boots still require both terminal tasks
and every existing success check.

Both local compiler builds passed the focused Q35 check under QEMU
8.2.2 with `-machine q35 -cpu qemu64 -m 512 -boot d -cdrom <iso>`.
Each clean VM reported the unavailable dictionary and stopped before
terminal creation. The focused command is:

```sh
build/Linux/TestBoot --q35-no-compiler qemu-system-x86_64 \
  build/unholyos.iso build/0000Boot/0000Kernel.BIN.C
```

The compiler remains in the image produced by the host linker. Using
an explicit path on the boot volume is the documented adaptation until
`KMain` loads the separate compiler from `/Compiler`. These checks do
not reproduce the reference's startup failure after a missing
dictionary or establish separate compiler-module loading.

## Host-built C++ and assembly modules

`make -j4 test-host-modules` builds the C++20 `MakeBIN` producer, a
freestanding C++/NASM fixture, and `build/host-modules-test.iso`. It checks
conversion and rejected inputs, verifies the exact module bytes on the
ISO, and boots a clean guest that loads the module twice. `make test`
includes this target. [Host modules](HostModules.md) describes the native
file format, explicit ABI bindings, and supported ELF relocations.

Local GCC 13.3.0 and Clang 20.1.2 builds both passed the focused target.
Each producer passed deterministic conversion and 30 rejection cases
that preserve an existing output file. The builds used NASM 2.16.01
and GNU ld 2.42. Both resulting binaries also passed in fresh TempleOS
VMs, with the same 121-byte normalized output in all four runs:

```text
HM results 00000000000001FF 00000000000001FF
HM local 000000000000003F 000000000000003F
HM pair 000000000000001F
HM DONE
```

The `1FF` results cover initialized and zeroed storage, internal and
external pointers, GOT references, direct and indirect HolyC calls,
and data and stack alignment. Each `3F` checks bounded module exports
and local pointers, the expected imported bitmap, alignment, and the
module header/hash record. `1F` checks nonoverlapping allocations,
distinct local addresses, equal relative offsets, a shared external
address, and unchanged first-load results after the second load.

| Local fixture compiler | BIN bytes | SHA-256 |
| --- | ---: | --- |
| GCC 13.3.0 | 1,168 | `b1b97ad91cc01e4544223e07c3543c6fa34c6517e75206dee46bd85cfed40e31` |
| Clang 20.1.2 | 1,152 | `231c9d55f3def9fa2a5497810ca09728ab548276d73a2c6178abb72aa47ca8b7` |

All four VMs used QEMU 8.2.2, `-machine pc -cpu qemu64 -m 512 -boot d`,
a clean CD boot, one CPU, `-display none -monitor none -qmp stdio`, a
serial capture, and `-no-reboot`. The reference added a debug console
capture and `-gdb tcp:127.0.0.1:45362` for byte-verified transfers.
The reference distribution ISO has SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

The native test calls the existing C++ `Load` through a gated boot probe.
It reads the opaque loader result's header through the module hash record.
The reference uses its public HolyC `Load`, which returns `CBinFile *`.
`HostModuleLoadProbe.HC` performs the equivalent two-load checks there.
That wrapper is 2,839 bytes with SHA-256
`819d157e52f018ac0ff10b1237a4d7205435ed606d74036e5c6326a40356641a`.
The reference harness verifies the uploaded module in memory, writes
only those bytes to the fresh guest's RAM drive, reads the file back,
and compares every byte before loading it.

The focused commands are:

```sh
make -j4 test-host-modules
make -j4 BUILD=build/clang CXX=clang++ HOSTCXX=clang++ test-host-modules
build/Linux/TestBoot --host-module-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO build/Linux/Fixtures/HostModuleProbe.BIN \
  build/host-modules-gcc-reference
build/Linux/TestBoot --host-module-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO build/clang/Linux/Fixtures/HostModuleProbe.BIN \
  build/host-modules-clang-reference
```

The Clang build selects the installed Clang 20.1.2 executable through
the `CXX` and `HOSTCXX` overrides. The two reference captures retain the
module uploads, exact RAM-file readbacks, wrapper upload, terminal text
and cells, and screenshots. Both normalized traces have SHA-256
`6ff271b393dc66e5157b3d3250b5fe4c2d39f3e884fc9de1fa6024f3b5f5bc85`.

These runs establish the fixture's TOSB and ABI behavior across the
two loaders. Initialization of the separately loaded compiler is covered
by the later compiler tests below. The public HolyC `Load` API has its
own [common-source comparison](#public-holyc-load). Adam remains linked
into the boot image, and the guest C++20 build toolchain remains unfinished.

## Native compiler bindings

`make -j4 test-native-imports` builds `build/native-import-test.iso`
and loads a freestanding C++/NASM module through the existing loader.
`Kernel/KLoad.UCPP` now publishes 44 explicitly named System V entries
under `__unholyos_sysv.`. Public HolyC names retain their stack-call
adapters. The focused fixture exercises two private entries, `PutS`
and `StrCmpCpp`, and the public HolyC `PutS` in the same module.

Local GCC 13.3.0 and Clang 20.1.2 builds both passed, using NASM 2.16.01,
GNU ld 2.42, and the QEMU 8.2.2 configuration described above. The
harness verifies the module bytes packaged on the ISO before boot.
Both native runs produced:

```text
NI START
NI native direct
NI native indirect
NI HolyC public
NI result 000000000000001F
NI bindings 0000000000000007
NI DONE
```

The `1F` result checks zero-initialized storage, direct and indirect
comparisons including unsigned bytes, distinct native and HolyC entry
addresses, and function-pointer bindings. `7` checks those recorded
addresses against the native C++ implementations and confirms that
the public `PutS` binding is unchanged.

| Local fixture compiler | BIN bytes | SHA-256 |
| --- | ---: | --- |
| GCC 13.3.0 | 832 | `1135b0c2719e652e355e355422c6c607999e9a221e221169049ced18ecdaec6c` |
| Clang 20.1.2 | 848 | `0625d9669fa901fd3ac20f1e6449457b7b2681a178146f0c17f2b34c23d8846c` |

Both binaries also passed in fresh pinned TempleOS VMs, with the same
trace. `NativeImportReference.asm` supplies a 192-byte test bridge
from System V calls to TempleOS's HolyC `PutS` and `_STRCMP`; its
SHA-256 is
`aa510862dca0179bfa4166f4b3c1d79d3b69160bd7874af009961de1690d8043`.
The 1,401-byte `NativeImportLoadProbe.HC` first requires the private
names to be absent, then loads the bridge and fixture. Its SHA-256 is
`b1bc3e562efb1ec9b1aaf65fbbdbed02dc4f4e9179728c396b9de5c1e212c2ad`.
The harness compares both uploaded modules byte for byte after RAM-file
readback and verifies the wrapper plus its trailing NUL before execution.
This bridge tests the explicit ABI boundary; it does not supply a native
C++ implementation in TempleOS.

```sh
build/Linux/TestBoot --native-import-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO build/Linux/Fixtures/NativeImportProbe.BIN \
  build/Linux/Fixtures/NativeImportReference.BIN build/native-import-gcc-reference
build/clang/Linux/TestBoot --native-import-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO build/clang/Linux/Fixtures/NativeImportProbe.BIN \
  build/clang/Linux/Fixtures/NativeImportReference.BIN build/native-import-clang-reference
```

The existing host-module target also passed with both compilers after
the harness changes, including its two-load checks and the producer's
30 rejection cases. The nine compiler adapters moved to matching
`Compiler/*.asm` files without changing their instruction bytes or
relocation records. The declaration audit covers all 44 private
function imports and the compiler's 30 data imports; the focused
runtime fixture directly exercises only the two private functions
named above. The compiler still links into the kernel at this stage.

## Failed assertion warnings

`Compiler/Lex.UCPP` previously called the four-argument `PrintWarnCpp`
through a three-argument declaration. Its shared declaration now
matches the definition, and the lexer supplies a null caller frame.
The existing caller formatter handles that null frame without reading
an unspecified address.

`Linux/Fixtures/AssertWarningProbe.HC` contains one failed assertion,
one successful assertion, and a function call that returns 42.
GCC and Clang startup images both passed source execution, AOT
compilation with `Errs:0 Warns:1`, and execution of the resulting
`AssertWarningProbe.BIN.Z`. The startup test checks both caller chains.
`ExeFile` runs the source first. `Cmp` then reads it through the project
that [ProbeProject.HC](../Linux/Fixtures/ProbeProject.HC) writes to `B:`.

```text
&LexWarn &Lex &ExePutS &ExeFile WARNING: Assert Failed "I64" T:/AssertWarningProbe.HC,4 I64 AssertWarningValue(I64 value)
&LexWarn &Lex PrsStreamBlk &Lex WARNING: Assert Failed "I64" T:/AssertWarningProbe.HC,4 I64 AssertWarningValue(I64 value)
```

Both the source and the loaded module print the same result.

```text
AW result 42
AW DONE
```

The loaded module emits no assertion warning. The native diagnostic
reports line 4 after the lexer consumes the consecutive directives.
The last `#exe` in [ProbeHeaders.HH](../Linux/Fixtures/ProbeHeaders.HH)
calls `Lex` before [PrsStreamBlk](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsStmt.HC#L805-L840)
returns. That call reaches the assertion in the next include. On VMware
Workstation 17.6.4 with one CPU and 1 GiB, I put the header and source
on drive B in both guests and compiled the two includes in that order.
The V5.03 DVD and UnholyOS printed the second caller chain and
`Errs:0 Warns:1 Code:60 Size:D0`. The desktop displayed a link to line
4 on B in place of the startup test's plain text location on T.

The focused commands are:

```sh
make -j4 test-native-imports build/unholyos-startup-test.iso
build/Linux/TestBoot --assert-warning qemu-system-x86_64 \
  build/unholyos-startup-test.iso build/assert-warning-gcc
make -j4 BUILD=build/clang CXX=clang++ HOSTCXX=clang++ \
  test-native-imports build/clang/unholyos-startup-test.iso
build/clang/Linux/TestBoot --assert-warning qemu-system-x86_64 \
  build/clang/unholyos-startup-test.iso build/assert-warning-clang
```

The focused warning command stops after the loaded module's completion
record. The full startup gate drives the later keyboard and other
interactive probes and applies the same warning assertions. The
138-byte HolyC fixture has SHA-256
`6f928c397b60f41494789a778afa77b0c0913a885040f5ebf9ec423475caaf13`.

A fresh pinned TempleOS VM also passed source execution of this exact
fixture after a byte-for-byte upload plus trailing-NUL check. Its
diagnostic contains one `WARNING:` and `Assert Failed`, followed by
the same `AW result 42` and `AW DONE` body and a return to the prompt.
The reference prints its caller chain and lexer position, including
token `I64` at line 4 of the uploaded source. The capture retains the
full visible diagnostic, terminal cells, and screenshot. This reference
run covers source continuation. The Workstation run above covers the
project warning and compiler summary.

```sh
build/Linux/TestBoot --assert-warning-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO build/assert-warning-reference
```

## Module entries and late imports

Pinned `Kernel/KLoad.HC::LoadPass2` runs every `IET_MAIN` record whenever
called. Pending imports do not suppress that pass, and publishing a
provider does not run it automatically. The native implementation now
follows those rules. It retains the `started` bookkeeping used by the
compiler-specific binder, but generic entry execution no longer rejects
an unresolved or previously started module. `LDF_JUST_LOAD` still defers
the initial pass.

`LateImportConsumer.asm` contains a module-owned counter and an entry
that increments it. A separate exported HolyC function calls the missing
`LateImportTarget` with argument 7. `LateImportProvider.asm` supplies that
function and returns 42. The entry never invokes the unresolved target.
The two explicit binding manifests let `MakeBIN` produce TOSB files from
these NASM objects. The focused fixture checks:

| Operation | Counter | Pending imports |
| --- | ---: | ---: |
| Load the consumer normally | 1 | 1 |
| Explicitly repeat its entry pass | 2 | 1 |
| Load the provider | 2 | 0 |
| Call the now-resolved function | 2 | 0 |
| Repeat the first consumer's entry pass | 3 | 0 |
| Load a second consumer with `LDF_JUST_LOAD` | 0 in the second image | 0 |
| Run the second image's entry twice | 1, then 2 | 0 |

The checks also cover module and export addresses, the pending import's
invalidation, and retention of the first image's counter after loading
and running the second. Existing caller probes keep their original
bytes; their test orchestration defers entries until the providers those
entries call are available.

```sh
make -j6 test-late-imports
build/Linux/TestBoot --late-import-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO \
  build/Linux/Fixtures/LateImportConsumer.BIN \
  build/Linux/Fixtures/LateImportProvider.BIN build/late-import-reference-extern
```

GCC 13.3.0 and Clang 20.1.2 native builds passed this focused gate.
The same consumer and provider bytes passed in the pinned TempleOS
guest. All three runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512`, one default vCPU, and a clean CD boot.
The native ISO is `build/late-import-test.iso`, or
`build/clang/late-import-test.iso` with `BUILD=build/clang`; the Clang
build selects its compiler through both `CXX` and `HOSTCXX`.
Both native builds and the reference produced these exact 114 normalized
output bytes:

```text
LI default 1 1
LI repeat 2 1
LI resolved 2 0
LI call 42
LI again 3
LI just 0
LI passes 1 2
LI checks FFFF
LI DONE
```

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Consumer BIN, GCC and Clang | 128 | `47cdb87d4132cad8f8060b77963a6f784b24e9482d826601e8c244f4382c2748` |
| Provider BIN, GCC and Clang | 80 | `bf3116c370a8a8ec1e200068b7f829cc75447b2c80e779f6b645423c484f4e24` |
| HolyC reference wrapper | 5,550 | `c5ad76e31ee1e32214d93c6fb630971bb7b1a21ee0d98c0728520a5336ab9e0a` |
| Normalized trace | 114 | `ffef912216f4ea2d8184f409350febf91bbe49129ade212df5c9691863c957dd` |

The source checkout stayed clean at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. The reference capture verifies
both uploaded BIN files byte for byte, their trailing NULs and RAM-file
readbacks, and the complete wrapper plus NUL before execution. It retains
the full terminal text and screenshot and requires a clean prompt after
the completion marker. The captured run is under
`build/late-import-reference-extern`; its reference ISO has SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.

The native guest probe uses the internal C++ loader. The pinned guest executes
`LateImportLoadProbe.HC` through its public `Load` and an explicit
declaration of the exported `LoadPass2` routine. This comparison targets
generic module entry and deferred relocation behavior. The native public
HolyC `Load` ABI, filename defaults, and caller-supplied destinations
have a separate [common-source comparison](#public-holyc-load). The compiler
boot binder still rejects pending imports before publishing its dispatch table.

## Public HolyC Load

`LoadApiProbe.HC` ran unchanged from source through the public HolyC `Load`
in both UnholyOS and pinned TempleOS. The native builds used GCC 13.3.0
and Clang 20.1.2. All three focused runs produced these exact 104 normalized
output bytes:

```text
LA paths 3F counts 1 33 17 33
LA flags F
LA override F F
LA failures F
LA small 7
LA retained 3
LA DONE
```

| Check | Observed behavior |
| --- | --- |
| Paths and defaults | Omitted flags run the entry; omitted destination uses `INVALID_PTR`. Relative paths, `.BIN.Z` fallback, and explicit `.BIN`/`.BIN.Z` precedence select the expected bytes. |
| Headers and names | `Load` returns the image header, and the public `HTT_MODULE` record retains that header in `user_data0`. Module keys stop at the first qualifying dot, including a dot in a directory component. |
| Relocations and flags | `LDF_JUST_LOAD` leaves the entry counter at zero. `LDF_NO_ABSS` leaves the absolute dword unchanged while the ordinary import still resolves. A separate image confirms that the absolute fixup preserves the upper dword. |
| Caller destinations | Two deliberately unaligned destinations are used exactly as supplied. They override a different `org` and an overflowing unused `org`, preserve the header's original `org`, and retain adjacent guards, allocation owner, and capacity. |
| Failures | A missing file returns null. A bad signature throws `BinModul`. Both leave the supplied destination untouched and publish no module record. |
| Retained images | Later loads preserve the first image's counter and anchor. The original consumer file remains byte-identical. |

The consumer's entry increments its own counter; its exported function
calls the existing `LateImportTarget` provider with 7 and returns 42.
The wrapper loads the provider first and checks the call's resolved
displacement before executing it. Its variants are private RAM-file
copies, and all loaded images and caller-owned destinations remain alive.

The `small 7` row checks an eight-byte alignment request with equal code
and data heaps. It observes a positive ordinary allocation size, the
expected heap owner, capacity of at least `file_size+1`, and working
relocations. Both implementations' source takes the branch that retains
the `FileRead` allocation in this case. The original buffer's identity
before `Load` returns is source evidence; the public wrapper cannot
observe that intermediate pointer. The relevant reference paths are
`Kernel/KLoad.HC::Load`, `Kernel/BlkDev/DskStrA.HC::FileExtDot`, and
`Kernel/Mem/MAllocFree.HC`.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `LoadApiConsumer.BIN` | 208 | `0ab6c5e92f72dc64ddca376a75d27063be8e7b63d8791073afbcaca7db6e2b55` |
| `LateImportProvider.BIN` | 80 | `bf3116c370a8a8ec1e200068b7f829cc75447b2c80e779f6b645423c484f4e24` |
| Initial `LoadApiProbe.HC` | 9,113 | `f27b3d351e988c659e7cc3ab131a117b755361e917dcd2d0c4a82cc088931a99` |
| Heap-aware `LoadApiProbe.HC` | 9,146 | `3e8b15af0b0fe12d408358f04b50b8c5168e0961178dc545e0220ba8bcff809c` |
| Normalized trace | 104 | `3524cc30c398264f08e29dc34d621f47a3b6c63dc31a05d2cd475d62ab52864f` |

The native driver compares all three packaged files with the host inputs.
The gated boot probe copies both BINs to the startup RAM drive B and
compares every byte read back before running the common source through
`ExeFile`. The driver requires that staging marker, the complete trace,
and `/LoadApiProbe.HC` completion with `checks 1`. The reference transport
verifies both uploaded BINs and their RAM-file readbacks, plus the entire
source and terminating NUL before `ExePutS`. It retains the terminal text
and screenshot and requires an empty prompt after completion.

The separate reference checkout stayed clean at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`, verified through the Git Human
Workflow helper before and after execution. The reference ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
All runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and a serial capture.
The reference additionally used the debug console and GDB on port 45362;
the VM exited and released that port afterward.

```sh
make -j6 test-load-api
make -j6 BUILD=build-clang CXX=clang++ HOSTCXX=clang++ test-load-api
build/Linux/TestBoot --load-api-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO \
  build/Linux/Fixtures/LoadApiConsumer.BIN \
  build/Linux/Fixtures/LateImportProvider.BIN build/load-api-reference-first
```

The Clang command selected the installed Clang 20 binary for both compiler
variables. The native ISOs were `build/load-api-test.iso` and
`build-clang/load-api-test.iso`; the latter build is retained under
`build/load-api-clang-rerun`. Both focused commands exited successfully;
their logs are `build/load-api-gcc.log` and `build/load-api-clang.log`.
Reference captures and the successful command log are under
`build/load-api-reference-first` and `build/load-api-reference-first.log`.

These checks cover source execution of the wrapper and the listed loader
cases. They do not exercise allocation failure, truncated images, malformed
patch tables, or higher-memory configurations. Only `I64_MAX` is the
automatic destination sentinel; null and `-1` are not tested destinations.
`make test` includes this fixture in the complete regression gate. The pull
request records the exact tested commit and the GCC and Clang CI results.

## Loader callbacks

[LoadFrames.HC](../Linux/Fixtures/LoadFrames.HC) printed
`Loader frames 7F 7F 7 7 7 DONE` on Terry A. Davis's TempleOS V5.03
and on UnholyOS built with GCC 13.3 and Clang 20.1. Both Workstation
pairs used one CPU and 1,024 MiB. The input DVD had SHA-256
`5d0fc944e5d89c155c0fc17c148646715bc1db6fa5750c0b913772cfec19ba26`.
Each run built `build/vmware-doc.iso` and booted the private `stock.iso`
and `rewrite.iso` under a fresh `VMWARE_DIR`.

```sh
make -j6 run-vmware-doc VMWARE_CPUS=1 VMWARE_MEMORY=1024 \
  VMWARE_UI=nogui VMWARE_DIR="$VMWARE_DIR"
make -j5 test-load-api test-load-pass2 test-late-imports test-doc-tree
make -j3 HEAP_DEBUG=1 test-load-api test-load-pass2 test-late-imports test-doc-tree
```

The first two masks cover the same records through `LoadPass1` and a
RAM drive file passed to `Load`. A console hook sees one unresolved
reference. Heap hooks check twelve events, including their caller chains,
and the probe checks the two heap exports, patch values, use count and
module registration. The other three masks cover the caller of an
`IET_MAIN` entry, the order of the two frees before `BinModul`, and an
89-byte name with the high bit set in each byte. Both entry points for
that name patch eight unaligned fields. The test compares all 80 bytes
of the destination and checks that the two lookups recorded two uses.

The revised `LoadApiProbe.HC` reads the heap owner through `CMemUsed.hc`
so it works with both header layouts. The reference command above ran
with the V5.03 DVD and QEMU 8.2.2. Its two BIN inputs retained the
published hashes. The reference, both native builds and their debug
heap builds all produced the same 104 normalized bytes.

A separate Workstation check alternated the native first pass with a
renamed copy of the three routines in `Kernel/KLoad.HC` in each guest.
Each trial applied 32,768 relocations to unaligned fields. All 184
destination comparisons passed on each build, including padding. The
table gives median cycle counts from 23 pairs per row.

| Relocations | GCC guest, HolyC | GCC native | Clang guest, HolyC | Clang native |
| --- | ---: | ---: | ---: | ---: |
| Grouped 64-bit | 275,386 | 155,018 | 282,026 | 217,308 |
| All eight widths and modes | 287,548 | 258,124 | 654,056 | 617,146 |
| Separate names | 3,615,874 | 2,509,126 | 4,725,562 | 3,714,226 |
| Absolute 32-bit | 92,024 | 63,130 | 92,136 | 62,558 |

Whole-file loads also pay for path resolution and the disk callbacks.
With 96 imports, the median for 64 RAM drive loads was 7.44 million
ticks on GCC against 6.97 million on the original, and 7.30 million on
Clang against 6.89 million. The earlier shortcut for small files skipped
the guest callbacks during startup. After the test removed each module
entry and freed its image, 64 loads with zero, 16 and 96 imports used
to retain 4,608, 100,352 and 428,032 bytes respectively. Both guests now
return to their initial heap usage in all three cases.

## Raw HolyC LoadPass2

`LoadPass2Probe.HC` declares the reference's ordinary
`extern U0 LoadPass2(U8 *src,U8 *module_base,I64 flags)` and runs unchanged
in both guests. GCC 13.3.0 and Clang 20.1.2 native builds and the pinned
TempleOS run all produced these exact 134 normalized output bytes:

```text
LP table 12 1212 121212 6
LP unsigned 1 2
LP empty 1 1
LP throw 6761543273736150 19 2 1
LP module 0 1 2 2 42 3
LP checks FFFF
LP DONE
```

The first table has no image header and starts 17 bytes into a 1,024-byte
allocation. Its 350 bytes include named records, ordinary import/export
records, an unknown type, two ordered `IET_MAIN` entries, `IET_END`, and
an entry after END that must never run. It exercises zero and two-offset
tails for `IET_ABS_ADDR`, both code-heap types, and both data-heap types.
Repeated passes produce orders 12, 1212, and 121212 even with
`LDF_JUST_LOAD` and other nonzero flags. A complete allocation snapshot
checks that the table and surrounding guards remain unchanged.

Separate tables use offsets `0x80000000` and `0xFFFFFFFF` with adjusted
integer bases that reach valid functions only when the offsets are
zero-extended from `U32`. A null computed target is skipped, and an
END-only table stops before a following entry. A throwing MAIN propagates
the exact `Pass2Tag` value to the outer HolyC catch, stops before the next
MAIN, and permits the wrapper to continue. Source review of
`Kernel/KLoad.HC::LoadPass2` and `Kernel/KUtils.HC::_CALL` establishes these
traversal and call rules; the shared trace reproduces the listed cases.

The module case reuses the unchanged late-import consumer and provider.
Public `Load` with `LDF_JUST_LOAD` leaves the counter at zero. Two raw
passes raise it to 1 and 2 while the unrelated import remains pending.
Loading the provider invalidates the pending record without running the
consumer again. After checking export ownership and the exact patched
CALL target, the wrapper obtains 42 and runs one more pass to reach 3.
The dedicated ISO suppresses the older C++ late-import probe so it cannot
preload this provider. The ordinary `test-late-imports` path is unchanged.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `LateImportConsumer.BIN` | 128 | `47cdb87d4132cad8f8060b77963a6f784b24e9482d826601e8c244f4382c2748` |
| `LateImportProvider.BIN` | 80 | `bf3116c370a8a8ec1e200068b7f829cc75447b2c80e779f6b645423c484f4e24` |
| Common `LoadPass2Probe.HC` | 7,899 | `8fe09bd63fbcd5da68443b380d5e5a557b2a604f37b6258f54557bfaca746956` |
| Normalized trace | 134 | `c09de2560149be3a193b361585f018b8a76f0a6f5c5ce28ca78a4a9ba1d3ce38` |

The native driver verifies all three packaged files. The boot probe
compares both BINs after staging and reading them back on B:; the driver
requires that staging marker, the complete trace, and source completion
with `checks 1`. The reference transport verifies both BIN
uploads and RAM-file readbacks, plus all 7,899 source bytes and the
terminating NUL before `ExePutS`. It retains the screen and full terminal
text and requires an empty prompt after completion.

```sh
make -j6 test-load-pass2
make -j6 BUILD=build/clang CXX=clang++ HOSTCXX=clang++ test-load-pass2
build/Linux/TestBoot --load-pass2-reference qemu-system-x86_64 \
  ../reference-media/TOS_Distro.ISO \
  build/Linux/Fixtures/LateImportConsumer.BIN \
  build/Linux/Fixtures/LateImportProvider.BIN build/load-pass2-reference-first
```

The Clang build selected the installed Clang 20 binary for both compiler
variables. The native ISOs are `build/load-pass2-test.iso` and
`build/clang/load-pass2-test.iso`. Both focused commands exited successfully;
their logs are `build/load-pass2-gcc.log` and `build/load-pass2-clang.log`.
The successful reference capture is `build/load-pass2-reference-first`,
with its command log at `build/load-pass2-reference-first.log`.

The separate reference checkout was verified clean through the Git Human
Workflow helper before and after the run at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. Its ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
All three runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
The reference additionally used the debug console and GDB on port 45362;
the VM exited and released the port afterward.

These tests supply valid, bounded tables and executable targets. They do
not exercise malformed pointers or unterminated tables; the raw reference
API has no image-size argument. `make test` includes this fixture in the
complete regression gate. The pull request records the exact tested
commit and the GCC and Clang CI results.

## Loading the compiler from the boot volume

The host build now puts the existing compiler implementation in
`Compiler/Compiler.BIN`. Its 17 C++ and four NASM objects are absent from
the kernel ELF link. Every ISO includes the module beside Terry A.
Davis's unchanged `Compiler/OpCodes.DD`. This follows the separate
compiler load in pinned `Kernel/KMain.HC`: keyboard and mouse setup,
`Load("Compiler",LDF_SILENT)`, then the compiler run-level bit before
`StartOS` begins. The native code uses the absolute path
`/Compiler/Compiler.BIN` and still initializes several Adam subsystems
directly afterward.

The module imports 45 native functions and 30 data symbols through the
explicit `Compiler/Compiler.bindings` manifest. It publishes the nine
existing public HolyC adapters and 16 private native compiler entries.
`Kernel/KExts.asm` dispatches kernel and Adam calls through a validated
table while preserving native arguments, including the hidden storage
argument for the 24-byte `CExeResult`. The compiler's C++ entry is reached
through the zero-argument HolyC `CInitHC` adapter. [Host modules](HostModules.md)
records the ownership, ABI, manifest, and initialization differences.

The build sizes, patch counts, and boot results below record PR #81 at
tested revision `2e9052c46dcd99dc2fe4c45527882dc3a631db74`. Those builds used
GCC 13.3.0 or Clang 20.1.2, NASM 2.16.01, GNU ld 2.42, and QEMU 8.2.2
(`1:8.2.2+ds-0ubuntu1.18`). The focused commands were:

```sh
make -j6 all build/unholyos-startup-test.iso build/Linux/TestBoot
build/Linux/TestBoot --compiler-failures qemu-system-x86_64 \
  build/unholyos.iso build/0000Boot/0000Kernel.BIN.C
build/Linux/TestBoot qemu-system-x86_64 build/unholyos.iso \
  build/0000Boot/0000Kernel.BIN.C build/unholyos-startup-test.iso

make -j6 BUILD=build/clang CXX=clang++ HOSTCXX=clang++ \
  all build/clang/unholyos-startup-test.iso build/clang/Linux/TestBoot
build/clang/Linux/TestBoot --compiler-failures qemu-system-x86_64 \
  build/clang/unholyos.iso build/clang/0000Boot/0000Kernel.BIN.C
build/clang/Linux/TestBoot qemu-system-x86_64 build/clang/unholyos.iso \
  build/clang/0000Boot/0000Kernel.BIN.C build/clang/unholyos-startup-test.iso
```

The local Clang commands set both compiler variables to the installed
Clang 20 binary. The default build paths are `build/unholyos.iso` and
`build/Compiler/Compiler.BIN`; the Clang paths are beneath `build/clang`.
The compiler bytes at that tested revision were:

| Build | Bytes | SHA-256 |
| --- | ---: | --- |
| GCC | 246,208 | `19324dd7315e5625dcaffdb2bfabd0975a50371edae0d081539e6b86aa3a71fe` |
| Clang | 254,976 | `c6130db6ba6979231359b1518c08df24603eb0a4239c834d6eda35b9ddd81f67` |

Each ordinary VM starts from a clean CD boot with one CPU. For example,
the harness launches:

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512 -boot d \
  -cdrom build/unholyos.iso -display none -monitor none \
  -serial file:<capture-dir>/serial.log -qmp stdio -no-reboot
```

Both GCC and Clang passed the complete boot and startup matrices.
The normal PC cases reached the desktop at 512, 3,072, and 4,608 MiB,
with HPET disabled, and with the DVD on the secondary IDE slave.
Q35's AHCI DVD remains unsupported: that case passed by verifying the
missing drive and compiler-load diagnostic, the early machine state,
and the absence of later Adam initialization. The missing-DVD message
now accompanies the early drive report, before the compiler-load guard.

The startup ISO passed at all three memory sizes. It expanded the
startup source, compiled and executed the existing HolyC and TOSB
fixtures through the loaded compiler, checked runtime calls and
interactive input, and verified the complete guest-built ISO against
its source files. A clean VM also booted the guest-built 512 MiB result,
including its copied compiler module. The complete regression command
is `make -j6 test`; the CI workflows run that gate with GCC and Clang.

The early record has run level `0x2ff`. After compiler initialization,
the pre-desktop report has `0x12ff`; the final desktop state has `0x32ff`
after `RLF_DOC`. The driver reconstructs every relocated compiler byte
from the packaged image and live import addresses, then compares the
hash reported before the entry runs. It also checks the retained patch
records, module hash entry, code and data heap ownership, 16 dispatch
targets, status word, and the single completed entry. At that revision,
the GCC module had 429 patch records and the Clang module had 630.

Both compiler builds passed all seven focused failure cases. Each case
uses a private ISO copy and checks the diagnostic and live guest state:

| Change to the test image | Expected result |
| --- | --- |
| Remove the compiler directory entry | Load fails; no compiler image or published imports |
| Corrupt the compiler signature | Load fails; no compiler image or published imports |
| Remove a required native export name | Binding fails; status remains `0`, imports unpublished |
| Replace a required target with a zero-valued immediate export | Binding fails; status remains `0`, imports unpublished |
| Rename a kernel import to an unavailable name | Binding fails with a retained unresolved import; status remains `0` |
| Remove the opcode dictionary entry | Entry runs; initialization fails with status `-1` |
| Replace the opcode dictionary with malformed input | Entry runs; initialization fails with status `-1` |

Every failure retains run level `0x2ff`, prints through the early VGA
path, and stops before Adam graphics and terminal tasks. Initialization
failures retain the published dispatch table; binding failures never
publish a partial table. These are native failure checks, not claims
about how the pinned system handles deliberately corrupted media.

Source review establishes the corresponding compiler load boundary.
`CInitCpp` loads definitions, fills the lexer, operator and register
tables and initializes `cmp.ic_nop` before `AsmHashLoad`.
`AsmHashLoad` now initializes the disassembler's opcode views before
publishing the dictionary. Native parts of Adam remain linked into the
kernel. The original-startup images test the guest's execution of
`StartOS.HC` and `Adam/MakeAdam.HC` alongside these native services.
The guest ISO builder copies existing files, including this compiler
module. Rebuilding C++20, HolyC, and assembly components entirely in
the guest remains a later milestone.

## Compiler definition lists

`Compiler/CInit.UCPP::CmpLoadDefines` installs the 14 lists from Terry A.
Davis's pinned `Compiler/CInit.HC::CmpLoadDefines` before `AsmHashLoad`.
The common `CompilerDefinesProbe.HC` ran unchanged in the pinned guest
and the GCC 13.3.0 and Clang 20.1.2 native builds. All three produced
these exact 109 normalized output bytes:

```text
CD lists 3FFF 3FFF
CD entries 207 207
CD bytes 3FFF 3FFF
CD stable 3FFF
CD selected FF
CD compile 42
CD DONE
```

Each inspection checks all 14 counts, all 207 indexed strings, and all
946 copied list bytes, including each terminating empty string. It also
rejects duplicate definitions and checks out-of-range `DefineSub` calls.
The index entries retain the reference's pointers into the original
compiler literals, while each record's `data` is a separate heap copy.
The second inspection follows a nested `ExePutS` assignment that sets a
fixture global to 42. All record, data, index-array, and individual index
pointers remain unchanged. This exercises ordinary compiler use; it does
not call compiler initialization again.

Selected `DefineMatch` and `%Z` cases check the two space entries in
`ST_RAW_TYPES`, the space at index 38 in `ST_ARG_TYPES`, and the different
meanings of byte-register indices 4 and 7 with and without REX.
The fixture uses the public `DefineMatch` declaration and its default
zero flags, matching `Kernel/KernelC.HH`. The native metadata now exposes
that existing three-argument HolyC bridge.

The native ISO contains only this source fixture alongside the normal
compiler and startup resources. The driver compares its packaged bytes,
requires one execution with `checks 1`, and checks the complete trace.
The source runs after Adam's existing file, DolDoc, and graphics
initialization, at run level `0x12ff`, before `RLF_DOC` and user startup
tasks. The reference transport reads back all 6,074 source bytes and the
terminating NUL before `ExePutS`, then retains the complete text and
screen and requires an empty prompt after completion.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `CompilerDefinesProbe.HC` | 6,074 | `b4ce39e3677b0fb2c9253b9afd9ab1611050b9ea5d304c8cdaa5db0f44a141cc` |
| Reference source readback, including NUL | 6,075 | `01dc6a9dbfe0c4f62138be7bb36da1ca12aa66f04760278ad241db08a658d90f` |
| Normalized trace | 109 | `fde5ac798f52f3dd24802a45f9533c3cc1a2059ed90f909e865f2c5bd89f4c68` |

```sh
make -j6 all build/unholyos-startup-test.iso test-compiler-defines
make -j6 BUILD=build/clang CXX=clang++ HOSTCXX=clang++ \
  all build/clang/unholyos-startup-test.iso test-compiler-defines
build/Linux/TestBoot --compiler-failures qemu-system-x86_64 \
  build/unholyos.iso build/0000Boot/0000Kernel.BIN.C
build/clang/Linux/TestBoot --compiler-failures qemu-system-x86_64 \
  build/clang/unholyos.iso build/clang/0000Boot/0000Kernel.BIN.C
build/compiler-defines-audit/TestBoot.gcc --compiler-defines-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/compiler-defines-reference-final
```

The reference command used the separately compiled GCC host driver from
the same `Linux/TestBoot.cpp`. The Clang build selected the installed
Clang 20 binary for both compiler variables. The native ISOs are
`build/compiler-defines-test.iso` and
`build/clang/compiler-defines-test.iso`. The commands exited successfully;
native logs are `build/compiler-defines-gcc-final.log` and
`build/compiler-defines-clang-final.log`. Reference evidence is retained
in `build/compiler-defines-reference-final` and its matching `.log`.

The reference checkout was verified clean through the Git Human Workflow
helper before and after execution at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. Its ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
All runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
The reference also used the debug console and GDB on port 45362; the VM
exited and released that port.

Separate host checks inspect the live records, copied bytes, heap
ownership, and every index's bounded location in the compiler payload.
They require all 14 lists in the successful and opcode-failure phases.
The missing and malformed opcode cases stop before Adam initialization;
loading and binding failures stop before entry and retain no lists.
Each `AD:0x` link identifies a distinct return address in the compiler
module. The host decodes the call immediately before that address and
checks its target against the loaded `DefineLstLoad` export.
In both GCC and Clang boots the two opcode failures retain 14 definitions
in 70 allocations using 5,472 heap bytes. The five earlier failures retain none.
These comparisons do not inject allocation failures.

`make test` includes this fixture in the complete regression gate. The
pull request records the exact tested commit and the GCC and Clang CI
results.

## Kernel string definitions

`StringDefinesProbe.HC` runs unchanged in the pinned TempleOS guest and
the GCC 13.3.0 and Clang 20.1.2 native builds. It exercises the public
`DefineLoad`, `Define`, `DefineCnt`, and `DefinePrint` interfaces from
Terry A. Davis's `Kernel/KDefine.HC` and `Kernel/KernelC.HH`. All three
runs produced these exact 190 normalized output bytes:

```text
SD copy 1F
SD values F
SD duplicate F
SD print F
SD caller F
ERROR: Undefined Define: 'ST_SD_MISSING_VALUE'.
ERROR: Undefined Define: 'ST_SD_MISSING_COUNT'.
SD errors F
SD cleanup 7
SD DONE
```

The copy checks mutate the caller's name and text buffers after loading
and verify that the definition retains its own copies on the current
task's heap. String records have `cnt=-1` and a null `sub_idx`. `Define`
returns the record's data pointer; a write through that pointer is visible
to the next lookup. Empty and null input text both produce allocated
empty strings. For null names, `Define` returns null and `DefineCnt`
returns -1 without an error. The existing `ST_U8_REGS` list still reports
16 entries and supplies its indexed strings.

Loading the same name twice creates two records. The newest shadows the
older record, which remains available as hash instance 2. Removing the
newest through the explicit `_HASH_REM_DEL` fixture alias exposes the
older value, and removing that record leaves the name absent. Mixed
`DefinePrint` arguments cover strings, signed and hexadecimal integers,
a character, a literal percent, `%S` substitution, and an F64 value that
formats as `1.50`. A second call has no variadic arguments. A test
assembly helper samples the caller's RSP before and after `DefineLoad`,
`Define`, `DefineCnt`, and both formatting calls; all five comparisons
must match.

Two direct `DefineLoad` call sites produce distinct nonzero source link
addresses. Two `DefinePrint` calls retain the same nonzero internal
`DefineLoad` call site address, distinct from both direct links. The
runtime checks compare these relationships without embedding guest
addresses. [ScanCallers.HC](../Linux/Fixtures/ScanCallers.HC) resolves
the internal address with `FunSegFind` and checks that it falls inside
`DefinePrint`.

Run `make test-strings` to check the source and compiled module. The
same fixture runs on both DVDs with `make run-vmware-doc`. The result
`Scan callers 3FFFFFFFFFF 3FFFFFFFFFF 3FFFFFFFFFF 1F DONE` covers 42
exceptions. The three long masks check the exception tags and flag
updates, the names in `Fs->except_callers`, and the corresponding
return addresses on the stack starting at `Fs->except_rbp`. The last
mask checks four interrupted writes by `StrPrint` and `CatPrint` and
the source link from a successful `DefinePrint`.

The fixture catches `UndefDef` from both missing name queries and
`StrPrint` from null format and missing format argument calls. Both
formatting failures preserve the existing record, data pointer, and
source link without publishing another definition. The native driver
requires those four exception tags in order and retains both visible error rows.
Every definition record created by the fixture is removed, the exception
chain is restored, and a separate successful create/print/remove cycle
restores the measured heap usage.

At tested revision `8ba41befec13e116700ccb9d974e7fb86550b8f6`, the
missing-argument failure had a formatter cleanup difference. Pinned
`Kernel/StrPrint.HC::StrPrintJoin` allocated its temporary buffer before
the argument check and threw without local cleanup. The native formatter
freed its temporary buffer before raising the deferred error. The
[missing format arguments](#missing-format-arguments) change now raises
immediately when an argument is unavailable, preserving the bytes written
before the failure. Native output allocation still starts lazily and
grows as needed, while the reference allocates its initial buffer on
entry. These allocation differences are source evidence; the shared
string-definition trace does not compare heap usage across deliberate
formatting failures. Null format fails before allocation in both
implementations. Allocation failures are not injected by this fixture.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `StringDefinesProbe.HC` | 8,502 | `c185cc3e3be758532e1b8bc749a191c92e734523bbf4df037add657b63faae58` |
| Reference source readback, including NUL | 8,503 | `2bf84be7d97600640f3731c90fc58d499e61b7346d5f27f68eb8aa523611127d` |
| Normalized trace | 190 | `caa6036d0bab28755bc01ffbbc0dbe47ace1a916b8b47ebbd07f408448504d48` |

```sh
make -j4 test-string-defines
make -j4 BUILD=build/clang \
  CXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  HOSTCXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  test-string-defines
mkdir -p build/string-defines-audit
g++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/string-defines-audit/TestBoot.gcc Linux/TestBoot.cpp
build/string-defines-audit/TestBoot.gcc --string-defines-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/string-defines-reference-final
```

The reference command used the separately compiled GCC host driver from
the same `Linux/TestBoot.cpp`. The Clang build selected the installed
Clang 20 binary for both compiler variables. The native ISOs are
`build/string-defines-test.iso` and `build/clang/string-defines-test.iso`.
The native driver verifies every packaged source byte, one source
execution at run level `0x12ff` before user startup tasks, completion
with `checks 1`, and the complete trace. The reference transport verifies
all 8,502 source bytes plus the terminating NUL before execution, saves
the full text and screen, and requires an empty prompt after completion.
All focused commands exited successfully. Native logs are
`build/string-defines-gcc-final.log` and
`build/string-defines-clang-final.log`; reference evidence is retained in
`build/string-defines-reference-final` and its matching `.log`.

The reference checkout was verified clean through the Git Human Workflow
helper before and after execution at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. Its ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
All runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
The reference also used the debug console and GDB on port 45362; the VM
exited and released that port.

`make test` includes this fixture in the complete regression gate. The
pull request records the exact tested commit and the GCC and Clang CI
results.

## Kernel system definitions

`SystemDefinesProbe.HC` runs unchanged in the pinned TempleOS guest and
the GCC and Clang native builds. Its ten lists come from Terry A. Davis's
`Kernel/KDefine.HC::SysDefinesLoad`: on/off names, hash types, weekdays,
months, file attributes, file utility flags, block device types, drive
types, colors, and interrupt names. All three runs produced these exact
182 normalized output bytes:

```text
SY lists 3FF entries 170 bytes 980
SY storage 3FF 3FF
SY consumers FF
SY flags 2003 1A00000
SY date Sat|Feb
SY wide 8000000000000001 21 4000000000000001 3 A5A5A5A5A5A5A5A5 1
SY DONE
```

The fixture checks every name and count, all 170 indexed strings and
offsets, and all 980 decoded bytes, including each list's terminating
empty string. It verifies the complete copied data separately from the
original storage retained by `sub_idx`, requires those addresses to
differ, rejects duplicate definitions, and checks out-of-range indexes.
The comparisons retain the single-space entries and the one decoded
dollar sign in `ST_FILE_UTIL_FLAGS`.

Public `Define`, `DefineCnt`, `DefineSub`, and `DefineMatch` calls feed
the checks. `%Z` formats color and interrupt names, including `Page
Fault`, `MP Crash`, `Wake`, and `Dbg`. `ScanFlags` first enables `r`, `d`,
and the dollar flag, then enables `la`, `lb`, and `f` while clearing the
first three. A 70-name list exercises bits 0, 62, 63, 64, 65 and 69,
preserves an adjacent guard word, and verifies that a bad flag raises
`ScanFlag` after the preceding valid update. The weekday and month consumers use the `%03tZ` pattern
from the untouched `Demo/DateTime.HC` with a fixed 2020-02-29 date. This
tests name lookup and formatting; it does not inject an interrupt fault.

Source review establishes that native `KMain` calls `SysDefinesLoad`
before `IntInit1` and compiler loading, matching the relevant ordering
in pinned `Kernel/KMain.HC`. Separate GCC and Clang runs of all seven
compiler-failure cases verify that the ten lists already exist before
Adam initialization. The host inspects all five allocations per list,
totaling 50 allocations and 4,376 heap bytes, their owning heap, exact
contents, and index pointers into the kernel image. Compiler lists
appear only after compiler entry has started; Adam definitions remain
absent in these failure captures. These observations establish early
availability, while the exact placement before interrupts is source
evidence. The common HolyC fixture runs later, after Adam's initializers
but before `RLF_DOC` and user startup tasks. Each native source link
points just past the corresponding call in the loaded kernel. The HolyC
implementation gets its return address from `Caller`. Allocation failures
are not injected.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `SystemDefinesProbe.HC` | 7,615 | `13c3d9b5d9bdafa98bfe8fb2503b965264284a18f3540d9d65e8ad9f73d1bd19` |
| Reference source readback, including NUL | 7,616 | `53759fe02a84d0de6f6092d294e79ef72e7fd0aa5242f61407e6fdcd682497b9` |
| Normalized trace | 182 | `374bf38615131d20919c749152c8559fefac9430fc941da70e064624b1c58c3b` |

```sh
make -j4 test-system-defines
make -j4 BUILD=build/clang \
  CXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  HOSTCXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  test-system-defines
build/system-defines-audit/TestBoot.gcc --compiler-failures \
  qemu-system-x86_64 build/unholyos.iso build/0000Boot/0000Kernel.BIN.C
build/system-defines-audit/TestBoot.clang --compiler-failures \
  qemu-system-x86_64 build/clang/unholyos.iso \
  build/clang/0000Boot/0000Kernel.BIN.C
build/system-defines-audit/TestBoot.gcc --system-defines-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/system-defines-reference
```

The audit drivers were built from the same `Linux/TestBoot.cpp` with
`-std=c++20 -O2 -Wall -Wextra -Werror`. The native ISOs are
`build/system-defines-test.iso` and
`build/clang/system-defines-test.iso`. Both native runs verify all 6,687
packaged source bytes, one execution at run level `0x12ff`, completion
with `checks 1`, and the full trace. The reference transport verifies
all source bytes plus the NUL before execution and saves the full text
and screen with an empty prompt afterward. All five focused commands
above exited successfully. Native logs are
`build/system-defines-gcc-first.log` and
`build/system-defines-clang-first.log`; failure-case logs use
`build/system-defines-failures-gcc-first.log` and
`build/system-defines-failures-clang-first.log`. Reference evidence is
in `build/system-defines-reference` and its matching `.log`.

The separate reference checkout was verified clean through the Git
Human Workflow helper before and after execution at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. Its ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
All runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
The reference also used the debug console and GDB on port 45362; its VM
exited and released that port.

`make test` includes this fixture in the complete regression gate. The
pull request records the exact tested commit and the GCC and Clang CI
results.

## Kernel color conversions

`ColorConversionsProbe.HC` runs unchanged in the pinned TempleOS guest
and the GCC and Clang native builds. It checks Terry A. Davis's
`Kernel/KDefine.HC::Color2Str`, `Str2ColorU16`, and `Str2ColorU32`, with
the public scalar records and declarations from `KernelA.HH` and
`KernelC.HH`. All three runs produced these exact 121 normalized bytes:

```text
CC abi 3F
CC names 16
CC numeric 256
CC u16 40
CC u32 32
CC format 18
CC delimiters F
CC shadow F
CC heap 24 0 7
CC DONE
```

Compile-time assertions check the two-byte and four-byte scalar records
and every field offset. Guarded, unaligned stores check their packed
values. Direct and typed function-pointer calls compare the results and
sample RSP before and after each call. Parsing checks all 16 color names,
case folding, all four combinations of `TWO` and `HALF`, 40 U16 edge
cases, and the complete numeric range 0 through 255. Prefix ambiguity,
transparent color, numeric
prefixes, repeated color tokens, and invalid color 16 retain the
reference behavior. For example, U16 `TWO` retains flags as `0x2010`,
while U32 rejects a half whose color byte is 16.

Every U16 call preserves all 128 input bytes. The 32 U32 cases compare
the entire mutated buffer, including bytes after its new terminator,
across `/`, `,`, `)`, `}`, and `>`; trailing and repeated delimiters;
and valid or invalid halves. `Color2Str` returns the supplied buffer,
uses `TWO|HALF|` order, distinguishes ordinary from probability dither,
and formats numeric values outside the named colors as `INVALID`, except
255 as `TRANSPARENT`. Eighteen additional packed-value cases cover flags
and both halves. A raw hash lookup locates the mutable `str2color_lst`
pointer slot; a temporary semicolon delimiter changes both parsers, and
the original pointer and behavior are restored.

A temporary `ST_COLORS` list verifies that color names remain formatting
inputs: `Tone%%` becomes `Tone%`, and `%d` without an argument raises
`StrPrint` before changing the empty output buffer. The fixture removes
only its owned definition, restores the original lookup and exception
chain, and requires exactly that one native exception. The shared
formatter now raises at the missing argument check; the separate
[formatter probe](#missing-format-arguments) checks its partial-output
behavior more broadly.

Pinned `Str2ColorU32` retains its first-segment allocation. The common
fixture makes 73 nonnull calls with inputs shorter than 128 bytes and
preserves that bounded behavior. A separate numeric `7/8` call, which
needs no token allocations, increases heap usage by exactly 24 bytes in
both guests. NULL U16 and U32 calls return 16 with no heap increase.
This does not claim heap recovery across the nonnull U32 calls or test
allocation failure. Sprite callers were reviewed in `SpriteCode.HC` and
`SpriteBitMap.HC`; this fixture tests the conversions rather than their
complete user interfaces.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `ColorConversionsProbe.HC` | 12,876 | `d53a0613c974734e148ee8caf7e6ec0f2243087d87eaab2977a93163ccff39b6` |
| Reference source readback, including NUL | 12,877 | `6df5e3f00e857780da83ef87e1cff148c0f5ed92805ce430d38f36bd64b56ef6` |
| Normalized color trace | 121 | `407a23f03d82a46bbe731ae78768e0ff506d5648ca4480ad4772b333dec86d25` |

The final native build and focused checks used:

```sh
make -j4 all build/unholyos-startup-test.iso \
  test-color-conversions test-format-missing-args
make -j4 BUILD=build/clang \
  CXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  HOSTCXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  all build/clang/unholyos-startup-test.iso \
  test-color-conversions test-format-missing-args
build/color-conversions-audit/TestBoot.gcc --color-conversions-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/color-conversions-reference-final
```

All three commands exited successfully. Native color ISOs are
`build/color-conversions-test.iso` and
`build/clang/color-conversions-test.iso`. The native driver verifies
every packaged source byte, one execution before user startup, completion
with `checks 1`, the expected exception, and the full trace. Final native
logs are `build/color-conversions-gcc-verified.log` and
`build/color-conversions-clang-verified.log`. Reference evidence is in
`build/color-conversions-reference-final` and its matching `.log`.
Its transport verifies the full source plus NUL, saves text and screen,
and requires an empty prompt after completion. The audit drivers were
built with `-std=c++20 -O2 -Wall -Wextra -Werror`.

Both reference comparisons in these two sections verified the separate
checkout clean through the Git Human Workflow helper before and after
execution at `c26482bb6ad3f80106d28504ec5db3c6a360732c`. The ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
The focused runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
Each reference VM also used debugcon and GDB port 45362, exited, and
released the port.

## Missing format arguments

The separate `FormatMissingArgsProbe.HC` runs unchanged in both native
builds and the pinned guest. It checks eight supplied-buffer failures
from `Kernel/StrPrint.HC`, producing the same exact 57 normalized bytes:

```text
FM errors FF
FM bytes FF
FM stack FF
FM queue FF
FM DONE
```

Each case compares all 128 destination bytes after catching `StrPrint`.
The expected buffer contains only the bytes already written before the
missing argument; the untouched suffix remains `0x5A`, without a
synthetic zero value or NUL terminator.

| Call | Bytes present before the unchanged suffix |
| --- | --- |
| `StrPrint(buf,"%d")` | None |
| `StrPrint(buf,"pre%d")` | `pre` |
| `StrPrint(buf,"ok=%d;bad=%d",7)` | `ok=7;bad=` |
| `StrPrint(buf,"left%*d")` | `left` |
| `StrPrint(buf,"left%.*f")` | `left` |
| `StrPrint(buf,"left%*.*f",8,2)` | `left` |
| `CatPrint(buf,"/%d")`, initially `saved` | `saved/` |
| `StrPrint(buf,"list=%Z",0)` | `list=` |

These cover missing value, width, precision, and list-name arguments.
The append case overwrites the old terminator with `/` and leaves the
following byte unchanged. Every call must throw without returning;
standalone RSP samples and both exception-chain pointers must match
before and after its try/catch. The native driver requires exactly eight
ordered `StrPrint` records. The public variadic `CatPrint` declaration
now matches pinned `Kernel/KernelC.HH`; its existing adapter is reused.
All destinations are supplied buffers. This fixture makes no claim
about the remaining lazy-versus-eager allocation behavior for NULL
destinations described in [Kernel string definitions](#kernel-string-definitions).

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `FormatMissingArgsProbe.HC` | 1,938 | `3f035734ccefe241556ce2ee22539558a9b9845ccf6faf7bf0273dd174272e9d` |
| Reference source readback, including NUL | 1,939 | `a76fb94366f0375252cea2056358e480950c459d169eebcbba5eb591b70523b6` |
| Normalized formatter trace | 57 | `561b69179752c055d8bdaf75daf6cfa6dfbdfb87678a5c8f9cf259f7aa95485d` |

```sh
build/format-missing-args-audit/TestBoot.gcc --format-missing-args-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/format-missing-args-reference
```

That command and both combined native commands above exited successfully.
The native ISOs are `build/format-missing-args-test.iso` and
`build/clang/format-missing-args-test.iso`; their results are in the same
two verified native logs. Reference text, screen, and full source-plus-NUL
readback are retained in `build/format-missing-args-reference` and its
matching `.log`, using the driver flags and VM configuration above.

Earlier captures remain available: the first color reference capture
rejected unsupported C conditional expressions in the initial fixture;
the first native color runs exposed the formatter's deferred error;
and the first formatter source runs exposed the missing typed
`CatPrint` declaration. Those failures are resolved. The final fixtures
and both final native traces match the successful reference captures.

`make test` includes both fixtures in the complete regression gate. The
pull request records the exact tested commit and the GCC and Clang CI
results.

## Compiler primitive types

`InternalTypesProbe.HC` executes unchanged as source and as a guest-built
TOSB module in pinned TempleOS and the GCC and Clang native builds. The
fixture follows Terry A. Davis's `Compiler/CInit.HC`, `AsmInit.HC`,
`PrsLib.HC`, and the scalar unions in `Kernel/KernelA.HH`. Every source
and module execution produced these 153 normalized bytes:

```text
IT table 1FFFF size 170 writable 1
IT metadata 1FFFF pointers 68
IT views 3F members 24
IT layout 3F
IT void FF stack FF
IT float 1
IT runtime F
IT DONE
```

The table check covers all 17 rows in order, their type and size fields,
and each bounded name through its NUL. It verifies the 10-byte row layout,
finds the mutable `internal_types_table` export, saves all 170 actual
bytes, changes unused name storage, then restores and compares the full
snapshot before further compilation. The reference's unused name bytes
are not required to be zero: `PrsVar.HC::PrsVarInit2` copies the fixed
eight-byte field from a temporary string, including bytes beyond its
terminator. The C++ initializer zeros that unused storage. Native host
checks separately require its exact 170-byte encoding in the packaged
and loaded compiler, one relative export, and ownership within that
module's payload.

The metadata checks inspect the listed fields of 17 base primitive
records and their 68 contiguous pointer companions, covering stars 0
through 4. They verify names, flags, raw types, widths, and selected
empty links. Six integer view classes retain raw type 10 and forward to
their scalar types; all 24 members are checked for offsets, dimensions,
effective types, and signed or unsigned reads. A fixture union forwarded
through `I16` checks a two-link chain and preserves raw type 10. These
checks do not compare every byte of each 128-byte class record. These
runs tested `24030d55f5cda28c6e4bec473fc203a61e5a501f`. At that revision,
native `PrsClassNew` used the current task's data heap instead of the
reference code heap, and initialized `last_in_member_lst` to NULL instead
of the reference's `&member_lst_and_root` sentinel. See
[Compiler class records](#compiler-class-records) for the subsequent
allocation and list-initialization checks with distinct heaps.

`I0` and `I0i` have raw type 2 and size zero; `U0` and `U0i` retain raw
type 3. Their pointer widths, direct and typed function-pointer calls,
float discard casts, and two void-to-void casts are exercised. Eight
calls accumulate distinct side effects while standalone RSP samples
remain equal. A subsequent floating operation verifies liveness.
Existing string, allocation, square-root, and definition-list functions
also run. Full `CmpFillTables`, intermediate-code tables, and complete
compiler parity remain outside this evidence.

Native `BootSourceModuleReport` uses the existing `FileWriteProbe.BIN` RAM
drive setup, executes the common source, calls `Cmp`, then loads and
executes its output. The driver requires one source and one module
completion with `checks 1`, their full traces, and the expected startup
order after Adam initialization but before `RLF_DOC` and user tasks. It
captures the generated `InternalTypesProbe.BIN.Z`; both native guests produced the same
5,232 bytes. Separate seven-case compiler-failure runs passed under GCC
and Clang with the new table checks, in
`build/internal-types-failures-gcc.log` and its Clang counterpart.

The reference transport verifies the complete source plus NUL and an
exact `B:/InternalTypesProbe.HC` file readback. The separate
`InternalTypesAOTProbe.HC` wrapper creates a project with the original
Kernel, Compiler, and Adam declaration headers, enabling extern imports
as in `Compiler.PRJ`, then includes that same verified source. This is
needed because reference `CmpJoin` starts AOT compilation from
`cmp.asm_hash`, without the terminal's declarations. After actual `Cmp`
and `Load`, the wrapper appends these rows, making the AOT trace 196 bytes:

```text
IT AOT compile 0
IT AOT load 1
IT AOT DONE
```

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `InternalTypesProbe.HC` and RAM-file readback | 10,045 | `5d378100aaf59f10988167faeddba0b8c0be232c1549ad80a5fa8e189b2153f5` |
| Core upload readback, including NUL | 10,046 | `3d31a354c72e2d29108bddf515733b4e5816247f38bc438e63ea623ac1b45474` |
| Reference AOT wrapper | 1,050 | `38a1cb89d0187cd8942ac1b59d8265a41a7afb2662141dac33a95363b06bcdd2` |
| Wrapper upload readback, including NUL | 1,051 | `2841258a6d91aa04f75ff8a58582a5b701dcafded284b6b8c5f5828dd87bb97e` |
| Common execution trace | 153 | `58e9155dc743d10c0614ab6282df824fdc49221feb5d8e79e7ee1dcca46593d8` |
| Reference AOT trace with status rows | 196 | `e4edd432ca1351a358c30a4baf55a1f6e52ae94dd3e54582e614ecf2cae9532a` |
| Native guest-built `InternalTypesProbe.BIN.Z` | 5,232 | `f830c0e5c0268d6057fc28de122a006496f9ed099f587f1d05c4778b748c13de` |

```sh
make -j4 build/internal-types-test.iso build/Linux/TestBoot
build/Linux/TestBoot --internal-types qemu-system-x86_64 \
  build/internal-types-test.iso build/internal-types-gcc-final
make -j4 BUILD=build/clang \
  CXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  HOSTCXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  build/clang/internal-types-test.iso build/clang/Linux/TestBoot
build/clang/Linux/TestBoot --internal-types qemu-system-x86_64 \
  build/clang/internal-types-test.iso build/internal-types-clang-final
g++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/internal-types-audit/TestBoot.final.gcc Linux/TestBoot.cpp
build/internal-types-audit/TestBoot.final.gcc --internal-types-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/internal-types-reference-verified
```

All final commands exited successfully. Native logs and captures use
`build/internal-types-gcc-final` and `build/internal-types-clang-final`;
reference text, screens, source readbacks, and log use
`build/internal-types-reference-verified`. Earlier attempts are retained
separately. They exposed the invalid zero-padding oracle, the missing AOT
header context and required `FileWrite` size argument, and an invalid
exact comparison of decimal literals. An isolated reference diagnostic
confirmed unchanged float return bits and FPU status across the eight
discard calls: `1.25+2.5` produced bits `400E000000000000`, while the
literal `3.75` parsed as `400E000000000002`. The final liveness check uses
`1.0+2.0==3.0`. The diagnostic also captured the reference Compiler.BIN:
its 193,792 bytes match the pinned checked-in binary at SHA-256
`3e64fe19c1a6c7eb7c7400ba6e4c56fc684612b5578722b9a7ebf495970a4bee`,
including the table export and incidental name tails.

The separate reference checkout was verified clean through the Git
Human Workflow helper before and after execution at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. The ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
All runs used QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`),
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
The reference also used the debug console and GDB on port 45362, returned
to an empty prompt after each probe, then exited and released the port.

`make test` includes the primitive fixture in the complete regression
gate. The pull request records the exact tested commit and the GCC and
Clang CI results.

## Compiler class records

`ClassRecordsProbe.HC` follows Terry A. Davis's `Compiler/PrsLib.HC`,
`PrsStmt.HC`, and `LexLib.HC` at the pinned revision. The common source
creates an extern class through `ExePutS`, completes the same record,
uses its members, then removes the owned class. Both comparison modes
use 3,072 MiB: at 512 MiB the code and data heap pointers alias, which
would not establish the allocation's ownership. Pinned TempleOS and the
GCC and Clang native builds produced these same 92 normalized bytes:

```text
CR heaps 1
CR forward FF pointers F
CR complete FF members 3
CR cleanup 7
CR heap 3
CR DONE
```

The fixture requires distinct heaps and a 640-byte class allocation
owned by `Fs->code_heap`. Before using the forward declaration, it checks
the base's empty fields and `&member_lst_and_root` tail sentinel, then
compares all 128 bytes of each of its four contiguous pointer companions.
Completing the declaration must retain the same base and create three
members on the data heap. Public `MemberFind`, declaration order, search
tree links, offsets, dimensions, and the final tail are checked. Actual
writes to a packed 13-byte object verify unaligned fields and preserve
eight guard bytes at each end. Removing the exact owned record must leave
no duplicate, restore both heap counters, and preserve RSP and exception
queue links.

These checks cover the stated base and member fields, not every byte of
their records. In particular, reference `LexLib.HC::MemberAdd` leaves an
ordinary member's `member_class_base` NULL, while the current C++ member
record retains its scalar class base. Primitive registration lifetime
and broader parser-failure cleanup parity are also outside this
comparison.

The separate native `BootClassRecordsReport` runs only after the common
source completes successfully. It creates another forward declaration,
attempts a definition that inserts a member before rejecting a negative
array extent, and requires the same record to recover its empty list and
self sentinel. A valid retry must produce the two ordered members;
deletion must restore both allocation counters. The host requires exactly
one `UnholyOS: class record recovery checks 0x00000000000000ff` line after
the source completion and before normal boot completion. This is a native
recovery regression, separate from the common reference trace.

The native startup verifier also walks each terminal's owned class table.
It requires the 17 primitive names, six integer views, and 58 runtime
classes, with no duplicates. Each class block must belong to that task's
code heap and contain the four complete pointer companions. The 81 blocks
charge 656 bytes each, so the terminal's code-heap used count must equal
53,136 bytes. Names and tables remain data-owned; idle and window-manager
tasks require empty code heaps. This checks the allocation change within
the existing full pool-coverage and startup-stack verification.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `ClassRecordsProbe.HC` | 6,671 | `e46dd44b61de331da935f31b63cca61db427769e224392e2e5d27b8d152113f3` |
| Reference upload readback, including NUL | 6,672 | `2cb67ee9958312f58f8ce1f464e854cb871c10f38b16554e727a439abdb4c601` |
| Common execution trace | 92 | `35c2c07fd3eecd0c04a10c5def0891140e4b9c79b9aea494a017ee01991f232f` |

```sh
make -j4 all build/unholyos-startup-test.iso build/class-records-test.iso
make -j4 BUILD=build/clang \
  CXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  HOSTCXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  all build/clang/unholyos-startup-test.iso build/clang/class-records-test.iso
g++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/class-records-audit/TestBoot.memory.gcc Linux/TestBoot.cpp
/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/class-records-audit/TestBoot.memory.clang Linux/TestBoot.cpp
build/class-records-audit/TestBoot.memory.gcc --class-records \
  qemu-system-x86_64 build/class-records-test.iso build/class-records-gcc
build/class-records-audit/TestBoot.memory.clang --class-records \
  qemu-system-x86_64 build/clang/class-records-test.iso build/class-records-clang
build/class-records-audit/TestBoot.memory.gcc --class-records-reference \
  qemu-system-x86_64 ../reference-media/TOS_Distro.ISO \
  build/class-records-reference
```

All three focused driver commands exited successfully. Native logs and
captures are `build/class-records-gcc` and `build/class-records-clang`;
both verify all 6,671 packaged source bytes, the exact common trace,
source completion with `checks 1`, and the recovery `ff` marker in order.
The repaired image-build logs are `build/class-records-images-gcc-fixed.log`
and its Clang counterpart. The initial image link exposed a test helper
call to compiler-private `MemberFind`; the helper now inspects its owned
list directly, while the common HolyC fixture still exercises the public
function. No new production reverse import was added.

The reference's complete source-plus-NUL readback, normalized text,
terminal screen, and PPM are retained in `build/class-records-reference`,
with the log at the same stem. The upload address was `0xacfade28`, above
the transport's previous 512 MiB limit. The shared reader now checks
each address and complete extent against the configured 3 GiB bound for
this mode; other modes retain their 512 MiB default. The entire readback
must equal the fixture plus its terminating NUL.

The separate reference checkout was verified clean through the Git Human
Workflow helper before and after execution at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. The ISO SHA-256 is
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`) used
`-machine pc -cpu qemu64 -m 3072 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
The reference also used the debug console and GDB port 45362, returned to
an empty `T:/Home>` prompt, then exited and released the port.

`make test` includes the dedicated class-record fixture and native
recovery check. The pull request records the exact tested commit and the
GCC and Clang CI results.

## Compiler function records

`FunctionRecordLayoutProbe.HC` checks a named function and a class member
with a callback signature. QEMU 8.2.2 uses `pc`, `qemu64`, 3 GiB of memory,
and one CPU for both guests. Each record lives on its task's code heap,
has 840 bytes of payload and a total allocation of 856 bytes, and exposes
all four pointer companions. Both guests print `FR layout 840 856 1 F`
for each record with the normal heap. With `HEAP_DEBUG=1` the native
guest prints `FR layout 840 888 1 F` twice. The payload stays at five
168-byte records. The two caller addresses and two links in `CMemUsed`
add 32 bytes to the allocation. The reference check always expects
856 bytes on the original DVD, even with a debug build of the driver.

```sh
make -j4 test-function-records
make -j4 HEAP_DEBUG=1 test-function-records
build/Linux/TestBoot --function-records-layout-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/function-records-layout-reference
```

The remaining captures in this section are from the original draft at
`631bd38`. The current source and AOT probe checks the allocation
against 840 bytes plus the size of the guest's active heap header.

The GCC and Clang native builds execute `FunctionRecordsProbe.HC` as source
and as a guest-built TOSB module. Its record checks follow Terry A. Davis's
`Compiler/PrsLib.HC::PrsFunNew`, `PrsStmt.HC`, `PrsVar.HC`, and
`Kernel/KHashB.HC` at
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. On Workstation, a 1 GiB
guest shared the code and data heaps, so the fixture skipped the callback
block. With 4,608 MiB and separate heaps, the stock guest stopped before
printing the results.

A smaller test declared the same four callback members, each with a
second argument defaulting to 2. TempleOS and both native builds agreed
on the four signatures, pointer levels and flags. The call `box.one(4)`
returned 42. The stock guest reached the call to `(*box.two)(4)` and
never printed its result. Compiling that helper on its own showed that
`Compiler/PrsExp.HC::PrsUnaryModifier` drops a dereference for the
member. The native compiler keeps the load through the pointer cell.
Both native builds returned 42 at all four levels. The native source and
module results below cover this difference.

Both native source runs produced these 146 normalized bytes:

```text
FR heaps 1
FR named F pointers FFFF
FR args 7
FR callbacks F pointers FFFF
FR behavior FF stack F
FR cleanup 1F heap 3
FR image F phase 0
FR DONE
```

Both loaded modules produced the same trace with `phase 1`. The source
phase checks the current functions against their JIT `CHashFun` records.
The module phase requires their raw export addresses inside the loaded
module payload and distinct from the retained JIT addresses, establishing
execution of the generated module. `BootSourceModuleReport` runs the source,
calls `Cmp`, and loads its output after the existing `FileWriteProbe.BIN`
RAM-drive setup. The host requires the full source and module traces, one
completion with `checks 1`
for each, and their order before normal boot completion. It also verifies
all packaged source bytes and captures the generated `.BIN.Z`.

Each execution constructs four fresh named functions and four callback
signatures through nested `ExePutS`. It checks 840-byte allocations owned
by the task's code heap, the empty base's self-list sentinel, and every byte
of four contiguous 168-byte companions. Argument names, offsets, types,
defaults, and data-heap ownership are checked separately. Direct calls,
typed function pointers, and callback pointers with one through four stars
must return the expected values with unchanged RSP. Removing only the owned
records and their generated code must restore both heap counters and the
saved compiler and exception links. These are selected base/member checks;
they do not compare every byte of those records or establish parser-error
cleanup parity.

The first native attempt exposed a missing typed `HashVal` declaration;
its existing raw export and adapter were already present. The runtime
headers now include the exact `I64 HashVal(CHash *tmph)` signature from
`Kernel/KernelC.HH`. The fixture also selects `_import` for `_MHEAP_CTRL`
and `_HASH_REM_DEL` under `#ifaot`, retaining `_extern` for source execution.
This records the kernel helper imports in the module while source calls
bind to the existing exports. The local RSP helper remains a module-local
assembly label.

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Common `FunctionRecordsProbe.HC` | 10,713 | `4c2cf18328fb3d14854bf1aa0188277c8053155dca35c6c5e4eb9d4a5dbb0d2e` |
| Reference `FunctionRecordsAOTProbe.HC` wrapper, comparison pending | 1,086 | `734808b845b04ef67c803ea5a36d370ea5222e18c8c2b31ef4aa202ee1cbdc72` |
| Native source trace, GCC and Clang | 146 | `852f51fc06e2ccf0225549fef49b08675506b40e3e93126ec787eda35103898e` |
| Native AOT trace, GCC and Clang | 146 | `4e2b685f19017cb3c5c63b014c409df40bbf6d137d9994e11ec40987c15daa1f` |
| Native guest-built `FunctionRecordsProbe.BIN.Z`, GCC and Clang | 5,690 | `51b64c1c84294bf42bc4d2ab830c9bbd04180e9547ab45afc3df44a18ec7ea70` |

```sh
make -j4 all build/unholyos-startup-test.iso build/function-records-test.iso
make -j4 BUILD=build/clang \
  CXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  HOSTCXX=/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  all build/clang/unholyos-startup-test.iso build/clang/function-records-test.iso
g++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/function-records-audit/TestBoot.gcc Linux/TestBoot.cpp
/mnt/c/Users/imike/Desktop/unholyos/build/input-fifo-allocation/build/clang-toolchain/usr/lib/llvm-20/bin/clang++ \
  -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/function-records-audit/TestBoot.clang Linux/TestBoot.cpp
build/function-records-audit/TestBoot.gcc --function-records \
  qemu-system-x86_64 build/function-records-test.iso \
  build/function-records-gcc-imports
build/function-records-audit/TestBoot.clang --function-records \
  qemu-system-x86_64 build/clang/function-records-test.iso \
  build/function-records-clang-imports
```

The native driver runs exited successfully in sessions 15060 and 62251.
Their capture directories contain both normalized traces, the generated
module, and serial output. QEMU 8.2.2 (`1:8.2.2+ds-0ubuntu1.18`) used
`-machine pc -cpu qemu64 -m 3072 -boot d -cdrom <iso>`, one default vCPU,
`-display none -monitor none -qmp stdio -no-reboot`, and serial capture.
Both heaps must be distinct. The reference mode uses the same memory size
and the shared bounded source-plus-NUL upload and RAM-file readback path;
no successful final reference trace is recorded yet.

A separate native cold boot of a preserved GCC standard ISO passed the
existing startup and pool verifiers without the interactive demo sequence
(session 68115). Each terminal contained exactly 424 named function blocks
and 29 callback blocks, charged at 856 bytes each, plus the 81 class blocks
charged at 656 bytes each: `453*856 + 81*656 = 440904` code bytes used.
The verifier checks the exact name inventory, owners, allocation extents,
companion records, member links, and callback signatures before requiring
that total. Both terminals had 452,608 code bytes allocated and 698,824
data bytes used within 707,072 allocated bytes. Idle and window-manager
code heaps remained empty. Existing pool coverage, startup-stack, compiler
image, handoff, interrupt, clock, and boot-drive checks also passed.

This diagnostic includes an immutable copy of the verifier and its headers
under `build/function-records-audit/heap-check-gcc-inputs/Linux`. Its input
ISO, kernel, compiler, and opcode resource were copied before execution.
The retained capture and log are `build/function-records-audit/heap-check-gcc-run`
and `build/function-records-audit/heap-check-gcc-run.log`. The preserved
standard ISO SHA-256 is
`c2cd877184f76b5bb9fbdde78227db97d99ca778d04bd9743c6f91b970a75f26`;
kernel SHA-256 is
`e04e9acd23a1f8629831367cafbd0b80ebb79fc6d01cd010b9f20a1f7259a4e2`;
compiler SHA-256 is
`ee6c2f4d24c861814cb647a108629909f73a86dd89bbcc52194a837e0abb682e`.
The diagnostic was built with GCC 13.3.0 and ran with the same QEMU settings,
without a GDB listener:

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -o build/function-records-audit/HeapCheck.gcc \
  build/function-records-audit/HeapCheck.cpp
cd build/function-records-audit/heap-check-gcc-inputs
../HeapCheck.gcc qemu-system-x86_64 unholyos.iso \
  0000Boot/0000Kernel.BIN.C ../heap-check-gcc-run
```

`make test` includes `test-function-records`. The full regression and
matched reference source/AOT comparison remain pending for this increment.

## Linked lists and queues

`ListUtilitiesProbe.HC` exercises Terry A. Davis's
`Kernel/KDataTypes.HC` functions against the pinned TempleOS guest and
UnholyOS. Both native builds and the reference produced the same trace:

```text
LU linked 7F
LU queue 7F
LU DONE
```

The fourteen checks cover empty lists and queues, counts, allocator-inclusive
sizes, independent copies of differently sized nodes and the queue head,
payload bytes, forward and backward links, default and explicit task
arguments, and the original heap usage after deletion. The copied
allocations remain independent of the source nodes. Allocation exhaustion
and arbitrary invalid pointers were not compared.

The source is 3,774 bytes with SHA-256
`01bd183df0ca08c7077ee790d11a541346a76c0f4c2f11cd31ce86ec7df76b0a`.
The reference upload readback contains those same bytes followed by a
single NUL. The common 33-byte trace hashes to
`812db9506769aefa07535a2aa53483a6ee88973dd18d1d32a3fc8820cb6b782c`.

```sh
make -j4 all test-list-utilities
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 all test-list-utilities
build/Linux/TestBoot --list-utilities-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/list-utilities-reference
```

The local Clang build used the installed Clang 20.1.2 executable by its
absolute path. GCC 13.3.0, NASM 2.16.01 and QEMU 8.2.2 were used.
The driver booted each ISO with `-machine pc -cpu qemu64 -m 512 -boot d
-cdrom <iso> -display none -monitor none -qmp stdio -no-reboot`, with a
serial capture and the reference's additional debug console and GDB
connection for fixture upload. Both native tests reached the kernel and
completed the HolyC probe. The reference returned to its empty
`T:/Home>` prompt. The native images are
`build/list-utilities-test.iso` and `build/clang/list-utilities-test.iso`.
The standard ISOs also built successfully. The focused test runs as part
of `make test`.

## Drive, filename and directory services

The storage-service fixture suite uses the pinned TempleOS reference and
the native GCC and Clang guests. Each executed all three HolyC files in
order, yielding the same result lines:

```text
Drive services 7FF
Path names 7FFF
Directory services FFF
```

The 38 checks cover drive letter aliases, type and signature validation,
remapping, drive selection, writable checks, default arguments, color
tables, model/serial extraction, record layouts, extensions, filename
validation, overlapping name buffers, relative and absolute paths,
compressed suffixes, cluster and parent lookup, recursive sorting and
flattening, and tree ownership.
The ATAPI record is absent in both guests. The separate native FAT32
read probe checks actual ATA identity retention and reports `1FFF`.
The reference uses the original system-export addresses through typed
function pointers where a private symbol has no typed public declaration.

| Fixture | Source bytes | SHA-256 |
| --- | ---: | --- |
| `DriveServicesProbe.HC` | 3271 | `f2515f32bb67979e4e8b4bb753270c07e485ad8a71d7e37d624ecec2252451f3` |
| `PathNamesProbe.HC` | 4310 | `14811e705d987fe4e7bb85ecc3e4b243da2d172f3f80bd68881a803c9567ab53` |
| `DirectoryServicesProbe.HC` | 4637 | `6a22ddc4c755e60e4ddacaa2b47163aca70833fd9dc70eedc9a90bf38730eb6a` |

The reference driver verifies each uploaded source plus its terminating
NUL. The native driver verifies the packaged bytes and source execution
cleanup. The three concatenated result lines hash to
`6ef87324f669c7c1f70779085bbda35479402497e0ae217c4fe64539e4c793cd`.
The comparison checks the result lines, not the preceding directory
creation and deletion diagnostics; full serial and terminal captures
are retained in the evidence directories.

```sh
make -j4 all test-storage-services
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 all test-storage-services
build/Linux/TestBoot --storage-services-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/storage-reference-verified
```

GCC 13.3.0, Clang 20.1.2, NASM 2.16.01 and QEMU 8.2.2 were used.
The local Clang build used the installed Clang 20 executable by its
path. Both native images built and booted with the same `pc`, `qemu64`,
512 MiB, one-vCPU DVD boot configuration as the reference. The reference
ISO hashes to `3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
Evidence is in `build/storage-native-probes-final`,
`build/storage-native-clang-verified` and `build/storage-reference-verified`.
`make test` includes the new focused suite and existing filesystem
regressions. The drive report's full interactive rendering, removable
media handling, lock and cache semantics remain unverified.

## Cluster and directory-entry services

The two cluster fixtures execute the same HolyC source in native GCC and
Clang guests and in the pinned TempleOS reference. All three produce:

```text
Cluster entry FFF
FAT32 cluster entry 7FF
```

The 23 checks cover RedSea extent allocation and bitmap updates,
cluster-to-block arithmetic, partial reads and writes, FAT32 fragmented
chain traversal, contiguous allocation and extension, both FAT copies,
directory publication, preserving and releasing replaced chains,
directory growth and cleanup. The fixtures verify the false return from
successful `DirNew` calls and check the resulting entries and data.

The UnholyOS-only `ClusterLockProbe.HC` checks that a failed RedSea
cluster read releases the lock it acquired and preserves a lock held
by the caller. Both checks set bits in the `Cluster lock 3` result.

| Fixture | Source bytes | SHA-256 |
| --- | ---: | --- |
| `ClusterEntryProbe.HC` | 3191 | `fd1f576517e47692ff203a77d4db96210413e0852994e8629ec67f0d961c27a6` |
| `Fat32ClusterProbe.HC` | 3145 | `baea41761247bc90c17f1f98c11708b1a0ce9757062eb91118fae715b41146c0` |

The FAT32 fixture mounts the primary IDE disk if it is not already
mounted, and uses a disposable QEMU snapshot of the generated writable
image (SHA-256
`9e458aed28c8cddcada016e182a64135a07b086bdd351de9ddf91a60bc55568e`).
The reference upload is checked byte-for-byte including the terminating
NUL, and native execution checks the packaged source and cleanup.

```sh
make -j4 test-cluster-entry
make -j4 BUILD=build/clang CXX=clang++-20 test-cluster-entry
build/Linux/TestBoot --cluster-entry-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/cluster-reference
build/Linux/TestBoot --fat32-cluster-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/fat32-writable.img \
  build/fat32-cluster-reference-mounted
```

The focused native and reference runs used QEMU 8.2.2, `pc`, `qemu64`,
512 MiB and one vCPU. The native builds used GCC 13.3.0 and Clang 20.1.2.
The focused tests are included in `make test`. They cover supported
operations, not full equivalence under device errors or concurrent access.

## Block cache and task-owned drive locks

The pinned reference DVD configuration sizes the cache with
`Scale2Mem(0x80000,0x8000000)` bytes. Native boot allocates the controller,
block records and compact hash table from Adam's data heap. The
two fixtures print the same results in all three guests.

```text
Disk cache FFFFF
Cache wrap 3F
```

The first 20 checks cover the disable threshold, record layout and actual
allocator capacity, hash collisions, per-drive invalidation,
prefix/suffix hits, LRU eviction and replacement, read/write caching,
lock reentry, reset, explicit release and release after a contending
child task exits. They also check I/O while the caller retains a
drive lock and zeroing across block boundaries. `DiskCacheWrap.HC`
checks a three-sector write across buckets 8191 and 0, its two neighbors,
two colliding entries and the LRU order. The sizes and SHA-256 hashes
below use the repository's LF line endings.

* `DiskCacheProbe.HC` (10313 bytes) `6ef40452b5be630228a2e10a37ddc83c254c342bf43b596f5de695ddc249d4d3`
* `DiskCacheWrap.HC` (1901 bytes) `b43231d16a4bdce21d27cdd0532ee4eff11f224e958b9c867052aef075c4ff0f`

The reference read-back includes the terminating NUL, and native
execution checks the packaged source.

```sh
make -j4 test-disk-cache
make -j4 BUILD=build/clang CXX=clang++-20 test-disk-cache
build/Linux/TestBoot --disk-cache-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/cache-reference-final
```

The focused runs use GCC 13.3.0, Clang 20.1.2, NASM 2.16.01 and
QEMU 8.2.2 with `pc`, `qemu64`, 512 MiB and one vCPU. The reference
ISO hashes to `3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
See [Source layout](SourceLayout.md) for the remaining cache,
locking and device lifecycle differences.

## Direct IDE writes

The [Workstation FAT comparison](VMware.md#compare-direct-ide-writes)
runs six HolyC files against separate copies of the same test disk.
`AtaSectorState.HC` checks the raw device, the block cache, a pending
FAT edit and the FSInfo hint independently. `ATAWriteBlks` leaves the
write count unchanged. `ATAWBlks` adds one for the single block written.
`AtaWriteGroups.HC` writes a 128-sector pattern, checks it through
`ATAReadBlks` and verifies the restored bytes with a 32-sector limit.
After `FatSectorCacheNativeProbe.HC`, the on-disk allocation hint is
4096 and the drive still has 18. `FatSectorRestore.HC` verifies the
entire sector before restoring it, then reads it back through ATA.

```text
Drive init F F DONE
ATA sectors FFFF DONE
ATA groups F DONE
FAT32 FSInfo 7 DONE
FAT sector native 25
Restore FSInfo 7 DONE
```

## Persistent FAT and RedSea bitmap sectors

`FatSectorCacheProbe.HC` runs unchanged on native GCC, native Clang
and the pinned reference. Its 18 checks cover 512-byte sector
contents, the 4095/4096 bitmap and 127/128 FAT entry boundaries,
selector 0/1/3 flushes, same-index copy selection, and physical
visibility of allocation/free operations. The original DVD also runs
`FatSectorCacheNativeProbe.HC`. Its name predates this comparison.
TempleOS returns `25` because a direct block write leaves the working
FAT sector and FSInfo copy alone and accepts a write under a dirty sector.
`DirectoryScanLockProbe.HC` checks listings while a writer changes two
entries in separate FAT32 sectors under one drive lock. Both native
toolchains and the reference report the following results.

```text
FAT pending FF DONE
FAT extent 7F DONE
FAT sector cache FF 3FF
Directory scan lock 7
FAT whole file extent FFFF
Stream open 7FFFF 7FFFF DONE
FAT cursor 3FFFF Cursor DONE
Copy protect 1FFFF 1FFFF DONE
MakeDir protect 3FFFFFF 3FFFFFF DONE
FAT sector native 25
```

Both DVDs run the ten shared fixtures in the same order. The native
drive guard test runs last so its deliberate changes to the FAT copies
cannot affect any of the comparisons.
With four vCPUs, the previous native code returned a mixed pair. The
current code completed all 128 scans with matching pairs. The tests use the same
disposable writable FAT32 disk (SHA-256
`9e458aed28c8cddcada016e182a64135a07b086bdd351de9ddf91a60bc55568e`)
and an isolated RAM drive. They verify that the source disk image is
unchanged. The SHA-256 hashes of `FatSectorCacheProbe.HC` and
`FatSectorCacheNativeProbe.HC` are
`7a9ffd904af1a1c3dfd424561307e2655587ed3ca98840b124b31ea8a0b38af8`
and `630b2d7cbb2889b6714c3e0f1046efe805e41966d8393171f0400dc513f361c0`.
The boot physical verifier also checks each mounted drive's cache
allocation (528 bytes including allocator overhead), its heap owner
and clean initial sector state.

`Fat32WholeExtentProbe.HC` writes three sectors across two FAT32
clusters, sets the logical size to 1,031 bytes, and closes the stream.
The whole-file read must return the original bytes, place a zero at the
logical end, and retain the remaining bytes of the third sector. The
caller locks the drive before the read and checks that the reader
released both the drive and the controller. The probe also checks
file deletion and archive reads on both filesystems.
Its SHA-256 is
`90934837adac140e55b0c56e8b56e4a6cc7a91c570ebba762dde44c1e0ca7122`.

`FatCursorProbe.HC` checks 18 properties of
[empty streams and buffered writes](FAT32StreamRuns.md#empty-streams-and-buffered-writes).
It changes one clean in-memory link within its own four-cluster file,
restores it, and compares the full file after closing and reopening it.
The native driver also requires one caught `Drv` on the empty stream.

`CopyProtectProbe.HC` checks the directory, locks and exception after
six protected copies on each filesystem. It also checks the pending
allocation sector, the source and destination bytes, and a writable
retry. The driver compares the directory and copy messages as well as
the final masks. It requires all twelve caught `BlkDev` diagnostics
from the native guest.

`MakeDirProtectProbe.HC` first checks that `DirMk` rejects an existing
directory without dirtying the allocation sector. On each drive it then
tries eight ways to create a missing directory, including a two-cluster
request and a recursive copy. Each attempt must raise `BlkDev`, release
both locks, leave the parent selected and change the expected number of
allocation entries in memory. The probe restores the sector from disk
after each attempt and retries with writes enabled. The native driver
checks all sixteen caught exceptions.

```sh
make -j4 test-fat-sector-cache
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-fat-sector-cache
build/Linux/TestBoot --fat-sector-cache-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/fat32-writable.img build/fat-sector-reference
```

GCC 13.3.0 and Clang 20.1.2 run under QEMU 8.2.2, `pc`, `qemu64`,
512 MiB, one vCPU. See [Source layout](SourceLayout.md) for native
protective differences and remaining lifecycle work.

## Drive and block device lifecycle

The same `StorageLifecycleProbe.HC` runs under native GCC, native
Clang and the pinned reference, with 13 matching checks:

```text
Storage lifecycle 1FFF
```

The checks cover enabling and disabling a drive, raw access while
disabled, cache invalidation, disk change, drive and block device
deletion and slot reuse. [DriveAliases.HC](../Linux/Fixtures/DriveAliases.HC)
maps a caller-owned record before setting its signature, toggles a
locked drive with pending writes, and reads a resident file across
a change of state. `StorageLifecycleNativeProbe.HC` checks `BlkDev`
and `Drv` exceptions during teardown, the pending write, alias cleanup
and preservation of borrowed RAM.

```text
Drive aliases 3FFF DONE
Storage lifecycle native 1F
```

Native media verifies the packaged fixtures against their source files.
The `StorageLifecycleProbe.HC` SHA-256 is
`783f77690f39103a479c8b0f09a40046880b379f4ca658e8c2dd67c749d08b46`;
the `StorageLifecycleNativeProbe.HC` SHA-256 is
`759c75339e75ca11351e6f8250343da419fd5447d8787f2a15bc4ca1d68cdac8`.

```sh
make -j4 test-storage-lifecycle
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-storage-lifecycle
build/Linux/TestBoot --storage-lifecycle-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/lifecycle-reference
```

All three focused runs exited successfully with GCC 13.3.0, Clang
20.1.2 and QEMU 8.2.2, `pc`, `qemu64`, 512 MiB and one vCPU.
The test also runs `WholeFileReadProbe.HC` on each system. It checks the
null result, zero size and attributes, and the missing-file message.
A writer changes the RedSea directory entry and payload under one drive
lock. A reader checks that the size and contents agree on every one of
1,024 reads. All three systems report `Whole file read 7`.

`DrivePathExceptionProbe.HC` checks invalid drive paths in `Cd`,
`FileRead`, `FileWrite`, `FilesFind`, `Del`, `DirMk`, `Dir`, `IsDir` and
`DirFile`. It also checks `DirCur` with a task whose current drive is null
or has an invalid signature.
The pinned TempleOS source raises `Drv` through `Let2Drv` and
`DirContextNew`. The guest adapters now raise after releasing temporary
native resources. Native C++ callers retain their failure returns.
`FileFind` and `FilesFind` with `FUF_SINGLE` still return false or null.
The probe also checks the untouched file-read output arguments, current
directory after each exception, and the silent flag left set by `IsDir`
and `DirFile`. `DirCur` falls back to the calling task's drive when the
supplied task has no drive, as `Drv2Let` does in the reference.
GCC 13.3.0, Clang 20.1.2 and stock TempleOS on QEMU 8.2.2 report
`Drive path exceptions 3FFF`. The probe adds the live
`offset(CMemUsed.start)` for each allocation left behind by the throw.
This checks the same payloads with 16-byte and 48-byte headers.
Both native builds also check all ten
`Drv` diagnostics. The stock case can run on its own:

```sh
build/Linux/TestBoot --drive-path-exception-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/drive-path-reference
```

The whole-file case can also run independently with
`--whole-file-read` or `--whole-file-read-reference`, using the same
images and arguments as the file-write case below. One stock lifecycle
run stalled after creating `B:/WholeRead`; a fresh full stock run passed
all eight reference probes without changing their sources. The intermittent
stall's cause has not been established.

`WholeFileExtentProbe.HC` checks the same whole-sector behavior on RedSea,
including a resident file's cold read and the subsequent logical-length
cache hit. It also checks the four directory-component diagnostics for
missing or invalid intermediate directories, followed by the final
file-not-found message, with the caller's current directory unchanged.
The low six bits cover these cases. The remaining bits check lock
ownership and directory restoration for direct reads, compressed
aliases, parent searches, missing files and resident hits. With
interrupts disabled at the root of B:, the task switch counter advances
by two for an exact read, four for a second attempt with `.Z` and zero
for a resident hit. A cached read leaves a vanished working directory
alone. A disk read tries to restore it and reports the missing name.

The original DVD reports `Whole file extent 1FFFF`. With the expanded
probe and runner, the Clang build of `9a958e62` reported `11C3F`.
The fixture SHA-256 is
`14ffe78d7addb55463814cd8ddf94395c7fdc0c74edc96e1a33da34a4fe46f47`.

```sh
make -j4 BUILD=build/gcc test-storage-lifecycle test-fat-sector-cache test-storage-services
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-storage-lifecycle test-fat-sector-cache test-storage-services
build/gcc/Linux/TestBoot --whole-file-extent-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/whole-file-extent-reference
```

`FileFindOrderProbe.HC` places a RedSea file before a directory of the
same name on disk. A lookup with no type filter returns the file.
`FUF_JUST_DIRS` and `FUF_JUST_FILES` select their respective entries.
A lookup with both flags returns false. All three systems report
`File find order F`.

`FileNameDiagnosticProbe.HC` checks the order of invalid-name messages
for direct and parent lookups, a successful alternate after a rejected
name, and suppression under `Silent`. The reference and both native
builds report `File name diagnostic 1F`.

`FileWritePathProbe.HC` checks directory context and file-name diagnostics,
then rewrites plain and compressed resident files. It verifies the original
hash entry, its use count, the replacement bytes, and removal of the cache
entry on a nonresident rewrite. GCC, Clang 20 and the pinned stock ISO all
reported `File write path 7FF` on the original eleven checks.

The expanded probe also checks Adam's heap ownership, allocation length,
bytes beyond the logical end and independence from the caller's buffer.
It exercises insertion, replacement and removal after the filesystem
rejects a leaf name, then checks that a failed directory change leaves
no cache entry. The previous Clang kernel at `47483fb0` reported
`File write path 816FFF`. The stock DVD reports `File write path FFFFFF`.
The expanded probe's SHA-256 is
`b40e4f989f5afb55427e3aaa56951c7f75a0e23ad1e1a4418c0290f58919b6fe`.

[ResidentFallback.HC](../Linux/Fixtures/ResidentFallback.HC) follows
`Kernel/BlkDev/DskFile.HC::FileRead` through both spellings of a file.
When `Spell.TXT.Z` is resident, a request for `Spell.TXT` finds the
resident archive before the plain disk file. This remains true after
`Del` removes the archive. Writing a new nonresident archive clears the
hash entry. Both VMware guests printed `Resident spellings FF DONE`.
Run `make test-storage-services` or use `--storage-services-reference`
to repeat these checks.

[WholeFileFull.HC](../Linux/Fixtures/WholeFileFull.HC) creates a new
1,024-sector RAM disk for each failed write. It tests `FileWrite` and
the direct RedSea and FAT32 calls, contiguous files and resident files.
The V5.03 DVD and UnholyOS printed `Whole file full FFFFFFFF FFFFFFFF DONE`
in VMware. Each retry reused cluster 4. A failed contiguous allocation
left the FAT slots free. The ordinary allocator linked clusters 5
through 974 and left the last link pointing at the free slot 4.

`ResidentFileNativeProbe.HC` catches `Drv` on both resident and
nonresident replacements. It checks that the name has disappeared from
disk while the resident copy retains its old bytes. It then recreates
the file and checks that a disk read repopulates the cache. A second
task repeatedly rewrites plain and compressed files while the reader
checks each version's bytes, size and terminator. Both GCC and Clang 20
report `Resident file native F`.

The individual probe can also be run without the other lifecycle cases:

```sh
build/Linux/TestBoot --file-write-path qemu-system-x86_64 \
  build/storage-lifecycle-test.iso build/file-write-path
build/Linux/TestBoot --file-write-path-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/file-write-reference
```

`KernelHelpersProbe.HC` calls `StrPrintHex`, `MPrintDate`,
`MPrintTime`, and `EdLiteFileLine` directly from HolyC. It checks the
hex write extent and return pointer, midnight rollover and a negative
year, and a raw editor link that opens the second line of a file.
TempleOS, GCC, and Clang report `Kernel helpers FF`.

These checks do not establish safe teardown with arbitrary open streams;
file-backed device lifetime is tested separately below.

## File-backed RedSea mounts

Two unchanged HolyC probes run on both UnholyOS and the pinned TempleOS
distribution: `FileBackedRedSeaProbe.HC` (3868 bytes) and
`FileBackedRedSeaWriteProbe.HC` (5155 bytes). They exercise default filename
resolution, image geometry, contiguous reads, creation and formatting of
a writable image, file and directory mutations, raw block writes and
unmount/remount persistence. The results match:

```text
File backed RedSea 1FF
File backed RedSea write 7FF
```

[`ImageMountErrors.HC`](../Linux/Fixtures/ImageMountErrors.HC) exercises
the same failures and retry on both guests. The VMware check also reads
the two error messages and the three short-image traces from the
serial logs. `FileBackedRedSeaNativeProbe.HC` adds eleven checks for
native lifetime and cache safeguards.

```text
Image mount errors FFFF DONE
Mount frames 3FFF DONE
File backed RedSea native 7FF
```

The read and write fixtures have SHA-256 hashes
`bf04f3147fa7d39bc2b3e42637e34bb508e651500ba942ab535565e78ae9092f`
and `d84ed801d391010fd7b68540d5d47108ec3ba8e3f3678ea9393998bfe8c086ce`.
The mount error and native fixture hashes are
`b616e15cae9807294601d10f7e0177efb0632f725556f0d1dec2d1fd2c249270`
and `e27ebd21b416424f36c130b35ff91e7b946dd0a4807c5c0153bfe0da76bd3829`.

```sh
make -j8 test-file-backed-redsea test-storage-lifecycle test-cluster-entry test-disk-cache test-fat-sector-cache
build/Linux/TestBoot --file-backed-redsea-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/file-backed-reference
```

The local GCC 13.3.0 and reference runs passed with NASM 2.16.01 and
QEMU 8.2.2, `pc`, `qemu64`, 512 MiB and one vCPU. The native boot media
is `build/file-backed-redsea-test.iso`. The fixtures establish the tested
RAM-backed image operations, not FAT32-backed image or full lifecycle
parity. See [Source layout](SourceLayout.md) for remaining differences.

## Typed optimizer passes

`OptimizerProbe.HC` (1247 bytes, SHA-256
`71a710366fe1334a75cff1685137061f7a7ac78bf17b3413d31a56d259771524`)
exercises integer and binary64 constant arithmetic, immediate operations,
signed and unsigned shifts, chained comparisons, short-circuit branches,
side effects, narrow arithmetic and pointer indexing. Both native compiler
builds and the pinned reference produced `Optimizer probe 3FF`.

The separate `OptimizerAOTProbe.HC` guest compiles the same source and loads
the resulting module without first executing its JIT definitions. GCC and
Clang both produced:

```text
Optimizer AOT compile 0
Optimizer probe 3FF
Optimizer AOT load 1
```

The host intermediate-code probe checks 43 transformations and retained
operations under each toolchain. The existing expression and function probes
retain their recorded result hashes; the unmodified `ClassMeta.HC` also runs.

```sh
make -j6 test-optimizer
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-optimizer
build/Linux/TestBoot --optimizer-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/optimizer-reference
```

The source comparison uses QEMU 8.2.2, `pc`, `qemu64`, 512 MiB and one vCPU.
Native AOT execution is tested separately; reference AOT and instruction-byte
parity are not established by these checks. See [Source layout](SourceLayout.md)
for unimplemented optimizer stages.

## Register allocation

`RegisterAllocationProbe.HC` (2,480 bytes, SHA-256
`be0e0942cf688b77156d2b6d959484e788d0e57bc11aafe67ba91096195b2538`)
checks register hints, default arguments, nested calls, escaped frame
addresses, register pressure, try/catch and static storage. The pinned
reference and both native compiler builds produced `Register allocation 1FF`
under QEMU 8.2.2, `pc`, `qemu64`, 512 MiB and one vCPU.

The same three runs produced `Narrow registers FF` and
`Reg requests FFF DONE`. [RegCallerProbe.HC](../Linux/Fixtures/RegCallerProbe.HC)
captures ten warnings before DolDoc processes their color and link commands.
It checks the caller names, four source line links, the number of callbacks
and the warning count on a direct call from HolyC. The old compiler produced
`C00`. Its counts and links matched, but all ten caller checks failed.

The native-only probe checks allocated member records and register masks,
distinct preserved registers, named R15, `noreg`, address escape,
arithmetic across calls and a store to a neighboring frame slot through
an escaped pointer. It also checks a call chain that clobbers R12 from
assembly and a callee that reads and updates the caller's frame.
Both native builds produce `Register allocation native 1FF`.
The host pass probe reports 14,776 checks across the opcode table,
register allocation, instruction encodings and clobber masks.

The separate AOT guest compiles and loads the shared source in a fresh
session. Both native builds produced:

```text
Register AOT compile 0
Register allocation 1FF
Register AOT load 1
Narrow AOT compile 0
Narrow registers FF
Narrow AOT load 1
```

```sh
make -j6 test-register-allocation
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-register-allocation
build/Linux/TestBoot --register-allocation-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/register-allocation-reference
```

The tests check execution and native allocation metadata, not reference
instruction bytes or the reference's complete register allocation policy.

## Address and right-operand lowering

`AddressFoldProbe.HC` (6151 bytes, SHA-256
`e293aae6b82fb08827218659b949de44908897270de9e5ac925788830db79789`)
checks signed and unsigned scaled loads, packed member displacements,
width-correct stores, compound-assignment evaluation order, frame updates,
comparison chains, immediate ranges and pointer increments. The initial
reference result exposed the one-byte stride for a class-pointer update
directly followed by an arrow. The expanded fixture tests all four arrow
forms, as well as ordinary full-stride updates and direct dereferences.
The pinned reference and both native builds produced `Address fold FFFF`
under QEMU 8.2.2, `pc`, `qemu64`, 512 MiB and one vCPU.

The native probe checks emitted memory and arithmetic encodings and
produced `Address fold native 1FF` in both builds. The host pass probe
passed 122 checks with GCC and Clang. Both native AOT runs produced:

```text
Address fold AOT compile 0
Address fold FFFF
Address fold AOT load 1
```

```sh
make -j6 test-address-fold
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-address-fold
build/Linux/TestBoot --address-fold-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/address-fold-reference
```

These checks establish the selected behavior and native encodings, not
reference instruction-byte equivalence or reference AOT execution.

## Stack temporary and short branch lowering

The extended `AddressFoldProbe.HC` (7378 bytes, SHA-256
`b8faebce0c77d760cdd244be0fc073b14436afe27d04b0573150ae2a4c987c01`)
adds nested integer operands, calls, division and shifts, plus forward,
backward and distant branches. The pinned reference and both native
builds produced `Address fold 3FFFF` with the same QEMU configuration
as the preceding tests. The native probe checks R9 save instructions,
used and clobbered register masks, call fallback, short conditional and
backward jumps, and a conditional branch outside rel8 range. Both native
builds produced `Address fold native FFF`.

The host tests passed 86 stack-temporary checks, 115 branch-layout checks
and the existing 122 operand-lowering checks with GCC and Clang. The
native AOT runs each compiled with result 0, produced `Address fold 3FFFF`
and loaded with result 1.

```sh
make -j6 test-opt-pass6 test-branch-layout test-address-fold
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  test-opt-pass6 test-branch-layout test-address-fold
build/Linux/TestBoot --address-fold-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/branch-reference
```

The earlier fixture hash and masks above identify the previous optimizer
batch, not the expanded source. These tests do not establish full reference
register allocation, branch selection, or instruction-byte equivalence.

## Backend intrinsics and call-aware spilling

The shared `BackendProbe.HC` (3533 bytes, SHA-256
`f130781b9fb9c8ca35a15f6ce9319586cb2b60eacb24005c18b96e4d3920caff`)
produced `Backend probe 1FFFF` on pinned TempleOS and in both native JIT
builds. It covers integer and floating intrinsics, conversions, argument
evaluation order, nested direct and indirect calls, x87 stack balance,
and positive, negative, fractional and zero power operands. The reference
lexer encodes `6.25` as `4019000000000001`, whereas `Sqr(-2.5)` produces
`4019000000000000`; the fixture asserts both rather than replacing exact
comparisons with a tolerance.

Both native builds produced `Backend native FF`, verifying typed internal
metadata (including forwarded unsigned classes), instruction signatures and
an indirect call that deliberately clobbers R9. Native AOT compiled with
result 0, produced `Backend probe 1FFFF` and loaded with result 1. The
power operation imports `SYS_POW` by name. The updated host constant-fold
probe passed 61 checks and the stack-temporary probe passed 89 checks.

```sh
make -j6 test-backend test-opt-pass012 test-opt-pass6 test-address-fold
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  test-backend test-opt-pass012 test-opt-pass6 test-address-fold
build/Linux/TestBoot --backend-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/backend-reference
```

The boot media contract now requires 44 native imports and 32 data imports
and explicitly rejects the removed native power import. These checks do not
establish full instruction-byte parity, complete reference spilling, or
cross-OS AOT loading.

The expanded intrinsic fixture is 6698 bytes, with SHA-256
`522ab9a386d4381c9475802dac582778a44d31cd81b4a230b959ef4aafefac6b`.
The same reference command now produces `Backend probe 7FFFFF` on the
pinned TempleOS ISO and both native JIT builds. The additional checks
cover previous-bit results and memory changes for locked and unlocked
bit operations across word boundaries, all four swap widths, unsigned
division with quotient writeback, serial scratch-register I/O, PCI
configuration reads, and explicit `_intern` aliases. The native probe
produces `Backend native 7FF`, including lock prefixes, immediate bit
instructions, unsigned division and immediate/variable port encodings.
Both native AOT runs produce compile result 0, the expanded shared mask
and load result 1. AOT cleanup excludes internal opcode declarations
from machine-code deallocation. These tests use a single QEMU CPU;
they do not establish SMP atomicity, every hardware port behavior, or
all reference register and memory operand selections.

### HolyC operands and number scanning

`test-backend` and `--backend-reference` share 23 source tests.
[RecordCastProbe.HC](../Linux/Fixtures/RecordCastProbe.HC) runs through
the indexed parser in the test kernel. The same source prints
`Record casts 1FF 1F DONE` through the public compiler on both DVDs.
The first mask covers nine casts and member accesses. The second covers
five checks on a two-word record, including a carry across a byte boundary.

[CompilerOperands.HC](../Linux/Fixtures/CompilerOperands.HC) uses
`ExePrint` to compile twelve functions for each of the eight signed
and unsigned integer types. It reads the length from `HashEntrySize`,
checks the used and clobbered registers and calls each function with
five sets of arguments. The 96 functions occupy 9,011 bytes in V5.03.
The test folds every length and byte into a 64-bit checksum. None of
these bodies need an address adjustment.

[LexNumbers.HC](../Linux/Fixtures/LexNumbers.HC) reads 512 lines of
decimal, hexadecimal, binary and floating-point literals. It checks
the final input pointer and line number on every pass. The three
masks check six operator-table cases, eight input cases and twelve
numeric cases. The latter change the decimal and hexadecimal bitmaps,
cross an include boundary with a digit in lookahead, split a number
at the cursor and check the characters after a literal. They also
check echo, ranges, ellipses, exponents and nonzero base prefixes.
The probe restores the maps before it resumes normal input.

```text
JIT code 9011 9445DB69E7815839 C0F3BBB07739FE41 DONE
JIT values 90903FD1C5E55503 1 DONE
Lex numbers 2361128BD1424001 1 3F FF FFF DONE
```

## CPU divide errors

`DivFaultProbe.HC` raises six CPU divide errors in HolyC functions.
It checks signed and unsigned division and remainder by zero, and
signed division and remainder overflow. The inner handler confirms
that the saved caller points to `DIV` or `IDIV` and declines the
exception. The outer handler accepts `'DivZero'`. The probe also checks
valid arithmetic, the exception queue, and the interrupt-enable flag
after unwinding.

```sh
make -j6 test-backend
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-backend
build/Linux/TestBoot --divide-fault-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/divide-fault-reference
build/Linux/TestBoot --divide-fault-aot-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/divide-fault-aot-reference
```

The native images are `backend-test.iso` and `backend-aot-test.iso`.
Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.
The expected result is `Divide fault FF` in both source and loaded
module execution, with AOT compile result 0 and load result 1.

## Interactive debugger

`TestBoot --debugger` types HolyC commands into the terminal and reads
the raw debugger screen. It enters `Dbg` with console output silenced,
checks the debugger message and help, then resumes with `G` and
checks that the previous output setting returned. The second run sets a live breakpoint, checks
that `G` asks for a step or breakpoint removal, reads `_RIP`, writes
`_RAX`, single-steps with `S`, and resumes with `G2`. The test waits for the original function to run
and checks that the breakpoint list is empty. Capture directories hold
screenshots of debugger entry, help, break, step, and return to the
terminal.

```sh
make -j6 test-debugger
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-debugger
build/Linux/TestBoot --debugger qemu-system-x86_64 \
  build/unholyos.iso build/debugger-native
build/Linux/TestBoot --debugger-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/debugger-reference
```

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Kernel bit-field helpers

`BitFieldProbe.HC` checks `BFieldOrU32` and `BFieldExtU32` across byte and
quadword boundaries, including overlap and extraction widths 0, 64, and
65. It checks that `BEqu` sets and clears the target bit and returns its
previous value. It expects `Bit field checks 3F`. Both guests use QEMU 8.2.2 with
`pc`, `qemu64`, one CPU, and 512 MiB of memory.

```sh
make -j4 test-bit-field
build/Linux/TestBoot --bit-field-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/bit-field-reference
```

## Disassembler initialization and entry points

The shared `UAsmProbe.HC` (1640 bytes, SHA-256
`7c16e3ad3a7b70eb8687accb9eb6f3e11409a5e07d7a1fddb660630c06deb797`)
produces `UAsm probe FFF` on the pinned reference and in both native JIT
builds. Its twelve checks compare decoded text, instruction lengths,
branch destinations and the full line's byte display. They include REX
registers, SIB, signed immediate formatting, RIP-relative addressing,
stack instructions and x87 operations.

The native companion produces `UAsm native 3F`. It checks the
nearest-entry decode, operand-size prefixes, 64-bit immediates, and
instruction-count and byte-range walks. Decoding a truncated final
instruction advances by one byte. The guest AOT fixture compiles with
result 0, produces `UAsm probe FFF` and loads with result 1.

`UAsmOrderProbe.HC` compares 34 decoded strings and instruction lengths
across 16-, 32-, and 64-bit modes. It covers `XCHG` operand order,
`WAIT`/`FWAIT`, signed and unsigned `MOV` forms, repeated size
prefixes, and the reference's nearest-entry choices. Both native builds
use `uasm-test.iso`. All guests run QEMU 8.2.2 with `pc`, `qemu64`,
one vCPU, and 512 MiB. The reference run uses GDB to upload the fixture.

```sh
make -j6 test-uasm
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-uasm
build/Linux/TestBoot --uasm-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/uasm-reference
build/Linux/TestBoot --uasm-order-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/uasm-order-reference
```

The compiler loader contract now includes `Ui`, `U` and `Un` among its
twelve public HolyC entry points. Operand families and source-link
formatting beyond the fixtures remain unverified.

## Assembler relocations

`make test-doc-tree` and `make run-vmware-doc` run
[`AsmRelocations.HC`](../Linux/Fixtures/AsmRelocations.HC). The fixture
checks ten assembler cases against Terry A. Davis's `Compiler/Asm.HC`,
`Compiler/AsmLib.HC` and `Compiler/AsmResolve.HC`, followed by nine
expressions from the `Compiler/PrsExp.HC::LexExpression2Bin` path.
It expects `Relocation callers 3FF 1FF DONE`.

The first four cases inspect local labels, import aliases, absolute
addresses and exports. Five more check block allocation, including a
write beyond a gap and a patch that crosses a 64 KiB boundary. The last
case checks the two references to a forward label from `DU16` and
`MOV`. The 68 heap events include expression parsing and optimization
for both operands.

The second mask covers 293 heap events during expression compilation.
The fixture checks allocation sizes, caller names, release order and
the addresses passed to `Free`. It calls the generated code for eight
expressions. For `2**5+10`, the second star dereferences address 5.
The fixture inspects the generated load, shift, addition and return
without reading that address. The companion expression
`2**&ar_factor+10` reads a variable set to 16 and returns 42.

## Directives inside assembly

TempleOS resolves assembly symbols as it reads a block. Its
`Compiler/PrsExp.HC` evaluates `$$` using the current position, and
`Compiler/AsmLib.HC` advances that position by the bytes emitted.
`AsmDirectiveProbe.HC` checks `#assert` and `#if` with an exported label
generated by `#exe`, an `@@` label, and `$$`. Its AOT path also checks
the distance to a label in the preceding assembly block.

It also checks the accumulator load and store encodings for absolute
addresses in `USE16` and `USE32`. The cases include an operand-size
override, an `FS` override, and a register-relative `MOV`. The seven
instructions occupy 30 bytes.

```sh
make -j5 all test-uasm
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 all test-uasm
build/Linux/TestBoot --asm-directives-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/asm-directives-stock
```

The fixture prints `Asm directives 3F DONE` on TempleOS at
`c26482bb6ad3f80106d28504ec5db3c6a360732c` and UnholyOS.
UnholyOS builds and loads the same fixture through `Cmp` from
`uasm-aot-test.iso`. Both systems booted QEMU 8.2.2 with
`-machine pc -cpu qemu64 -smp 1 -m 512 -boot d -display none`;
the JIT run uses `uasm-test.iso` or the pinned TempleOS ISO.

An installer probe staged Terry A. Davis's original `Compiler` and
`Kernel` sources on a writable RedSea RAM disk and ran both `Cmp`
calls from `Adam/Opt/Boot/BootHDIns.HC::MakeAll`. The first call wrote
the compiler binary and map with zero errors and warnings. The
second got past the first three layout assertions in `Kernel/KStart16.HC`.
An isolated probe traced the following diagnostic to the symbolic immediate
in `SUB BX,GET_RIP`.

## 16-bit installer assembly

`Asm16AbsoluteProbe.HC` assembles a 16-bit call and a subtraction from its
return address, emits a symbolic word, and appends a byte from a multiline
`#exe` block. The test checks all 17 emitted bytes, the two `IET_ABS_ADDR`
offsets, and the payload returned by `Load` with `LDF_NO_ABSS`, the mode
used by the kernel bootstrap. `Compiler/Asm.HC::AsmStoreNum` records
`AAT_ADD_U16` for this operand width. `Compiler/CMain.HC::Cmp` serializes
those records as offsets in the TOSB patch table.

GCC and Clang run the test through `make test-uasm` and
`uasm-aot-test.iso`. The VM settings match the directive test above.
The 16-bit operand and multiline `#exe` changes took the original
installer project through the VGA configuration block in `KStart16.HC`.
The next error occurred during the fixups at the closing brace.

## Assembly references across blocks

TempleOS gives top-level assembly labels module scope and resolves
outstanding references in `Compiler/AsmResolve.HC::AOTGlblsResolve`
after parsing the module. UnholyOS keeps the outstanding operands in the
AOT context and patches the stored payload before writing the TOSB image.
[TempleOS scoping and linkage](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/ScopingLinkage.DD)

`AsmForwardProbe.HC` checks the emitted far jump and relative branch
from a 16-bit block to a later 32-bit label, the difference between two
later labels, and the absolute relocation offset. It also loads the module
and calls later HolyC functions from standalone and inline assembly.
GCC and Clang run this fixture through `make test-uasm` in QEMU 8.2.2
with `-machine pc -cpu qemu64 -smp 1 -m 512`.

With the original sources on the installer probe's RAM disk,
`Kernel.PRJ` now parses `KStart16.HC`, `KStart32.HC`, and `KStart64.HC`
and reaches the floating-point immediates in `KMathA.HC::_SIGN`.

## Numeric assembly operands

`Compiler/Asm.HC::PrsAsmImm` evaluates operands as HolyC expressions.
UnholyOS carries the binary64 representation through assembly expressions
and uses the HolyC evaluator for floating-point operators. The assembler
continues an operand after a comma or operator when the next token is on
another line.

`AsmFloatProbe.HC` checks the `MOV` immediates, a complemented `AND` mask,
the bytes emitted by a multiline mask expression and floating-point data
directives, and the guest's decimal rounding. Both JIT and AOT run under
`make test-uasm` using the QEMU settings above.

The installer probe first reached `Fs->rip=$$;` in `Kernel/KTask.HC`
after the fixes for `KMathA.HC` and `Sched.HC`. The compiler now parses
`$$` as `IC_RIP` and emits the current instruction address in both
the kernel and ordinary HolyC code.

## Rebuilding the original HolyC kernel and compiler

Use a byte-preserving export of Terry A. Davis's TempleOS sources at
`c26482bb6ad3f80106d28504ec5db3c6a360732c` and the stock `TOS_Distro.ISO`.

```sh
make -j5 test-original-kernel-project \
  TEMPLEOS_STARTUP_ROOT=/path/to/pinned/TempleOS \
  TEMPLEOS_REFERENCE_ISO=/path/to/pinned/TOS_Distro.ISO
```

The host builds `build/original-kernel-project.iso` with the pinned sources
and stock DVD. Inside UnholyOS, the fixture stages the source files on a
writable RedSea RAM drive and runs `BootDVDIns`. It compiles the two
original projects and places the DVD kernel at `/0000Boot/0000Kernel.BIN.C`.
The original `Kernel/KCfg.HC`
reads the answers for a DVD on T, the secondary IDE master at port
`0x170`, and the default cache and kernel options. The fixed optical
drive selection works after RAM startup, when there is no DVD bootstrap
block to probe. The fixture copies the stock distribution
tree, installs the new binaries, and calls `RedSeaISO`. It calls
`BootHDIns` with the same source tree and checks the resulting
`/Kernel.BIN.C` and the RAM volume's partition boot record.

The host saves the guest's ISO as
`build/original-kernel-project/guest-build/Rebuilt.ISO.C` and compares the
two RedSea directory entries byte for byte against the binaries from
`Cmp`. It then mounts the rebuilt disc in place of the seed disc and
calls `BootRAM` on the newly compiled kernel. A separate TempleOS VM
cold-boots the rebuilt disc and reboots into the same kernel.
The stock and rebuilt DVDs also boot in fresh QEMU 8.2.2 VMs with
identical settings. This command starts the rebuilt DVD.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -boot d \
  -cdrom build/original-kernel-project/guest-build/Rebuilt.ISO.C
```

The automated driver runs headless with QMP. Both projects compile with
zero errors and warnings. Both DVDs reach `T:/Home>`, load the AutoComplete
dictionary, evaluate `6*7` to `42`, and report `0 1 1` for drive
writability, `/Tmp`, and `/Tmp/ScrnShots`. Both RAM boots report source
2, block 0, the captured kernel's compile timestamp, and a HolyC
result of 42. The driver saves the serial log, terminal text, and
screenshots under `build/original-kernel-project/`.
This test covers compatibility with the original HolyC build workflow.
The full UnholyOS guest rebuild is tracked in [Development](Development.md).

## Running the original distribution script

UnholyOS ships Terry A. Davis's `Misc/DoDistro.HC` unchanged as
`/Misc/DoDistro.HC.Z`. Run it from a writable drive containing the original
TempleOS distribution tree. Its `MakeMyISO` rebuilds the original HolyC
compiler and kernel and writes `/Tmp/MyDistro.ISO.C` on that drive. The
script removes any existing `/Distro` tree and replaces that ISO.
[Pinned DoDistro.HC source](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Misc/DoDistro.HC)

```sh
make -j5 test-original-distro TEMPLEOS_REFERENCE_ISO=/path/to/TOS_Distro.ISO
```

The driver uses the same stock tree in UnholyOS and TempleOS. It copies
that tree onto a 96 MiB RedSea RAM drive in each VM, removes the two
existing binaries, and seeds an old `/Distro` tree and ISO. The driver
runs `ExeFile2` from each system's HolyC terminal. The UnholyOS VM reads
the script from its seed DVD. The driver uploads the pinned script to
TempleOS because the stock DVD uses a shifted space (`0x1F`) in the
configuration string where the pinned source has a regular space. The
host compares both executed copies with the pinned source and compares both
new binaries with the files in the resulting DVD. It checks that the old
staging file was removed and that `/Kernel.BIN.C` stays on the writable
drive while the DVD uses `/0000Boot/0000Kernel.BIN.C`.

The build and cold-boot checks use QEMU 8.2.2. The driver boots each output
DVD in a fresh VM and checks the HolyC result `42`, AutoComplete, and the
temporary directories. The ISOs and terminal captures are under
`build/original-distro/`. This command opens the DVD built in UnholyOS.

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -boot d \
  -cdrom build/original-distro/native-build/MyDistro.ISO.C
```

## Disassembly listings

`UAsmListingProbe.HC` compiles a HolyC function from the RAM drive
and finds an instruction with a source line. It checks the link at
the start of a full listing, the instruction-only and raw modes, and
the two byte columns for a ten-byte instruction. It also saves the
DolDoc output from `U` and `Un` and checks its source link and
highlight commands. The branch tests compare a mapped source link,
the debugger's symbol format, and an unmapped destination. The range
test requests six bytes of a ten-byte instruction and checks the full
listing. The expected result is `UAsm listing 7F`.

```sh
make -j6 test-uasm
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-uasm
build/Linux/TestBoot --uasm-listing-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/uasm-listing-reference
```

The test uses `uasm-test.iso` and the same QEMU settings as the opcode
order probe.

## Disassembly operands

`UAsmOperandProbe.HC` compares 32 encodings and their consumed lengths
with `Compiler/UAsm.HC` in the pinned guest. It checks x87 stack
registers, repeated segment overrides, absolute memory operands,
interrupt names, and the extra byte after `ENTER`. Its relative
targets are printed as offsets from the next instruction so traces
from both guests can be compared.

```sh
make -j6 test-uasm
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-uasm
build/Linux/TestBoot --uasm-operand-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/uasm-operand-reference
```

The native images are `uasm-test.iso` under each build directory.
QEMU 8.2.2 runs both guests with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Function reports and disassembly by name

`FunRepProbe.HC` checks local and argument locations, values read from a
supplied frame, and a saved register overlaid on a copy of that frame.
It also checks `Uf` with a debug map and with the map removed. The
expected result is `Function report 1F`.

```sh
make -j6 test-uasm
build/Linux/TestBoot --uasm-funrep-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/uasm-funrep-reference
```

The native test uses `uasm-test.iso`. Both guests use QEMU 8.2.2
with `pc`, `qemu64`, one vCPU, and 512 MiB.

## Original Adam math source

`Adam/AMath.HC` is preserved byte-for-byte from the pinned reference
(2458 bytes, SHA-256
`3023888ca30f37c76548ffb67593a5a3d3ccbcb272205b9029081aa75adb88d9`).
The test media place it at its original path. `AdamMathProbe.HC`
includes it and exercises coordinate conversion, optional outputs,
angle wrapping, inverse trigonometry, hyperbolic functions, complex
arithmetic and polynomials, rounding and x87 control-word restoration.
The original inverse-trigonometric endpoint behavior is retained.

The shared probe (2271 bytes, SHA-256
`fde2f46aef0f3d51ba102b6763b7cee20af3c88456d4f35116d4364621089f48`)
produces `Adam math 1FFF` in GCC and Clang JIT builds and on the pinned
TempleOS distribution. Both native AOT builds produce compile result 0,
the same mask, and load result 1.

```sh
make -j6 test-adam-math
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-adam-math
build/Linux/TestBoot --adam-math-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-math-reference
```

`test-adam-startup` checks the addresses of the 16 native math entries.
`test-adam-math-native` calls the public functions from the desktop.
Its 16 input pairs cover signed zero, values on either side of one,
aliased destinations, a quiet NaN and negative polynomial counts. It
checks the returned pointers and integer overflow separately from the
512 binary64 results. Three timings for 16,384 calls to `CPoly` are
diagnostic and have no pass threshold.

The second fixture checks the result register for omitted and shared
outputs, 256 binary64 values from overlapping complex arguments and
64 pairs of magnitude and angle from the polynomials in
`Demo/Graphics/PoleZeros.HC`. It times five batches of 8,192 evaluations.
The interactive `test-pole-zeros` checks all 307,200 pixels after drawing
the magnitude, switching to phase, releasing the button and dragging a zero.

The same test resumes a sine wave from 64 amplitudes on each slope.
The stock DVD uses the original `Sup1Snd/SndMath.HC` from the first
supplemental drive with the class declaration in `SndWaveRef.HC`.
UnholyOS uses its native mixer. Each zero-sample call updates the phase,
last value and derivative without advancing into the next sample.

```sh
make -j6 test-adam-startup test-adam-math-native
build/Linux/TestBoot --adam-math-native-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-math-stock
cmp build/adam-math-stock/values.bin build/adam-math-native/values.bin
cmp build/adam-math-stock/sine.bin build/adam-math-native/sine.bin
cmp build/adam-math-stock/aliases.bin build/adam-math-native/aliases.bin
cmp build/adam-math-stock/plane.bin build/adam-math-native/plane.bin
```

These comparisons cover the selected inputs under QEMU. Other x87
control words and exceptional inputs remain untested by this probe.

## Original Adam memory inspection

`Adam/AMem.HC` retains the original 4037 bytes, SHA-256
`b1f64f5775feab9138eba3cafaa5bb959dd4f40497e50357d7cd04be3614e0e8`.
The host verifies these bytes in both test ISOs. The shared
`AdamMemProbe.HC` (2406 bytes, SHA-256
`6f925070f7488d6ec713d98830c964e9a017b26e45f9a63bea73953baa3d8eb1`)
checks heap layouts, task allocation and usage accounting, real
free-list traversal, membership before and after allocation,
caller-held locks, interrupt-state preservation, invalid task
rejection, and allocations in both task heaps. At 512 and 3072 MiB,
the reference and both native JIT builds produce `Adam memory FFF`.
Both native AOT builds at both sizes compile with result 0, produce
the same mask and load with result 1.

```sh
make -j6 test-adam-mem
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-adam-mem
build/Linux/TestBoot --adam-mem-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-mem-reference
build/Linux/TestBoot --adam-mem-large-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-mem-large-reference
```

Run the reference probes serially because the reference GDB injection
uses a shared port. These checks cover the non-debug heap layout on
one CPU. Debug heap integrity and simultaneous allocator activity on
multiple processors need separate tests.

`test-adam-heap` calls the desktop entries without including the HolyC
implementations again. It checks live allocations and two private heap
records. The latter let the probe test the end of a block, an entry in
the wrong free list and a caller-held lock without changing the running
allocator's lists. Three 40-byte entries in bucket five produce
`028:00000078`. The code and data free lists print `123, 456,` in that
order. The 24 checks also cover the RAX values visible after a successful
`HeapRep`, a callback, silent output and empty calls.

```sh
make -j6 test-adam-heap
build/Linux/TestBoot --adam-heap-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-heap-reference
```

The desktop probe uses the active task's types and functions. Compiling
it as a standalone project requires declarations. Stock `Cmp` rejected
the initial `I64` declaration in a standalone trial. UnholyOS accepted
it and stopped at `IsInHeapCtrl`. The separate AOT test above includes
the original `AMem.HC`.

## Original Adam task reporting

`Adam/TaskRep.HC` retains its original 784 bytes (SHA-256
`ef515dba6bb49ee63ff3d44a8e5f1fc6c2092f586edd9ca738414f04195fe978`).
The probe includes the unchanged memory and task-report sources.
It spawns a parent and child, saves the report from a real DolDoc,
checks CPU ownership, task ordering, the child address in its Kill
link, actual allocation and flag values, restoration of the interrupt
flag, and eventual task cleanup.

`AdamTaskProbe.HC` (1771 bytes, SHA-256
`cf95cff0c4304f1bde4ebfa7929dc0594a4f16c8f2e6f6774ebcea2f80011f36`)
produces `Adam tasks FF` in GCC and Clang native JIT builds and on
the pinned TempleOS distribution. Both AOT builds compile with result
0, report the same mask and load with result 1. The host verifies
the original source bytes inside the test media.

```sh
make -j6 test-adam-task
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-adam-task
build/Linux/TestBoot --adam-task-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-task-reference
```

The source probe uses one CPU. `test-task-report` runs the desktop
implementation on one and four CPUs. It checks each CPU heading, follows
the link for the child it created and checks the next report for removal.

### Heap log

`make test-heap-log-native` runs the installed heap logger on the DVD
with one and four CPUs. `Linux/Fixtures/HeapLogNativeProbe.HC` checks
the two allocator callbacks, all five caller addresses, aligned blocks,
heap selection and shutdown. The probe keeps 4,097 blocks live at once
to force at least one collision, then frees alternate blocks and checks
the queue links and the remaining entries.

The report test allocates 48 blocks of 64 bytes at two call sites.
It checks 48 address rows, groups of 32 and 16 blocks, and totals of
3,072 bytes before freeing 47 blocks and 64 bytes afterward. Return
addresses and the names of deeper native frames can differ between
builds. Compare the 160 bytes of results in `checks.bin` and inspect
the DolDoc links in `report.bin` separately.

```sh
make -j6 test-heap-log-native
build/Linux/TestBoot --heap-log-native-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/heap-stock-1 1
build/Linux/TestBoot --heap-log-native-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/heap-stock-4 4
cmp build/heap-stock-1/checks.bin build/heap-log-native-1/checks.bin
cmp build/heap-stock-4/checks.bin build/heap-log-native-4/checks.bin
```

### Memory report

`test-memory-report` boots the distribution DVD on one and four CPUs.
It checks the nine entry addresses from `Adam/Opt/Utils/MemRep.HC`.
`Linux/Fixtures/MemRepNativeProbe.HC` runs 64 cases with different
stack chains, TSS stacks, waiting and completed jobs, and auxiliary
strings. It also checks invalid tasks and the interrupt and job lock
flags. `MemoryFrames.HC` checks the full return register and the
caller chain from a task's own `AutoCompleteSize`. It also raises an
exception from that callback. The same fixture totals six tables with
1 to 2,048 buckets, including empty buckets and repeated keys.
The last test checks both genuine tasks and records with the wrong
self pointer or signature, then verifies stack cleanup. The success
lines are `Memory frames FF DONE`, `Hash buckets 3F DONE` and
`Report validation 3F DONE`.

Compare the 2,048 bytes in `sizes.bin` with the same cases on
Terry A. Davis's original system.

```sh
make -j6 test-memory-report
build/Linux/TestBoot --memory-report-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/memory-stock-1 1
build/Linux/TestBoot --memory-report-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/memory-stock-4 4
cmp build/memory-stock-1/sizes.bin build/memory-report-1/sizes.bin
cmp build/memory-stock-4/sizes.bin build/memory-report-4/sizes.bin
```

`report.bin` contains the saved DolDoc report padded to 64 KiB. The
driver checks each CPU heading, the fixed area link and address range,
the FPU allocation, graphics sizes and entries for a live compiler
control and a paused ODE. Task addresses and live heap totals vary
between boots.

## Supplemental debug Adam

`test-supplemental-debug-adam` assembles the seven files listed in
`Demo/AcctExample/TOS/TOSDistro.HC` under `B:/Adam` on a temporary RAM
drive. It loads the original `Sup1Distro/DbgMakeAdam.HC` as `MakeAdam.HC.Z`
with `DbgMount.HC.Z` and the five compressed Adam includes. The forward
declaration in `AExts.HC` returns `U8` and names its argument
`caller_is_prtdsk`. The debug definition returns `I64` and names the
argument `repartition`. The test checks the unused extern, return type
and argument warnings. It also verifies
that the addresses of `HeapWalk`, `TaskRep` and `Mount` change before it
calls them. The debug version of `Mount` creates RAM drive A and returns
one. The test writes and reads a file there. It leaves the normal boot
sequence in place, so this covers the Adam portion of the debug project.

```sh
make -j6 test-task-report test-supplemental-debug-adam
UNHOLYOS_SUPPLEMENTAL_MEDIA=/path/to/discs \
  build/Linux/TestBoot --supplemental-debug-adam-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/debug-adam-reference
```

## Adam startup source ownership

The standard DVD starts with Terry A. Davis's `Adam/AExts.HC`,
`AMath.HC`, `Training.HC`, `AMem.HC`, `TaskRep.HC` and `AMathODE.HC`.
The graphics includes follow in the order in
[MakeGr.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/Gr/MakeGr.HC).
After the window manager declarations, Adam loads
[`DolDoc/DocGr.HC`](../Adam/DolDoc/DocGr.HC).
The desktop boot check counted 335 original function definitions. It
checks their source links and the heap allocations for code, declarations
and line tables. It also checks that the two `winmgr` declarations refer
to the same storage.

[StartOS.HC](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/StartOS.HC)
uses one table for Adam and chains it to the assembler dictionary.
After startup a typed function or global can take the place of an
older export. [TestBootSymbols.hpp](../Linux/TestBootSymbols.hpp)
reads the original relocation values from the kernel patch table in
guest memory and the compiler on the boot DVD. It checks surviving
exports and their replacements separately. `SignI64` and `ToUpper` use
internal opcodes. On an edited test DVD a replacement must come from
an edited file and point to the start of its compiled body.

`make test-compiler-failures-adam` substitutes a private copy of
[`DocGrEdited.HC`](../Linux/Fixtures/DocGrEdited.HC) in the test DVD.
[`DocGrCalls.HC`](../Linux/Fixtures/DocGrCalls.HC) calls the four native
adapters with distinct arguments and checks the transform's output.
The test also checks that the original `PopUpColor` declaration keeps
its address. A separate malformed file checks the compiler's error
location and startup rollback.

`make test-directory-reports` checks the live table, address formatting
and equal-address lookup order. On VMware Workstation the original DVD
and both native builds printed `Utility symbols 111111 F DONE`.
`make test-doldoc-help` checks eight kernel labels without function
declarations. In both native builds the original HolyC definition,
stack adapter, C++ name and machine address all resolved to source.
See [Adam source namespace](SourceLayout.md#adam-source-namespace)
for the publication order and startup rollback.

`AdamTrainingProbe.HC` checks that `KeyMap` and `TipOfDay` still resolve
to the original `Adam/Training.HC` from a terminal. Boot inspection
compares all nine function addresses with their kernel exports and
checks the retained line tables and help headings. The
`wrong-tip-arguments` test adds an optional argument to `TipOfDay` on a
temporary DVD. Adam rejects the stack mismatch and frees the private
namespace.

`AdamODEStartupProbe.HC` checks that `ODENew` and `ODEsUpdate` resolve to
`AMathODE.HC` and that the window manager updates the original source's
`ode_alloced_factor`. The compiler failure test changes that variable to
an integer on a temporary DVD and checks that the late type mismatch
discards the source namespace and all of its allocations.

[ODEFrames.HC](../Linux/Fixtures/ODEFrames.HC) checks the caller chain
for Euler, RK4, Cash–Karp and RK5. It follows a nested slope back to
`GrUpdateTaskODEs`, throws from the solver and a worker, and records
eight allocation and release calls. The worker case calls `ODEMPTask`
inside a local handler so a throw cannot strand a remote CPU.
A separate Euler case replaces the buffers and changes the step size
and count inside the callback. A Cash–Karp slope changes those fields
on its first call. All five calls still use the saved buffers and step
size, and each reads the new time.

The same probe compares the callback times and twelve arrays for 480
RK5 steps across six vector lengths and five tolerances. On the stock
DVD, 294 steps needed another trial. The 5,265 derivative calls gave
a combined checksum of `3BAB4C66CCB0608C`. The expected line is
`ODE frames 1FFFF DONE` in `test-adam-startup` and on both VMware DVDs.
The multiprocessor tests also check each live worker's caller and the high bit of `ode->flags`.

`AdamGraphicsStartupProbe.HC` checks the source links of `GrInit1` and
`CSprite`, the packed layout, and the two 30-entry sprite lists. The
probe also calls `GrBitMap4ToBitMap8`, `SpriteQue2Sprite` and the full
nine-argument `SpriteSetSettings` signature through the inherited declarations.
It also checks the original `CGrGlbls` layout and the published display constants.
`AdamGraphicsAOTProbe.HC` checks that UnholyOS can compile and load a
module that reads the live graphics text buffer.
The host heap check accounts for the top-level graphics statements and
confirms that the guest's `gr` declaration and the renderer use the same address.

`make test-compiler-failures-adam` also boots a private DVD with equal-length
edits to the first labels in `GrPalette.HC`, `SpriteBitMap.HC` and
`SpriteEd.HC`. It reads the three defines from Adam's task, checks each
copy and indexed string, and compares six function addresses with their
HolyC line tables. The ordinary boot test checks that the original files
use native callers and writable literals in the kernel and compiler.

`AdamTextBaseProbe.HC` checks all seven entry points from
`Gr/GrTextBase.HC`, including the four bindings to its assembly labels.
It covers character and string clipping, packed cells, the stop on
occupied cells, variadic output, border glyphs, and rectangle clipping.
The DVD includes the original `Doc/TextBase.DD` as `TextBase.DD.Z`.
The boot heap check also accounts for the assembled text image.

`AdamGrAsmProbe.HC` calls the five routines assembled from `Gr/GrAsm.HC`
in an ordinary terminal on both systems. It checks bit reversal and
pointer advancement for VGA scanlines, cache hits and forced writes,
four-plane packing, unsigned window coverage, and underlined glyphs
with a padded stride. The boot heap check pairs each typed function
with its original assembler label and verifies that all five addresses
belong to the retained image.

`AdamPaletteProbe.HC` checks that the original palette routines and arrays
are inherited by the terminal. It changes one standard color, checks that
device contexts read it during allocation, save, and load, then verifies the
DAC write and restores the saved palette. It also checks the default task-exit
hook and rainbow list. `AdamPaletteAOTProbe.HC` compiles and loads a module
that verifies the addresses of all three shared arrays.

`AdamDCProbe.HC` checks the device-context functions through their original
declarations. It exercises shared pixel storage for an alias, private storage
for a copy, default transform callbacks, padded depth, and a compressed GR
round trip. It also checks the two help files and the HolyC `MemSetU32`
return address, flags, and guarded writes across counts from zero to 65.
`AdamDCAOTProbe.HC` compiles the AOT branch of `AdamDCProbe.HC` and
loads the module. Its entry allocates a device context, checks the
transform callback and returns the published `GR_FILE_MAX`.

`AdamStartupProbe.HC` runs in a normal terminal without including those
files again. It checks inherited source functions, task heap accounting,
compiler option state and the no-register option, same-table symbol
purging, protected task rejection and execution of the Kill command
from the original report. It also copies, inserts and deletes a document
entry through the original declarations. GCC, Clang and the pinned
reference reported `Adam startup 3FF`.

`AdamWindowProbe.HC` calls `WinCursorPosSet`, `DocUpdateTaskDocs` and
`DrawCtrls` through the inherited Adam declarations. It uses a separate
task to check cursor placement with scroll and viewport offsets, lookups
outside the window or on hidden documents, title and border updates, and
control drawing and exception propagation. The expected result is
`Adam windows 1F F F DONE`.

[DrawCtrlFrames.HC](../Linux/Fixtures/DrawCtrlFrames.HC) tests ten paths
through `DrawCtrls` and `GrUpdateTaskWin`. It checks empty and hidden
queues, border and interior controls, a missing callback, and exceptions
in both drawing hooks. The heap log records allocations, frees and caller
names. The probe checks the window bounds, scroll, update owner and stack,
then restores the saved state and releases any retained alias. The expected
result is `Draw controls 7FF DONE`.

[MenuDrawCalls.HC](../Linux/Fixtures/MenuDrawCalls.HC) records 65 callbacks
while the pointer crosses a menu, leaves a row and returns. It checks the
selection and scan code at each call, follows the progress bar and pointer
callbacks through `WinFinalUpdate`, and interrupts a label draw. The next
draw must select the other row. The expected result is `Menu draw 1FFF DONE`.

[InputFrames.HC](../Linux/Fixtures/InputFrames.HC) changes the mouse buttons
and keyboard focus while `TaskMsg` allocates each message. It checks the
order and coordinates of the events, the target of both key messages and
the callers of all seven allocations. The expected result is
`Input frames 3FF DONE`.

`AdamAutoCompleteProbe.HC` calls the four autocomplete actions through the
Adam declarations. It checks the suffixes sent through the input filter,
index and prefix bounds, the dictionary popup heading, and the source
editor opened for `TaskRep`. The expected result is
`Adam autocomplete 3F DONE`.

`AdamDocHexProbe.HC` checks `DocD` and `DocDm` geometry and text cells, caret
placement, hex and character edits to the backing buffer, binary-resource
reference counts, and the output from `DocDump` and `DocPutLine`. The expected
result is `Adam hex 7F 3 3 3 DONE`.

`HexCallers.HC` formats a temporary RAM disk and writes a two-block file.
The heap hooks record the callers while `DocD`, `DocDm`, `DBlk`, `DClus` and
`Dump` display the live bytes. The test checks the stack, the document
calls and the disk operations, then restores the drive and directory.
Both VMware guests and `test-adam-startup` should print
`Hex callers FFFFF DONE`.

`DriveMaps.HC` interrupts the allocation of a RedSea bitmap and a FAT32
table on a temporary RAM disk. Each catch must release the drive lock
and return to the saved exception handler with the original stack.
The test traces a successful free-space query and checks the callers
of the transform, text formatter and flood-fill allocator on a 64 by 64
bitmap. Expect `Drive maps 1FFFFF DONE` from both VMware guests and
`test-adam-startup`.

`DiskFrames.HC` puts a 700-byte file two directories deep on a RAM
disk and allocates two clusters outside the file. It checks the
directory walk, repair and warning callers, then reads the file back.
Run `make test-disk-check` or the paired VMware test for
`Disk frames FFF FFF DONE` on RedSea and FAT32.

The native test also runs `DiskRepair.HC`. A RedSea entry without a
name terminator must stop repair and leave the allocation map intact.
A FAT32 orphan that points into a file must lose only its own link.
The probe checks both FAT copies and the file bytes before printing
`Disk repair 3F DONE`.

`AdamEdSpriteProbe.HC` selects Make Sprite and Abort in the resource menu
through the original `EdSprite` declaration. It checks the complete DolDoc
command and the null result on cancellation. The expected result is
`Adam sprite 3 DONE`.

The optional window benchmark puts a 32 KiB `DocD` buffer in a terminal,
waits for its last row to be visible, and measures the window update counter
during a title-bar drag. Both modes use the same one-CPU, 512 MiB QEMU guest.

```sh
build/Linux/TestBoot --window-hex qemu-system-x86_64 build/unholyos.iso build/window-hex
build/Linux/TestBoot --window-hex-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/window-hex-reference
```

```sh
make test-adam-startup
build/Linux/TestBoot --adam-startup-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/adam-startup-reference
```

The compiler failure matrix also tests a missing and a malformed
`TaskRep.HC` after compiling the earlier three sources. Both variants retain
the compiler run level, discard the private startup namespace and leave
no additional live code or data allocations. These rollback cases stop
before Adam initializes graphics or the terminal. The original-startup
images exercise the separate successful path to the Home prompt.

## DolDoc tree services

`DocTreeProbe.HC` runs in an ordinary terminal and in a freshly compiled
guest AOT module. It checks nested tree lookup and creation, replacement
and append, independent sibling contents, inclusive copy and cut,
recursive lock ownership, execution after a caught Break, and in-memory
modification without a write on read-only media. It also writes a tree
to a RedSea RAM drive, reopens it, appends a second expression and checks
the actual saved bytes and execution results. The native GCC and Clang
builds produce:

```text
Tree disk 0 1 61 1 73
Doc tree 3FF
```

The AOT runner reports `Tree AOT done` after a successful guest compile
and load. The pinned reference produced the same disk results and
`3FF` mask in its terminal.

Two more source programs run in `test-doc-tree` and the VMware document
suite. [TaskTypes.HC](../Linux/Fixtures/TaskTypes.HC) checks the symbols
of a parent, child and grandchild. The child declares a class that adds
a two-byte field to an eight-byte class. Four more tasks evaluate a menu
argument, a document, an input string and a text command with only the
assembler's names behind their own tables.

[DocExecContext.HC](../Linux/Fixtures/DocExecContext.HC) checks a direct
call and a tree copy, both before and after the lexer reaches the end.
Each child raises `Break`, `Compiler`, `DocThrow` or zero. The checks cover
the compiler queue, current title, document ownership and lock. A normal
two-statement document returns 42 and leaves no allocation behind.
An empty document stays with the caller. On an interrupted command,
increasing the saved title from 7 to 143 characters costs 136 more bytes
in the task heap.

[StreamFrames.HC](../Linux/Fixtures/StreamFrames.HC) runs 42 cases
across `ExePutS` and `ExePutS2`. Each child checks the stream depth,
saved hash contexts, task title and heap use. In a nested block the
outer `#exe` consumes the generated expression and returns zero. A
single block passes the same expression to the caller and returns 7.

The VMware probe runs during Adam startup. Six calls to `StreamPrint`
lack an argument. Each child needs Adam to accept a job before its
handler can run. The probe serves those requests while it waits for
the child. In the terminal, Adam is already serving jobs.

The VMware check reads all six fields of each log entry. It expects
`StrPrintJoin`, `StreamPrint`, `StreamContextCall`, the address of the
generated statement, `ExeCmdLine` and `PrsStreamBlk`, in that order.
The address and offsets depend on the build.

[PrintFrames.HC](../Linux/Fixtures/PrintFrames.HC) checks eight
missing arguments through twelve kernel and compiler entry points.
It counts the `StrPrint` exceptions, first frames in `StrPrintJoin`
and call chains that lead back to the test function. The fourth count
covers an unpadded `%X` with zero, 15 and the signed limits, followed
by 18 positions of a 16-digit field across the end of the buffer.
The last count checks that a failed `KeyDescSet` leaves both the old
description and the handler address intact.

The VMware and terminal checks expect these lines.

```text
Task types 1FF FF 10 18 1F DONE
Doc execution 7FFFF DONE
Stream context 3FFFFFFFFFF DONE
Print frames 96 96 96 19 8 DONE
Key device frames FFFFFFFFFFF FFFF 3F DONE
Prompt input 3FFF FF 7FFF 3FF DONE
Job frames FFFFFFFFFFFFFFF DONE
```

The VMware run also checks `Startup stream jobs 6 DONE` and
`StreamDoc 42 1 DONE`. [StreamDocProbe.HC](../Linux/Fixtures/StreamDocProbe.HC)
injects a function with tabs, newlines and a color change through
`StreamDoc`. The function returns 42. The caller can still release the
document lock it took before the call.

```sh
make test-doc-tree
make BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-doc-tree
build/Linux/TestBoot --doc-tree-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doc-tree-reference
```

## Registry startup and demo

Adam opens `~/Registry.HC.Z` and executes its `Adam` branch before the
user terminals start. The packaged `Demo/RegistryDemo.HC` is Terry A.
Davis's original file from TempleOS revision
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. It prints
`High Score:1.23000` and `Val:1234` on its first run in both guests.
The probe then reads back the incremented value and tests branch defaults,
counts, replacement, append, execution in Adam, and saving and reopening
a compressed registry on a writable RedSea RAM drive.

The native test ISO boots with a read-only registry containing version
4.0 and message flags 123. The check requires the cached version to
match the running OS and the saved flags to survive initialization.
The pinned distribution starts with no registry file and flags 0.
Both guests report `Registry probe 7F` with their respective starting flags.

```sh
make -j4 test-registry
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-registry
build/Linux/TestBoot --registry-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/registry-reference
```

The harness boots `build/registry-test.iso` or the pinned DVD with QEMU
8.2.2 using `-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>` and
the default single CPU. It runs the source through the guest terminal.
The builds use GCC 13.3.0 or Clang 20.1.2 and NASM 2.16.01.

## Once queues and first terminal startup

The native test DVD contains a prepared `Home/Once.HC` and a compressed
registry with two queued entries. The first terminal executes that
script through `XTalk`. The Adam entry sets a flag to 21 in the Adam
task. The user entry sees that value and changes it to 42 in its own
task. The terminal reports `Once startup 2A 2 2`. The two counts show
the emptied branches. On a normal boot, the first terminal looks for
the script in the home directory and its parents.

The shared `OnceProbe.HC` creates a temporary registry on a writable
RedSea RAM drive. It checks replacement before the run-level bits
are set, subsequent append, drive override and restoration, Adam and
user task identity, repeat execution after a flush, and propagation of
a thrown exception after both branches are cleared. The native GCC
and Clang builds and the pinned TempleOS guest report `Once probe FF`.

```sh
make -j4 test-once
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-once
build/Linux/TestBoot --once-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/once-reference
```

The harness boots `build/once-test.iso` or the pinned DVD with QEMU
8.2.2 using `-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`
and the default single CPU. The configured home-script boot check
runs on the native test DVD. The pinned run checks the shared queue
operations.

## ROM and null boot sources

`make test-boot-sources` checks the low word of `sys_boot_src` with a
512 MiB PC, a DVD and a FAT32 disk in snapshot mode. Run the same cases
on TempleOS with `make test-boot-sources-reference TEMPLEOS_REFERENCE_ISO=/path/to/TempleOS.ISO`.

The native cases have separate Make targets so each can run in a free
slot. They share a read-only base disk and save screenshots under
`rom-yes`, `rom-no` and `null`. The test waits for `CmdLinePmt` and
counts key presses and releases in `kbd.cnt`. The reference test keeps
its original typing intervals.

The test changes one byte in a private copy of the loader. It leaves the
kernel, block shift and `Once.HC` intact. This tests the register handoff
from the last far jump. It does not test a physical ROM.

With `BOOT_SRC_ROM` the terminal asks whether to continue booting the
hard drive. **No** returns to Home. **Yes** calls `ExeFile("C:/Home/Once")`.
The normal DVD leaves C unmounted, so the first call reports `Except:Drv`.
After `ATAMount`, the same startup file runs the test script on C and
prints `C Once 42 DONE`. With `BOOT_SRC_NULL` the terminal reaches Home
without a question. Each case checks the block shift in RAM and evaluates
`6*7` in the terminal. The screenshots are in `build/boot-sources/` and
`build/boot-sources-reference/`.

## Startup file execution and input

`StartupExecProbe.HC` checks formatted execution, `LastFun`, extension
lookup and argument order in `RunFile` and `RunFile2`, and the two ways
the execution calls handle Break. The same probe also runs a nested
`InStr`, includes a relative `.IN` file from a RAM drive, and submits a
command through the terminal input queue. GCC, Clang, and pinned
TempleOS report `Startup exec 3F input F` and return to the prompt.

```sh
make -j4 test-startup-exec test-once
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-startup-exec test-once
build/Linux/TestBoot --startup-exec-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/startup-exec-reference
```

The harness uses QEMU 8.2.2 with `-machine pc -cpu qemu64 -m 512`
and the default single CPU for `build/startup-exec-test.iso` and the
pinned DVD.

## Stock DVD startup

`make test-stock-once` runs three fresh boots of `build/stock-once-test.iso`.
All three start with Terry A. Davis's unmodified `Once.HC` from the DVD
root. Each run checks the bytes of the script, the startup and help
documents, and all thirteen tour scripts against the pinned sources.

* `test-stock-once-decline` declines the installer and tour, opens Help
  Index with F1, and opens About TempleOS with Shift-F1.
* `test-stock-once-tour` declines installation, runs the first tour
  chapter and performs six modifier-key holds in the help pane.
  It returns to the prompt and checks AutoComplete and the dictionary.
* `test-stock-once-install` opens the installer, checks the guide and
  declines the installation and tour. The disk installation tests run
  separately.

With two Make jobs and KVM on one host, the three runs took about 9,
38 and 3 seconds in that order with both GCC and Clang. The planner
allows 10, 40 and 5 seconds respectively. The `--stock-once` driver
option still runs all three in sequence and accepts an evidence directory.

The default QEMU 8.2.2 command uses `-machine pc -cpu qemu64 -m 512 -boot d`
and one CPU. The pinned TempleOS DVD showed the same prompts and tour menu
in that configuration. The decline test runs `Seed(12345);TipOfDay;` on
the unmodified `Tips.DD` and checks the same tip about switching between
the standard and Cyrillic fonts that appears in the reference guest.

The stock startup files and documentation are by Terry A. Davis.
`Once.HC` matches blob `d8b4d0d621ed6b3ee8d3d5001b5a00815d541461` and
`Misc/Tour/Tour.IN` matches `abe48134532155e8be139c6c1a692db3acfe2738`
at the pinned revision. [TempleOS credits](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Doc/Credits.DD)

The same target runs `InputTrainingProbe.HC` after declining the tour.
It checks the three wrong-key popups, the echoed string, replayed
keyboard messages, formatted output, Esc from `InView`, and
`InSetMs` at a fixed destination. The probe also checks the old bit
and final value from `LBEqu` across two words. Both native builds
and pinned TempleOS report `Training result FF` and return to the
prompt.

`FileEditorProbe.HC` checks one-based line selection, case-insensitive
text search, case-sensitive anchors, and link conversion. The QEMU
driver types into a plain-text document on a guest RAM drive. Esc writes
the edited bytes and Shift-Esc discards the second edit. The driver
follows a DolDoc link to Help Index and dismisses the non-text warning
for a new filename. Both native builds and pinned TempleOS report
`File editor 1FF`.

```sh
make -j4 test-stock-once
build/Linux/TestBoot --training-input-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/training-input-reference
build/Linux/TestBoot --file-editor-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/file-editor-reference
```

## Keyboard output hooks and key maps

`make test-training-native` compares 256 scan codes with different
modifiers, description colors, quote escaping and 32-byte sort keys.
`TrainingNativeProbe.HC` calls the private functions through Adam's
hash table, records 128 comparisons and saves four DolDoc documents
from `Tips.DD` with seeds 12345 through 12348. The captures include
shifted spaces and link markup. The first nine descriptions link to
all nine functions in `Training.HC`. Both DVDs store `Training.HC.Z`.
The test compares the full descriptions including the compressed
filenames and source line numbers.

```sh
make -j4 test-training-native
build/Linux/TestBoot --training-native-reference qemu-system-x86_64 \
  "$TEMPLEOS_REFERENCE_ISO" build/training-stock
cmp build/training-stock/keys.bin build/training-native/keys.bin
cmp build/training-stock/sort.bin build/training-native/sort.bin
cmp build/training-stock/tips.bin build/training-native/tips.bin
```

[TrainingFrames.HC](../Linux/Fixtures/TrainingFrames.HC) runs in
`test-doc-tree` and in both VMware document guests. It checks eleven
heap calls while formatting a Ctrl-Alt-Tab description, the print
caller in `TipOfDay`, and 16 allocations and releases while saving and
restoring task settings at the root of drive B. The quote test escapes
255 double quotes and reads them back. It checks 24 heap events,
including the 289- and 593-byte requests from `SPutChar`. Three bare `%s`
fields have 145, 144 and 143 bytes. The first grows in `OutStr`, the
second grows in `StrPrintJoin` when it writes the NUL and the last fits.
The test checks all 16 heap calls. Both systems reported
`Training frames 7F 0 DONE`.

`make test-key-map` boots `build/key-map-test.iso` and runs
`KeyMapProbe.HC`. The probe checks output-hook priority and replacement,
character and string interception, and description queries against the
editor and a separate task. It invokes a Ctrl-Alt-Q handler through the
PS/2 keyboard, then checks the generated map for the guest hook and
Ctrl-Alt descriptions. The probe also checks `KbdMsEvtTime` with newer,
equal, and older mouse timestamps while interrupts are disabled.
GCC, Clang, and pinned TempleOS report `Key map probe FF`.

```sh
make -j4 test-key-map
build/Linux/TestBoot --key-map-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/key-map-reference
```

The probe uses QEMU 8.2.2 with the PC machine, qemu64, 512 MiB, and one
CPU. `make test-native-source-map` also checks the popup source links
for all 84 description sites in `Adam/DolDoc/DocPutKey.HC`. It expects
`Key targets 3F FF 84 DONE` and `Key rows 84 DONE`. Boot the two
guests prepared by `make vmware-doc` and run `make test-vmware-doc`
to compare the first result. The second check reads the translated
source lines on the UnholyOS test DVD.

## God input

`make test-god-input` boots `build/god-input-test.iso` and runs
`GodInputProbe.HC` from the terminal. The probe checks the global record
and both FIFOs, integer and hex bit order, and reads shorter and longer
than a machine word. It then empties the input FIFO, clicks the timer
dialog's OKAY button, and verifies that the dialog adds 24 bits before
the caller consumes one.

GCC 13.3.0, Clang 20.1.2, and pinned TempleOS all report
`God input 7F`. The runs use NASM 2.16.01 for UnholyOS and QEMU 8.2.2
with PC, `qemu64`, one vCPU, and 512 MiB. The test reads back the
uploaded TempleOS fixture and verifies the packaged UnholyOS fixture and
Terry A. Davis's `HSNotes.DD` against the checkout. The timer values depend
on the input event.

```sh
make -j6 BUILD=build/gcc test-god-input
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-god-input
build/gcc/Linux/TestBoot --god-input-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/god-input-reference
```

## God vocabulary

`make test-god-vocabulary` boots `god-vocab-test.iso` and runs the
same HolyC source on both guests. It hashes all 7,569 words from Terry A.
Davis's pinned `Adam/God/Vocab.DD`, including their terminators, in
the order returned at startup. GCC 13.3.0, Clang 20.1.2, and pinned
TempleOS report `8FAEDDDD52AF79FD` and `God vocabulary checks FF`.

The probe also checks a custom vocabulary on a RAM drive, cluster order,
alphabetical order with `-O`, the `FUF` error, and empty-list
behavior. It calls the F7 DolDoc handler with a controlled keyboard
timestamp and checks the inserted word. The runs use QEMU 8.2.2 with
PC, `qemu64`, one vCPU, 512 MiB, and optical boot.

```sh
make -j6 BUILD=build/gcc test-god-vocabulary
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-god-vocabulary
build/gcc/Linux/TestBoot --god-vocabulary-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/god-vocabulary-reference
```

## God song generation

`GodSongProbe.HC` calls the F6 document handler and drives both settings
dialogs through QEMU. The first uses the default rhythm. The second
selects Complex, Rests, and Six Eight. A worker feeds the same bit
sequences into both guests while the timer dialog is open.

The probe checks the resulting score byte for byte, including both
repeated phrases, the meter change, rests, dotted notes, and triplets.
It verifies that the DolDoc song task uses the score, that clearing the
document ends playback, and that the generator resets its progress
counter. Pinned TempleOS and UnholyOS built with GCC 13.3.0 or Clang 20.1.2
report `God song checks FF`. The runs use QEMU 8.2.2 with PC,
`qemu64`, one vCPU, 512 MiB, and optical boot.

```sh
make -j6 BUILD=build/gcc test-god-song
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-god-song
build/gcc/Linux/TestBoot --god-song-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/god-song-reference
```

## Bible passages and viewer

The standard DVD packages the pinned `Misc/Bible.TXT` under
`Misc/Bible.TXT.Z`. `GodBibleProbe.HC` checks the book offsets, the
last passage line, verse names across continuation and blank lines,
a verse link with a range, and line copying from the DVD and a RAM file.
It counts the book and chapter trees and checks both the direct passage
call and Shift-F7 with a fixed FIFO seed. The QEMU driver sends Ctrl-Alt-B
and Shift-Esc to open and close the viewer. Pinned TempleOS and UnholyOS
built with GCC 13.3.0 or Clang 20.1.2 report `Bible probe FFF 1252`
and return to the prompt after closing the viewer.

```sh
make -j6 test-god-bible
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-god-bible
build/Linux/TestBoot --god-bible-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/bible-reference
```

These commands use QEMU 8.2.2 with PC, `qemu64`, one vCPU, and
512 MiB. The standard DVD is `build/unholyos.iso` after `make -j6`.

## God doodles

`GodDoodleProbe.HC` feeds the same hex string to `GodDoodleSprite`
and `GodDoodle`. It checks sprite layout, the bitmap stored in
DolDoc, leftover bits, restored task settings, and the Shift-F6
description. On pinned TempleOS and on UnholyOS built with GCC 13.3.0
or Clang 20.1.2, the probe reports a 640 by 472 sprite of 302098 bytes
with FNV-1a hash `C702EBD576E52EC0` and `Doodle checks F 646`.
The QEMU driver sends Shift-F6, clicks OKAY, and checks for the
green prompt in the canvas. It sends Enter, 1, and Space before
cancelling with Shift-Esc and checking that the terminal resumes.

```sh
make -j6 test-god-doodle
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-god-doodle
build/Linux/TestBoot --god-doodle-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/god-doodle-reference
```

The runs use QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB.

## Generated help indexes

`HelpIdxProbe.HC` defines HolyC symbols and a help file in two
categories. It checks sorted headings, repeated index membership,
source links and comments, private-symbol filtering, and the
missing-topic message. It also checks `Who` ordering and
`HashDepthRep` on small hash tables. Both guests produce
`Help index checks 3FF` and return to the prompt after closing the
`HI:` report. The native run also opens and closes the
`PopUpHelpIndex` report. The pinned guest showed a blank window in
the popup comparison, so the popup result covers UnholyOS.

[LinkTargets.HC](../Linux/Fixtures/LinkTargets.HC) checks all 16 editor
link types with uppercase and lowercase prefixes. It also opens links
to RAM files and an in-memory document. An anchor is case-sensitive.
A search for the second occurrence of a word ignores case. A file can
pass `DocLinkChk` even when `Ed` cannot reach the requested line.

[EdPages.HC](../Linux/Fixtures/EdPages.HC) uses the two definitions
written by `ACReloadProbe.HC`. It checks the size of each retained page
and the dictionary use count with and without `EDF_WAS_WRITE`.
[DocLinkExit.HC](../Linux/Fixtures/DocLinkExit.HC) checks Esc, Shift-Esc
and a final action that throws. Run `make test-doc-callbacks
test-dictionary-marker test-storage-services`. The original DVD and both
native builds returned the following results.

```text
Link targets FFFF DONE
Ed pages 3F DONE
Link exit 3F 3F 3F DONE
Link check 7F 3 0 0
```

```sh
make -j6 test-help-idx
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-help-idx
build/Linux/TestBoot --help-idx-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/help-idx-reference
```

The native image is `build/help-idx-test.iso`. The reference driver
writes the same source to the RAM disk so help can read its comments.
Both run on QEMU 8.2.2 with PC, `qemu64`, one vCPU, and 512 MiB.

## AutoComplete modifier pane

`make test-stock-once` includes the original `Doc/StandBy.DD` by Terry A.
Davis on the stock DVD image. The first chapter of the unchanged tour
holds Ctrl-Alt and checks for the auxiliary-font and zoom-in descriptions.
After release, it checks that StandBy returns. Ctrl-Alt-Shift displays
the zoom-out description. The test then leaves the tour and checks that
`AutoComplete(0)` closes the pane and `AutoComplete(1)` starts it again.
These checks use the PS/2 keyboard and the rendered DolDoc text layer.

The first chapter can also run independently on either DVD. The test
keeps the modifiers down while waiting for the same command descriptions,
with up to 900 polls at 30 ms intervals. In the pinned reference,
`Adam/AutoComplete/ACTask.HC::ACTaskCtrl` calls
`Adam/Training.HC::KeyMapFamily` before reading the modifier state
again. The 256 key-description probes can each force a screen refresh.
The earlier Clang shard failure showed CTRL ALT in the status row but
the CTRL-only map in the pane. This is consistent with delayed map
generation; the local tests did not reproduce that delay.

On runtime revision `0bff6e5e00491df03e133ac47525ed12856f4b5b`,
the focused runs observed the following elapsed host seconds from
modifier injection to the required descriptions:

| Guest | Ctrl-Alt | Ctrl-Alt-Shift |
| --- | ---: | ---: |
| GCC 13.3.0 | 0.539 | 0.977 |
| Clang 20.1.2 | 0.500 | 0.963 |
| Pinned stock DVD | 0.593 | 1.032 |

All three finished the first chapter and returned to the home prompt
on QEMU 8.2.2, PC, `qemu64`, one vCPU, 512 MiB. The stock and GCC
runs used host CPU 14, and Clang used CPU 16. These are observations
on a shared host, not a latency guarantee. The guest code is unchanged.

```sh
make -j4 test-stock-once
build/Linux/TestBoot --stock-once qemu-system-x86_64 \
  build/stock-once-test.iso build/stock-once-capture
build/Linux/TestBoot --tour-help qemu-system-x86_64 \
  build/stock-once-test.iso build/tour-help-capture
build/Linux/TestBoot --tour-help-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/tour-help-reference
qemu-system-x86_64 -machine pc -cpu qemu64 -smp 1 -m 512 -boot d \
  -cdrom build/stock-once-test.iso -serial stdio
```

The regular DVD and hard-drive images start AutoComplete after opening the
terminals. `HomeSys.UCPP::StartUpTasks` follows `HomeSys.HC` by indexing the
boot drive while Adam's output is silent. A boot image can supply its own
`Once.HC` independently of AutoComplete. Small test media without the standby
document still index words and open the pane. `make test-boot-case-512` checks
the index allocations, the topmost pane and the focused terminal. It closes
the pane before reading the answer beneath it in the right terminal.
`make test-distro-boot` checks that the pane appears and that both source
and dictionary words are loaded.

`ACInit(mask)` indexes words from the matching text files. The stock test
uses a compressed file with repeated words and checks that the pane sorts
matching words by frequency. Ctrl-F1 inserts the selected suffix into the
live command line.

The source scan uses a temporary 128 KiB cache for repeated words. A miss
still uses the original hash lookup and insertion; a hit updates both
the word frequency and hash use count. The public 2,048-bucket table,
case-sensitive keys, and bucket traversal order are unchanged. The
dictionary-marker test creates a RAM text file with 2,048 distinct
generated words and three repeated, case-sensitive words. Stock TempleOS
and the GCC and Clang builds all produce `AC scan 2047 2051 2051
8D5EB8099C9CF2B3 DONE`, hashing the bucket numbers, keys, frequencies,
and use counts in traversal order.

With the same GCC distribution media and QEMU `pc`, `qemu64`, 512 MiB,
one vCPU pinned to host CPU 18, the time to the kernel serial boot marker
fell from 24.831 to 10.967 seconds. An interleaved baseline/cache/baseline
run under concurrent build load took 38.297, 18.458, and 30.935 seconds.
These are wall-clock boot measurements, not isolated hash benchmarks;
the stock DVD contains a different set of source files.

The stock test also runs the HolyC dictionary probe, searches for
`Albatros`, opens the first definition with Ctrl-Shift-0, and inserts
the final `s` with Ctrl-0. It opens the numbered definition through
`Ed("DN:Albatross,1")`. It then clicks System Keys Quick Guide in the
StandBy pane with the PS/2 mouse, opens HelpIndex, and clicks Key Map.
The test waits for `KeyMap Completed.` and closes both popups. The
reference mode repeats these checks on the pinned TempleOS DVD.

```sh
make -j4 test-stock-once
build/Linux/TestBoot --dictionary-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/dictionary-reference
```

`test-dictionary-marker` checks 32,768 lookups in a packed dictionary
with marker bytes in the definition indexes. It also checks 32,768
lookups in the installed dictionary and runs the original
`Demo/SuggestSpelling.HC` with `Albatros` as input.

```sh
make -j4 test-dictionary-marker
build/Linux/TestBoot --dictionary-marker-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/dictionary-marker-reference
```

Both DVDs produced the packed-dictionary checksum `CC2BEF5A802CB965`
and the installed-dictionary sum `2416640` with QEMU 8.2.2, `pc`,
`qemu64`, 512 MiB, and one vCPU. In two GCC comparisons pinned to the
same host CPU, the installed-dictionary loop took 125–126 ms before
the change and 107–114 ms with the wider scan.

The writable dictionary test gives both guests a private copy of the
same FAT32 disk containing the compressed dictionary. It runs `ACInit`
on that drive, tracks the `Uncompressing Dictionary` bar, and checks
that `ACDefs.DATA.Z` is removed. It reads back the 26,124,337 definition
bytes and checks the 95,293-word load.

```sh
make -j4 test-dictionary-install
build/Linux/TestBoot --dictionary-install-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/dictionary-install.img \
  build/dictionary-install-reference
```

`test-dictionary-recovery` runs `test-dictionary-retry` and
`test-dictionary-write-failure` on separate copies of the writable disk.
Both runs inject an IDE write error about 8.9 MB into
`ACDefs.DATA`. The one-time error run checks the complete dictionary and
the loaded word count. The recurring error run checks that the compressed
input remains, the incomplete output stays out of the directory, and both
FAT copies match the original allocation tables after shutdown.
[The test](../Linux/TestDictionaryInstall.hpp) also reads QEMU's
sector trace. The disk starts the file at sector 27,078 and reports
a write error at 44,556. The first run must write the failed sector
twice and continue through all 51,025 sectors. The second must stop
after the fourth attempt at that sector. Each earlier sector gets
exactly one write in both runs.

```sh
make -j4 test-dictionary-recovery
```

### Generating the Webster dictionary

`ACDictGen` reads `DICTIONARY.DD` in the current directory and writes
`DICTIONARY2.DD` there. It writes `ACDefs.DATA` and `ACWords.DATA.Z` to
`/Adam/AutoComplete` on that drive. Create that directory before running it.

The comparison booted both guests with QEMU 8.2.2, `pc`, `qemu64`, 1536 MiB,
and one CPU. The test gives each guest a snapshot of the same raw FAT32
input disk and stages the input on a 128 MiB RedSea RAM drive. It compares
the intermediate text, the definition stream, and the expanded word index.
The small fixture covers hex escapes, dollar escaping, inline tags, empty
heads, and case-insensitive sorting and duplicate handling. The comparison
uses Terry A. Davis's unmodified `Adam/AutoComplete/ACDictGen.HC` from
TempleOS revision `c26482bb6ad3f80106d28504ec5db3c6a360732c`. The regression
checks both the C++ command and the unmodified HolyC program in UnholyOS
against the captured TempleOS result.

```sh
make -j4 test-dictionary-generator
build/Linux/TestBoot --dictionary-generator-reference-check qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/dictionary-generator.img \
  build/dictionary-generator-reference
```

The full run used the archived 44,893,843-byte `DICTIONARY.TXT` as
`DICTIONARY.DD`. Its SHA-256 is
`0af00cba7414a5aa38cdc2186f958c82ea79decda1b48d8ba313d7ace42af74e`.
The C++ generator and the unmodified HolyC script in UnholyOS both matched
the TempleOS run byte for byte for the 44,785,771-byte intermediate, the
26,381,073-byte definition stream, and the 1,253,930-byte expanded word index.
Each reported 95,293 words and a largest entry of 12,031 bytes.
[Archived dictionary input](https://archive.org/download/TerryADavis_TempleOS_Archive/docs/DICTIONARY.TXT)

```sh
make -j4 all build/Linux/TestBoot build/webster.img AC_GEN_DISK=build/webster.img \
  AC_GEN_INPUT=/path/to/archived/DICTIONARY.DD
build/Linux/TestBoot --dictionary-generator-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/webster.img build/webster-reference
build/Linux/TestBoot --dictionary-generator qemu-system-x86_64 \
  build/unholyos.iso build/webster.img build/webster-cpp
build/Linux/TestBoot --dictionary-generator-holyc qemu-system-x86_64 \
  build/unholyos.iso build/webster.img build/webster-holyc
```

## Popup menus and one-time notices

`PopupProbe.HC` checks results from synchronous and asynchronous
servants, parent focus restoration, menu selection and cancellation,
form defaults, and interception of an ending popup task. It also
checks the one-time notice's checkbox, cancellation, and registry
update. The test uses a bit in the second word for the caller-owned
notice and reads back the saved system flag through the registry's
HolyC branch. GCC, Clang, and the pinned TempleOS guest each reported
`Popup probe 1FF`.

The test also drives Terry A. Davis's unmodified
`Demo/DolDoc/MenuBttn.HC` from TempleOS revision
`c26482bb6ad3f80106d28504ec5db3c6a360732c`. It opens and navigates the
frequency popup, then exits the demo through its Done button.
The standard ISO includes the original file.

```sh
make -j4 test-popup-menus
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-popup-menus
build/Linux/TestBoot --popup-menus-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/popup-menus-reference
```

The harness boots `build/popup-test.iso` or the pinned DVD with QEMU
8.2.2 using `-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>`
and the default single CPU. It sends input through the VM keyboard
and checks the terminal text and return to the prompt.

The malformed-menu probe writes `A:/BadMenu.HC` to a scratch RedSea RAM
drive and starts with a valid menu on the stack. Both guests report
`Missing ';' at`, show the `}` token, and throw `Compiler`. The saved
terminal DolDoc links to `FL:A:/BadMenu.HC,3` and shows the linked source line.
The same active menu remains on the stack after the exception. Symbolic
backtrace rendering depends on the guest's own symbol information.

The same session runs `Linux/Fixtures/DocTermProbe.HC`. It writes two
versions of `A:/Doc/EdPullDown.DD` and starts a child terminal for each.
Each child temporarily selects A as the boot drive. The test checks the
menu owner, action values 73 and 94, and the parent's original menu.
It counts tag callbacks in the editor task before `DocEd` replaces the
caller's documents. The window manager may run the same callback during
a redraw. The test also checks that Escape and Shift+Escape restore the
caller's documents. Both compiler builds
and stock TempleOS printed `Terminal setup F` in QEMU 8.2.2.

```sh
make -j4 test-menu-diagnostic
build/Linux/TestBoot --menu-diagnostic-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/menu-diagnostic-reference
```

## Personal Menu and Personal Notes

QEMU 8.2.2 opened Terry A. Davis's original Personal Menu from Ctrl+M and
from the title-bar MENU action under GCC, Clang, and the pinned TempleOS
guest. The menu showed the embedded Titanium and Diamond entries.
Shift+Esc returned to the original prompt. The original
`Cd;Dir;` menu entry listed the home directory and returned to the
prompt. Ctrl+Shift+M opened the original Personal Notes in the editor,
and Shift+Esc closed it. The harness saves each screen when an output
directory is supplied.

```sh
make -j8 test-personal-menu
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-personal-menu
build/Linux/TestBoot --personal-menu-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/personal-menu-reference
```

The harness uses `build/unholyos-test.iso` or the pinned DVD with a
PC machine, one `qemu64` CPU, 512 MiB, and CD boot. The standard
distribution also includes both original files from the reference CD
at the root.

## DolDoc text and formatting shortcuts

`make test-doc-tree` runs `DohKeys` in `DocOutputFrames.HC`. It deletes a
newline and a row, edits the remaining text and restores it with
Alt+Backspace. Heap callbacks check the live caller names, then observe
an 84-byte command buffer grow to 168 and 336 bytes. Ctrl+P must call
`DocPrint` from `DocPutKey` and leave the stack balanced. `DohCommands`
logs the compiler calls and the entry allocation for a literal color,
an unknown command and a checkbox. It checks that `CmpCtrlDel` runs
before the exception record is freed. The combined line ends in
`7FFFFFFFFFFFFFFF FF FF DONE`. `make run-vmware-doc` checks the same
line in both guests.

`DocPlainToggleProbe.HC` drives the Ctrl+T and Ctrl+Shift+T actions
through `DocPutKey`. It checks the visible source of a color command,
the saved bytes after a full-document round trip, conversion of a
single link to text and back, and the form guard. GCC, Clang, and the
pinned TempleOS guest each reported `Plain Toggle 1F`.

`DocFormatKeyProbe.HC` checks indentation, blink, underline, word
wrap, inversion, and both script modes through the same key entry
point. It checks the key descriptions, the distinction between
Ctrl+I and Tab, and the bytes saved from both formatted and plain-text
documents. The probe reports `Format Keys FF` when all checks pass.

`DocLineTreeKeyProbe.HC` checks deleting a hard line and a wrapped
row, keeping filtered entries, and collapsing and expanding nested
and tagged-text trees. It reports `Line Tree Keys 7F` when all seven
checks pass. The separate `test-doc-find` replay also sends Ctrl+Y
while the line filter is active and checks that hidden lines return
after clearing the filter.

`DocPaginationProbe.HC` checks page breaks, the Shift variant of
Return, overstrike, hex input, and incomplete commands. It checks
the saved markup, the header and footer rows, window-relative
dimensions, and the `CDocSettings` offsets. The probe reports
`Page Keys 3FF` when all checks pass. QEMU also sends Ctrl+Enter to
an open editor, checks that the suffix lands six rows below the
prefix, and verifies the saved page break after Escape.

`DocWindowKeyProbe.HC` checks the Ctrl+B and Ctrl+D descriptions,
the Shift variants, and the border and dimensions of the document's
window. It reports `Window Keys 1F` when all checks pass. QEMU also
toggles the editor border twice, opens File Manager with Ctrl+D,
and saves an edit after Escape restores the editor.

```sh
make -j8 test-doc-plain-toggle
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-doc-plain-toggle
build/Linux/TestBoot --doc-plain-toggle-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doc-plain-toggle-reference
```

The harness uses `build/doc-plain-toggle-test.iso` or the pinned DVD
with QEMU 8.2.2, a PC machine, one `qemu64` CPU, 512 MiB, and CD boot.

`make test-tour-basics` drives Terry A. Davis's unchanged second
tour chapter on `build/stock-once-test.iso`. It opens Personal Menu,
follows the chapter's keyboard sequence, checks the raw DolDoc link
markup after Ctrl+T, and returns from the tour to the home prompt.
The same chapter passed under GCC, Clang, and the pinned DVD with
the same QEMU settings.

```sh
make -j8 test-tour-basics
build/Linux/TestBoot --tour-basics-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/tour-basics-reference
```

## Run from the DolDoc editor

`make test-doc-run-key` drives the editor with the same HolyC fixtures
under GCC, Clang, and pinned TempleOS. F5 saves a typed edit and runs
the new source in a servant. The servant accepts another HolyC command
and returns `42`. For a document with a sibling `Run.HC.Z`, F5 runs
the sibling in the servant and Shift+F5 includes it in Adam. The
harness checks the value left in Adam by the included program.
It also calls `PopUpRunFile` with 11 and 9. All three guests return
`42` from the loaded function.

The same test cancels Ctrl+A Save As, then saves the document to a new
directory. F5 runs a relative file link from that directory. The test
verifies that Ctrl+S wrote a subsequent edit to the copy, that the
original lacks the edit, and that exiting restores the terminal directory.

```sh
make -j8 test-doc-run-key
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-doc-run-key
build/Linux/TestBoot --doc-run-key-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doc-run-key-reference
```

The harness uses `build/doc-run-key-test.iso` or the pinned DVD with
QEMU 8.2.2, a PC machine, one `qemu64` CPU, 512 MiB, and CD boot.

## File Manager and pickers

`make test-file-manager` creates a scratch RedSea RAM disk and opens
the pickers from the DolDoc command line. F4 inserts the selected
filename. Shift+F4 inserts the directory. Shift+Escape cancels the
picker and preserves the input already typed at the prompt. GCC,
Clang, and the pinned TempleOS guest passed the picker checks.

The test installs a HolyC keyboard device at priority `0x20000000`.
It consumes Z and Alt+R, passes Down on to DolDoc and checks that the
cursor reaches `Choice.HC`. The three events add 1, 10 and 100 to the
counter. The old direct call to `DocPutKey` left the counter at zero.

The same test opens File Manager, presses Enter to open its menu, and
uses Make Directory to create `Made`. It copies `Choice.HC` into `Made`
using Shift+Down, Ctrl+C, and Shift+Insert. Right-click opens the menu
for renaming the original to `ChoicX.HC`. The test cancels a drive
format, cancels the first deletion, and confirms the second.
It drags a file and a directory into `Made`, verifies that the screen
callback is restored after each drop, and checks both source and
destination paths on the scratch disk. It builds `Media.ISO.C` from
`Made`, mounts it on `M:`, reads the original byte from `M:/Pack/Leaf.HC`,
and unmounts the drive. File Manager returns to the `B:/Pick` prompt after
each operation. The Directory link in `Dir` opens the directory picker.
Canceling preserves `B:/Pick`. Selecting `Made` changes the working
directory to `B:/Pick/Made` and lists that directory.

```sh
make -j8 test-file-manager
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-file-manager
build/Linux/TestBoot --file-manager-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/file-manager-reference
```

The harness boots `build/unholyos-test.iso` or the pinned DVD with
QEMU 8.2.2, a PC machine, one `qemu64` CPU, 512 MiB, and CD boot.

## DolDoc filename forms

`test-file-manager` edits and accepts a default filename in
`FileNameForm` and in `PopUpFileName`. The terminal reads and frees both
returned strings, then cancels a popup opened with a blank default.

```sh
make -j8 test-file-manager
build/Linux/TestBoot --file-manager-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/filename-form-reference
```

## Fifth Tour chapter

`test-tour-links` runs Terry A. Davis's original `Misc/Tour/Tour5.IN`.
It checks the Ctrl+L widget menu and the link type menu, then uses F4
to choose a Tour source file in the link form. It accepts the form and
checks that the editor displays the chosen file link. The chapter ends
back at the Tour menu, which then returns to a working terminal prompt.

```sh
make -j8 test-tour-links
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-tour-links
build/Linux/TestBoot --tour-links-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/tour-links-reference
```

The harness boots `build/stock-once-test.iso` or the pinned DVD with
QEMU 8.2.2, `pc`, `qemu64`, one CPU, 512 MiB, and CD boot.

## DolDoc content and layout widgets

`test-doc-widget-content` opens the Ctrl+L menu in a scratch document.
It fills the Text, Tree Branch, HTML, and Song forms and saves each
result with `DocSave`. The checks cover center alignment and invert,
the collapsed branch with its default two-column indent, the HTML
payload, and the song tag and notes. A right click leaves the Center X
checkbox clear, and a left click selects it, following the button
handling in `Adam/WinMgr.HC::WinMgrTask`. The test also saves a foreground
color, a window-relative page length, and a cursor movement with
an X expression.

```sh
make -j8 test-doc-widget-content
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-doc-widget-content
build/Linux/TestBoot --doc-widget-content-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doc-widget-content-reference
```

The harness boots `build/unholyos-test.iso` or the pinned DVD with
QEMU 8.2.2, `pc`, `qemu64`, one CPU, 512 MiB, and CD boot.

The same case opens a caller-owned document with `PopUpViewDoc` and
formatted text with `PopUpViewPrint`. Both calls return a child task that
ends when its viewer closes. The original document can still be saved
after its viewer closes.

## DolDoc control widgets

`test-doc-widget-controls` saves the output of the Macro, Menu Val,
Bttn, Check Box, List, Data, and Hex Edit forms. It exercises a click
macro, two click expressions, a list using `ST_COLORS`, an `I8` data
format, and the default hex dimensions. The last four forms insert
quoted DolDoc source. The saved files include one trailing cursor byte
for each of the first three forms and two for each quoted form.
All seven saves matched the pinned TempleOS DVD byte for byte on GCC and Clang.
The popup checks select 6 from a stepped integer range, reject 99 and
accept `2*3` in a bounded integer prompt, and choose both NO and YES.
They also enter `1.25+0.5` in a floating point prompt and choose the
second value in each of the linear, exponential, and logarithmic ranges.

```sh
make -j8 test-doc-widget-controls
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-doc-widget-controls
build/Linux/TestBoot --doc-widget-controls-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/doc-widget-controls-reference
```

The harness boots `build/unholyos-test.iso` or the pinned DVD with
QEMU 8.2.2, `pc`, `qemu64`, one CPU, 512 MiB, and CD boot.

## DolDoc sprite resources

`test-sprite-resource-actions` uses the Ctrl+R menu to insert a pointer,
a duplicate, and a size for the same existing attachment. It draws a
point for each new macro, menu item, and file link. It saves the six
documents with `DocSave`, including a literal percent sign in the macro tag.
All six saved documents matched byte for byte on GCC, Clang, and the
pinned TempleOS guest, including the binary attachment records.

```sh
make -j8 test-sprite-resource-actions
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-sprite-resource-actions
build/Linux/TestBoot --sprite-resource-actions-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/sprite-resource-actions-reference
```

The harness boots `build/unholyos-test.iso` or the pinned DVD with
QEMU 8.2.2, `pc`, `qemu64`, one CPU, 512 MiB, and CD boot.

## Extern conversion during ahead-of-time compilation

`ExternImportOption.PRJ` enables `OPTf_EXTERNS_TO_IMPORTS` around both
function and data declarations. It uses both `extern` spellings,
completes a forward class and union, and turns the option off before
declaring a function implemented in the same module. The test compiles
the project before defining its providers, loads it, and gets 42 from
the exported function. Pinned TempleOS also reports two unused
forward-type warnings for this fixture.

A second VM executes `ExternImportOptionInvalid.HC` in JIT mode. The
converted declaration reports `import not needed at` with the `;`
token and the source link before returning to the prompt. Both VMs use
QEMU 8.2.2 with `pc`, `qemu64`, one CPU and 512 MiB.

```sh
make -j4 test-extern-import-option
build/Linux/TestBoot --extern-import-option-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/extern-import-option-reference
```

## Ahead-of-time data-heap globals

The data-heap test compiles the same two HolyC projects in QEMU 8.2.2
with `pc`, `qemu64`, one CPU, and 512 MiB for each guest. GCC, Clang,
and pinned TempleOS each produce a 288-byte TOSB file from `HeapGlobals.PRJ`.
The patch table describes 8-byte and 65,536-byte allocations and points
to the address placeholders used by the generated code. The unused
array has no record. The test loads the module, calls the exported
function and reads the value it stored through a second function.

`HeapGlobalsInvalid.PRJ` enables the same option and attempts to
initialize a global during compilation. Both systems return one error
and leave the output file absent.

```sh
make -j4 test-aot-data-heap
build/Linux/TestBoot --aot-data-heap-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/aot-data-heap-reference
```

## HolyC compiler diagnostics

The compiler diagnostic test uses QEMU 8.2.2 with `pc`, `qemu64`, 512 MiB
and one CPU for both guests. An unknown identifier typed at the prompt
reports `Undefined identifier at` with the following `;` token, then
returns to the prompt after `Compiler`.

The test writes malformed input to a RedSea RAM drive. `ExeFile` reports
the missing expression and enclosing parse error and returns zero.
`ExeFile2` reports the same pair and raises `Compiler`. Both saved
terminal documents link to the source line. Ahead-of-time `Cmp` reports
both errors, repeats the source location, returns two, and leaves no
BIN file. A valid expression then executes at the prompt.

In a fresh VM, the failed-output check declares a global with the internal type
`I64i`, then assigns an unknown identifier. Both systems report two
errors and zero output bytes. The native startup fixture keeps its
`I64` spelling. TempleOS requires its type header for that spelling
in a standalone AOT source.

```sh
make -j4 test-compiler-diagnostic
build/Linux/TestBoot --compiler-diagnostic-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/compiler-diagnostic-reference
```

The compiler warning test uses the same VM settings. It checks the token
and source line after a false `#assert`, function links for missing and
unexpected return values, and the warning for a forward declaration with
no uses. `Cmp` reports five warnings and no errors. `ExeFile` reports
the same warnings, and the resolved function returns 42 at the prompt.

`ForwardTypeWarningProbe.HC` runs in a fresh VM with the same settings.
Both `Cmp` and `ExeFile` warn when the compiler completes an unused
forward class or union declaration. A type used in a pointer declaration
before its definition does not warn. `Cmp` reports two warnings and no
errors, and the source probe reads back 42 through the completed types.

`HeaderWarningProbe.HC` checks return-class warnings and changes to
parameter names, classes, counts and defaults. It covers repeated
forward headers, equal string defaults, the variadic comparison limit
and disabling the mismatch warnings through `OPTf_WARN_HEADER_MISMATCH`.
`Cmp` reports 25 warnings and no errors. `ExeFile` emits the same
warnings, and the latest definition and default values produce 42.

`LocalWarningProbe.HC` checks the warnings for unused parameters and
unnecessary `no_warn` in both `Cmp` and `ExeFile`. It also checks
anonymous parameters, comma-separated suppression, and the
`OPTf_WARN_UNUSED_VAR` setting. The function returns 42 and `Cmp`
reports zero counted warnings.

`ParserWarningProbe.HC` checks duplicate local types, operator precedence,
and suppression of parenthesis warnings in macro expansions and postfix
casts. It compares the function and lexer source links. The assembly
cases check operand size warnings for `INC` and `ADC`. Explicit wide
branches to nearby labels trigger a short-displacement warning.
A branch just outside that range keeps its encoding without a warning.
`Cmp` reports seven counted warnings and no errors. The saved DolDoc
contains ten warning lines for each pass. The two operand size warnings
end their caller lists with `&LexStmt2Bin` during `Cmp` and `CmpJoin`
during `ExeFile`. The test checks the order of the twenty diagnostics,
the emitted instructions and the return value of 42.

`ParserCallerProbe.HC` calls `ParenWarning`, `AsmStoreNum` and `AsmResolve`
through two HolyC functions. It checks that turning off parenthesis
warnings suppresses the second call. A displacement of -124 warns and
stores the result. A displacement of -129 in a one-byte branch raises
`Compiler` and leaves the byte untouched. The saved document records
the caller names and colors for those three warnings and the error.
The probe then assembles a forward global branch with both `CmpBuf`
and `ExePutS`. It checks the two different caller lists and the
seven output bytes, including the jump over a single `NOP`.

The same probe checks duplicate locals, class members, arguments and
the implicit `argc` on a variadic function. It feeds both `CmpBuf` and
`ExePutS` an assertion, a malformed `#exe` and a nine-byte character
constant. It also tests an identifier of exactly `STR_LEN` bytes. The
last call goes through two HolyC functions to an undefined external.
The document records all four names and links to `PCRef+0x0010`.
Both guests report `Parser callers 7FFF DONE`. The probe also checks
`Fs->except_callers` for an out-of-range branch in `AsmResolve` and
an unbound function in `UndefinedExtern`.

Run `make test-task-output` to compare the compiler diagnostics with
Terry A. Davis's [expression parser](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsExp.HC),
[point readers](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/CMisc.HC)
and [optimizer](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler/PrsLib.HC).

* [ExpressionCallerProbe.HC](../Linux/Fixtures/ExpressionCallerProbe.HC)
  checks all 32 cases in `Expression callers FFFFFFFF DONE`. It compares the
  point of failure, error count, catch behavior and up to eight saved caller
  names. The cases include array bounds, defaults, metadata, switches,
  assembly alignment, directives, menu arguments, DolDoc and sprites.
* [SpriteSyntaxProbe.HC](../Linux/Fixtures/SpriteSyntaxProbe.HC)
  reports `Point callers 1FFFF DONE`. It tests 17 direct and nested failures
  in point readers, sprite elements, complete sprite documents and
  `StreamExePrint`. A failed element parse logs one compiler exception.
* [OptimizerCallerProbe.HC](../Linux/Fixtures/OptimizerCallerProbe.HC)
  reports `Optimizer callers 1FFFFF FFFFFFFFFFFFFF DONE`. Fourteen cases check the
  error text, stack depth, four printed names and saved callers. They
  leave operands or calls on the stack or send an instruction to the
  wrong pass. Pass 3 pushes the result before it rejects `IC_SIZEOF`.
  The other seven cases check `U0` warnings on direct calls and when
  compiling a function. The latter prints `&LexWarn &OptPass012
  &COCCompile PrsFun` before each optimizer warning.
  The second mask checks 56 relative branch sites through
  `CmpFixUpJITAsm`, `CmpFixUpAOTAsm` and their callers in `OptPass789A`.
  A displacement just outside a signed 8-, 16- or 32-bit range raises
  `Compiler` without changing the operand. The AOT path has already
  detached the site at that point. JIT leaves it linked. Both paths
  accept the limits, including both 64-bit extremes.

`make test-doc-tree` also checks the fixups that return to their caller.
On VMware Workstation with one CPU and 1,024 MiB, `make run-vmware-doc`
reported `Cmp heap frames 1FF 1FF 1F 1F 1F 1F DONE` on both guests.
[CmpHeapFrames.HC](../Linux/Fixtures/CmpHeapFrames.HC) checks 22 JIT
and six AOT heap events. The export allocation passes through `MAlloc`
and `CAlloc` before the hook finds `CmpFixUpJITAsm` and `JhFix`.
For an unresolved name the key device sees `PutS`, `Print`, the fixup
and `JhFix`. The unresolved AOT branch starts at zero. Subtracting
the block offset 257 leaves 255 in the byte and moves the site from
50 to 307 in the parent queue.

In `make test-sprite-code` the editor displays
`&LexExcept &Code2Sprite &SpriteEdText &SpriteTextEditProbe ERROR: Expecting`.
The next row starts with `sprite element type name at "Bogus"` in the same
column. Escape reopens the draft. Shift-Escape cancels the edit and leaves
the original 12 attachment bytes in place.

[AssemblerCallerProbe.HC](../Linux/Fixtures/AssemblerCallerProbe.HC)
passes 29 malformed inputs to `CmpBuf` and checks label scope across
assembly and HolyC. It inspects the opcodes and relocation lists of
two unreachable blocks. It also compiles a project from the RAM disk
and runs four commands with `ExePutS`. The host checks the caller names,
colors, tokens and messages in the saved document. The stock comparison
uses `--assembler-callers-reference`. Both guests report
`Asm callers 1FFFFFFF 1FF DONE`.

The same target runs [LabelCallerProbe.HC](../Linux/Fixtures/LabelCallerProbe.HC).
It calls `COCDel` from HolyC, compiles functions with `CmpBuf` and runs
an interactive function with `ExePutS`. The saved document must contain
24 diagnostics in order. The test checks the four callers, the warning
or error colors and the text. It also checks that an invalid function
returns one compiler error even though the compiler prints two lines
for an undefined label.

The statement test runs 37 malformed files on a RAM disk. Eleven cases
also trigger a second error when the expression parser checks its stack.
The test then compiles an unused local array, runs Terry A. Davis's
`Demo/GlblVars.HC` and compiles a malformed `for` loop ahead of time.
It checks all 50 errors and the unused variable warning in order,
including their callers and DolDoc colors. Each error must link to
the offending source line. The final command checks that the failed
compile left no binary and that a new array expression returns 42.

The startup tests exercise the indexed compiler separately. They check
that rejected functions leave no declaration behind and that the heap
usage returns to its starting value. The test drains earlier input before
measuring because `LexExcept` flushes the task's messages.

```sh
make -j4 test-compiler-warning
make -j4 test-compiler-parser-warning
make -j4 test-statement-diagnostics
build/Linux/TestBoot --statement-diagnostics-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/statement-diagnostics-reference
build/Linux/TestBoot --compiler-warning-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/compiler-warning-reference
build/Linux/TestBoot --compiler-parser-warning-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/compiler-parser-warning-reference
build/Linux/TestBoot --parser-callers-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/parser-callers-reference
build/Linux/TestBoot --label-callers-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/label-callers-reference
```

## Install registration

`InsRegProbe.HC` checks the 33-byte `CInsReg` layout, the startup
registry branch, the choices for host OS and VM, acceptance of the
defaults, duplicate registration, cancellation, and unregistration.
It also checks the public flag and help index on the machine number
define written by the registry. GCC, Clang, and pinned TempleOS report
`InsReg probe 7F`.

The harness then drives the form through the VM keyboard. It selects
Linux and QEMU, enters `ABC` and `4`, and checks the printed registration
and both stored list values.

```sh
make -j4 test-ins-reg
make -j4 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-ins-reg
build/Linux/TestBoot --ins-reg-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/ins-reg-reference
```

The harness boots `build/ins-reg-test.iso` or the pinned DVD with QEMU
8.2.2 using `-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso>` and
the default single CPU.

A separate native check used `InsReg('C')` to save the branch to a copy
of the FAT32 fixture while the home drive was `T:`. A cold boot configured
with `C:/Home` replayed the registration before the terminal started.
The live record held all four selected values, and replay left the disk
bytes unchanged.

## Post-installation commands

`TOSStdIns` and `TOSStaffIns` reopen registration, offer the three
supplemental discs, and queue `TOSBootHDIns` through the user registry.
`TOSStdIns` also copies the original account example into Home. The
distribution carries Terry A. Davis's account files at their original
paths under `Demo/AcctExample`. [Pinned post-installation source](https://github.com/cia-foundation/TempleOS/blob/c26482bb6ad3f80106d28504ec5db3c6a360732c/Adam/Opt/Utils/TOS.HC)

```sh
make -j4 test-post-install
build/Linux/TestBoot --post-install-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/post-install-reference
```

The test boots fresh QEMU 8.2.2 PC VMs with `qemu64`, one vCPU, and 512 MiB.
It supplies a temporary Home and registry on a RedSea RAM drive. It
checks cancellation, all three disc-change prompts, the copied Home
and TOS sources, the deferred boot command, and restoration of the
original window settings. It declines regeneration and reboot.

## Adam device reports

`make test-pci-bios` exercises the HolyC PCI calls from source and
after `Cmp` and `Load`. The probe finds the VGA device by class, changes
its interrupt-line byte with all three write widths, and restores the
original configuration. It checks the byte, word and dword reads,
the missing BIOS service, and a read while another task holds the BIOS
semaphore. GCC 13.3 and Clang 18.1 each printed `PCI BIOS 3FF DONE`
twice. The stock TempleOS V5.03 DVD printed the same result from the
same source with one `qemu64` CPU, 512 MiB and QEMU 8.2.2.

```sh
build/Linux/TestBoot --pci-bios-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/pci-bios-reference
```

`DevInfoProbe.HC` calls `PCIRep`, `MemBIOSRep` and `MemPageRep` from
the HolyC terminal and examines the saved DolDoc output. It checks the
Intel host bridge and IDE controller names and class codes, DolDoc color
commands, the `Unknown` fallback, repeated PCI output, the 32-bit device window, the
E801 and E820 memory ranges, and all three page counts. The standard
DVD ships the pinned `Misc/PCIDevices.DD` at its compressed path.

`test-dev-info` boots a second VM to compile the original
`Adam/DevInfo.HC` from the DVD. `DevInfoSource.HC` checks that all three
report functions acquired new addresses before it runs the same ten output
checks. On the stock DVD, the driver copies the pinned 5,457-byte source
to the RAM drive and checks every byte after reading it back. Run
`build/Linux/TestBoot --dev-info-source-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO build/dev-info-source-reference`.
Both guests printed the following lines on the 512 MiB PC.

```text
Compiled reports 1
Device reports 3FF
```

```sh
make -j2 test-dev-info
make -j2 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-dev-info
build/Linux/TestBoot --dev-info-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/dev-info-reference
```

GCC 13.3.0, Clang 20.1.2 and the pinned TempleOS distribution all
reported `Device reports 3FF` with QEMU 8.2.2, `pc`, `qemu64`,
512 MiB and one vCPU. In WSL, use a copy of the reference ISO on the
Linux filesystem so the installer and tour prompts arrive in time
for the harness. The run used the distribution with SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`.
The probe covers the report fields above on that VM configuration.
[Pinned device report source and database](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c)

## Adam server and CPU report

The pre-desktop boot report still shows run level `0x12ff`. After
terminal startup, the live kernel reaches `0x432ff` with `RLF_DOC`
and `RLF_ADAM_SERVER` set. Adam waits in the job server loop.
The boot probe checks that the halted CPU's FS base and stack belong
to its idle task after startup and to Adam on earlier failure paths.
`CPURepProbe.HC` submits `17*23;` to `adam_task` and requires the
completed job to return `391`.

The probe also compares `CPURep;` and `CPURep(FALSE);` to the live CPU
count and clock frequency. It runs `CPURep(TRUE);`, checks the two-second
sample, and compares the single CPU's rates with the total and average.
It checks the cycles per swap and nanoseconds per swap fields for positive
values. The probe also sets a sentinel TSC frequency and waits for the
window manager to resample it while preserving the initial boot frequency.
The GCC, Clang, and pinned TempleOS runs all reported `CPU reports 1FF`.

```sh
make -j2 test-cpu-rep
make -j2 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-cpu-rep
build/Linux/TestBoot --cpu-rep-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/cpu-rep-reference
```

In QEMU 8.2.2 with `pc`, `qemu64`, 512 MiB and one vCPU,
the report sampled 907 yields per second before the server handoff and
587,454 in a later UnholyOS run after the change. A pinned TempleOS run
sampled 929,489 yields per second. These are individual samples. The
regression checks the job result and the report fields on one CPU.

## Sampling profiler

`ProfilerProbe.HC` checks `Prof` and `ProfRep` on one CPU. It tests the
empty report, caller depth, idle samples, hit filtering, resuming a
capture, CPU validation, and the sample capacity. `ProfilerMPProbe.HC`
checks sampling on a secondary CPU and switching back to CPU 0.
The native multicore suite runs with one, two, and four vCPUs.

```sh
make -j4 test-cpu-rep test-multiproc
build/Linux/TestBoot --cpu-rep-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO
build/Linux/TestBoot --multiproc-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO 2
```

## Nested images, FAT32 backing, and mounted ISO generation

The shared `NestedRedSeaProbe.HC`, `RedSeaFreeListProbe.HC`, and `Fat32ImageProbe.HC` fixtures run on
both UnholyOS and the pinned TempleOS distribution. They cover nested
writable images, forwarded locking, two levels of read-only remounts,
contiguous FAT32 backing chains, raw write-through, and persistence of
777-byte payloads. The FAT32 harness boots twice with the same temporary
disk copy and checks that the source disk image remains unchanged.

[ImageTransfers.HC](../Linux/Fixtures/ImageTransfers.HC) writes two
sectors in the inner image and checks the data, both stream positions
and all three timestamps. With a backing drive disabled, a cache hit
still returns the data. A miss raises `Drv` and releases the drive locks.
Eighteen checks select three cache settings and six starting lock
states. With no locks held, a read yields four times on a miss, three
times on an outer hit and twice on an inner hit. With every drive
already locked, both operations keep the locks and never yield.

Another task takes the shared controller during the first yield. The
reader still owns all three drives. The observer must see the reader
release the RAM drive, the outer image and finally the inner image.
It then releases the controller through the outer image. The six
checks cover the order, the four yields, the bytes and both owners.

[ImageErrors.HC](../Linux/Fixtures/ImageErrors.HC) runs 23 more cases
on the same disposable drives. It changes the visible size and write
permission at each level, tests cache hits above a short drive and
disables each backing filesystem in turn. Two throws start with locks
already held. The fixture checks the remaining owners and follows
`Fs->except_callers` through 16 throws. The result is
`Image errors 7FFFFF FFFF DONE` on both systems.

`make test-disk-cache` also runs `test-disk-forwarding`. The host links
the guest objects for `DskBlkDev` and `DskCFile` against private records.
It checks every depth through 26 device slots, an image that refers to
itself, a cyclic IDE pair and a partner on another channel. These
malformed records never reach a mounted drive.

```text
Nested RedSea 7F
Image transfers FFFFFFFFFFFF DONE
RedSea free list 7F
FAT32 image 7F
FAT32 image reboot 7
```

Native-only tests also cover nested boot-image
creation and stage-one patching, failed allocation recovery, and guarded
parent teardown. The [VMware comparison](VMware.md) uses the same
`Embedded.ISO.C` on the two test DVDs. It compares file contents before
and after the first unmount and verifies the DVD after both unmounts.
The QEMU test also checks three DVD letters with four active image mounts.

```text
RedSea ISO image FF
Nested RedSea native 7F
Optical image 3FFFFF DONE
Optical letters FFF DONE
```

```sh
make -j6 test-nested-redsea test-fat32-image test-optical-image
make -j6 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 \
  test-nested-redsea test-fat32-image test-optical-image
build/Linux/TestBoot --fat32-image-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/fat32-writable.img build/fat32-image-reference
build/Linux/TestBoot --nested-redsea-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/nested-redsea-reference
```

The tests use QEMU 8.2.2, `pc`, `qemu64`, 512 MiB and one vCPU,
with GCC 13.3.0 or Clang 20.1.2 and NASM 2.16.01. Native media are
`build/nested-redsea-test.iso`, `build/fat32-image-test.iso`, and
`build/optical-image-test.iso` (or the corresponding Clang build paths).
The reference does not exercise the native lifetime safeguards or the
UnholyOS-specific stage-one marker. See [Source layout](SourceLayout.md)
for failure-path limits; the matching masks do not establish full storage
parity.

## HolyC source maps and address links

`Linux/Fixtures/SourceMapProbe.HC` loads a DolDoc binary map from the RAM
drive, checks relocation and source-link replacement, and resolves HolyC
address expressions through `EdLinkCvt`. The same probe compiles a small
HolyC module with `Cmp`, loads the module and its generated map, and
checks the source lines for the entry point and two statements. It opens
the source through `Ed("AD:...")` and returns to the prompt on Shift-Esc.
The probe also compiles a private function in a child task. It finds that
function and its source link from the parent when debugger mode is set.
The TempleOS AOT project includes its kernel type declarations before
the shared module source.

`Linux/Fixtures/ExprMapProbe.HC` checks three call operands on separate
lines of one return expression. For both JIT code and a guest-built
module, it verifies distinct addresses, looks up all three line numbers,
and checks the editor link for the middle operand. It reports
`Expression JIT 7` and `Expression AOT 7` on both native builds and the
pinned reference. `FunSegCacheProbe.HC` checks function names and offsets
in `%p` and `%P`, the idle label, and the debugger's cache range and
timestamp rule. It verifies the debugger record sizes through the
HolyC type information. Both native builds and pinned TempleOS report
`Function segment cache 3F`.

`Linux/Fixtures/FloatUpdateProbe.HC` runs 24 compound assignments as JIT
functions and again from a loaded module. Each hexadecimal digit checks
the first source line (1), the continuation line (2), the return bits
or saved RAX (4), and the destination and neighboring cells (8). The
pinned compiler reports `E` for every case. Only the continuation line
has a code address. The cases include aliased operands, a stack-resident
pointer, register pairs, indexed memory, a global and a sum whose low
bit would disappear if rounded before the update.

The full source map test includes this probe. To run it separately with
QEMU 8.2.2, PC, one qemu64 CPU and 512 MiB, use the following commands.

```sh
make -j4 build/Linux/TestBoot build/source-map-test.iso
build/Linux/TestBoot --float-update qemu-system-x86_64 build/source-map-test.iso build/update
build/Linux/TestBoot --float-update-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO build/update-reference
```

`Linux/Fixtures/StackProbe.HC` checks the HolyC stack record and its
inclusive bounds, live callers, and the saved return address and frames
of a suspended child. It checks the 56-byte difference between the
caller's stack pointer and the live `UnusedStk` measurement. It captures `StkRep`
and `CallerRep` in DolDoc and checks their stack rows, function names,
and restoration of the caller's symbol table. It expects
`Stack report checks 7F`.

`Linux/Fixtures/StackEndProbe.HC` reserves extra storage above a four-word
stack. It checks saved callers at the last word and the inclusive limit,
rejects a frame above that limit and reads the last row of a 32-word
snapshot. It expects `Stack end FF DONE`. Run just these two fixtures
with `--stack-frames` on the source map DVD or `--stack-frames-reference`
on the reference DVD.

```sh
make -j8 BUILD=build/gcc test-source-map
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-source-map
build/gcc/Linux/TestBoot --source-map-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO /tmp/source-map-reference
```

The native media are `build/gcc/source-map-test.iso` and
`build/clang/source-map-test.iso`. Both builds and the pinned reference
run use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and 512 MiB.

The standard ISO also loads maps for the host-built binaries. The boot
test looks up a kernel and a compiler address, verifies the shipped
native sources against their host files, and opens the compiler source
in the editor. The same probe checks the matching compressed HolyC
source paths on pinned TempleOS. It reports "Native boot maps F" and
"Native source editor 1" after Shift-Esc returns to the prompt.

```sh
make -j8 BUILD=build/gcc test-native-source-map
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-native-source-map
build/gcc/Linux/TestBoot --native-source-map-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO /tmp/native-source-map-reference
```

Both tests boot `source-map-test.iso` with the same map and source
files shipped in `unholyos.iso`. The host build uses binutils
`addr2line` to resolve the DWARF records emitted by GCC or Clang and NASM.

## VGA update timing

To time clean VGA scans from the HolyC prompt, run the same benchmark
against both DVD images. The harness warms the image cache and times
2,000 calls to `GrUpdateVGAGraphics` in each of five samples. It reports
guest elapsed time for the median sample.

```sh
make -j8 all build/Linux/TestBoot
build/Linux/TestBoot --clean-vga qemu-system-x86_64 build/unholyos.iso build/clean-vga
build/Linux/TestBoot --clean-vga-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/clean-vga-reference
```

Both commands use QEMU with `pc`, `qemu64`, one vCPU, and 512 MiB.
In QEMU 8.2.2, the GCC build took 984 ms before skipping clean bands
and 453 ms after. The stock DVD took 430 ms in the same benchmark.
The benchmark measures repeated VGA update calls. The separately
scheduled desktop refresh uses its usual 1001/30000-second period.

In a paired GCC run pinned to the same WSL CPU, 2,000 clean updates took
168.2 ms on `bd8e004` and 165.1 ms with the scan change. Both timings are
medians of five samples on QEMU 8.2.2 with the settings above. The scan
skips pairs of unchanged words and visits only set bits when grouping
dirty plane writes. The zoom and raw VGA tests check the resulting pixels
and the redirected framebuffer's plane order.

Comparing four words at a time reduced the median for 2,000 clean
updates from 170.7 ms on `39234c7` to 85.6 ms. The stock TempleOS DVD
took 373.9 ms. All three runs used QEMU 8.2.2, `pc`, `qemu64`, one vCPU,
512 MiB, and the same WSL CPU affinity. The updated build passed the
redirected VGA flush and delta checks and matched every pixel at zoom
levels 2 through 8.

The sparse VGA benchmark changes one screen word in each plane before
every transfer. It pauses the window manager while the guest times five
samples of 2,000 transfers. The clean benchmark measures scans with no
pixel changes.

```sh
build/Linux/TestBoot --dirty-vga qemu-system-x86_64 build/unholyos.iso build/dirty-vga
build/Linux/TestBoot --dirty-vga-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/dirty-vga-reference
```

Reading the source words and plane masks in groups of eight in
`Adam/Gr/GrScrn.UCPP::GrUpdateVGAPlanes` reduced the sparse median from
120.5 ms on `03be101` to 110.8 ms. The pinned TempleOS DVD took 496.6 ms.
All three used QEMU 8.2.2, `pc`, `qemu64`, one vCPU, 512 MiB, and the
same WSL CPU affinity. The zoom tests matched all pixels from 2× through
8× and recorded about 30 window updates per second at 8× on both guests.

## Screen overlay timing

`DCBlotColor8` in `Adam/Gr/GrScrn.HC` composites the graphics overlay
before the window manager sends the screen to VGA. The test checks every
byte of a 640×480 destination after sparse, mixed, and opaque blits.
The mixed pattern includes all 256 byte values. Only `0xFF` leaves the
destination pixel in place.

```sh
make -j8 test-screen-overlay
build/Linux/TestBoot --screen-overlay-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/screen-overlay-reference
```

Each timing is the median of five samples of 400 blits. In QEMU 8.2.2
with `pc`, `qemu64`, one vCPU, 512 MiB, and fixed WSL CPU affinity,
UnholyOS `548b064` took 38.0 ms for sparse, 80.5 ms for mixed, and
71.1 ms for opaque overlays. The stock DVD took 714.2 ms, 842.0 ms,
and 845.6 ms for the same inputs. These are compositor timings.

## Raw VGA output

`Linux/Fixtures/RawVGAProbe.HC` checks the raw cursor, glyph cache,
control characters, escaped dollars, wrapping, scrolling, and output
routing through `PutS` and `PutChars`. It verifies that normal output
returns to DolDoc. The text-mode check uses a 4×2 memory buffer for
the VGA aperture. It checks the character and attribute bytes and the
first row after a scroll.

The QEMU test expects `Raw VGA checks FF`, compares all 320 pixels of
the 40×8 ` ABC ` crop with the reference font, and waits for a fresh
DolDoc prompt after leaving raw mode. The crop begins at pixel (56, 88)
on a 640×480 display.

```sh
make -j8 BUILD=build/gcc test-raw-vga
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-raw-vga
build/gcc/Linux/TestBoot --raw-vga-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO /tmp/raw-vga-reference
```

The native images are `build/gcc/raw-vga-test.iso` and
`build/clang/raw-vga-test.iso`. Both native builds and the pinned
TempleOS reference use QEMU 8.2.2 with `pc`, `qemu64`, one vCPU, and
512 MiB. The test driver boots each ISO with
`-machine pc -cpu qemu64 -m 512 -boot d -cdrom <iso> -display none
-monitor none -serial file:<log> -qmp stdio -no-reboot`. The reference
run also uses GDB to upload the HolyC fixture. The startup test harness
sends Adam's fixture traces to serial through a temporary key device
so the traces leave the demo frames intact. It removes the device
before the terminal starts. Booting the raw renderer on a VGA
text-mode console remains unverified.

## Original software interrupt lecture

The distribution ships Terry A. Davis's `Demo/Lectures/InterruptDemo.HC`
byte for byte from the pinned checkout. The guest compiles and runs it
through the normal HolyC prompt. Its original code installs an `I_USER`
trap gate, measures the x87 sign change through `INT` and `CALL`, and
restores the previous interrupt vector.

The probe then calls both original routines on positive and negative
finite values, positive and negative zero, and a subnormal. It compares
the exact result bits and checks the interrupt vector after restoring it.
Both guests use QEMU PC with `qemu64`, one vCPU, and 512 MiB.

```sh
make -j8 test-interrupt-demo
build/Linux/TestBoot --interrupt-demo-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/interrupt-demo-reference
```

## Original web log demos

The distribution includes Terry A. Davis's `WebLogRep.HC` and
`WebLogScramble.HC` with the six sample logs from the pinned source.
The QEMU probe copies the original programs to a writable RedSea RAM
drive and gives both guests the same synthetic request log. It accepts
the report's date range and proposed filename, then reopens the
compressed DolDoc report to check the file hits and download totals.
The scrambler gets its own confirmation. The probe checks that matching
addresses still match, distinct clients stay distinct, and every
request field after the address is preserved.

```sh
make -j4 test-web-log-demos
build/Linux/TestBoot --web-log-demos-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/web-log-demos-reference
```

## Original PCI interrupt lecture

`Demo/Lectures/PCIInterrupts.HC` is Terry A. Davis's original source
from the pinned checkout. The test boots the stock DVD copy and verifies
the same behavior with the UnholyOS copy. It checks delivery of keyboard
and timer interrupts to the lecture's HolyC handlers, then checks all four
IDT gates, APIC destinations, and masked routes after the lecture returns.
The probe restores the saved gates and routes before leaving the prompt.

Both guests use QEMU 8.2.2 with `pc`, `qemu64`, and 512 MiB. The test runs
with one and four vCPUs, targeting CPU 0 and CPU 1 respectively.
On four vCPUs, the counter check allows for a keyboard or timer vector
that the destination APIC already accepted when the lecture masked the
routes. Each active vector may have one interrupt pending and one in
service. The inactive counters must still be zero.

```sh
make -j4 test-pci-interrupts-1 test-pci-interrupts-4
build/Linux/TestBoot --pci-interrupts-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/pci-interrupts-reference-1 1
build/Linux/TestBoot --pci-interrupts-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/pci-interrupts-reference-4 4
```

## Original serial driver

The distribution includes Terry A. Davis's `Doc/Comm.HC` byte for byte
from the pinned checkout. The probe loads that file from the guest DVD
and checks the IRQ 3 and IRQ 4 entries installed by `CommInit`. It opens
COM1 through `CommInit8n1`, sends binary and formatted output through
`CommPutBlk` and `CommPrint`, and receives bytes via `IRQComm4` and the
driver's RX FIFO. The test reinitializes the UART at 9600 baud, then restores
the original UART settings, PIC mask, and interrupt vectors.

GCC, Clang, and the stock TempleOS DVD passed on QEMU 8.2.2 with `pc`,
`qemu64`, one vCPU, and 512 MiB. Each guest connects COM1 to a private Unix
socket. The host checks outgoing and incoming bytes in separate phases.
In internal UART loopback, both systems received only the first queued
byte while the remaining transfers waited for another interrupt edge.
The external serial test exercises each direction without that condition.

```sh
make -j8 test-comm
build/Linux/TestBoot --comm-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/comm-reference
build/Linux/TestBoot --comm-example-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/comm-example-reference
```

The second half of `test-comm` boots the distribution DVD with a fresh
interrupt table. The stock comparison supplies the same 417 bytes of
`Sup1CodeScraps/Comm/CommTest.HC` in the terminal. Each guest includes its
own copy of `Doc/Comm.HC`. The host listens as soon as it sends Enter.
After each byte it waits one frame at 9600 baud and reads COM1's
interrupt enable and line status registers through the QEMU monitor.
It echoes the byte once `CommHndlr` has switched to receive interrupts,
the transmitter is idle and the previous echo has left the receiver. The test reads
`TestingTesting` from the screen, presses and releases Q, then evaluates
`6*7` at the prompt. [VMware](VMware.md#echo-the-supplemental-serial-example)
uses a named pipe and checks the guest's output callbacks.

## Raw debugger reports

`Linux/Fixtures/RawReportProbe.HC` verifies all 16 saved register
addresses and out-of-range indexes, then checks the DolDoc register
report. The raw tests check formatted output, byte dumps with offsets
and addresses, restoration of the input filter and interrupt state,
and the register panel's register rows, decoded `RET`, and border.
They expect `Raw report checks 3F`.

```sh
make -j8 BUILD=build/gcc test-raw-reports
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-raw-reports
build/gcc/Linux/TestBoot --raw-reports-reference qemu-system-x86_64 \
  /path/to/pinned/TOS_Distro.ISO /tmp/raw-reports-reference
```

The native images are `build/gcc/raw-report-test.iso` and
`build/clang/raw-report-test.iso`. The tests use the same QEMU
configuration as the raw VGA probe above. The register panel gets
instruction names from the compiler module's `Ui` entry.

## HolyC static local storage

`test-static-initializers` compiles a three-byte local static with `ExeFile`
and checks that the configured fill byte reaches the end of its eight-byte
allocation. It then compiles and loads a module with `Cmp` and `Load`.
The module checks the initialized bytes, zero padding, the shared
address of an empty static and the next declaration, and storage placement
before the function entry. The string pointer test checks relocation
and the byte distance between two adjacent initializer strings. A second
module checks global alignment, an empty global's shared address, the
declared bytes of packed globals, and the bytes after a string literal.

```sh
make -j8 BUILD=build/gcc test-static-initializers
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-static-initializers
build/gcc/Linux/TestBoot --static-initializers-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/static-initializers-reference
```

The harness boots `build/gcc/unholyos.iso`, `build/clang/unholyos.iso`, or
the TempleOS DVD with QEMU 8.2.2, `-machine pc -cpu qemu64 -smp 1 -m 512
-rtc clock=rt -boot d`, and QMP on standard input and output. The
expected result lines include `SL JIT 34 165 165`, `SL layout 8 0 1`,
`SL bytes 34 0 56`, `SL text 16 parity`, `SL next 7 abc`, and
`SL globals 28`.

A separate `Cmp` measurement used 4,096 globals of the form
`U8 *s0="abc";`. With the same QEMU configuration and fixed WSL CPU
affinity, the median of five runs was 417.2 ms before direct relocation
sites, 234.6 ms after, and 268.1 ms on TempleOS. The two UnholyOS builds
produced identical module files. The TempleOS payload and decoded patch
entries matched. Its module alignment field and absolute patch order
differed.

`test-aot-module-order` now checks the complete 96-byte module from
`U8 *b="b",*a="a";`, then loads it and reads the exported string. The
module covers the default alignment field, absolute patch order, and
export hash order. GCC, Clang, and the pinned DVD produce the same bytes.
The same test compiles a 128-byte import module with repeated references,
a redeclaration, and a reference inherited from an earlier assembly
block. It checks the exact patch table, the pending import entries, and
the patched addresses after loading the module that provides the symbols.
An 80-byte fixture covers all four widths of imported assembler data,
including positive and negative constant offsets. The test compares
the emitted bytes and checks that loading replaces each field with
the resolved address truncated to its width.

In a separate QEMU workload with 4,096 assembler import sites, the module
shrank from 61,488 to 57,392 bytes and matched the pinned DVD byte for byte.
The median of five runs on the same WSL CPU was 78.5 ms before grouping,
64.5 ms after grouping, and 861.6 ms on TempleOS.
The 4,096-global benchmark also matches the pinned module byte for byte
after the ordering change. Its 125,904 bytes include the header and patch
table. A paired run measured 255.0 ms before the ordering change and
243.3 ms after, using the same median of five runs.

```sh
make -j8 BUILD=build/gcc test-aot-module-order
make -j8 BUILD=build/clang CXX=clang++-20 HOSTCXX=clang++-20 test-aot-module-order
build/gcc/Linux/TestBoot --aot-module-order-reference qemu-system-x86_64 \
  /path/to/TOS_Distro.ISO build/aot-module-order-reference
```

## Subsystem map

| Area | Pinned TempleOS entry points | UnholyOS scope |
| --- | --- | --- |
| DVD boot and CPU startup | `BootDVD.HC`, `KStart16.HC` through `KStart64.HC`, `PCIBIOS.HC` | DVD entry, firmware discovery, segmentation, paging, long mode, and BIOS32 PCI reads |
| Interrupts and timers | `Kernel/KInts.HC`, `Kernel/KMain.HC`, `Kernel/KMisc.HC` | Both IDT stages, PIC setup, PIT ticks, HPET, the initial TSC calibration sample, and boot fault diagnostics. Debugger recovery is pending. |
| Memory | `Kernel/Mem/PageTables.HC`, `BlkPool.HC`, `MAllocFree.HC` | Initial identity map, code and data pools, and early heap allocation. Heap allocation and freeing, the 32-bit device range list, and the uncached device alias are active. |
| Tasking and CPUs | `Kernel/KTask.HC`, `Sched.HC`, `MultiProc.HC` | Core 0 runs Adam and the desktop. Secondary CPUs run Seth tasks with local queues, PIT forwarding, HolyC jobs, and explicitly assigned tasks. CPU restart and cross-core debugging remain pending. |
| Storage | `Kernel/BlkDev/DskATA.HC`, `DskATAId.HC`, `DskCDDVD.HC`, `DskBlkDev.HC`, `FileSysRedSea.HC`, `FileSysFAT.HC`, `DskFile.HC`, `DskStrA.HC`, `Kernel/Compress.HC` | Boot DVD identification, task-relative reads, writable RedSea RAM drives, and `.Z` expansion and encoding. ATA block writes, explicitly enabled FAT32 file and directory mutations, and buffered streams persist across cold boots. Fragmented streams, recursive file operations, cluster reclamation, and quick and full formatting of mounted FAT32 primary partitions are tested. Unmounted partitions and full cache and error-path parity remain pending. |
| Graphics | `Kernel/Display.HC`, `Adam/Gr/GrScrn.HC` | VGA text and graphics composition, 16-color palette, cursor, zoom, and a scheduled refresh task |
| Input and sound | `Kernel/SerialDev/Keyboard.HC`, `Mouse.HC`, `Message.HC`, `Kernel/KMisc.HC`, `Adam/Gr/ScrnCast.HC`, `Adam/ASnd.HC` | PS/2 keyboard and mouse messages, PC speaker tones, queued sound recording, event shifting, packed AU output, music notation playback, and waveform math. Full desktop input and remaining media APIs are pending. |
| Desktop and system tools | `StartOS.HC`, `Adam/MakeAdam.HC`, `Adam/WinMgr.HC`, `Adam/DolDoc`, `Apps` | The refresh task draws visible DolDoc text and borders. The full editor and interactive desktop remain pending. |
| HolyC | `Compiler/CMain.HC`, `Lex.HC`, `Prs*.HC`, `Back*.HC`, `Kernel/KLoad.HC` | Source execution with `ExeFile` and `ExePutS`, compile-time streams, plain and DolDoc tokenization, scalar expressions and functions, typed pointers, packed classes, unions, fixed arrays and their initializers, print calls, and TOSB module generation and loading for supported source. Full language support and native kernel compilation remain pending. |
