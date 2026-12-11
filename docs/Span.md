# Span application

The eight original files by Terry A. Davis are byte-for-byte expansions
of the `Apps/Span` files on the TempleOS DVD (SHA-256
`3c68ca395d0b64f779f1ffa330e2685798b17862e3c36ae4e349537fd676b40b`).
No application source changes are needed. The `.gitattributes` entry
preserves the original bytes across checkouts.

| File | Expanded SHA-256 |
| --- | --- |
| `Install.HC` | `ecc2ea096e3115b6768fd9109369822f23c554393b74445c91b8781205deb2d6` |
| `Load.HC` | `ee13f28dca7f1cf53ff38532f35ce54c2b9aff3de444b850d0bd9e167b8f521a` |
| `Run.HC` | `33b7f152ca1843d4e242d4746b7efcd7758c94d5978926c1d40872c05ab40fd6` |
| `Span.HH` | `4f22e1241dee1f9fef98c691f1d39c374484847d3c23b583cd9d17d57d8f7f4a` |
| `SpanBridge.HC` | `e6e2022dc09863cb52af069162a9708bb0fe758063a6e448898214cee46fcf7b` |
| `SpanDerive.HC` | `25fb88f4967702c79b64f52e6047725d8a96c138da3ce27f12de4ccbfc9ba045` |
| `SpanMain.HC` | `d4c8dc9a9bf496eadacaadbd39cfaed4a4eaf72ff1f8eb3d06814a69b1b29435` |
| `SpanNew.HC` | `66b4de3d984045673907e0cb5876af81a51c7c8293022c38078c639081ed8ba7` |

`make test-span` checks the original application's editor, ODE queues,
packed save format, file picker, simulation state, and return to the
terminal. The host test's `--span-reference` mode runs the same sequence
against the original DVD. The test uses a writable RedSea RAM disk so
neither the stock nor the UnholyOS distribution image is modified.
The 1,812-byte save matched exactly between the GCC and Clang guests and
the stock DVD (SHA-256
`763d4bbad656d80bf9bf420f107ddc5cf8a04a8cb43aab81e7f32dd5a031520a`).
The regression also checks its FNV-1a fingerprint, version and queue counts.
