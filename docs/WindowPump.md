# Window messages and refresh

In Terry A. Davis's `Adam/WinMgr.HC`, `WinMgrSleep` queues keyboard and mouse
messages from the previous sample before `WinMsUpdate` reads the next one.
A control can suppress delivery while the caller still receives the mouse
message code. Passing `TRUE` flushes the keyboard FIFO and skips both queues.
`SEMA_JUST_PUMP_MSGS` skips the draw and wait for one call.

During a normal frame, `WinMgrTask` waits for `WinMgrSleep` to return,
updates the tasks in reverse order, then handles menu and mouse actions.
A click handler can see the new frame count and the old button state.
`old_ms` tracks these transitions. `ms_last` holds the sample for the
message queue. A release handler can change one without changing the other.

## Native implementation

`Adam/WinMgr.UCPP` keeps the state of a drag or pending document release
across loop iterations. The original keeps much of it in local variables
across nested calls to `WinMgrSleep`. The manager sets its geometry, calls
`GrSetUpTables`, creates the screen alias and updates window coverage before
setting `RLf_WINMGR`. Adam waits for that flag during native startup.
`Adam/WinRegistry.UCPP` makes the existing `winmgr` binding public at the
point where `Adam/Win.HC` defines it after the extern in `Adam/AExts.HC`.

`Adam/WinMgr.asm` and `Adam/Win.asm` adapt HolyC stack arguments to the
C++ calling convention. `ExtendedASCII` takes no arguments, including
when the Ctrl+Alt+A handler launches it in a separate task.

## Reproduce the comparison

From the repository root, run both commands with a stock TempleOS DVD.

```sh
make test-window-pump
build/Linux/TestBoot --window-pump-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/window-pump-reference
make test-window-startup
build/Linux/TestBoot --window-startup-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/window-startup-reference
```

The pump tests upload `Linux/Fixtures/WindowPumpProbe.HC`. Compare `checks.bin`
and `messages.bin` in the two output directories. The driver also checks
the native entry addresses against the boot exports, closes the character
chooser with Escape and evaluates `6*7` at the prompt. Separate graphics
and unwind tests cover dragging, focus changes and exceptions in callbacks.

The startup tests upload `Linux/Fixtures/WindowStartupProbe.HC` and save
their results in `checks.bin`. The probe checks geometry, the heaps of all
four families of pens, the zoom tables and the shared screen buffers.
The screen alias shares its bitmap with `gr.dc2` and has its own matrix.
Two child tasks set their own window bounds before calling `SrvStartUp`
and `UserStartUp`. Each hook must keep those text and pixel bounds,
attach the terminal and border documents and show the window.

`make test-compiler-failures-adam` also boots a temporary DVD copy that
throws at the first zoom allocation. The driver checks the exception,
the cleared graphics record and manager pointer, and the startup flags.
