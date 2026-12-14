# When a task's heap is freed

`Kernel/KTask.HC` in Terry A. Davis's TempleOS splits task exit into two
steps. `TaskEnd` invalidates the task, unlinks it and appends it to the
current CPU's dying queue. Its memory remains allocated for at least
`DYING_JIFFIES`. `TaskKillDying` checks the CPU's deadline before taking
the queue lock. Both the CPU deadline and a task's wake time must be
strictly earlier than the current tick for that task to be freed.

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

## Check the timing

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

Two other tests explicitly request cleanup. The startup probe runs before
Adam's server loop. The menu test holds a key until the old window's heap
has been freed, so its terminal task calls `TaskKillDying` while the
manager remains in the menu.
