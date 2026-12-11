# Original OS test suite

`Misc/OSTestSuite.HC` and the first six games it invokes are restored from
the expanded files on the pinned TempleOS DVD. Their source bytes, including
DolDoc binary data, have not been edited. The DVD version of the suite differs
from the reference Git checkout at two hard-space bytes.

| Source | SHA-256 |
| --- | --- |
| `Misc/OSTestSuite.HC` | `7c781dd70b859572deb09764735dd4bf8a2acc5f95eb685e75cc16f61f6bf7e4` |
| `Demo/Games/BlackDiamond.HC` | `78534f1bf2d7e174986405db301c74b11c44c54b15d0bf0299d9631e7127e37e` |
| `Demo/Games/Talons.HC` | `af31e209e1b13b4363c81b2a244b2876fe2592ac56b1b67c3074b6396a5c66b6` |
| `Demo/Games/FlatTops.HC` | `6c1ff880e80131ad7f8d7b4b1ff00815b6032de15b784460158b33634dc7825c` |
| `Demo/Games/DunGen.HC` | `eca0cf31068a93d0570683ac16673f7f0d6bb6c8a97b18070d4f706948bd7e28` |
| `Demo/Games/CastleFrankenstein.HC` | `2eb19bbf98230d18dfafd109e96c350be602a909de25df05ef50d4a5b22d8dc2` |
| `Demo/Games/ZoneOut.HC` | `fe2a85167b903c845f0ac563a3683ece63b93e6c76a460f93fb98c326149b07f` |

## Compile and run

`make test-ostest-build` compiles the complete original source to an AOT
module on a writable guest RAM disk and checks the resulting module header.
The stock compiler uses `Linux/Fixtures/OSTestSuite.PRJ` to import the stock
kernel, compiler and Adam declarations. The project also declares `RegExe`
and `InSetMs` with the signatures in `Adam/ARegistry.HC` and `Adam/InFile.HC`,
and supplies `BIBLE_FILENAME` from `Adam/DolDoc/MakeDoc.HC`. It does not supply
replacement function bodies.

Run the execution tests with the built `Linux/TestBoot` executable:

```sh
build/Linux/TestBoot --ostest-prefix qemu-system-x86_64 build/unholyos.iso build/ostest-prefix
build/Linux/TestBoot --ostest-prefix-reference qemu-system-x86_64 /path/to/pinned.iso build/ostest-stock
build/Linux/TestBoot --ostest-run qemu-system-x86_64 build/unholyos.iso build/ostest-run
```

`make test-ostest-prefix` runs the native prefix check directly.
The execution modes redirect the guest home directory and a copy of the
registry to the scratch RAM disk before running the original suite. The
prefix check observes live game draw callbacks and the suite's progress
through BlackDiamond, Talons, FlatTops, DunGen, CastleFrankenstein (FPS), and
ZoneOut, stopping when the original suite reaches Varoom. The `--ostest-run`
mode continues to the suite's own completion message or reports a stall.
An elapsed-time message alone does not verify the later games.

## Remaining work

The baseline native suite advanced past absent BlackDiamond and Talons
files and then waited for a popup from the missing FlatTops source. After
restoring the first three games, the next missing-source stall was ZoneOut.
Restoring the six source files fixes those media omissions without changing
the suite or its assertions. Subsequent game files, starting with
`Demo/Games/Varoom.HC`, are still absent; reaching the next progress counter
does not establish that any of those games executed. The full suite has not
been validated on either system, and this change does not claim a separate
compiler or runtime defect was fixed.
