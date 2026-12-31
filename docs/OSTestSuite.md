# Original OS test suite

`Misc/OSTestSuite.HC` and the original games it invokes are restored from
the expanded files on the pinned TempleOS DVD. Their source bytes, including
DolDoc binary data, have not been edited. The DVD version of the suite differs
from the reference Git checkout at two hard-space bytes.

| Source | SHA-256 |
| --- | --- |
| `Misc/OSTestSuite.HC` | `7c781dd70b859572deb09764735dd4bf8a2acc5f95eb685e75cc16f61f6bf7e4` |
| `Demo/Games/BlackDiamond.HC` | `78534f1bf2d7e174986405db301c74b11c44c54b15d0bf0299d9631e7127e37e` |
| `Demo/Games/Talons.HC` | `af31e209e1b13b4363c81b2a244b2876fe2592ac56b1b67c3074b6396a5c66b6` |
| `Demo/Games/FlatTops.HC` | `6c1ff880e80131ad7f8d7b4b1ff00815b6032de15b784460158b33634dc7825c` |
| `Demo/Games/DunGen.HC` | `eca0cf31068a93d0570683ac16673f7f0d6bb6c8a97b18070d4f706948bd7e28` |
| `Demo/Games/CastleFrankenstein.HC` | `2eb19bbf98230d18dfafd109e96c350be602a909de25df05ef50d4a5b22d8dc2` |
| `Demo/Games/ZoneOut.HC` | `fe2a85167b903c845f0ac563a3683ece63b93e6c76a460f93fb98c326149b07f` |
| `Demo/Games/Varoom.HC` | `e8671b31da6e3ba249780aa277487611296917231ba4b4efb7111549bab4b089` |
| `Demo/Games/Rocket.HC` | `5097308abd1748b1f797e3d19f4b1579a6858c4ee9087957139591eeed195e4a` |
| `Demo/Games/RocketScience.HC` | `277d8c826ba7acfe577db89b9cb3bbd811f641e416aa9e9d738da9059ef00ace` |
| `Demo/Games/BattleLines.HC` | `52ccea640edf696a1b648e60adfb686268036faeb5c0622667eb64b25d247ec0` |
| `Demo/Games/BomberGolf.HC` | `9a4712a266cd19798a32dbc8406a1b2bb9524d1117abd7b546fffda5fd55023c` |
| `Demo/Games/RawHide.HC` | `1e13b7a4e75d990bdd96ef2c31e2b507c9caa9107b87f1c7bfbb63902fa8551d` |
| `Demo/Games/Squirt.HC` | `67f0406f9dc3198e2640afe086ff00647f425e08207013ed0c6814a474c15a39` |
| `Demo/Games/Stadium/Stadium.HC` | `3cea1de07fe3596e600267abac74416713e6b1378e1295c249767ee48c4ec1f2` |
| `Demo/Games/Stadium/StadiumBG.GR` | `18bd27ad4817b661e0e05064fca0fcb455bccaeedd770fcc8871d799a6081130` |
| `Demo/Games/Stadium/StadiumGen.HC` | `b09a62297160727c2909ce205bebbea3606264f8322998bfeb74fe134c2d78b6` |
| `Demo/Games/Wenceslas.HC` | `019abfdfd387d88b74ee144f8d5be85bfbbcafc30934df3393e5431ad0a6fb25` |
| `Demo/MultiCore/LoadTest.HC` | `09f23ac0a4cd204e95127274fb6902223ec96bef1dc951de440b661a92f01ca5` |
| `Demo/Templates/InEdUtil.IN` | `259d0d92417e38602f2136753d736e21a5d73495bd2d3b5d72ccda7358dde58e` |

## Compile and run

`make test-ostest-build` compiles the complete original source to an AOT
module on a writable guest RAM disk and checks the resulting module header.
The stock compiler uses `Linux/Fixtures/OSTestSuite.PRJ` to import the stock
kernel, compiler and Adam declarations. The project also declares `RegExe`
and `InSetMs` with the signatures in `Adam/ARegistry.HC` and `Adam/InFile.HC`,
and supplies `BIBLE_FILENAME` from `Adam/DolDoc/MakeDoc.HC`. It does not supply
replacement function bodies.

Run the execution tests with the built `Linux/TestBoot` executable:

```sh
build/Linux/TestBoot --ostest-prefix qemu-system-x86_64 build/unholyos.iso build/ostest-prefix
build/Linux/TestBoot --ostest-prefix-reference qemu-system-x86_64 /path/to/pinned.iso build/ostest-stock
build/Linux/TestBoot --ostest-prefix-titanium qemu-system-x86_64 build/unholyos.iso build/ostest-entry
build/Linux/TestBoot --ostest-prefix-titanium-reference qemu-system-x86_64 /path/to/pinned.iso build/ostest-stock-entry
build/Linux/TestBoot --ostest-apps qemu-system-x86_64 build/unholyos.iso build/ostest-apps
build/Linux/TestBoot --ostest-apps-reference qemu-system-x86_64 /path/to/pinned.iso build/ostest-stock-apps
build/Linux/TestBoot --ostest-run qemu-system-x86_64 build/unholyos.iso build/ostest-run
```

`make test-ostest-prefix` runs the native prefix check directly.
The DVD execution modes redirect the guest home directory and a copy of the
registry to the scratch RAM disk before running the original suite.
The prefix and full runs set the wheel to 25 and wait for two refreshes
before starting. `Demo/Games/BattleLines.HC` sets the same value in `Init`.

On both VMware guests, a change in wheel position could reach
`WheelChangeWinScroll` after `SettingsPop` restored the terminal controls.
The next screen refresh applied `WSSf_SET_TO_POS` in `DocRecalc`. With
the `B:/>` prompt, delaying the second key of `Exit;` across that refresh
left the E at the prompt and appended the other characters to the
previous timing line. Setting the initial wheel position in the driver
keeps the original suite, window manager and command input intact.

The prefix check observes live game draw callbacks and the suite's progress
through BlackDiamond, Talons, FlatTops, DunGen, CastleFrankenstein (FPS),
ZoneOut, Varoom, Rocket, RocketScience, BattleLines, BigGuns, FlapBat,
Titanium and ToTheFront, stopping when the original suite reaches Psalmody.
The fourteen-game prefix was observed with GCC, Clang and the pinned stock
DVD. It is not deterministic: a later Clang run and a pinned stock run both
entered Titanium and then stalled at stage 12. The Clang serial log recorded
a `Graphics` exception in a queued drawing callback. The original Titanium
DolDoc bin 9 contains a 4042-byte mesh whose final byte is `0x38` instead of
`SPT_END` (`0x00`); bin 8 has the same mesh dimensions and a valid terminator.
Titanium's drawing worker clears `mp_not_done_flags` only after sprite
interpolation and drawing finish. An exception can leave the caller waiting
for that flag indefinitely. The original asset remains unchanged.
Routine CI uses `test-ostest-prefix-titanium` to require live gameplay in all
of the first thirteen games, stopping on entry into Titanium. The independent
`test-titanium` and `test-to-the-front` checks still require gameplay, input
and application state, and the Titanium check verifies the malformed frame's
exception. The strict `test-ostest-prefix` target remains available and still
requires the original suite to reach Psalmody. Entry into Titanium is not
evidence that the original suite completed Titanium or ToTheFront.
The `--ostest-run` mode continues to the suite's own completion message
or reports a stall.
An elapsed-time message alone does not verify the later games.

## ToTheFront through Strut

`make test-ostest-apps` runs stages 13 through 17 on a writable RAM
disk. The test verifies the full suite on the DVD, compiles it, then
copies its declarations and the original statements from
`TS("ToTheFront")` up to but excluding `TS("RawHide")`. It starts the
counter at 13. This isolates the five applications from the earlier
Titanium drawing failure.

The driver reads `ts_i` on both sides of the callback check. The suite
increments it before each call. `Apps/ToTheFront/TTFDraw.HC` resets the
progress bars while drawing, so the label can disappear between frames.
When the label is empty, the driver requires both the drawing and task
exit callbacks that `ToTheFront` installs before entering its game loop.

ToTheFront, Psalmody, Span and Strut must each install a drawing
callback on a new task under Adam. JukeBox opens a song chooser. The
test checks for the chooser and a separate child with the locked title
set by `Apps/Psalmody/JukeBox.HC::SingleSong`. Both systems opened
`night` and returned from Strut with the counter at 18. This checks
the song task's lifetime. It does not compare speaker output.

Five Psalmody sources and the three example songs on the rewrite DVD
come from the original compressed archives. The test compares those
archives byte for byte and checks that they expand. It compares the
four sources compressed at build time after expansion.

An occasional stall on exit also occurs on the stock DVD. In
`Apps/Strut/Strut.HC`, `CleanUp` clears `ode` before `SettingsPop`.
`Adam/TaskSettings.HC` unlinks the saved settings and calls `Cd` before
restoring `draw_it`. Releasing the drive lock can yield to WinMgr in
that interval. On a stock VMware boot with one CPU and 1 GiB of RAM,
WinMgr stopped at 0x2DE3D867, 0x3F bytes into `DrawIt`. The Shift-Esc
release was still queued. On a rewrite boot under QEMU the addresses
were 0x15234867 and 0x15234828. The first mass read uses a null `ode`.

After five seconds without progress at stage 17 the driver checks for
that instruction offset, the pending release, an empty settings stack
and a null `ode`. It resolves `DrawIt`, `Strut` and `ode` in the task's
own hash table. If all five applications started and these checks match,
it saves the screen and reports the addresses. A CI shard boots once
more in a separate directory and must pass the entire five-application
test. A second occurrence, or any occurrence outside CI, fails the test.
Other stalls keep their original timeout.

## RawHide through TreeCheckers

`make test-ostest-games` runs stages 18 through 24 separately. The driver
checks Terry A. Davis's full DVD source byte for byte and compiles the whole
suite. It then copies two ranges to the guest RAM disk, the declarations
before `OSTestSuite()` and the statements from `TS("RawHide")` up to
`TS("RadixDort")` exclusive. It sets the original counter to 18 and runs
these files with the original game and input routines.

The scratch registry starts with X-Caliber's two tips dismissed
(`msg_flags=3` in `Apps/X-Caliber/X-Caliber.HC`). The driver checks the
stage number, description and live drawing callback in a new user task
for RawHide, KeepAway, XCaliber, Wenceslas, BomberGolf, TheDead and
TreeCheckers. All seven calls must return. The saved settings run passed
on both the pinned DVD and UnholyOS with one CPU and 512 MiB of RAM.

```sh
build/Linux/TestBoot --ostest-games qemu-system-x86_64 build/unholyos.iso build/late
build/Linux/TestBoot --ostest-games-reference qemu-system-x86_64 /path/to/pinned.iso build/late-stock
```

Use `make test-ostest-games-fresh` or `--ostest-games-fresh-reference`
to keep the original registry defaults. This run can stall at the tip
described below. Both modes leave the installed registry untouched.

## RadixSort through Interrupts

`make test-ostest-multicore` boots a temporary FAT32 snapshot with
four CPUs and 512 MiB. It checks the [three restored documents](SourceLayout.md)
in the guest and runs `Demo/Dsk/SerializeTree.HC` while the current drive
still contains the demo directory. It then checks the original suite bytes
and compiles the entire suite. The driver copies the declarations and
the contiguous calls for stages 25 through 33 to a RAM disk.

The first label in the original source is `RadixDort`. During each stage,
the driver checks the new user task's own symbol table for a function from
the selected demo. It waits for the final call to return and checks the
compiler module left by LoadTest. The original DVD skips LoadTest because
the boot drive is read-only. The other eight stages ran on both systems.

```sh
build/Linux/TestBoot --ostest-multicore-reference qemu-system-x86_64 /path/to/TOS_Distro.ISO build/ostest-mp-reference
```

## Multicore load

`make test-multicore-load` runs Terry A. Davis's `Demo/MultiCore/LoadTest.HC`
on four CPUs. QEMU keeps writes in a temporary snapshot of the FAT32 boot
disk. The test starts with no `Compiler.BIN.Z` in the compiler directory.
It sends a space when the file appears or the guest reaches a 30-second
deadline. The demo must return with all three workers accounted for.

The compiler worker runs silently, so the test checks the serial log for
compiler exceptions and reads the new module back through HolyC. It saves
the expanded bytes in `build/multicore-load/Compiler.BIN` and checks the
signature, file size and patch table offset.

## Continuous hard-drive run

Run `make test-ostest-disk` to execute Terry A. Davis's complete
`Misc/OSTestSuite.HC` from BlackDiamond through TaskRep. This optional
test boots a temporary snapshot of the FAT32 hard drive in QEMU with
four CPUs and 1 GiB. It keeps the normal writable home directory. The
XCaliber registry entry marks the tips as already seen, as in
`test-ostest-games`. Changes to the registry and files go away at shutdown.

The driver checks the suite's bytes before calling `ExeFile` once. Each
call to `TS` increments `ts_i` and executes the registry branch
`TempleOS/OSTestSuite`. The test uses that branch to record the counter
in the guest. This catches fast reports that can finish between two
host reads and avoids losing a stage when a game resets the progress bars.
The driver defines `TSFinish` before the run and calls it in the same
command as `ExeFile`. The guest can report the final counter and the
module written by LoadTest even if a key typed during the return to the
prompt would be lost. The driver sends no input while the suite runs.

After the elapsed-time report and return to the caller, the test checks
all 171 counters in order. It saves them as little-endian 64-bit integers
from 1 through 171 in `build/ostest-disk/stages.bin`. The displayed stage
numbers start at zero. The compiler directory starts without a module.
The driver verifies the identity of the calling task, then checks the
module's header, file size and patch table offset.

The test rejects missing attachments, `OutMem` and a change in the number
of compiler exceptions. The original GlblVars demo raises one on both
systems. The focused tests still check individual diagnostics, live draw
callbacks, song tasks and worker functions. A stage entry alone only
shows that the suite reached the call.

## VMware Workstation

Use a fresh VM directory on a drive Workstation can read. For example,
from WSL in a Windows checkout, run

```
make -j4 run-vmware-suite VMWARE_DIR=VMs/suite1
```

`make vmware-suite` prepares the same machine without starting it. This
profile uses BIOS, four CPUs, 1 GiB and an IDE disk on the primary master.
The build puts the C-drive kernel in `build/suite-c` and checks the suite
and startup file on the FAT32 image. Workstation writes to its own copy.
The tool refuses to reuse an existing suite VM directory.

The test floppy queues the `1` key through BIOS INT 16h and transfers
control to the original MBR at 0000:7C00. The menu, partition
loader and kernel follow the ordinary hard-drive path. No further host
input is needed. The CI target `test-vmware-menu` exercises the same
floppy on a snapshot of the D-drive test disk in QEMU.

`Linux/Fixtures/VMwareSuite.HC` runs from `Home/Once.HC.Z`. It waits for
AutoComplete to register its exit callback before starting BlackDiamond.
On both TempleOS and UnholyOS, closing the task before its first instruction
can leave `ac.task` pointing at freed storage. Another user task can reuse
that address. The fixture sets the same XCaliber tips as the QEMU test,
then calls the original suite once. It records the number of registry
calls, `ts_i`, guest time and the displayed name at each step.

Watch `VMs/suite1/UnholyOS-Suite/serial.log`. After the line beginning
`OS suite end 171 171 1`, power off this test VM and run

```
make test-vmware-suite-result VMWARE_DIR=VMs/suite1
```

The checker reads the stopped VM's flat disk, walks the FAT chains and
compares the installed suite with the expanded DVD file. It checks all
171 names in source order and requires the compiler exception in
GlblVars. It also expands `Compiler/Compiler.BIN.Z` from LoadTest and
checks the TOSB signature, length, patch table offset and a rolling
checksum against the guest's report. A missing final line fails the
check even when all 171 stages started.

`make test-tour-suite` covers the other way into the suite. It selects
Part 12 in the original tour, accepts the prompt in `TourC.IN` and
requires a new task with a live draw callback and a local BlackDiamond
definition. It stops there. Use the disk run for the full sequence.

## Remaining work

The baseline native suite advanced past absent BlackDiamond and Talons
files and then waited for a popup from the missing FlatTops source. After
restoring the first three games, the next missing-source stall was ZoneOut.
Restoring the six source files fixed those media omissions without changing
the suite or its assertions. The remaining thirteen demo paths are now
restored, and the prefix additionally requires actual live draw callbacks
for Varoom, Rocket, RocketScience, BattleLines, BigGuns, FlapBat, Titanium and
ToTheFront. Separate runs cover stages 13 through 17, 18 through 24
and 25 through 33.

A separate four-CPU run on a 512 MiB writable disk reached every stage
from 25 through 153. It reported `OutMem` during StkGrow at stage 143.
A fresh boot starting at StkGrow reached the final report and returned
without that exception. The stack demo requires a large contiguous block.
After allocating and releasing five 32 MiB blocks, both the original and
native 512 MiB DVDs raised `OutMem` on the third recursion test. The
continuous run uses 1 GiB. Allocation patterns can still differ.

With a new registry, the original `DoXCaliber` looks for the solar-storm
tip once, after `Sleep(100)`. A tip that opens later can stall stage 20.
The [Workstation probe](VMware.md#check-the-first-x-caliber-tip-and-supplemental-drafts)
samples the popup every two milliseconds. If it still awaits a message
after three seconds, the observer repeats Ctrl+Down and Space and
records the intervention.

In two paired runs the stock guest first showed the tip at 236 and
258 ms and required the second set of keys. The GCC and Clang guests
showed it at 29 and 20 ms and returned unaided. Timing depends on host
load. These runs isolate a first-use delay. The continuous suite still
checks for a two-minute pause and saves the screen and CPU registers
if it sees one.
