# Paste host text

Run `HostPaste` on the host, copy text there, then press **Ctrl+Shift+V** in
the UnholyOS terminal or DolDoc editor. On Windows the helper reads the
current clipboard for each paste. Leave it running for repeated pastes.
Ctrl+V and Shift+Insert use the guest clipboard as usual.

Paste supports up to 1 MiB of printable ASCII, tabs, and line breaks after
normalizing line endings. For pastes over 16 KiB, build both the helper and
the guest from this version. Large transfers can take time over the serial
port. The guest inserts the text after receiving the whole paste. Dollar
signs are inserted literally, and text pasted at the prompt stays there
for review. Paste long files into the editor so they fit outside the
terminal's scrollback limit.

## Build the Windows helper

Build from the repository root in a Visual Studio x64 Developer PowerShell.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
cl /nologo /std:c++20 /EHsc /W4 /Fo:build/HostPaste.obj /Fe:build/HostPaste.exe Linux/HostPaste.cpp /link user32.lib ws2_32.lib
```

## VMware Workstation on Windows

Use WSL from the repository root on a Windows drive.

```sh
make run-vmware VMWARE_DIR=VMs/with-paste VMWARE_PASTE_PIPE=unholyos-paste
```

Run the helper in Windows PowerShell.

```powershell
.\build\HostPaste.exe --pipe '\\.\pipe\unholyos-paste'
```

You can use the same options with `run-vmware-hd`. To add paste to an
existing VM, power it off and add a second serial port in Workstation.
Connect it at power on and set it to use named pipe
`\\.\pipe\unholyos-paste`, with the VM end as the server and the peer as
an application. Keep the first serial port for boot logging. Give each
running VM a different pipe name.

## QEMU

Start QEMU with a loopback socket for its second serial port.

```sh
make run-qemu QEMU_PASTE_PORT=39027
```

Run the Windows helper in PowerShell.

```powershell
.\build\HostPaste.exe --tcp 39027
```

On a Linux host, build with `make host-paste` and pipe one clipboard
selection to the helper. Use `wl-paste` on Wayland.

```sh
wl-paste --no-newline | build/Linux/HostPaste --tcp 39027 --stdin
```

Press Ctrl+Shift+V in the guest once the helper is ready. On X11, use
`xclip -selection clipboard -o` in place of `wl-paste --no-newline`.
The Windows helper also accepts `--stdin` for a single transfer.

## Guest behavior

Terry A. Davis's `Adam/DolDoc/DocPutKey.HC` handles Ctrl+V and Shift+Insert
through `ClipPaste` in `Adam/DolDoc/DocClipBoard.HC`. UnholyOS adds the
Ctrl+Shift+V shortcut and contacts COM2 when it is pressed. The temporary
document goes through the existing `DocInsDoc` path after the full transfer
is received and validated. The guest holds its document lock only while
inserting text. Clipboard transfers leave form fields alone.

The helper waits for an acknowledgement before sending up to 16 bytes.
The guest sets the COM2 receive trigger to 14 bytes. With a trigger of
one, [QEMU 8.2.2](https://github.com/qemu/qemu/blob/v8.2.2/hw/char/serial.c#L519-L538)
can stop reading from the host after each byte until the guest reads
the port. The guest still checks the line status before reading each
byte, including the last short block.

## Verification

Run `make test-doc-clipboard` for the QEMU editor check. It exercises the
host shortcut over COM2 alongside the guest copy, cut, and paste shortcuts.
It covers literal dollar signs, tabs, multiple lines and a saved 48 KiB
paste. It also sends a split first block followed by an invalid second
block. The next successful paste must start at the same position, with
none of the rejected text in the document.
