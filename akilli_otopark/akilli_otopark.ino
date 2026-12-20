// =============================================================================
//  AKILLI OTOPARK – Arduino Mega 2560
//    Giriş: abone RFID kartı okutur ya da ziyaretçi "bilet al" butonuna basar
//    Çıkış: abone kartı okutur; ziyaretçi bilet numarasını tuşlar, ücret gösterilir,
//           görevli '#' ile ödemeyi onaylar
//    LCD'ler boş yer sayısını ve mesajları gösterir. Ayarlar seri porttan yapılır.
//  Gerekli kütüphaneler (Kütüphane Yöneticisi): MFRC522, LiquidCrystal I2C, Keypad
// =============================================================================
#include <SPI.h>
#include <Wire.h>
#include <EEPROM.h>
#include <Servo.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include "Ayarlar.h"
#include "Otopark.h"
#include "Bariyer.h"

// ---------------- Donanım ----------------
MFRC522 rfidGiris(PIN_RFID_GIRIS_SS, PIN_RFID_RST);
MFRC522 rfidCikis(PIN_RFID_CIKIS_SS, PIN_RFID_RST);
LiquidCrystal_I2C lcdGiris(LCD_GIRIS_ADRES, 16, 2);
LiquidCrystal_I2C lcdCikis(LCD_CIKIS_ADRES, 16, 2);
Servo servoGiris, servoCikis;

char tuslar[4][3] = { {'1','2','3'}, {'4','5','6'}, {'7','8','9'}, {'*','0','#'} };
Keypad tusTakimi = Keypad(makeKeymap(tuslar), (byte*)TUS_SATIR_PIN, (byte*)TUS_SUTUN_PIN, 4, 3);

// ---------------- Mantık ----------------
Otopark otopark(KAPASITE_VARSAYILAN, ABONE_KONTENJANI);
BariyerMantik bariyerGiris, bariyerCikis;

// Bariyer açıldı ama araç geçmezse geri almak için bekleyen işlem
struct Bekleyen { uint8_t tip; uint32_t uid; uint16_t bilet; };   // tip: 0 yok, 1 abone, 2 bilet
Bekleyen bekleyenGiris = {0, 0, 0}, bekleyenCikis = {0, 0, 0};

// Çıkış tuş takımı durumu
char biletGirdi[5];
uint8_t biletUzunluk = 0;
uint16_t odemeBiletNo = 0;
uint16_t odemeUcret = 0;

bool kartTanimlamaModu = false;
unsigned long mesajBitisGiris = 0, mesajBitisCikis = 0;
bool biletButonOnceki = HIGH;
unsigned long biletButonZaman = 0;

char satir[40];
uint8_t satirUzunluk = 0;

// =============================================================================
//  Yardımcılar
// =============================================================================
void bip(int adet, int ms = 80)
{
  for (int i = 0; i < adet; i++) { tone(PIN_BUZZER, 2200, ms); delay(ms + 60); }
}

void lcdYaz(LiquidCrystal_I2C& lcd, const char* s1, const char* s2)
{
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(s1);
  lcd.setCursor(0, 1); lcd.print(s2);
}

void girisMesaj(const char* s1, const char* s2, unsigned long sure = 3000)
{
  lcdYaz(lcdGiris, s1, s2);
  mesajBitisGiris = millis() + sure;
}

void cikisMesaj(const char* s1, const char* s2, unsigned long sure = 3000)
{
  lcdYaz(lcdCikis, s1, s2);
  mesajBitisCikis = millis() + sure;
}

void girisBekleEkrani()
{
  char s1[17], s2[17];
  uint8_t zbos = otopark.ziyaretciyeBos();
  snprintf(s1, sizeof(s1), "BOS YER:%3u/%3u", otopark.bos(), otopark.kapasite);
  if (zbos == 0) snprintf(s2, sizeof(s2), "DOLU: sadece abn");
  else snprintf(s2, sizeof(s2), "Kart/Bilet butonu");
  lcdYaz(lcdGiris, s1, s2);
  digitalWrite(PIN_LED_YESIL, zbos > 0);
  digitalWrite(PIN_LED_KIRMIZI, zbos == 0);
}

void cikisBekleEkrani()
{
  char s2[17];
  if (biletUzunluk > 0) snprintf(s2, sizeof(s2), "Bilet: %s_", biletGirdi);
  else snprintf(s2, sizeof(s2), "Bilet no + #");
  lcdYaz(lcdCikis, "Kart okut veya", s2);
}

// RFID UID'nin ilk 4 baytını tek sayıya çevirir
uint32_t uidOku(MFRC522& r)
{
  uint32_t u = 0;
  for (uint8_t i = 0; i < 4 && i < r.uid.size; i++) u = (u << 8) | r.uid.uidByte[i];
  r.PICC_HaltA();
  return u;
}

void uidYaz(uint32_t u)
{
  char b[9];
  snprintf(b, sizeof(b), "%08lX", (unsigned long)u);
  Serial.print(b);
}

// =============================================================================
//  EEPROM: abone listesi ve tarife
//  [0] imza 0xB7, [1] abone sayısı, [2..] uid'ler (4 bayt) + aktif (1 bayt), sonra tarife, kapasite
// =============================================================================
const int EE_TARIFE = 2 + 30 * 5;

void kaydet()
{
  EEPROM.update(0, 0xB7);
  EEPROM.update(1, otopark.aboneSayisi);
  for (uint8_t i = 0; i < otopark.aboneSayisi; i++) {
    EEPROM.put(2 + i * 5, otopark.abone[i].uid);
    EEPROM.update(2 + i * 5 + 4, otopark.abone[i].aktif);
  }
  EEPROM.put(EE_TARIFE, otopark.tarife);
  EEPROM.update(EE_TARIFE + sizeof(Tarife), otopark.kapasite);
}

void yukle()
{
  if (EEPROM.read(0) != 0xB7) return;
  uint8_t n = EEPROM.read(1);
  if (n > MAKS_ABONE) return;
  otopark.aboneSayisi = n;
  for (uint8_t i = 0; i < n; i++) {
    EEPROM.get(2 + i * 5, otopark.abone[i].uid);
    otopark.abone[i].aktif = EEPROM.read(2 + i * 5 + 4);
    otopark.abone[i].icerde = false;          // Elektrik kesintisinden sonra herkes dışarıda kabul edilir
  }
  EEPROM.get(EE_TARIFE, otopark.tarife);
  uint8_t k = EEPROM.read(EE_TARIFE + sizeof(Tarife));
  if (k > 0 && k < 250) otopark.kapasite = k;
}

// =============================================================================
//  Giriş şeridi
// =============================================================================
void girisKartOkundu(uint32_t uid)
{
  if (kartTanimlamaModu) {
    kartTanimlamaModu = false;
    if (otopark.aboneEkle(uid)) { kaydet(); Serial.print(F("Abone eklendi: ")); uidYaz(uid); Serial.println(); girisMesaj("ABONE EKLENDI", ""); bip(2); }
    else girisMesaj("ABONE LISTESI", "DOLU");
    return;
  }
  if (bariyerGiris.durum != B_KAPALI) return;      // Önceki araç geçmeden yeni işlem yok
  switch (otopark.kartlaGiris(uid)) {
    case GIRIS_ABONE_OK:
      bekleyenGiris = { 1, uid, 0 };
      bariyerGiris.ac(millis());
      girisMesaj("HOS GELDINIZ", "Abone girisi");
      bip(1);
      break;
    case GIRIS_TANIMSIZ_KART:  girisMesaj("TANIMSIZ KART", "Bilet alin"); bip(3, 60); break;
    case GIRIS_ZATEN_ICERDE:   girisMesaj("KART ZATEN", "ICERIDE"); bip(3, 60); break;
    case GIRIS_PASIF_ABONE:    girisMesaj("ABONELIK", "PASIF"); bip(3, 60); break;
    default:                   girisMesaj("OTOPARK DOLU", ""); bip(3, 60); break;
  }
}

void biletButonu()
{
  bool b = digitalRead(PIN_BILET_BUTON);
  if (b == LOW && biletButonOnceki == HIGH && millis() - biletButonZaman > 300) {
    biletButonZaman = millis();
    // Sadece önde araç bekliyorsa bilet ver (boşuna bilet basılmasın)
    if (digitalRead(PIN_GIRIS_ONCE) == LOW && bariyerGiris.durum == B_KAPALI) {
      uint16_t no;
      if (otopark.biletAl(millis(), no) == GIRIS_ZIYARETCI_OK) {
        char s2[17];
        snprintf(s2, sizeof(s2), "BILET NO: %u", no);
        girisMesaj("BILETINIZI ALIN", s2, 5000);
        Serial.print(F("Bilet verildi: ")); Serial.println(no);
        bekleyenGiris = { 2, 0, no };
        bariyerGiris.ac(millis());
        bip(1);
      } else {
        girisMesaj("OTOPARK DOLU", "Uzgunuz");
        bip(3, 60);
      }
    }
  }
  biletButonOnceki = b;
}

// =============================================================================
//  Çıkış şeridi
// =============================================================================
void cikisKartOkundu(uint32_t uid)
{
  if (bariyerCikis.durum != B_KAPALI) return;
  switch (otopark.kartlaCikis(uid)) {
    case CIKIS_ABONE_OK:
      bekleyenCikis = { 1, uid, 0 };
      bariyerCikis.ac(millis());
      cikisMesaj("IYI YOLCULUKLAR", "");
      bip(1);
      break;
    case CIKIS_ZATEN_DISARIDA: cikisMesaj("GIRIS KAYDI", "YOK"); bip(3, 60); break;
    default:                   cikisMesaj("TANIMSIZ KART", ""); bip(3, 60); break;
  }
}

void tusIsle(char t)
{
  if (bariyerCikis.durum != B_KAPALI) return;
  if (t == '*') {                                     // İptal
    biletUzunluk = 0; biletGirdi[0] = 0; odemeBiletNo = 0;
    cikisBekleEkrani();
    return;
  }
  if (t == '#') {
    if (odemeBiletNo != 0) {                          // İkinci '#': görevli ödemeyi onayladı
      otopark.biletOde(odemeBiletNo, odemeUcret);
      Serial.print(F("Odeme alindi: bilet ")); Serial.print(odemeBiletNo);
      Serial.print(F(", ")); Serial.print(odemeUcret); Serial.println(F(" TL"));
      bekleyenCikis = { 0, 0, 0 };                    // Ödenen bilet geri alınmaz
      bariyerCikis.ac(millis());
      cikisMesaj("ODENDI", "Iyi yolculuklar");
      odemeBiletNo = 0; biletUzunluk = 0; biletGirdi[0] = 0;
      bip(1);
      return;
    }
    uint16_t no = (uint16_t)atoi(biletGirdi);
    uint16_t ucret; unsigned long dk;
    biletUzunluk = 0; biletGirdi[0] = 0;
    if (!otopark.biletUcreti(no, millis(), ucret, dk)) { cikisMesaj("BILET", "BULUNAMADI"); bip(3, 60); return; }
    char s1[17], s2[17];
    snprintf(s1, sizeof(s1), "Sure: %lu dk", dk);
    if (ucret == 0) {                                 // Ücretsiz süre içinde
      otopark.biletOde(no, 0);
      bariyerCikis.ac(millis());
      cikisMesaj(s1, "UCRETSIZ CIKIS");
      bip(1);
      return;
    }
    snprintf(s2, sizeof(s2), "%u TL  Onay: #", ucret);
    odemeBiletNo = no; odemeUcret = ucret;
    lcdYaz(lcdCikis, s1, s2);
    mesajBitisCikis = millis() + 60000UL;             // 1 dk içinde onay bekle
    return;
  }
  if (t >= '0' && t <= '9' && biletUzunluk < 4 && odemeBiletNo == 0) {
    biletGirdi[biletUzunluk++] = t;
    biletGirdi[biletUzunluk] = 0;
    cikisBekleEkrani();
  }
}

// =============================================================================
//  Bariyerler
// =============================================================================
void bariyerleriGuncelle()
{
  unsigned long simdi = millis();
  bariyerGiris.guncelle(simdi, digitalRead(PIN_GIRIS_SONRA) == LOW, BARIYER_HAREKET_MS, ARAC_GELMEDI_MS, KAPANMA_GECIKME_MS);
  bariyerCikis.guncelle(simdi, digitalRead(PIN_CIKIS_SONRA) == LOW, BARIYER_HAREKET_MS, ARAC_GELMEDI_MS, KAPANMA_GECIKME_MS);
  servoGiris.write(bariyerGiris.acikOlmali() ? SERVO_ACIK : SERVO_KAPALI);
  servoCikis.write(bariyerCikis.acikOlmali() ? SERVO_ACIK : SERVO_KAPALI);

  if (bariyerGiris.aracGecti) bekleyenGiris = { 0, 0, 0 };
  if (bariyerGiris.aracGelmedi) {                     // Araç girmedi: işlemi geri al
    if (bekleyenGiris.tip == 1) otopark.aboneGirisIptal(bekleyenGiris.uid);
    if (bekleyenGiris.tip == 2) otopark.biletIptal(bekleyenGiris.bilet);
    Serial.println(F("Giris: arac gecmedi, islem iptal"));
    bekleyenGiris = { 0, 0, 0 };
  }
  if (bariyerCikis.aracGecti) bekleyenCikis = { 0, 0, 0 };
  if (bariyerCikis.aracGelmedi) {
    if (bekleyenCikis.tip == 1) otopark.aboneCikisIptal(bekleyenCikis.uid);
    Serial.println(F("Cikis: arac gecmedi"));
    bekleyenCikis = { 0, 0, 0 };
  }
}

// =============================================================================
//  Seri yönetim komutları
// =============================================================================
void rapor()
{
  Serial.print(F("Kapasite ")); Serial.print(otopark.kapasite);
  Serial.print(F(" | Dolu ")); Serial.print(otopark.dolu());
  Serial.print(F(" (abone ")); Serial.print(otopark.icerdekiAbone());
  Serial.print(F(", ziyaretci ")); Serial.print(otopark.icerdekiZiyaretci());
  Serial.print(F(") | Bugun giris ")); Serial.print(otopark.gunlukGiris);
  Serial.print(F(", cikis ")); Serial.print(otopark.gunlukCikis);
  Serial.print(F(", gelir ")); Serial.print(otopark.gunlukGelir); Serial.println(F(" TL"));
}

void komutIsle(char* s)
{
  if (strcmp(s, "rapor") == 0) rapor();
  else if (strcmp(s, "abone ekle") == 0) {
    kartTanimlamaModu = true;
    Serial.println(F("Giristeki okuyucuya yeni karti okut"));
    girisMesaj("YENI KART", "OKUTUN", 10000);
  } else if (strncmp(s, "abone ekle ", 11) == 0) {
    uint32_t uid = strtoul(s + 11, NULL, 16);
    if (otopark.aboneEkle(uid)) { kaydet(); Serial.println(F("Eklendi")); }
  } else if (strncmp(s, "abone sil ", 10) == 0) {
    uint32_t uid = strtoul(s + 10, NULL, 16);
    Serial.println(otopark.aboneSil(uid) ? F("Silindi") : F("Bulunamadi"));
    kaydet();
  } else if (strncmp(s, "abone pasif ", 12) == 0) {
    int i = otopark.aboneBul(strtoul(s + 12, NULL, 16));
    if (i >= 0) { otopark.abone[i].aktif = false; kaydet(); Serial.println(F("Pasif yapildi")); }
  } else if (strcmp(s, "abone liste") == 0) {
    for (uint8_t i = 0; i < otopark.aboneSayisi; i++) {
      uidYaz(otopark.abone[i].uid);
      Serial.print(otopark.abone[i].aktif ? F(" aktif") : F(" PASIF"));
      Serial.println(otopark.abone[i].icerde ? F(" icerde") : F(" disarida"));
    }
  } else if (strncmp(s, "kapasite ", 9) == 0) {
    otopark.kapasite = (uint8_t)constrain(atoi(s + 9), 1, 249); kaydet(); rapor();
  } else if (strncmp(s, "tarife ", 7) == 0) {
    int a, b, c, d;
    if (sscanf(s + 7, "%d %d %d %d", &a, &b, &c, &d) == 4) {
      otopark.tarife.ucretsizDk = a; otopark.tarife.ilkSaat = b; otopark.tarife.ekSaat = c; otopark.tarife.gunlukMaks = d;
      kaydet(); Serial.println(F("Tarife guncellendi"));
    } else Serial.println(F("Kullanim: tarife <ucretsiz_dk> <ilk_saat> <ek_saat> <gunluk_maks>"));
  } else if (strcmp(s, "biletler") == 0) {
    for (uint8_t i = 0; i < 40; i++) if (otopark.bilet[i].acik) {
      Serial.print(otopark.bilet[i].no); Serial.print(F(": "));
      Serial.print((millis() - otopark.bilet[i].girisMs) / 60000UL); Serial.println(F(" dk"));
    }
  } else if (strcmp(s, "gun sifirla") == 0) {
    rapor(); otopark.gunuSifirla(); Serial.println(F("Gunluk sayaclar sifirlandi"));
  } else {
    Serial.println(F("Komutlar: rapor | abone ekle [UID] | abone sil UID | abone pasif UID | abone liste"));
    Serial.println(F("          kapasite N | tarife dk ilk ek maks | biletler | gun sifirla"));
  }
}

void seriOku()
{
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (satirUzunluk) { satir[satirUzunluk] = 0; komutIsle(satir); satirUzunluk = 0; }
    } else if (satirUzunluk < sizeof(satir) - 1) satir[satirUzunluk++] = c;
  }
}

// =============================================================================
void setup()
{
  Serial.begin(SERI_HIZ);
  uint8_t girisler[] = { PIN_GIRIS_ONCE, PIN_GIRIS_SONRA, PIN_CIKIS_ONCE, PIN_CIKIS_SONRA, PIN_BILET_BUTON };
  for (uint8_t p : girisler) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT); pinMode(PIN_LED_YESIL, OUTPUT); pinMode(PIN_LED_KIRMIZI, OUTPUT);

  SPI.begin();
  rfidGiris.PCD_Init();
  rfidCikis.PCD_Init();
  lcdGiris.init(); lcdGiris.backlight();
  lcdCikis.init(); lcdCikis.backlight();
  servoGiris.attach(PIN_GIRIS_SERVO); servoGiris.write(SERVO_KAPALI);
  servoCikis.attach(PIN_CIKIS_SERVO); servoCikis.write(SERVO_KAPALI);

  yukle();
  Serial.print(F("Akilli otopark hazir. Abone: ")); Serial.println(otopark.aboneSayisi);
  komutIsle((char*)"yardim");
  girisBekleEkrani();
  cikisBekleEkrani();
}

void loop()
{
  seriOku();

  if (rfidGiris.PICC_IsNewCardPresent() && rfidGiris.PICC_ReadCardSerial()) girisKartOkundu(uidOku(rfidGiris));
  if (rfidCikis.PICC_IsNewCardPresent() && rfidCikis.PICC_ReadCardSerial()) cikisKartOkundu(uidOku(rfidCikis));
  biletButonu();
  char t = tusTakimi.getKey();
  if (t) tusIsle(t);

  bariyerleriGuncelle();

  // Mesaj süresi dolunca bekleme ekranına dön
  if (mesajBitisGiris && (long)(millis() - mesajBitisGiris) >= 0) { mesajBitisGiris = 0; girisBekleEkrani(); }
  if (mesajBitisCikis && (long)(millis() - mesajBitisCikis) >= 0) {
    mesajBitisCikis = 0; odemeBiletNo = 0; cikisBekleEkrani();
  }
}
