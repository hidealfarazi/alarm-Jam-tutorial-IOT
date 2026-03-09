#include <ThreeWire.h>  
#include <RtcDS1302.h>
#include <Wire.h> 
#include <LiquidCrystal_I2C.h>
#include <Preferences.h> // Library untuk simpan data ke memori ESP32

// Pinout
ThreeWire myWire(19, 18, 5); // DAT, CLK, RST
RtcDS1302<ThreeWire> Rtc(myWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Preferences pref;

const int pinPot = 34;
const int pinBtnSet = 12;
const int pinBtnOk = 14;
const int pinBuzzer = 4;

// Variabel Global
int alarmJam, alarmMenit;
int mode = 0; // 0: Normal, 1: Set Jam, 2: Set Menit
bool alarmAktif = true;
bool bunyiSekarang = false;

void setup() {
  lcd.init();
  lcd.backlight();
  Rtc.Begin();
  
  pinMode(pinBtnSet, INPUT_PULLUP);
  pinMode(pinBtnOk, INPUT_PULLUP);
  pinMode(pinBuzzer, OUTPUT);

  // Ambil data alarm yang tersimpan di memori ESP32
  pref.begin("alarm-clock", false);
  alarmJam = pref.getInt("jam", 7); // default jam 7
  alarmMenit = pref.getInt("menit", 0); // default menit 0
}

void loop() {
  RtcDateTime now = Rtc.GetDateTime();
  int nilaiPot = analogRead(pinPot);

  // --- LOGIKA TOMBOL ---
  if (digitalRead(pinBtnSet) == LOW) {
    mode++;
    if (mode > 2) mode = 0; // Kembali ke normal
    if (mode == 0) { // Jika baru keluar dari setting, simpan ke memori
       pref.putInt("jam", alarmJam);
       pref.putInt("menit", alarmMenit);
    }
    lcd.clear();
    delay(300);
  }

  if (digitalRead(pinBtnOk) == LOW) {
    if (bunyiSekarang) {
      bunyiSekarang = false; // Matikan suara alarm
      digitalWrite(pinBuzzer, LOW);
    } else {
      alarmAktif = !alarmAktif; // Toggle ON/OFF alarm
    }
    delay(300);
  }

  // --- LOGIKA TAMPILAN & POTENTIOMETER ---
  if (mode == 1) { // Set Jam
    alarmJam = map(nilaiPot, 0, 4095, 0, 23);
    lcd.setCursor(0, 0); lcd.print("> SET JAM ALARM ");
    lcd.setCursor(0, 1); lcd.print("Pilih: ["); 
    if(alarmJam < 10) lcd.print("0"); lcd.print(alarmJam); lcd.print("]:--  ");
  } 
  else if (mode == 2) { // Set Menit
    alarmMenit = map(nilaiPot, 0, 4095, 0, 59);
    lcd.setCursor(0, 0); lcd.print("> SET MENIT ALM ");
    lcd.setCursor(0, 1); lcd.print("Pilih: "); lcd.print(alarmJam);
    lcd.print(":["); if(alarmMenit < 10) lcd.print("0"); lcd.print(alarmMenit); lcd.print("]  ");
  } 
  else { // Mode Normal
    tampilkanWaktu(now);
    cekAlarm(now);
  }
}

void tampilkanWaktu(RtcDateTime dt) {
  char datestring[10];
  snprintf_P(datestring, 10, PSTR("%02u:%02u:%02u"), dt.Hour(), dt.Minute(), dt.Second());
  
  lcd.setCursor(0, 0); lcd.print("JAM: "); lcd.print(datestring);
  lcd.setCursor(0, 1); lcd.print("ALM: ");
  if(alarmJam < 10) lcd.print("0"); lcd.print(alarmJam); lcd.print(":");
  if(alarmMenit < 10) lcd.print("0"); lcd.print(alarmMenit);
  lcd.print(alarmAktif ? " [ON] " : " [OFF]");
}

void cekAlarm(RtcDateTime dt) {
  if (alarmAktif && dt.Hour() == alarmJam && dt.Minute() == alarmMenit && dt.Second() < 2) {
    bunyiSekarang = true;
  }

  if (bunyiSekarang) {
    // Bunyi Beep Beep
    digitalWrite(pinBuzzer, HIGH);
    delay(200);
    digitalWrite(pinBuzzer, LOW);
    delay(200);
  }
}