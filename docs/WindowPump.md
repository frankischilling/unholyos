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

`Adam/WinMgr.cpp` keeps the state of a drag or pending document release
across loop iterations. The original keeps much of it in local variables
across nested calls to `WinMgrSleep`. The native startup code sets window
geometry in `WinMgrInit` and creates the screen alias in the manager task.
`Adam/WinRegistry.cpp` makes the existing `winmgr` binding public at the
point where `Adam/Win.HC` defines it after the extern in `Adam/AExts.HC`.

`Adam/WinMgr.asm` and `Adam/Win.asm` adapt HolyC stack arguments to the
C++ calling convention. `ExtendedASCII` takes no arguments, including
when the Ctrl+Alt+A handler launches it in a separate task.

## Reproduce the comparison

From the repository root, run both commands with a stock TempleOS DVD.

```sh
make test-window-pump
build/Linux/TestBoot --window-pump-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/window-pump-reference
```

Both runs upload `Linux/Fixtures/WindowPumpProbe.HC`. Compare `checks.bin`
and `messages.bin` in the two output directories. The driver also checks
the native entry addresses against the boot exports, closes the character
chooser with Escape and evaluates `6*7` at the prompt. Separate graphics
and unwind tests cover dragging, focus changes and exceptions in callbacks.
