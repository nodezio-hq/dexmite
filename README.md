# Picodroid

**Run small Android apps in 196 KB.** An Android app runner written from scratch: one C file, plus a small Android framework in Java.

[Play it in your browser](https://picodroid.nodezio.com) · [Download for Windows](https://github.com/nodezio-hq/picodroid/releases/latest) · [Bahasa Indonesia](README.id.md)

![Picodroid running the Bricks demo](docs/cover.png)

Picodroid does not emulate a phone. It opens the APK, runs the app's bytecode in its own interpreter, and draws the screen itself.

| | Size |
|---|---|
| Windows program, nothing to install | 196 KB |
| WebAssembly build | 97 KB (43 KB gzipped) |
| Engine source | about 840 lines of C |

> **Experimental.** It runs small apps, not apps from the Play Store. There is no sandbox on Windows and bytecode is not verified, so only open APKs you trust.

## Run it

Download the zip, open `picodroid.exe`, and drag an APK onto the window. Or from a terminal:

```
picodroid.exe bricks.apk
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

Without a manifest reader, Picodroid starts the first activity it finds.

## Build

On Ubuntu or WSL:

```sh
sudo apt install gcc make zip python3 openjdk-21-jdk-headless dalvik-exchange gcc-mingw-w64-x86-64 clang lld
make            # Linux build and the demo APKs
make windows    # build/picodroid.exe
make web        # build/picodroid.wasm
make test       # compare the output with a real JVM (Java 19 to 21)
```

To add a demo, put `.java` files in `demo/name/` and run `make build/name.apk`.

## Inside

| Path | What it is |
|---|---|
| [`src/picodroid.c`](src/picodroid.c) | APK reader (zip and inflate), DEX loader, Dalvik interpreter, garbage collector, renderer, Win32 window |
| [`boot/`](boot) | Small versions of `java.lang`, `java.util` and `android.*`, stored inside the program |
| [`web/`](web) | WebAssembly build of the same C file, with a tiny libc |
| [`site/`](site) | The landing page |
| [`demo/`](demo) | Bricks, Snake and Counter |
| [`test/`](test) | A program whose output must match the JVM line for line |

## License

[MIT](LICENSE). The font is [font8x8](https://github.com/dhepper/font8x8) by Daniel Hepper, public domain.

Android is a trademark of Google LLC. Picodroid is not affiliated with Google.
