# Architecture

Dexmite has two halves: an engine in C, and a small Android framework in Java that is compiled to DEX and stored inside the program.

```
src/dexmite.c             interpreter, memory, files, window
  │ starts the app, passes on time and touches
dexmite.Host
  │
app (APK) → android.app → android.widget → android.view → android.graphics, android.os
  │ draws
dexmite.Screen            native methods, back in src/dexmite.c
```

## Rules

`test/architecture.py` fails the build when one of these breaks.

1. Apps use `android.*` and `java.*` only.
2. Packages depend on each other in the direction of the arrows, and never in a circle.
3. Android classes draw through `dexmite.Screen`. Only `java.*` and `dexmite.Screen` have native methods.
4. Nothing below `dexmite.Host` may use it.
5. Every native method in Java has an entry in `natives[]`, and the other way round.
6. Every class belongs to a layer, and no `catch` block hides an error.

## The engine, in file order

| Section of `src/dexmite.c` | Job |
|---|---|
| inflate and zip | Finds `classes.dex` in the APK and unpacks it |
| objects and garbage collector | References are indexes into a handle table. Mark and sweep, run at safe points |
| DEX loader | Reads classes on first use, and links methods and fields |
| interpreter | One function that runs one Dalvik instruction after another |
| renderer | Rounded rectangles and 8×8 text into a 360 × 640 pixel buffer |
| native methods | The C side of the Java methods marked `native` |
| app lifecycle | Finds the first activity, starts it, passes on touches and timer ticks |
| window | The Win32 window, or a script of taps and screenshots without one |

`web/web.c` includes the same file, adds the few C library functions it needs, and exports it to JavaScript. To embed it, a page needs `site/dexmite.js` and `site/dexmite.wasm`.

## One frame

1. The window calls `tick` about 60 times a second.
2. `dexmite.Host.tick` runs the timers that are due.
3. If a view asked to be redrawn, it measures, lays out and draws the whole tree.
4. The engine copies the pixels to the window.

When nothing changed, step 3 is skipped and the frame costs almost nothing.
