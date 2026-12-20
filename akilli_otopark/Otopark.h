// =============================================================================
//  Otopark.h – İş kuralları (donanımdan bağımsız, bilgisayarda test edilir)
//    * Kapasite ve abone kontenjanı
//    * Abone listesi (RFID UID), içeride/dışarıda bilgisi (anti-passback)
//    * Ziyaretçi biletleri ve süreye göre ücret
//    * Günlük rapor
// =============================================================================
#pragma once
#include <stdint.h>

struct Tarife {
  uint16_t ucretsizDk = 15;      // İlk 15 dk ücretsiz
  uint16_t ilkSaat    = 40;      // TL
  uint16_t ekSaat     = 20;      // Sonraki her başlayan saat
  uint16_t gunlukMaks = 200;     // 24 saatte en fazla
};

// Süreye göre ücret (TL). Başlayan saat tam sayılır.
uint16_t ucretHesapla(unsigned long dakika, const Tarife& t);

struct Abone {
  uint32_t uid = 0;    // Kartın ilk 4 baytı
  bool icerde = false;
  bool aktif = false;
};

struct Bilet {
  uint16_t no = 0;
  unsigned long girisMs = 0;
  bool acik = false;
};

enum GirisSonuc { GIRIS_ABONE_OK, GIRIS_ZIYARETCI_OK, GIRIS_DOLU, GIRIS_TANIMSIZ_KART,
                  GIRIS_ZATEN_ICERDE, GIRIS_PASIF_ABONE };
enum CikisSonuc { CIKIS_ABONE_OK, CIKIS_ODEME_BEKLE, CIKIS_TANIMSIZ, CIKIS_ZATEN_DISARIDA };

class Otopark {
public:
  uint8_t kapasite;
  uint8_t aboneKontenjani;
  Tarife tarife;

  Abone abone[30];
  uint8_t aboneSayisi = 0;
  Bilet bilet[40];
  uint16_t sonBiletNo = 0;

  // Gün sonu raporu
  uint32_t gunlukGelir = 0;
  uint16_t gunlukGiris = 0;
  uint16_t gunlukCikis = 0;

  Otopark(uint8_t kap = 20, uint8_t kontenjan = 5) : kapasite(kap), aboneKontenjani(kontenjan) {}

  uint8_t icerdekiAbone() const;
  uint8_t icerdekiZiyaretci() const;
  uint8_t dolu() const { return icerdekiAbone() + icerdekiZiyaretci(); }
  uint8_t bos() const { return dolu() >= kapasite ? 0 : kapasite - dolu(); }
  // Ziyaretçiye açık boş yer: abone kontenjanı kadar yer (içerdeki aboneler düşüldükten sonra) saklanır
  uint8_t ziyaretciyeBos() const;

  // Abone işlemleri
  int  aboneBul(uint32_t uid) const;
  bool aboneEkle(uint32_t uid);
  bool aboneSil(uint32_t uid);

  // Giriş
  GirisSonuc kartlaGiris(uint32_t uid);
  GirisSonuc biletAl(unsigned long simdiMs, uint16_t& biletNo);

  // Çıkış
  CikisSonuc kartlaCikis(uint32_t uid);
  // Bilet ücretini hesaplar (bilet yoksa false)
  bool biletUcreti(uint16_t no, unsigned long simdiMs, uint16_t& ucret, unsigned long& dakika) const;
  // Ödeme alındı: bileti kapat, geliri ekle
  bool biletOde(uint16_t no, uint16_t ucret);

  // Bariyer açıldı ama araç geçmedi: yapılan işlemi geri al
  void aboneGirisIptal(uint32_t uid);
  void aboneCikisIptal(uint32_t uid);
  bool biletIptal(uint16_t no);

  void gunuSifirla() { gunlukGelir = 0; gunlukGiris = 0; gunlukCikis = 0; }

private:
  int biletBul(uint16_t no) const;
};
