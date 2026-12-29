# Dexmite

[English](README.md) · [Mainkan di browser](https://dexmite.nodezio.com) · [Download untuk Windows](https://github.com/nodezio-hq/dexmite/releases/latest)

**Menjalankan aplikasi Android kecil dalam 112 KB.** Ditulis dari nol: satu file C, ditambah framework Android mini dalam Java.

![Dexmite menjalankan demo Bricks](docs/cover.png)

Dexmite tidak meniru satu HP utuh. Ia membuka APK, menjalankan bytecode-nya sendiri, lalu menggambar layarnya sendiri.

> **Masih eksperimental.** Aplikasi Play Store belum bisa jalan. Di Windows tidak ada sandbox, jadi buka hanya APK yang kamu percaya.

## Cara pakai

Ekstrak zip-nya, buka `dexmite.exe`, lalu drag APK ke jendelanya. Butuh Windows 10 ke atas, 64-bit. Lewat terminal juga bisa:

```
dexmite.exe bricks.apk
```

Programnya belum ditandatangani, jadi Windows menampilkan peringatan saat pertama dibuka.

## Yang sudah dan belum bisa

| Sudah | Belum |
|---|---|
| Aplikasi Java satu layar yang tampilannya dibuat lewat kode | Aplikasi Play Store, AndroidX, Compose |
| Teks, tombol, toast, layout bertingkat | Layout XML, resource, `AndroidManifest.xml` |
| View buatan sendiri dengan `Canvas` | Gambar, suara, jaringan, penyimpanan |
| Tap, geser, dan timer `Handler` | Input teks, scroll, pindah activity |
| Teks ASCII | Huruf lain, thread, library native (`.so`), lambda |

Cara build, struktur kode, dan panduan kontribusi ada di [README bahasa Inggris](README.md).

## Lisensi

[MIT](LICENSE). Font: [font8x8](https://github.com/dhepper/font8x8) oleh Daniel Hepper, domain publik. Android adalah merek dagang Google LLC. Dexmite tidak berafiliasi dengan Google.
