// Otopark iş kuralları ve bariyer testleri. Çalıştırmak için: ./testleri_calistir.sh
#include <cstdio>
#include "Otopark.h"
#include "Bariyer.h"

int hata = 0;
#define KONTROL(x, m) do { if(!(x)) { printf("HATA: %s\n", m); hata++; } else printf("  ok: %s\n", m); } while(0)
const unsigned long DK = 60000UL;

int main()
{
  printf("Ucret tarifesi (15 dk ucretsiz, ilk saat 40, ek saat 20, gunluk 200)\n");
  Tarife t;
  KONTROL(ucretHesapla(10, t) == 0, "10 dk: ücretsiz");
  KONTROL(ucretHesapla(16, t) == 40, "16 dk: ilk saat 40 TL");
  KONTROL(ucretHesapla(60, t) == 40, "60 dk: 40 TL");
  KONTROL(ucretHesapla(61, t) == 60, "61 dk: başlayan 2. saat 60 TL");
  KONTROL(ucretHesapla(5 * 60, t) == 120, "5 saat: 40 + 4x20 = 120 TL");
  KONTROL(ucretHesapla(20 * 60, t) == 200, "20 saat: günlük tavan 200 TL");
  KONTROL(ucretHesapla(26 * 60, t) == 260, "26 saat: 200 + (40 + 20) = 260 TL");

  printf("Kapasite ve abone kontenjani (kapasite 6, kontenjan 2)\n");
  Otopark o(6, 2);
  o.aboneEkle(0xA1); o.aboneEkle(0xA2); o.aboneEkle(0xA3);
  uint16_t no;
  for (int i = 0; i < 4; i++) o.biletAl(0, no);
  KONTROL(o.icerdekiZiyaretci() == 4 && o.ziyaretciyeBos() == 0, "4 ziyaretçi: kalan 2 yer abonelere saklı");
  KONTROL(o.biletAl(0, no) == GIRIS_DOLU, "5. ziyaretçi alınmaz");
  KONTROL(o.kartlaGiris(0xA1) == GIRIS_ABONE_OK && o.kartlaGiris(0xA2) == GIRIS_ABONE_OK, "İki abone girer");
  KONTROL(o.bos() == 0 && o.kartlaGiris(0xA3) == GIRIS_DOLU, "Otopark tam dolu: 3. abone de giremez");

  printf("Anti-passback ve tanimsiz kart\n");
  KONTROL(o.kartlaGiris(0xA1) == GIRIS_ZATEN_ICERDE, "İçerdeki kart tekrar girişte okutulamaz");
  KONTROL(o.kartlaGiris(0xFF) == GIRIS_TANIMSIZ_KART, "Tanımsız kart reddedilir");
  KONTROL(o.kartlaCikis(0xA3) == CIKIS_ZATEN_DISARIDA, "Dışarıdaki abone çıkış yapamaz");
  KONTROL(o.kartlaCikis(0xA1) == CIKIS_ABONE_OK && o.bos() == 1, "Abone çıkınca bir yer boşalır");
  o.abone[o.aboneBul(0xA3)].aktif = false;
  KONTROL(o.kartlaGiris(0xA3) == GIRIS_PASIF_ABONE, "Pasif abone giremez");

  printf("Ziyaretci bileti ve odeme\n");
  Otopark p(10, 2);
  p.biletAl(0, no);
  uint16_t ucret; unsigned long dk;
  KONTROL(p.biletUcreti(no, 95 * DK, ucret, dk) && dk == 95 && ucret == 60, "95 dk sonra 60 TL");
  KONTROL(p.biletOde(no, ucret) && p.gunlukGelir == 60 && p.icerdekiZiyaretci() == 0, "Ödeme kaydedildi, yer boşaldı");
  KONTROL(!p.biletUcreti(no, 100 * DK, ucret, dk), "Ödenmiş bilet tekrar kullanılamaz");
  KONTROL(!p.biletUcreti(9999, 0, ucret, dk), "Olmayan bilet bulunamaz");

  printf("Arac gecmezse islem geri alinir\n");
  Otopark r(10, 2);
  r.aboneEkle(0xB1);
  r.kartlaGiris(0xB1);
  r.aboneGirisIptal(0xB1);
  KONTROL(r.icerdekiAbone() == 0 && r.gunlukGiris == 0, "Abone girişi iptal edildi");
  r.biletAl(0, no);
  KONTROL(r.biletIptal(no) && r.icerdekiZiyaretci() == 0, "Bilet iptal edildi");

  printf("Bariyer durum makinesi\n");
  BariyerMantik b;
  const unsigned long H = 800, G = 15000, K = 1500;
  b.ac(0);
  b.guncelle(500, false, H, G, K);
  KONTROL(b.durum == B_ACILIYOR && b.acikOlmali(), "Açılıyor");
  b.guncelle(800, false, H, G, K);
  KONTROL(b.durum == B_ACIK, "800 ms sonra açık");
  b.guncelle(2000, true, H, G, K);
  KONTROL(b.durum == B_GECIYOR, "Araç bariyerin altında");
  b.guncelle(9000, true, H, G, K);
  KONTROL(b.durum == B_GECIYOR, "Araç uzun süre altında beklese de kapanmaz");
  b.guncelle(9500, false, H, G, K);          // Araç sensörü 9000-9500 arasında terk etti
  b.guncelle(10400, false, H, G, K);
  KONTROL(b.durum == B_GECIYOR, "Araç çıktıktan sonra 1.5 sn dolmadan kapanmaz");
  b.guncelle(10600, false, H, G, K);
  KONTROL(b.durum == B_KAPANIYOR && b.aracGecti, "Araç geçti, kapanıyor");
  b.guncelle(10900, true, H, G, K);
  KONTROL(b.durum == B_ACILIYOR, "Kapanırken araç gelirse geri açılır (emniyet)");

  BariyerMantik c;
  c.ac(0); c.guncelle(800, false, H, G, K);
  c.guncelle(15800, false, H, G, K);
  KONTROL(c.durum == B_KAPANIYOR && c.aracGelmedi, "Araç 15 sn gelmezse kapanır ve bildirir");
  c.guncelle(16600, false, H, G, K);
  KONTROL(c.durum == B_KAPALI && !c.acikOlmali(), "Kapandı");

  printf(hata ? "\n%d TEST BASARISIZ\n" : "\nTUM TESTLER GECTI\n", hata);
  return hata != 0;
}
