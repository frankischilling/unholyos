# Snippets on the DVD and hard disk

Press **F1** and choose **Snippets**, or open the catalog from the HolyC prompt.

```c
Ed("~/Snippets/README.DD");
```

Each guide links to the source and shows how to run it. The tools load
on demand. Press Shift+Esc to leave the editor without saving.

## Two-pane file manager

Include the program once per terminal. Run `FileManager;` again to reopen it.

```c
#include "~/Snippets/FileManager/FileManager.HC"
FileManager;
```

Tab switches panes. F1 opens the manager's help and F10 exits.
Ctrl+D still opens the built-in file manager.

## Plot a column of numbers

```c
ExeFile("~/Snippets/PlotCSV/PlotCSV.HC");
PlotCSV("~/Snippets/PlotCSV/Example.CSV");
```

For your own chart, give `PlotCSV` a file with one number per line and no
header. The catalog also covers `DeskLinks`, `FindSrc`, `HexHead`,
`RecentNotes`, `ScratchForm` and three short compiler examples.

## Terminal aliases

Load the commands you want once per boot. These six can run together.

```c
AdamFile("~/Snippets/CdAlias.HC");
AdamFile("~/Snippets/DelAlias.HC");
AdamFile("~/Snippets/EdAlias.HC");
AdamFile("~/Snippets/Cal.HC");
AdamFile("~/Snippets/LsAlias.HC");
AdamFile("~/Snippets/ClearAlias.HC");
```

`AdamFile` loads the input handlers in Adam, so they keep working after
you close the terminal. The aliases take plain paths without quotes or a
trailing semicolon. Try these commands one at a time.

```text
cd ~/Snippets
ls *.HC
ed CdAlias.HC
cd
del
cal 2 2024
clear
```

A bare `cd` returns
home. A bare `del` prints its usage. On a writable drive, `del path`
permanently removes a file or an empty directory. `del -r path` removes
the directory and its contents.

Each handler saves the one it replaces. Turn them off in reverse order.

```c
ClearAliasOff;
LsAliasOff;
CalOff;
EdAliasOff;
DelAliasOff;
CdAliasOff;
```

## Source and checks

The 17 HolyC files and sample CSV come from
[UnholyOS Snippets at ea8c3fd](https://github.com/frankischilling/unholyos-snippets/tree/ea8c3fd27613cb74fcb845bcffb9707b8f5a8a3e).
Single-file tools live directly in `~/Snippets` so existing alias paths
still work. The catalog and guides use the installed paths. The Paste
guide covers a [Windows host script](https://github.com/frankischilling/unholyos-snippets/tree/ea8c3fd27613cb74fcb845bcffb9707b8f5a8a3e/Paste)
that stays outside the guest. The build uses local files and needs no network.

`make test-supplemental-media` checks installed bytes and guide links.
`make test-home-snippets` opens the catalog, runs the compiler examples,
stacks and removes the six input handlers, and exercises the file manager
on a scratch RAM disk.
