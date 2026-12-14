# Terminal aliases

The DVD and hard disk include three HolyC files in `/Home/Snippets`.
They stay off until you load them. Run each line once at the HolyC prompt
to use all three together.

```c
AdamFile("~/Snippets/CdAlias.HC");
AdamFile("~/Snippets/DelAlias.HC");
AdamFile("~/Snippets/EdAlias.HC");
```

`AdamFile` loads the input handlers in Adam, so they keep working after
you close the terminal. The aliases take plain paths without quotes or a
trailing semicolon. Try these commands one at a time.

```text
cd ~/Snippets
ed CdAlias.HC
cd
del
```

Press Shift+Esc to leave the editor without saving. A bare `cd` returns
home. A bare `del` prints its usage. On a writable drive, `del path`
permanently removes a file or an empty directory. `del -r path` removes
the directory and its contents.

Each handler saves the one it replaces. Turn them off in reverse order.

```c
EdAliasOff;
DelAliasOff;
CdAliasOff;
```

The files come from [UnholyOS Snippets at 4972f98](https://github.com/frankischilling/unholyos-snippets/tree/4972f98d67cd3ee872e08903c9359e51f238a52f).
The build uses the checked-in HolyC files and needs no network access.
Run `make test-home-snippets` to exercise the three handlers from the DVD
with a scratch file on a RAM drive.
