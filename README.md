# Challenge IoT Materi 10 — Level 1 & Level 2

**Stack sesuai PDF:** ESP32 Wokwi + DHT22 → `broker.emqx.io:1883` → Node-RED Dashboard (Codespaces).  
**NIM default:** `2410010272` (ganti dengan `python3 scripts/configure_nim.py NIM`).  
**Tanpa instalasi Node-RED, Mosquitto, atau Arduino IDE di laptop.** Internet, akun Wokwi, dan akun GitHub dibutuhkan.

**Mulai di sini:** [PANDUAN_LANGKAH_DEMI_LANGKAH.md](PANDUAN_LANGKAH_DEMI_LANGKAH.md).

## Struktur proyek

- `Wokwi/Level-1/` — `sketch.ino`, `diagram.json`, `libraries.txt`
- `Wokwi/Level-2/` — `sketch.ino`, `diagram.json`, `libraries.txt`
- `Node-RED/level-1-flow.json` — flow ekspor Level 1 (gauge, switch, feedback LED)
- `Node-RED/level-2-flow.json` — flow ekspor Level 2 (tambahan PWM, alarm >35°C)
- `.devcontainer/devcontainer.json` — install Node-RED dan Dashboard di userDir Codespaces secara otomatis
- `scripts/start.sh 1` / `scripts/start.sh 2` — ganti level dashboard
- `laporan/` — template per level, jangan mengisi hasil uji sebelum dijalankan
- `bukti/` — tempat screenshot dan video asli

## Rancangan pin

| Komponen | GPIO | Keterangan |
| --- | --- | --- |
| DHT22 SDA | 15 | Suhu setiap 5 detik |
| LED ON/OFF | 2 | Level 1 dan Level 2 |
| LED PWM kedua | 18 | Level 2 saja, independen dari LED ON/OFF |

## Verifikasi

`python3 scripts/validate.py` memeriksa struktur kode dan flow secara **offline**. Hasil ini tidak menggantikan pengujian langsung di Wokwi atau Node-RED.

## Keamanan

EMQX yang ditetapkan dosen adalah **broker publik tanpa autentikasi**. Jangan kirim data pribadi atau rahasia di payload; NIM pada topik bukan bentuk autentikasi. Gunakan port dashboard Codespaces dengan visibility **Private**.
