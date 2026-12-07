# Tester Kabel LAN UTP — ESP32 + 2x RJ45 + LCD I2C

WiFi mati, ternyata kabel LAN putus di dalam? Alat kecil ini bilang pin
nomor berapa yang putus — dalam tiga detik, tanpa menebak-nebak.

Colokkan kabel UTP ke soket A dan soket B. ESP32 mengirim sinyal HIGH ke
8 pin soket A satu per satu, lalu membaca 8 pin soket B. Pin yang
tersambung ikut HIGH; pin yang putus tetap LOW; pin yang short ikut HIGH
di pin lain. Hasilnya tampil di LCD 16x2 I2C, LED hijau menyala kalau
kabel sehat, dan buzzer berbunyi kalau ada pin putus atau short.
Pengujian berulang otomatis tiap 2 detik.

Video penjelasan (60 detik):
https://youtube.com/shorts/6QBdqInat9Y

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| 2x soket RJ45 | Soket A (kirim sinyal), soket B (baca sinyal) |
| LCD 16x2 I2C (0x27) | Tampil peta pin + ringkasan kerusakan |
| Buzzer aktif | Bunyi 3x kalau ada pin putus atau short |
| LED hijau | Menyala kalau kabel sehat |
| 2x resistor 10k | Pull-down untuk pin baca GPIO34 dan GPIO35 |
| Resistor 220 Ω | Seri LED hijau ke GND |

## Wiring

| Dari | Ke |
|---|---|
| Soket A P1..P8 | ESP32 GPIO 32, 33, 25, 26, 27, 14, 12, 13 |
| Soket B P1..P8 | ESP32 GPIO 4, 16, 17, 18, 19, 23, 34, 35 |
| LCD SDA | ESP32 GPIO21 |
| LCD SCL | ESP32 GPIO22 |
| LCD VCC | 5V USB (sama dengan VIN ESP32) |
| LCD GND | GND |
| Buzzer + | ESP32 GPIO15 (HIGH = bunyi) |
| Buzzer - | GND |
| LED hijau | ESP32 GPIO2 (seri 220 Ω ke GND) |
| Soket B P7 (GPIO34) | Resistor 10k ke GND |
| Soket B P8 (GPIO35) | Resistor 10k ke GND |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. ESP32 mengirim HIGH ke pin 1 soket A, lalu membaca kedelapan pin
   soket B. Pin B yang sama ikut HIGH berarti pin 1 tersambung.
2. Kalau semua pin B LOW, pin 1 PUTUS di dalam kabel.
3. Kalau pin B lain ikut HIGH, pin 1 SHORT atau tertukar dengan pin itu.
4. Ulangi untuk pin 2 sampai 8, lalu tampilkan hasilnya di LCD:
   baris 1 peta pin (`.` = OK, `X` = putus, `S` = short, contoh
   `P1-8:..X...S.`), baris 2 ringkasan (`KABEL SEHAT`, `PUTUS: 3 6`,
   atau `SHORT: 2-5`).
5. LED hijau menyala kalau semua pin OK; kalau ada yang bermasalah,
   buzzer berbunyi 3 kali. Hasil yang sama juga dicetak ke Serial.
6. Pengujian berulang otomatis tiap 2 detik — cukup colok kabel dan baca.

## Konfigurasi (di awal sketch)

- `PIN_KIRIM[]` — 8 pin soket A (default 32, 33, 25, 26, 27, 14, 12, 13).
- `PIN_BACA[]` — 8 pin soket B (default 4, 16, 17, 18, 19, 23, 34, 35).
- `PIN_BACA_TANPA_PULLDOWN[]` — pin baca yang tidak punya pull-down
  internal (GPIO34, GPIO35): diberi resistor pull-down 10k eksternal.
- `PIN_BUZZER` (15) — buzzer aktif, HIGH = bunyi.
- `PIN_LED_HIJAU` (2) — LED hijau, HIGH = kabel sehat.
- `ALAMAT_LCD` (0x27) — alamat I2C LCD 16x2.
- `TUNGGU_SINYAL_MS` (5) — jeda setelah pin kirim HIGH sebelum dibaca.
- `JEDA_UJI_MS` (2000) — jeda antar pengujian penuh.
- `JUMLAH_BEEP_RUSAK` (3) — jumlah beep saat kabel putus atau short.

Catatan pin: GPIO34 dan GPIO35 adalah pin input-only tanpa pull-up /
pull-down internal, jadi keduanya WAJIB diberi resistor pull-down 10k
eksternal ke GND (lihat skema). GPIO12 adalah pin strapping (harus LOW
saat boot): saat boot pin ini dibiarkan mengambang / ditarik LOW oleh
pull-down di ujung lain lewat kabel, jadi aman dipakai sebagai pin kirim.

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| LiquidCrystal_I2C | 1.1.2 | LCD 16x2 I2C |

Library di atas juga tersedia sebagai ZIP di folder [`libraries/`](libraries/)
— install lewat Arduino IDE: Sketch → Include Library → Add .ZIP Library.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 TesterKabelLanUtp
```

Terverifikasi 7 Des 2026: sketch 316.721 byte (24% flash),
RAM 24.616 byte (7%), ESP32 core 4.0.0.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
