# Picodroid

[English](README.md) · [Coba di browser](https://picodroid.nodezio.com)

Runner aplikasi Android super mini, ditulis dari nol: satu file C (VM) dan framework Android kecil dalam Java.

## Jalankan

Windows: buka `picodroid.exe`, lalu drag APK ke jendelanya. Atau lewat terminal:

    picodroid.exe counter.apk

Opsi untuk tes tanpa jendela: `--tap x,y`, `--wait ms`, `--shot hasil.ppm`, `--stats`.
Di Linux baru ada mode tanpa jendela ini.

## Build (Ubuntu atau WSL)

    sudo apt install gcc make zip python3 openjdk-21-jdk-headless dalvik-exchange gcc-mingw-w64-x86-64
    make            # versi Linux dan APK demo
    make windows    # build/picodroid.exe
    make test       # bandingkan hasilnya dengan JVM asli

Demo baru: buat folder `demo/nama/` berisi file `.java`, lalu `make build/nama.apk`.

## Isi

| Bagian | Isi |
|---|---|
| `src/picodroid.c` | pembaca APK (zip dan inflate), loader DEX, interpreter Dalvik, garbage collector, renderer, jendela Win32 |
| `boot/` | `java.lang`, `java.util`, dan `android.*` versi mini, ditanam ke dalam program |
| `web/`, `site/` | versi WebAssembly dan halaman picodroid.nodezio.com |
| `demo/` | aplikasi hitungan, game ular, dan Bricks |
| `test/` | tes yang keluarannya harus sama persis dengan JVM |

## Belum ada

- `AndroidManifest.xml`, `resources.arsc`, dan layout XML (`R.layout`). Activity pertama yang ketemu langsung dijalankan.
- AndroidX, Compose, WebView, library native (`.so`), gambar, suara, jaringan, thread, penyimpanan
- Input teks, scroll, dan pindah antar-Activity
- `invoke-custom` / `invoke-polymorphic`
- Font selain ASCII

Jadi aplikasi dari Play Store belum bisa jalan.

**Keamanan:** bytecode tidak diverifikasi dan tidak ada sandbox. Jangan jalankan APK yang tidak kamu percaya.

Font: `font8x8` oleh Daniel Hepper, domain publik.
