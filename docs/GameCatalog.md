# Game and graphics comparisons

For interactive comparisons, start [VMware Workstation](VMware.md) with
`make run` and `make run-vmware-reference`. For a whole catalog, use
Workstation or Linux QEMU with KVM. Use the same monitor on both DVDs.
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

The driver opens a fresh DVD session per entry. It runs the source
include, handles startup dialogs and saves two images with the intervening
window update count. It enters the same program as the menu shortcut without testing
the icon hitbox. Models gets a ball with the default dimensions.
ToTheFront gets two human players and seed 12345.

The two wallpaper demos need to stay loaded in Adam. A regular include
prints a warning and returns. For WallPaperFish the driver checks that
Adam installed the callback, exposes part of the desktop and verifies
movement in both the fish coordinates and the captured pixels. For
WallPaperCtrl it exposes the control, drags the sliders, checks their
pixels and verifies that the control stays attached during the sample.
These rows are marked `wallpaper` and `control`.

## Run the catalog on Workstation

Use a new directory on a local drive visible to Workstation. Allow about
10 GiB for both sets of private DVDs and captures, plus the active VMs.
From WSL, give Make a path under `/mnt/c` or another mounted Windows drive.
For a single comparison, run

```sh
export VMWARE_DIR=/mnt/c/Temp/catalog-talons
export TEMPLEOS_REFERENCE_ISO=/mnt/c/Temp/TempleOS.ISO
export CATALOG_SOURCES=Demo/Games/Talons.HC
make -j1 -k vmware-catalog vmware-catalog-reference
make vmware-catalog-report
```

For the complete set, unset `CATALOG_SOURCES`, select another
`VMWARE_DIR` and repeat both Make commands. The report is
`$VMWARE_DIR/catalog/index.html`. Every case keeps its own `Once.HC`,
`case.iso`, guest directory, serial log, text and PPM captures and
`sample.tsv`. A failed case has no sample. The report lists missing
results and returns an error if either side is incomplete.

The host copies the DVD and gives the first terminal a private
`Once.HC`. The boot still goes through `HomeSys`. The observer waits
for `ACTask` to register its cleanup callback before closing AutoComplete.
Closing it earlier can leave `ac.task` pointing at the next task to use
that address. The observer sends keys to the focused task and uses
`MsSet` for clicks and drags. It saves `gr.dc2`, the text cells and the
16-color palette twice. The host reads those buffers from the running
guest's memory image before stopping the VM. This checks the composed
screen before the VGA plane conversion. The slider comparison covers all
62 by 70 pixels after a drag beyond the left slider's upper limit and a
click on the right slider.

`make test-vmware-catalog-media` boots a copy of the rewrite DVD in QEMU
and reads both saved slider frames through the monitor. It runs in CI
without a Workstation installation.

## Run the catalog on KVM

Use Linux QEMU with access to `/dev/kvm`. The driver types the include
at the prompt, checks the typed line and captures VGA output. It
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
The rate counts `winmgr.updates` over a nominal three seconds. Workstation
uses the guest's `tS` clock. KVM uses the host clock. Keep rates from the
two clocks separate, especially under load.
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
