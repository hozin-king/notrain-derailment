# No Train Derailment — AML Mod (Remake)

Mod [AML (Android Mod Loader)](https://github.com/RusJJ/AndroidModLoader) untuk **GTA:SA Android**: kereta tidak akan anjlok.

Remake dari nol berdasarkan hasil analisis REA atas mod aslinya (`libNoTrainDerailment64.so` / `libNoTrainDerailment.so` karya theoffficialritmz.mods), ditulis ulang bersih dengan AML SDK resmi. Laporan analisis aslinya: lihat folder `gtasa-notrain-dump` di hasil-dump.

## Install

Copy file yang sesuai ke folder `mods/` di `Android/data/com.rockstargames.gtasa/` (atau `Android_unprotected/data/com.rockstargames.gtasa/mods/`):

| File | Buat |
|---|---|
| `libNoTrainDerailment64.so` | GTA:SA **v2.10 (64-bit)** |
| `libNoTrainDerailment.so` | GTA:SA **v2.00 (32-bit)** |

Lalu jalankan game seperti biasa. Mod aktif otomatis lewat AML.

## Cara kerja

1. **Hook `CTrain::IsInTunnel`** — dipaksa selalu return `true`, jadi game menganggap kereta sedang di dalam terowongan dan logika anjlok tidak berjalan.
2. **Patch NOP di `libGTASA.so`** — menonaktifkan satu instruksi pemicu anjlok di kode kereta (arm64: NOP 4-byte di `+0x6a1628`; ARM 32-bit: Thumb NOP 2-byte di `+0x57da5e`).
3. **Hook `CTrain::ProcessControl`** — wrapper; fungsi asli tetap dipanggil, jadi proses normal kereta tidak berubah.

## Tahan update

Mod ini dirancang supaya tidak langsung mati begitu GTA:SA update:

- **Hook tahan update** — `CTrain::IsInTunnel` dan `CTrain::ProcessControl` dicari lewat **nama simbol**, bukan alamat. Selama nama fungsinya tidak berubah, hook tetap jalan walau alamat di gamenya bergeser.
- **Offset patch dari config** — offset NOP tidak hardcode mati. Mod membaca file `net.hozinking.notrain.ini` (dibuat otomatis saat pertama jalan, section `[Patch]`):
  - `EnablePatch` (default `true`) — matikan patch, hook saja yang jalan
  - `PatchOffset64` (default `0x6a1628`) — offset patch buat game 64-bit
  - `PatchOffset32` (default `0x57da5e`) — offset patch buat game 32-bit

  Kalau game update dan offset berubah, **cukup edit angka di INI** — tidak perlu rebuild modnya.
- **Pengaman** — sebelum nulis patch, alamat target dicek masih di dalam `libGTASA.so`. Kalau offset lama sudah tidak valid, patch di-skip dengan aman (mod tetap jalan lewat hook) dan ada peringatan di log. Versi game juga dicatat ke log setiap kali mod dimuat, biar ketahuan kapan offset harus dicari ulang.
- **Batasnya:** yang paling tahan update itu *pattern scan* (cari lokasi patch dari signature byte, bukan offset) — tapi itu butuh file `libGTASA.so` untuk mengambil signaturenya, dan binary gamenya tidak tersedia saat mod ini ditulis. Kalau nanti ada `libGTASA.so`, pattern scan bisa ditambahkan.

## Build

Butuh Android NDK. Lokal:

```sh
ndk-build NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=./Android.mk NDK_APPLICATION_MK=./Application.mk NDK_DEBUG=0
```

Hasilnya di `libs/armeabi-v7a/libNoTrainDerailment.so` dan `libs/arm64-v8a/libNoTrainDerailment64.so`.

Atau lewat GitHub Actions: setiap push ke `main` otomatis build dan release (lihat `.github/workflows/build.yml`).

## Catatan

- Offset patch di atas berlaku untuk `libGTASA.so` versi yang dianalisis (v2.10 64-bit / v2.00 32-bit). Kalau Rockstar mengubah gamenya, offset harus dicari ulang.
- Mod single-player biasa: hanya patch memori proses game sendiri, tidak ada network.

## Kredit

- Mod asli: theoffficialritmz.mods
- Remake: Hozin King
- AML SDK: [RusJJ/AndroidModLoader](https://github.com/RusJJ/AndroidModLoader) (MIT, lihat `LICENSE-AML`)
