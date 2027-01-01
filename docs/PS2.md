# PS/2 initialization from HolyC

Terry A. Davis’s `Kernel/KMain.HC` initializes the input queues and
keyboard, then passes `&MsHardDrvrInstall` to `Spawn`. In
`Kernel/KMain.UCPP`, Adam queues the same installer before loading the
compiler. The task starts on the current CPU with a zero argument and
returns through `Exit`. An EFI boot with an active USB mouse keeps its
USB driver.

The window manager waits for an installation attempt before polling
the mouse. Once Adam starts serving jobs, the window manager calls
`TaskKillDying` to reclaim exited tasks. If startup stops before the
window manager runs, the idle loop in `Kernel/KStart64.asm` yields
to pending work and handles delayed cleanup itself.

- `Kernel/SerialDev/Mouse.HC::KbdMsInit` replaces five queues, clears
  the keyboard and mouse records, centers the pointer and copies the
  initial state to `ms_hard_last`. A second call allocates fresh queues
  and leaves the old allocations alone. The native DVD port prompt and
  kernel startup can share an earlier initialization.
- On the legacy BIOS path, `Kernel/SerialDev/Keyboard.HC::KbdInit`
  flushes the controller, disables the mouse and enables the keyboard.
  It sends `0xF0` and `0x02` to select scan set 2, sets the LEDs from
  the scan code and unmasks IRQ1. An explicit HolyC call repeats setup
  even if the boot code has already initialized the keyboard.
  During native boot the fallback console polls before the mouse task
  clears the queues. It would interpret a pending `0xFA` as a key
  release, so startup consumes those acknowledgements and stages any
  other input. An explicit HolyC call leaves the replies at the port.
- `Kernel/SerialDev/Mouse.HC::MsHardDrvrInstall` takes a dummy `I64`
  argument with a default of zero. The declaration in `Kernel/KernelC.HH`
  omits it. The desktop uses the implementation signature so the caller
  supplies the same stack slot as `Spawn`. The adapter removes eight
  bytes and extends the Boolean result. Code that declares its own
  function pointer should use the one-argument form.

The legacy PS/2 path clears stale device capabilities before it probes
the mouse. As in `MsHardRst`, an unanswered command does not prevent the
driver from enabling IRQ12. `KbdMsRst` drains the controller and clears
the two decoded byte queues, the scan code queue and the keyboard reset
flag. The [ThinkPad](ThinkPad.md) and EFI USB paths retain their device
setup rules.

HolyC can call the private controller routines by address. In
`Keyboard.HC`, `KbdCmdSend` and `KbdCmdRead` throw with tag zero on
timeout. A direct read returns the next data byte, including a byte from
the mouse. Firmware setup can still request a specific device and queue
other input. `KbdLEDsSet` leaves the replies for the legacy keyboard
interrupt. The caller of `KbdMsCmdAck(...)` removes the count and all
arguments. Each command gets up to five attempts, including when the
preceding command needed retries.

`KbdCmdSend` and `KbdCmdRead` wait up to 125 ms. `KbdCmdFlush` reads
the data port for 30 ms. The controller uses HPET when available, as
`Kernel/KMisc.HC::tS` does. Without HPET, the native code measures
elapsed time with the timestamp counter. The PIT used by the original
`tS` needs interrupts to count full periods, and controller setup can
run with interrupts masked. Packet timestamps still use the timestamp
counter on both paths.

`Mouse.HC::MsHardPktRead` stages bytes even if the driver has yet to
install. The IRQ handler checks installation before calling it.
`MsHardGetType` sets the wheel flag for ID 3 and the extra button flag
for ID 4. On a legacy BIOS with the extended BIOS data area at segment
`0x9FC0`, `MsHardRst` writes 1 to `0x9FC30`, as in the original.

## Controller replies and packet queues

Terry A. Davis's `Kernel/SerialDev/Keyboard.HC::KbdMsCmdAck` gives each
mouse command five attempts. A timeout drains the controller before the
next attempt. A reply other than `0xFA` triggers a retry without a drain.
After the reset command, `Mouse.HC::MsHardRst` waits up to ten seconds
for the first reply and tries one more read for the device ID. The
legacy driver uses HPET or the timestamp counter because the PIT cannot
track multiple periods with interrupts masked during installation.

During mouse installation, both interrupt handlers acknowledge the
interrupt and set `kbd.rst` without reading the data port. IRQ12 does
the same if the mouse is absent. When the next byte arrives after a
gap longer than an eighth of a second, the driver drops the incomplete
packet. As in `KbdPktRead` and `MsHardPktRead`, a completed packet moves
to the second queue one byte at a time. If the queue fills up, the bytes
that fit stay there.

On a BIOS boot with the legacy controller, IRQ1 calls `KbdPktRead`
and IRQ12 calls `MsHardPktRead`. IRQ1 records the address of the saved
instruction pointer in `keydev.ctrl_alt_ret_addr`. The interrupt frame
is live only during the handler. `Mouse.HC::KbdMsHndlr` polls the mouse
first when requested, provided it is installed and IRQ12 has yet to
fire. A keyboard poll reads any bytes left at the port.

The window manager requests only a mouse poll with interrupts enabled.
A key can arrive just as the poll masks interrupts. In this case
`KbdMsHndlr` leaves the keyboard byte for IRQ1. Reading it as part of a
mouse packet lost characters during command entry. Explicit polling
with interrupts masked follows the original read order.

A task callback can inspect its callers with `Caller`. A key from the
private queue in [InputFrames.HC](../Linux/Fixtures/InputFrames.HC)
passes through `KbdMsHndlr`, `KbdHndlr` and `KbdBuildSC`. In debugger
mode [GetKey](../Kernel/SerialDev/Message.UCPP) polls the same handlers
with interrupts masked. The callback sees the previous `kbd.scan_code`
and the new `kbd.last_down_scan_code`. If it throws, the assignment to
`kbd.scan_code` never runs. A key release updates the two bitmaps and
queues the scan code without calling the Ctrl+Alt handler.

`make test-adam-startup` checks these calls and the window input messages.
`make run-vmware-doc` expects `Input frames 3FF 3FFF DONE` on both guests.
The direct `KbdBuildSC` call selects interrupt dispatch with a flag.
The separate keyboard port checks exercise IRQ1.

A pending interrupt can also arrive after startup has drained the
controller. The native handlers skip an empty data port to avoid
queuing a stale key on the fallback console. A status of `0xFF` stops
polling so a missing controller cannot trap the task in the loop.
The AHCI and EFI paths keep using the auxiliary status bit to
distinguish devices when they share a polling loop.

On the legacy PS/2 path, `KbdTypeMatic` and lock key changes leave
replies at the controller. With IRQ1 enabled, the two LED acknowledgements
appear as key releases in `Demo/MsgLoop.HC`. With delivery disabled,
QEMU 8.2.2 left one `0xFA` byte at the port for each command pair.

## Finding the input code in DolDoc

At the prompt, `Ed("MN:Char2ScanCode");` follows the live HolyC link
to Terry A. Davis’s original routine. Use `Ed("MN:Char2ScanCodeCpp");`
for the C++ body or `Ed("MN:Char2ScanCodeHC");` for the assembly adapter.
The latter opens the macro call that emits the entry point.

The source index also covers the queue helpers `KbdStageByte` and
`MsHardStageByte`. The retry and reset helpers `KbdMsRetry` and
`MsHardResetWait` open in their respective headers. `MN:KbdPktRead`
and `MN:MsHardPktRead` open the assembly entries. To see the C++ reader,
use `Ed("FF:::/Kernel/SerialDev/Mouse.UCPP,MsHardPktRead");`.
The original bodies are in `::/Kernel/SerialDev/Keyboard.HC.Z` and
`::/Kernel/SerialDev/Mouse.HC.Z`.

## Guest checks

`make test-boot-case-512` checks the installer's entry point, parent,
return address and argument before the compiler loads. The failure
tests also check that an installation attempt completed and that the
task left both the run queue and the delayed cleanup queue before the
heap inspection.

`make test-mouse-state` runs the same
[coordinate probe](../Linux/Fixtures/MouseScaleProbe.HC) on the native
DVD that `TestBoot --mouse-state-reference` runs on TempleOS. It checks
726 combinations of wheel positions and scales, 240 pairs of edge
corrections and 90 speed samples. With a grid spacing of 2⁻⁶⁴, the wheel
position stays at 7. The probe also checks that the x87 control word
survives the calculations. It saves the mouse and grid records, keyboard
scan code and clock calibration and restores them before enabling
interrupts again.

`make test-mouse-state` runs `Linux/Fixtures/InputInitProbe.HC` after
the mouse motion and click tests. The probe replaces the queues, masks
IRQ1, runs keyboard setup, seeds pending input and calls the installer
through a function pointer. The same source runs on the original DVD
with `TestBoot --mouse-state-reference`. The five checks produce
`Input install 1F`. The harness then types `6*7;` and checks for 42.

[InputPacketProbe.HC](../Linux/Fixtures/InputPacketProbe.HC) uses private
queues and the controller's output buffers. It invokes the installed IRQ1
and IRQ12 gates with software interrupts. Both guests reported
`Input packets 3FF DONE`, `Repeat rate FA 0 0 DONE` and
`LED replies FA 1 DONE`. The startup tests check delivery with interrupts
enabled. The host test `make test-usb-hid` also exercises retry exhaustion,
late replies, a missing reply and a wrapping timer.

[InputPollProbe.HC](../Linux/Fixtures/InputPollProbe.HC) writes bytes
with the opposite device tag before invoking each interrupt gate.
It also checks the poll order, the handoff to IRQ12 and the saved
return address. The original DVD and UnholyOS both printed
`Input polling FF DONE`.

`make test-processor-services` runs [MousePortProbe.HC](../Linux/Fixtures/MousePortProbe.HC)
and [KeyboardCommandProbe.HC](../Linux/Fixtures/KeyboardCommandProbe.HC)
as source and compiled modules. The first checks partial packets,
queue reset, wheel detection and the controller configuration byte.
The second reads a mouse byte, checks the LED reply, sends empty and
multi-command lists and catches a read timeout. Both check stack cleanup
and the interrupt flag. The expected lines are `Mouse ports 7F DONE`
and `Port commands 7F DONE`.

`make test-mouse-state` runs [KeyboardTimerProbe.HC](../Linux/Fixtures/KeyboardTimerProbe.HC)
on a single CPU with HPET. It masks interrupts, disables the two PS/2
ports and temporarily sets the recorded timestamp frequency to eight
ticks per second. It checks the elapsed time for a flush and an empty
read and checks the zero exception tag. The probe restores the frequency
and controller settings before enabling interrupts again. Both the
original DVD and UnholyOS printed `Controller clock 7 DONE` on QEMU
8.2.2. The host test checks both clock sources across counter wrap and
checks fractional tick rounding.

This exercises emulated PS/2 devices. It does not cover physical
keyboards, missing devices or concurrent resets.
