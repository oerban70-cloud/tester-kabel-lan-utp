// Tester Kabel LAN UTP — ESP32 + 2x soket RJ45 + LCD I2C + buzzer + LED
//
// Cara kerja: kabel UTP dicolokkan ke soket A dan soket B. ESP32 mengirim
// sinyal HIGH ke 8 pin soket A satu per satu, lalu membaca 8 pin soket B.
//   - Pin B yang sama ikut HIGH  -> pin itu tersambung (OK)
//   - Semua pin B LOW            -> pin itu PUTUS di dalam kabel
//   - Pin B lain ikut HIGH       -> pin itu SHORT / tertukar dengan pin lain
// Hasil tampil di LCD 16x2 I2C, LED hijau menyala kalau kabel sehat,
// buzzer berbunyi kalau ada pin putus atau short. Pengujian berulang
// otomatis tiap 2 detik, jadi cukup colok kabel dan baca hasilnya.
//
// Wiring (harus sama dengan schematic.png):
//   Soket A (kirim)  : GPIO 32, 33, 25, 26, 27, 14, 12, 13  (pin 1..8)
//   Soket B (baca)   : GPIO 4, 16, 17, 18, 19, 23, 34, 35  (pin 1..8)
//   LCD 16x2 I2C     : SDA GPIO21, SCL GPIO22, alamat 0x27,
//                      VCC <- 5V USB (sama dengan VIN ESP32),
//                      GND -> GND
//   Buzzer aktif      : GPIO15 (HIGH = bunyi)
//   LED hijau         : GPIO2 + resistor 220 ohm ke GND (HIGH = kabel sehat)
//   Pin baca 34 & 35 : GPIO input-only tanpa pull-down internal, jadi
//                      masing-masing diberi resistor pull-down 10k ke GND.
//
// Library: LiquidCrystal_I2C 1.1.2 (tersedia di folder libraries/).

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- konfigurasi (di atas) ----------------
const uint8_t JUMLAH_PIN = 8;            // kabel UTP punya 8 konduktor
const uint8_t PIN_KIRIM[JUMLAH_PIN] = {  // soket A: kirim sinyal, pin 1..8
  32, 33, 25, 26, 27, 14, 12, 13
};
const uint8_t PIN_BACA[JUMLAH_PIN] = {   // soket B: baca sinyal, pin 1..8
  4, 16, 17, 18, 19, 23, 34, 35
};
// Pin baca yang TIDAK punya pull-down internal (GPIO input-only):
// diberi resistor pull-down 10k eksternal ke GND di skema.
const uint8_t PIN_BACA_TANPA_PULLDOWN[] = { 34, 35 };
const uint8_t JUMLAH_TANPA_PULLDOWN = 2;

const uint8_t PIN_BUZZER = 15;           // buzzer aktif, HIGH = bunyi
const uint8_t PIN_LED_HIJAU = 2;         // LED hijau, HIGH = kabel sehat
const uint8_t ALAMAT_LCD = 0x27;         // alamat I2C LCD 16x2
const uint8_t PIN_SDA = 21;              // SDA bus I2C
const uint8_t PIN_SCL = 22;              // SCL bus I2C

const uint16_t TUNGGU_SINYAL_MS = 5;     // jeda setelah pin kirim HIGH
const uint16_t JEDA_UJI_MS = 2000;       // jeda antar pengujian penuh
const uint16_t BUNYI_BEEP_MS = 200;      // lama satu beep saat ada kerusakan
const uint16_t JEDA_BEEP_MS = 150;       // jeda antar beep
const uint8_t JUMLAH_BEEP_RUSAK = 3;     // beep saat kabel putus/short

// ---------------- status tiap pin ----------------
enum StatusPin : uint8_t {
  PIN_OK,      // tersambung ke pin yang sama di ujung lain
  PIN_PUTUS,   // tidak ada sinyal balik sama sekali
  PIN_SHORT    // sinyal balik muncul juga di pin lain
};

struct HasilPin {
  StatusPin status;   // status pin ini
  int8_t pinLain;     // kalau SHORT: nomor pin lain (0..7), kalau tidak -1
};

LiquidCrystal_I2C lcd(ALAMAT_LCD, 16, 2);

// ---------------- inisialisasi ----------------
void inisialisasiPin() {
  // Pin kirim: diam dulu (INPUT, impedansi tinggi) sampai gilirannya.
  for (uint8_t i = 0; i < JUMLAH_PIN; i++) {
    pinMode(PIN_KIRIM[i], INPUT);
  }
  // Pin baca: pull-down internal supaya tidak mengambang saat kabel lepas.
  for (uint8_t i = 0; i < JUMLAH_PIN; i++) {
    pinMode(PIN_BACA[i], INPUT_PULLDOWN);
  }
  // Pin input-only (34, 35) tidak punya pull-down internal: pakai INPUT
  // saja, pull-down 10k eksternal di skema yang menjaga pin tetap LOW.
  for (uint8_t i = 0; i < JUMLAH_TANPA_PULLDOWN; i++) {
    pinMode(PIN_BACA_TANPA_PULLDOWN[i], INPUT);
  }
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_LED_HIJAU, OUTPUT);
  digitalWrite(PIN_LED_HIJAU, LOW);
}

void tampilkanLayarAwal() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("TESTER KABEL LAN");
  lcd.setCursor(0, 1);
  lcd.print("Colok kabel UTP..");
}

// ---------------- pengujian ----------------
// Uji satu pin: kirim HIGH dari soket A pin i, baca semua pin soket B.
HasilPin ujiSatuPin(uint8_t i) {
  HasilPin hasil;
  hasil.status = PIN_PUTUS;
  hasil.pinLain = -1;

  pinMode(PIN_KIRIM[i], OUTPUT);
  digitalWrite(PIN_KIRIM[i], HIGH);
  delay(TUNGGU_SINYAL_MS);

  const bool balikSendiri = digitalRead(PIN_BACA[i]) == HIGH;
  int8_t pinIkut = -1;
  for (uint8_t j = 0; j < JUMLAH_PIN; j++) {
    if (j != i && digitalRead(PIN_BACA[j]) == HIGH) {
      pinIkut = j;
      break;
    }
  }

  // Kembalikan pin kirim ke diam (INPUT) supaya tidak mengganggu pin lain.
  pinMode(PIN_KIRIM[i], INPUT);

  if (balikSendiri && pinIkut < 0) {
    hasil.status = PIN_OK;
  } else if (pinIkut >= 0) {
    hasil.status = PIN_SHORT;
    hasil.pinLain = pinIkut;
  } else {
    hasil.status = PIN_PUTUS;
  }
  return hasil;
}

// Uji kedelapan pin, kembalikan jumlah pin yang bermasalah.
uint8_t ujiSemuaPin(HasilPin hasil[JUMLAH_PIN]) {
  uint8_t bermasalah = 0;
  for (uint8_t i = 0; i < JUMLAH_PIN; i++) {
    hasil[i] = ujiSatuPin(i);
    if (hasil[i].status != PIN_OK) {
      bermasalah++;
    }
  }
  return bermasalah;
}

// ---------------- tampilan ----------------
// Baris 1 LCD: peta 8 pin, '.' = OK, 'X' = putus, 'S' = short.
// Contoh: "P1-8:..X...S." (13 karakter, muat di 16 kolom).
void tampilkanPetaPin(const HasilPin hasil[JUMLAH_PIN]) {
  lcd.setCursor(0, 0);
  lcd.print("P1-8:");
  for (uint8_t i = 0; i < JUMLAH_PIN; i++) {
    if (hasil[i].status == PIN_OK) {
      lcd.print('.');
    } else if (hasil[i].status == PIN_PUTUS) {
      lcd.print('X');
    } else {
      lcd.print('S');
    }
  }
  lcd.print("  ");
}

// Baris 2 LCD: ringkasan. Sehat -> "KABEL SEHAT".
// Rusak -> daftar pin putus dulu ("PUTUS: 3 6"), kalau tidak ada yang
// putus -> daftar short ("SHORT: 2-5"). Maksimal 16 karakter.
void tampilkanRingkasan(const HasilPin hasil[JUMLAH_PIN],
                        uint8_t bermasalah) {
  lcd.setCursor(0, 1);
  if (bermasalah == 0) {
    lcd.print("KABEL SEHAT      ");
    return;
  }
  // Kumpulkan nomor pin yang putus (1..8, bukan 0..7, supaya enak dibaca).
  char daftar[17];
  uint8_t n = 0;
  for (uint8_t i = 0; i < JUMLAH_PIN && n < 9; i++) {
    if (hasil[i].status == PIN_PUTUS) {
      daftar[n++] = '0' + (i + 1);
      daftar[n++] = ' ';
    }
  }
  if (n > 0) {
    daftar[n] = '\0';
    lcd.print("PUTUS: ");
    lcd.print(daftar);
    lcd.print("      ");
    return;
  }
  // Tidak ada yang putus: pasti ada short, tampilkan pasangan pertamanya.
  for (uint8_t i = 0; i < JUMLAH_PIN; i++) {
    if (hasil[i].status == PIN_SHORT) {
      lcd.print("SHORT: ");
      lcd.print(i + 1);
      lcd.print('-');
      lcd.print(hasil[i].pinLain + 1);
      lcd.print("      ");
      return;
    }
  }
}

void tampilkanSerial(const HasilPin hasil[JUMLAH_PIN],
                     uint8_t bermasalah) {
  Serial.println("--- Hasil uji kabel UTP ---");
  for (uint8_t i = 0; i < JUMLAH_PIN; i++) {
    Serial.print("Pin ");
    Serial.print(i + 1);
    Serial.print(": ");
    if (hasil[i].status == PIN_OK) {
      Serial.println("OK");
    } else if (hasil[i].status == PIN_PUTUS) {
      Serial.println("PUTUS");
    } else {
      Serial.print("SHORT dengan pin ");
      Serial.println(hasil[i].pinLain + 1);
    }
  }
  Serial.print("Pin bermasalah: ");
  Serial.println(bermasalah);
}

// ---------------- alarm ----------------
void bunyikanAlarmRusak() {
  for (uint8_t k = 0; k < JUMLAH_BEEP_RUSAK; k++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(BUNYI_BEEP_MS);
    digitalWrite(PIN_BUZZER, LOW);
    delay(JEDA_BEEP_MS);
  }
}

// ---------------- program utama ----------------
void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  inisialisasiPin();
  tampilkanLayarAwal();
  Serial.println("Tester kabel LAN UTP siap.");
}

void loop() {
  HasilPin hasil[JUMLAH_PIN];
  const uint8_t bermasalah = ujiSemuaPin(hasil);

  tampilkanPetaPin(hasil);
  tampilkanRingkasan(hasil, bermasalah);
  tampilkanSerial(hasil, bermasalah);

  digitalWrite(PIN_LED_HIJAU, bermasalah == 0 ? HIGH : LOW);
  if (bermasalah > 0) {
    bunyikanAlarmRusak();
  }
  delay(JEDA_UJI_MS);
}
