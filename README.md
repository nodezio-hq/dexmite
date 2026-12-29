# Dexmite

[![build](https://github.com/nodezio-hq/dexmite/actions/workflows/build.yml/badge.svg)](https://github.com/nodezio-hq/dexmite/actions/workflows/build.yml)

**Run small Android apps in 112 KB.** An Android app runner written from scratch: one C file, plus a small Android framework in Java.

[Play it in your browser](https://dexmite.nodezio.com) · [Download for Windows](https://github.com/nodezio-hq/dexmite/releases/latest) · [Bahasa Indonesia](README.id.md)

![Dexmite running the Bricks demo](docs/cover.png)

Dexmite does not emulate a phone. It opens the APK, runs the app's bytecode in its own interpreter, and draws the screen itself.

| | Size |
|---|---|
| Windows program, nothing to install | 112 KB |
| WebAssembly build | 98 KB (43 KB gzipped) |
| Engine | one C file, about 2,100 lines |

> **Experimental.** It runs small apps, not apps from the Play Store. There is no sandbox on Windows and bytecode is not verified, so only open APKs you trust.

## Run it

Download the zip, open `dexmite.exe`, and drag an APK onto the window. It needs 64-bit Windows 10 or later. Or from a terminal:

```
dexmite.exe bricks.apk
```

The program is unsigned, so Windows shows a warning the first time.

For scripted checks without a window: `--tap x,y`, `--wait ms`, `--shot out.ppm`, `--stats`. On Linux only this mode exists.

## What works

| Works now | Not yet |
|---|---|
| Java apps with one screen, built in code | Play Store apps, AndroidX, Compose |
| Text, buttons, toasts, nested layouts | XML layouts, resources, `AndroidManifest.xml` |
| Custom views drawn on a `Canvas` | Images, sound, network, storage |
| Taps, drags, `Handler` timers | Text input, scrolling, switching activities |
| ASCII text | Other scripts, threads, native libraries (`.so`), lambdas (`invoke-custom`) |

Without a manifest reader, Dexmite starts the first activity it finds.

## Build

On Ubuntu or WSL:

```sh
sudo apt install gcc make zip python3 openjdk-21-jdk-headless dalvik-exchange gcc-mingw-w64-x86-64 clang lld nodejs
make            # Linux build and the demo APKs
make windows    # build/dexmite.exe (the release is built on Windows and is smaller)
make web        # build/dexmite.wasm
make test       # compare with a real JVM and check the screens (Java 19 to 21)
```

To add a demo, put `.java` files in `demo/name/` and run `make build/name.apk`.

## Inside

| Path | What it is |
|---|---|
| [`src/dexmite.c`](src/dexmite.c) | APK reader (zip and inflate), DEX loader, Dalvik interpreter, garbage collector, renderer, Win32 window |
| [`boot/`](boot) | Small versions of `java.lang`, `java.util` and `android.*`, stored inside the program |
| [`web/`](web) | WebAssembly build of the same C file, with a tiny libc |
| [`site/`](site) | The landing page |
| [`demo/`](demo) | Bricks, Snake and Counter |
| [`test/`](test) | Comparison with the JVM, screenshots, bad files and layer rules |

[How it fits together](docs/ARCHITECTURE.md) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Security](SECURITY.md)

## License

[MIT](LICENSE). The font is [font8x8](https://github.com/dhepper/font8x8) by Daniel Hepper, public domain.

Android is a trademark of Google LLC. Dexmite is not affiliated with Google.
