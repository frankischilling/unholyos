# When a task's heap is freed

`Kernel/KTask.HC` in Terry A. Davis's TempleOS splits task exit into two
steps. `TaskEnd` invalidates the task, unlinks it and appends it to the
current CPU's dying queue. Its memory remains allocated for at least
`DYING_JIFFIES`. `TaskKillDying` checks the CPU's deadline before taking
the queue lock. Both the CPU deadline and a task's wake time must be
strictly earlier than the current tick for that task to be freed.

The eight-byte store to `task_signature(I64)` also clears `win_inhibit`.
Once the task enters the dying queue, the same eight bytes hold its
previous link. `TaskKillDying` reads the clock again for each wake time
and after unlocking the queue to schedule the next check. Unlike
`Kernel/KTask.HC`, the C++ routine masks local interrupts around the
locked section to prevent reentry on the same CPU.

## Call sites

On CPU 0, `Adam/WinMgr.HC` calls `TaskKillDying` at the top of the
`WinMgrTask` loop after Adam starts serving jobs. Nested calls to
`WinMgrSleep` can draw many frames while a menu stays open. Those calls
leave the queue alone.

On each other CPU, `Kernel/MultiProc.HC` starts Seth in `CoreAPSethInit`.
It installs the local interrupt controller and restores the task at
`CoreAPSethTask`. Seth checks the queue before each job and before
sleeping. In the C++ implementation `JobRunOne` owns the job lock, so
`TaskJobIdle` checks for new work under that lock again before sleeping.

Like `Kernel/Sched.HC`, `Kernel/Sched.asm` switches tasks without freeing
their storage in `_YIELD`. During startup CPU 0 still polls the native
keyboard and mouse driver until the window manager takes over.
`Kernel/KernelAMultiProc.UHPP` holds the processor and dying queue records
from `Kernel/KernelA.HH`. `Compiler/RuntimeMultiProc.inc` supplies the
HolyC declarations from `Kernel/KernelC.HH`.

## Ctrl-Alt-X

In Terry A. Davis's `Kernel/Sched.HC`, `END_FOCUS_USER` saves the old
focus and advances to the next window. With no previous focus the
scheduler starts at Seth. Otherwise it switches FS to the old task.
If `WIf_SELF_FOCUS` is set, the scheduler checks that task for readiness
and leaves it alive. Otherwise it sets `TASKf_KILL_TASK` and enters
`END_RSI_TASK` immediately. A pending Ctrl-Alt-C reaches the new focus
after `TaskEnd` has handled the old one.

`Kernel/Sched.asm` leaves the old pointer in RSI across
`TaskFocusNext`. The scheduler checks the starting task before walking
the queue and validates the old focus again before switching FS.
A stale pointer takes the same path as a missing focus. The direct
HolyC entry also accepts a private circular list, as in `Kernel/Sched.HC`.

`TaskLinkProbe.HC` checks the window callback with interrupts disabled.
The saved frame pointers are 48 bytes apart from the callback to
`CallExtNum` and 80 bytes apart from there to `TaskFocusNext`. The
extension number, argument count, selected task and update flag are
still on the stack. This also covers a missing extension and a queue
where each candidate has `WIf_SELF_FOCUS` set.

The HolyC `Kill` function checks the window manager and the Seth tasks.

[FocusExit.HC](../Linux/Fixtures/FocusExit.HC) puts two child tasks in
the queue. The first check observes which runs when the old focus has
`WIf_SELF_FOCUS` set. The second queues both shortcuts and checks the old
task's callback, wake time and flags while the new focus holds a break
lock. The callback runs once. The original and native Workstation guests
both print `Focus exit FF DONE`. A separate child takes focus and exits.
Its palette callback checks that `TaskEnd` has cleared the focus, still
holds the task lock and has yet to invalidate the signature. It looks
up the caller after the child exits. The result is `Exit hook F DONE`.

Run `make run-vmware-doc` or the individual `test-task-cleanup-1` and
`test-task-cleanup-2` targets.

## HolyC bindings

`TaskStkNew`, `TaskInit`, `TaskDel` and `TaskEnd` are kernel exports.
`Kernel/KernelC.HH` leaves them undeclared. HolyC can take their
addresses and call them through typed pointers. `Kernel/KTask.asm`
adapts the HolyC stack arguments to the C++ entry points.
`Kill` protects the Seth task of every active CPU by looking it up in
`cpu_structs`. A detached task's own `gs` can point elsewhere.

`TaskInit` in `Kernel/KTask.UCPP` takes the next task number from
`sys_num_spawned_tasks`. HolyC reads the same counter through the public
declaration in `Kernel/KernelC.HH`. The CPU count, initial count, lock,
processor table and semaphore array follow `Kernel/KernelB.HH`. Their
hash records point at the kernel's storage and carry `GVF_ALIAS`.

`TaskContextRestore` and `TaskEndNow` use the two assembly labels in
`Kernel/Sched.asm`. Both transfer control without returning to the caller.
The private declarations for `InputFilterTask` and `SysSymImportsResolve`
use the ordinary function names from `Kernel/KernelC.HH`. Adam's help
links lead to the corresponding lines in Terry A. Davis's archived
kernel sources.

The fallback source index points `Exit` at `ExitHC` in `Kernel/KTask.asm`
and both scheduler entries at their labels in `Kernel/Sched.asm`.
The build checks those destinations separately from the live help records.

A HolyC caller can build a pending import with just the 80 bytes in
`Kernel/KernelA.HH`'s `CHashImport`. `SysSymImportsResolve` follows
`module_header_entry` and writes the named patch and its unnamed
continuations relative to `module_base`. A new name ends the group.
The loader keeps its validated patch list for the first pass and counts
any imports still pending when that pass finishes. Compiler startup
checks this count before it publishes the compiler entry points.

## Check the timing and bindings

```sh
make test-task-cleanup-1 test-task-cleanup-2
build/Linux/TestBoot --task-cleanup-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/task-stock-1 1
build/Linux/TestBoot --task-cleanup-reference qemu-system-x86_64 "$TEMPLEOS_REFERENCE_ISO" build/task-stock-2 2
```

`Linux/Fixtures/TaskCleanupProbe.HC` suspends the manager, tests equality
at both deadlines, then resumes the manager to observe automatic disposal.
The two-CPU run also queues two jobs on CPU 1. The first yields beyond the
delay and the second checks that Seth freed the child between jobs.
Compare `checks.bin` for each CPU count.

`TaskLifetimeProbe.HC` checks the four export records and calls each
entry. It initializes a detached task, allocates a second stack and
checks which registers and flags change when an exit callback is set.
It also checks `Kill` on a detached task with a private CPU record.

`TaskExitProbe.HC` reads the initial stacks of two detached tasks created
by `Spawn` and `SpawnQue`. It checks the parent, CPU, hash chain, entry
point, stack position, argument and return address. The old Clang build
printed `Exit frames 1DB DONE` on two CPUs. Both return addresses pointed
to a private helper. With the HolyC address of `Exit` in both slots,
TempleOS and both native builds print `Exit frames 1FF DONE` on one and
two CPUs. The last three bits check that the exit callback runs once
on return, on explicit exit and when a suspended child is killed.

On two CPUs, `TaskDyingProbe.HC` holds CPU 1's queue lock from CPU 0.
This lets it inspect the cleared fields before insertion. It then holds
the lock for at least 25 ticks while a job on CPU 1 calls
`TaskKillDying`. The next deadline must be at least `DYING_JIFFIES`
ticks after the lock was released.

`Linux/Fixtures/TaskStateProbe.HC` uses a private task ring to check that
insertion and removal leave the window update flag alone. It also checks
both update modes on the running task, seeds a separate task, and compares
all seven random results from seed 3, including the F64 bits. A final
sleep lets the scheduler rearm a breakpoint on a local byte. Both systems
print `Task state 1FFF DONE` when all 13 checks pass.

`Linux/Fixtures/TaskBindingsProbe.HC` checks visibility, help indexes,
function flags and storage aliases. It spawns a child that resolves two
imports, drains an empty input queue, resumes at a saved instruction
pointer and exits through `TaskEndNow`. Its patch list exercises unaligned
relative and immediate writes of one, two, four and eight bytes. The
next named patch must stay untouched. Compare `bindings.bin` and
`TaskBindingsProbe-uploaded.bin` between the two systems. The rewrite
also checks seven live addresses against the boot exports.

Two other tests explicitly request cleanup. The startup probe runs before
Adam's server loop. The menu test holds a key until the old window's heap
has been freed, so its terminal task calls `TaskKillDying` while the
manager remains in the menu.
