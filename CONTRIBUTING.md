# Contributing

Bug reports, missing Android methods and small fixes are all welcome. For anything larger than about 100 lines, open an issue first so we can agree on the approach.

## Set up

Follow [Build](README.md#build) in the README, then run `make test`. It runs four checks:

| Check | What it guards |
|---|---|
| `test/architecture.py` | Code stays in its layer, and every native Java method has a C function |
| `test/Conformance.java` | Program output is the same as on a real JVM |
| `test/ui.py` | Demo apps draw the right pixels, react to taps, and bad files give a clear error |
| `test/web.mjs` | The WebAssembly build behaves like the native one |

If you change drawing on purpose, run `python3 test/ui.py build/dexmite build --update` and explain the new look in the pull request.

## Adding an Android method

1. Write it in Java under `boot/`, with the same name, arguments and result as Android 11.
2. Leave it out rather than faking it. An app should get a clear "not found" error, not a wrong answer.
3. Use C only when Java cannot do the job. Add the function to `natives[]` in `src/dexmite.c`.
4. Add a case to `test/Conformance.java` for `java.*`, or to a demo and `test/ui.py` for `android.*`.

[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) explains the layers.

## Rules that keep Dexmite small

- The engine stays in one C file with no libraries beyond the C runtime and the Windows API.
- Every byte in `dexmite.exe` has to earn its place. Say how much your change adds.
- Do not copy code from Android, OpenJDK or other projects. Write it from the public documentation.
- Format with `clang-format -i`. The settings are in `.clang-format`.

By contributing you agree that your work is released under the [MIT license](LICENSE).
