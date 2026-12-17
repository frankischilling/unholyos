# Game and graphics comparisons

For interactive comparisons, start [VMware Workstation](VMware.md) with
`make run` and `make run-vmware-reference`. The automated catalog below
uses QEMU's monitor to read the window update counters on both DVDs.
The desktop FPS indicator in `Adam/WinMgr.HC` and `Adam/WinMgr.UCPP` uses
the time since the preceding update. One reading cannot establish a
sustained frame rate.

Terry A. Davis's `PersonalMenu.DD` has 11 entries under Fun Games and 12
under Unfun Games, including Models. The catalog covers the 16 menu
entries in `Demo/Games` and the seven in `Apps`. It also runs the other
14 top-level game files, Stadium and all 50 programs in `Demo/Graphics`.
That makes 88 distinct launches per DVD. StadiumGen builds an asset.
It is separate from the playable Stadium program.

`make -j4 test-original-apps` runs the interaction tests for all 12
directories in Terry A. Davis's `Apps` tree. These include the seven
catalog applications, Logic, Budget, Psalmody, Vocabulary and TimeClock.
Vocabulary runs with the search demos. TimeClock runs on the 512 MiB
guest-built DVD. Each test covers selected actions in the original program.

The driver opens a fresh DVD session per entry. It types the source
include at the HolyC prompt, checks the typed line, handles startup
dialogs and saves two VGA images with the intervening window update
count. It enters the same program as the menu shortcut without testing
the icon hitbox. Models gets a ball with the default dimensions.
ToTheFront gets two human players and seed 12345.

The two wallpaper demos need to stay loaded in Adam. A regular include
prints a warning and returns. For WallPaperFish the driver checks that
Adam installed the callback, exposes part of the desktop and verifies
movement in both the fish coordinates and the captured pixels. For
WallPaperCtrl it exposes the control, drags the sliders, checks their
pixels and verifies that the control stays attached during the sample.
These rows are marked `wallpaper` and `control`.

## Run the catalog

Use Linux QEMU with access to `/dev/kvm`. The driver requires KVM and
checks `query-kvm` after connecting. It uses the PC machine, one qemu64
vCPU, 512 MiB RAM, real-time RTC and a 640 by 480 VGA display. See
[Scheduled frames](ScheduledFrames.md) for the stock DVD hash and the
pinned source revision.

```sh
make -j8 all build/Linux/TestBoot build/Linux/CatalogReport
export TEMPLEOS_REFERENCE_ISO=/path/to/TOS_Distro.ISO
make -j1 -k catalog catalog-reference
make catalog-report
```

Open `build/catalog/index.html`. Each capture directory has the guest
text layer, the original first and last PPM images, QEMU and serial
logs and a tab-separated sample. Use a fresh `CATALOG_DIR` per build.
The report command fails on missing records and still lists the gaps.
For a quick coverage pass, use parallel Make jobs. Run suspected
slowdowns separately with the same host CPU affinity. For example,

```sh
taskset -c 6 make -j1 CATALOG_SECONDS=12 catalog/Demo/Games/Talons catalog-reference/Demo/Games/Talons
```

## What rate should I expect?

The window manager schedules one update every 1001/30000 seconds.
`Demo/Games/TheDead.HC` and `Demo/Graphics/SpritePlot.HC` describe
the drawing callback as running at 30 FPS. `Demo/Graphics/SunMoon.HC`
calls `Refresh` once per step. BlackDiamond counts penalty time in
drawing callbacks and explicitly warns that the timing is irregular.

Other programs do work between refreshes. Talons gives terrain drawing
a budget of `JIFFY_FREQ/40` ticks and waits for a refresh. That budget
alone does not set the frame rate. Bounce yields after plotting 16 pixels.
PredatorPrey waits for the participating processors to finish each step.
Compare each program with the same source, input and CPU count on the
stock DVD. Keep any local timing or input waits when investigating a
result below 30.

## Interpreting a row

The stock period comes from `WINMGR_PERIOD` in `Kernel/KernelA.HH`.
The rate counts `winmgr.updates` over three host seconds by default.
Set `CATALOG_SECONDS` to a positive whole number for a longer sample.
Talons, X-Caliber and ToTheFront wait for the drawing callback and two
completed updates to keep startup work out of the timing. Guest scheduling,
the timing of two monitor reads and other VMs affect the result. A
`draw` label means the owner installed a drawing callback. `settings`
records a change in saved task settings. `screen` means the driver
observed the screen without either signal. An idle prompt on a terminal
body row counts as `returned` even if the include has scrolled offscreen,
as it can in `Demo/Graphics/EdSprite.HC`. The report omits a rate
when a program changes state or returns to the prompt. The filter shows
any row with a rate below 30 on either guest, including runs close to the
stock period. A single update changes a three-second result by about
0.33 updates per second. Two identical captures can be a
stationary board, a prompt or two frames at the same animation phase.

The rate is a window manager measurement. It cannot establish display
latency, unique animation frames, simulation rate, completion of a game
or equality of its rules. Use the individual input and raster tests for
those checks. The scheduled frame probes measure consecutive callbacks
and time spent drawing before presentation. The desktop period stays
unchanged even when a game updates its simulation more frequently.

For the generated Models meshes run `FRAME_ACCEL=kvm make test-gr-models`
and use `FRAME_ACCEL=kvm` with `TestBoot --gr-models-reference` on the
stock DVD. On the tested Core i7-13700H, the 2,778-byte ball produced by
TempleOS has FNV-1a hash `40D5250A76D4F521` under KVM and
`3C7D782B6A51B090` under TCG. The driver checks the corresponding stock
hash. The catalog itself captures the model generator's visible result.

## Check the VGA conversion loop

Run `make test-color-planes` to compare the guest assembly with a
byte-by-byte conversion. It checks shared and unaligned buffers, sparse
lists of changed screen words and alternate byte tables. The list
timings use ordinary RAM as the destination. They exclude the VM's
VGA device and cannot predict a game's FPS.
