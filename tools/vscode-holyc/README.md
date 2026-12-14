# HolyC Syntax for VS Code

HolyC Syntax highlights `.HC`, `.HH`, and `.holyc` files. It recognizes
HolyC types, packed character literals, nested comments, compiler directives
such as `#exe`, and mnemonics, registers, and labels in inline `asm` blocks.
It also highlights DolDoc commands embedded in source comments and strings.

## Install

In VS Code, run **Extensions: Install from VSIX…** and select the package.
Open a HolyC file and check that the status bar shows **HolyC**.

For TempleOS `.PRJ` files, select **HolyC** in the language picker or set a
file association in your workspace settings.

```json
{
  "files.associations": {
    "*.PRJ": "holyc"
  }
}
```

The grammar reads plain text. Decompress `.HC.Z` and `.HH.Z` before opening
them. To use a different language mode for a C++ `.hh` file, select **C++** in
the language picker or set a workspace-specific file association.

## Package from source

Run from `tools/vscode-holyc` with Node.js and npm installed.

```sh
npx --yes @vscode/vsce@4.1.1 package --out holyc-syntax-0.1.0.vsix
```

## References

Terry A. Davis wrote HolyC and TempleOS. The grammar follows the pinned
TempleOS `Compiler/Lex.HC` and `Compiler/OpCodes.DD`, with standard TextMate
scopes for VS Code themes.

- [TempleOS](https://www.templeos.org/)
- [HolyC language notes](https://tinkeros.github.io/WbTempleOS/Doc/HolyC.html)
- [Pinned TempleOS source](https://github.com/cia-foundation/TempleOS/tree/c26482bb6ad3f80106d28504ec5db3c6a360732c/Compiler)
