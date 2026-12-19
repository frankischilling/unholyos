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
- `Kernel/SerialDev/Keyboard.HC::KbdInit` sets the keyboard LEDs from
  the scan code and unmasks IRQ1. An explicit HolyC call repeats setup
  even if the boot code has already initialized the keyboard.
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

## Guest checks

`make test-boot-case-512` checks the installer's entry point, parent,
return address and argument before the compiler loads. The failure
tests also check that an installation attempt completed and that the
task left both the run queue and the delayed cleanup queue before the
heap inspection.

`make test-mouse-state` runs `Linux/Fixtures/InputInitProbe.HC` after
the mouse motion and click tests. The probe replaces the queues, masks
IRQ1, runs keyboard setup, seeds pending input and calls the installer
through a function pointer. The same source runs on the original DVD
with `TestBoot --mouse-state-reference`. The five checks produce
`Input install 1F`. The harness then types `6*7;` and checks for 42.
This exercises emulated PS/2 devices. It does not cover physical
keyboards, missing devices or concurrent resets.
