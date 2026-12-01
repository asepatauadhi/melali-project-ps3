# Melali Project — GTA V PS3 Mod Installer & Menu (`.pkg`)

**Melali Project** adalah aplikasi Homebrew PS3 (`.pkg`) bergaya **iOS Glassmorphism** dengan animasi halus 60 FPS yang muncul langsung di menu Game XMB PS3.

## Cara Kerja
1. Install **`MelaliProject.pkg`** di PS3 HEN / CFW lewat *Package Manager*.
2. Di menu Game XMB akan muncul aplikasi/game bernama **Melali Project** (`MLPR00001`).
3. Saat dibuka, **Melali Project** langsung memindai instalasi **GTA V PS3** di `/dev_hdd0/game/` (mendukung semua region: `BLES01807`, `BLUS31156`, `NPEB01283`, `NPUB31154`, `BLJM61019`, `BLAS50639`).
4. Jika belum terpasang mod → muncul tombol **Pasang Mod Sekarang** (otomatis backup `EBOOT.BIN` asli).
5. Jika sudah terpasang → muncul tombol **Cabut Mod (Restore)** untuk mengembalikan GTA V bersih seperti semula, atau **Update / Pasang Ulang**.
6. Atur semua fitur default (FPS Counter, FPS Unlock, Graphics Quality, GTA 6 UI Style, Tema iOS, dll.) langsung dari tab **Pengaturan**.
7. Di dalam GTA V, buka Mod Menu dengan kombinasi tombol **`KOTAK (□) + R1`**.

## Fitur Unggulan
- **FPS Counter Overlay** & **FPS Unlock (VSync Patch)**
- **Graphics Quality Presets** (Ultra Performance, Balanced, High, Cinematic, GTA VI Vice Glow)
- **GTA 6 UI Style** (HUD & minimap modern bergaya Leonida/Vice + Speedometer pill)
- **UI iOS Simpel & Animasi Halus** (Aurora mesh background, glass cards, spring transitions, Dynamic Island toast)
- **50+ Fitur Mod**: Player, Vehicle Spawner & Tuning, Weapons & Fun Guns, Teleport, World & Weather.

## Build Otomatis `.pkg`
Repo ini sudah dilengkapi GitHub Actions (`.github/workflows/build.yml`) menggunakan **PSL1GHT / ps3dev** untuk otomatis meng-compile `MelaliProject.pkg` setiap kali ada push ke branch `main`.
