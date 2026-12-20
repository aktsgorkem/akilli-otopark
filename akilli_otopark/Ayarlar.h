// =============================================================================
//  AKILLI OTOPARK – Ayarlar.h   (Arduino Mega 2560)
//  Mega seçildi: RFID + tuş takımı + LCD + 4 sensör + 2 servo Uno'nun pinlerine sığmıyor.
// =============================================================================
#pragma once
#include <Arduino.h>

// ---------------- Giriş şeridi ----------------
const uint8_t PIN_GIRIS_ONCE  = 2;   // Bariyerden önceki kızılötesi sensör (araç bekliyor), aktif LOW
const uint8_t PIN_GIRIS_SONRA = 3;   // Bariyerden sonraki sensör (araç bariyerin altında / geçti)
const uint8_t PIN_GIRIS_SERVO = 5;
const uint8_t PIN_BILET_BUTON = 4;   // Ziyaretçi "bilet al" butonu (GND'ye)

// ---------------- Çıkış şeridi ----------------
const uint8_t PIN_CIKIS_ONCE  = 7;
const uint8_t PIN_CIKIS_SONRA = 8;
const uint8_t PIN_CIKIS_SERVO = 6;

// ---------------- RFID RC522 (Mega SPI: SCK 52, MISO 50, MOSI 51) ----------------
const uint8_t PIN_RFID_GIRIS_SS = 53;   // Giriş okuyucusu
const uint8_t PIN_RFID_CIKIS_SS = 48;   // Çıkış okuyucusu
const uint8_t PIN_RFID_RST      = 49;   // İki okuyucu ortak reset

// ---------------- Tuş takımı 4x3 (çıkışta bilet numarası) ----------------
const uint8_t TUS_SATIR_PIN[4] = { 22, 24, 26, 28 };
const uint8_t TUS_SUTUN_PIN[3] = { 30, 32, 34 };

// ---------------- Göstergeler ----------------
const uint8_t PIN_BUZZER   = 9;
const uint8_t PIN_LED_YESIL = 10;    // "Boş yer var"
const uint8_t PIN_LED_KIRMIZI = 11;  // "Dolu"
const uint8_t LCD_GIRIS_ADRES = 0x27;   // Giriş LCD'si (I2C: SDA 20, SCL 21)
const uint8_t LCD_CIKIS_ADRES = 0x26;   // Çıkış LCD'si (modüldeki A0-A2 lehim köprüsüyle adres değişir)

// ---------------- Otopark ----------------
const uint8_t KAPASITE_VARSAYILAN = 20;
const uint8_t ABONE_KONTENJANI    = 5;     // Abonelere ayrılan yer: ziyaretçiler bu kadar yeri dolduramaz
const uint8_t MAKS_ABONE          = 30;
const uint8_t MAKS_ZIYARETCI      = 40;    // Aynı anda açık bilet sayısı

// ---------------- Bariyer zamanlaması ----------------
const uint8_t SERVO_KAPALI = 0, SERVO_ACIK = 90;
const unsigned long BARIYER_HAREKET_MS = 800;    // Servonun açılma / kapanma süresi
const unsigned long ARAC_GELMEDI_MS    = 15000;  // Bariyer açıldı ama araç 15 sn geçmezse kapan
const unsigned long KAPANMA_GECIKME_MS = 1500;   // Araç sensörden çıktıktan sonra bekleme

const long SERI_HIZ = 9600;
