# Percent signs in HolyC paths

Terry A. Davis's `Kernel/BlkDev/DskStrA.HC` passes directory components
and the final filename to `CatPrint` as format strings with no arguments.
This matters even when the path names a drive that does not exist.

| HolyC expression | Result |
| --- | --- |
| `DirNameAbs("X:/One%%two/%%/a%Yb")` | `X:/One%two/%/ab` |
| `FileNameAbs("x:/A%%B/name%%.HC")` | `x:/A%B/name%.HC` |
| `FileNameAbs("X:/Leaf%s.HC")` | Throws `StrPrint` |
| `MountFile("X:/Folder%d/Image")` | Throws `StrPrint` before choosing a drive |
| `MountFile("X:/Image%s.ISO.C")` | Throws `StrPrint` in the final component |
| `DirNameAbs("X:/Folder")` with a current directory and no current drive | Throws `Drv` |

`DirNameAbs` checks the current drive with `Drv2Let` before it reads
the drive prefix. When the task has no current directory, it returns
a copy of the input before trimming or formatting it.

`MountFile` applies the default `.ISO.C` extension and expands the path
before looking for an unused letter from M through P. The
[partition and mount probe](../Linux/Fixtures/PartitionDeclProbe.HC)
checks these exceptions and the HolyC declarations for both commands.

## Names on disk

`Cd` in `Kernel/BlkDev/DskDirB.HC` looks up each directory by its literal
name. After a successful lookup it uses `CatPrint` to update the task's
path. A directory named `Fmt%%Dir` at the root therefore leaves
`Fs->cur_dir` set to `/Fmt%Dir`.

`FileWrite` in `Kernel/BlkDev/DskFile.HC` builds an absolute name for
the resident file table and passes the original name to `DirContextNew`.
Writing `Pct%%.TXT` creates an entry with two percent signs. Both
`FileRead` and `FOpen` use the formatted name for lookup, so the same
file opens as `Pct%%%%.TXT`.

## Native implementation and checks

`StrPrintNoArgs` in `Kernel/StrPrint.UCPP` uses the same flag parser as
`StrPrintJoin`. It compacts a temporary string in place. A conversion
that needs an argument returns an error so callers can free their
buffers before raising the HolyC exception. For an ordinary `StrPrint`
call, a missing width or precision argument raises the exception before
the formatter writes the final zero byte. The NASM entry points in
`Kernel/KUtils.asm` keep the original argument counts.

Run `make test-cluster-entry` for [the path checks](../Linux/Fixtures/PathFormatProbe.HC)
and [the function records](../Linux/Fixtures/PathDeclProbe.HC).
The latter checks 29 declarations from `Kernel/KernelC.HH`, including
the private `Cd2DirEntry` and the zero-argument `FileNameTmpTxt` and
`DrvRep`. Run `make test-doldoc-help test-supplemental-media` to check
the HolyC links and the native source index on the DVD.

## Adam file commands

The original `Adam/ABlkDev/ADskA.HC` counts one for each invocation of
`CopyTree2`, even for an empty list. Copying one file inside a subdirectory
returns three. The destination root and the subdirectory both count.

`DelTreeFiles` removes files and leaves directories in place.
`DelTreeDirs` calls `Del` with `make_mask` set. That enters each child
directory and deletes its contents. An empty child stays in place and
contributes zero. The public `DelTree` makes two further calls to `Del`.

`Size1` in `ADskB.HC` looks up the drive of a compressed file when the
caller requests expansion. Passing a rounding unit still performs this
lookup, even though rounding ultimately uses the stored size. An invalid
drive raises `Drv` in either case. `SizeRep1` in `Adam/Opt/Utils/LineRep.HC`
uses the same lookup.

Run `make test-cluster-entry` to exercise the
[tree calls](../Linux/Fixtures/ADskTreeProbe.HC) on a temporary RAM drive
and check [30 function records](../Linux/Fixtures/ADskDeclProbe.HC).
The records link to the archived `ADskA.HC` and `ADskB.HC` and the installed
`LineRep.HC`. The native index also locates the three dump routines in
`ADskADump.UCPP`, which the compiler module builds alongside `DocD`.
