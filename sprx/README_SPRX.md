# Melali Project — Source Code SPRX GTA V PS3 (1.27)

Folder ini berisi source code C++ untuk plugin in-game **`melaliproject.sprx`** (GTA V PS3 Title Update 1.27).

## Fitur Utama
- **Aktivasi Menu**: Tekan **`KOTAK (□) + R1`** secara bersamaan di dalam GTA V.
- **Sinkronisasi Otomatis**: Membaca pengaturan dari `/dev_hdd0/tmp/melaliproject.cfg` yang disimpan oleh aplikasi XMB **Melali Project Installer**.
- **UI Gaya iOS**: Animasi spring buka/tutup, highlight pill halus, Dynamic Island toast.
- **FPS Counter & FPS Unlock**: Patch VSync/30FPS cap + penghitung FPS real-time.
- **Graphics Quality**: 5 preset (Ultra Performance, Balanced, High, Cinematic, GTA VI Vice Glow).
- **GTA 6 UI Style**: HUD & minimap modern bergaya Leonida/Vice.
- **Player, Vehicle, Weapon, Teleport, World**: God Mode, Never Wanted, Super Jump, Vehicle Spawner, Rainbow Neon, Boost L3, Explosive/Fire Ammo, Waypoint Teleport, Weather/Time Control.

## Cara Compile `melaliproject.sprx` (di PC Windows)
1. Install **Visual Studio** + **PS3 Cell SDK 4.x** (ProDG/SNC PPU PRX target).
2. Buat project **PS3 PRX Library**, tambahkan semua file di `sprx/src/`.
3. Build dalam mode **Release (PS3 PRX)** hingga menghasilkan `melaliproject.sprx`.
4. Untuk langsung dibundle ke `.pkg` atau diinstal lewat aplikasi **Melali Project** di PS3:
   - **Cara 1 (USB, paling praktis)**: Salin `melaliproject.sprx` (dan `EBOOT_<TITLEID>.BIN` SPRX loader untuk region GTA V kamu) ke root flashdisk FAT32 (`/dev_usb000/`), lalu buka game **Melali Project** di PS3 dan tekan **Pasang Mod Sekarang**.
   - **Cara 2 (Bundle ke PKG)**: Taruh `melaliproject.sprx` di `pkgfiles/USRDIR/payload/` lalu push ke GitHub untuk otomatis build ulang `MelaliProject.pkg`.
