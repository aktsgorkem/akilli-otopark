#include "Otopark.h"

uint16_t ucretHesapla(unsigned long dakika, const Tarife& t)
{
  if (dakika <= t.ucretsizDk) return 0;
  unsigned long gun = dakika / 1440;
  unsigned long kalan = dakika % 1440;
  uint32_t ucret = gun * t.gunlukMaks;
  if (kalan > 0) {
    unsigned long saat = (kalan + 59) / 60;               // Başlayan saat tam sayılır
    uint32_t gunici = t.ilkSaat + (saat > 1 ? (saat - 1) * t.ekSaat : 0);
    if (gunici > t.gunlukMaks) gunici = t.gunlukMaks;
    ucret += gunici;
  }
  return ucret > 65535UL ? 65535 : (uint16_t)ucret;
}

uint8_t Otopark::icerdekiAbone() const
{
  uint8_t n = 0;
  for (uint8_t i = 0; i < aboneSayisi; i++) if (abone[i].icerde) n++;
  return n;
}

uint8_t Otopark::icerdekiZiyaretci() const
{
  uint8_t n = 0;
  for (uint8_t i = 0; i < 40; i++) if (bilet[i].acik) n++;
  return n;
}

uint8_t Otopark::ziyaretciyeBos() const
{
  // Saklanması gereken abone yeri = kontenjan − içerdeki abone (en az 0)
  uint8_t ab = icerdekiAbone();
  uint8_t sakli = ab >= aboneKontenjani ? 0 : aboneKontenjani - ab;
  int kalan = (int)kapasite - dolu() - sakli;
  return kalan > 0 ? (uint8_t)kalan : 0;
}

int Otopark::aboneBul(uint32_t uid) const
{
  for (uint8_t i = 0; i < aboneSayisi; i++) if (abone[i].uid == uid) return i;
  return -1;
}

bool Otopark::aboneEkle(uint32_t uid)
{
  int i = aboneBul(uid);
  if (i >= 0) { abone[i].aktif = true; return true; }
  if (aboneSayisi >= 30) return false;
  Abone a; a.uid = uid; a.icerde = false; a.aktif = true;
  abone[aboneSayisi++] = a;
  return true;
}

bool Otopark::aboneSil(uint32_t uid)
{
  int i = aboneBul(uid);
  if (i < 0) return false;
  for (uint8_t j = i; j + 1 < aboneSayisi; j++) abone[j] = abone[j + 1];
  aboneSayisi--;
  return true;
}

GirisSonuc Otopark::kartlaGiris(uint32_t uid)
{
  int i = aboneBul(uid);
  if (i < 0) return GIRIS_TANIMSIZ_KART;
  if (!abone[i].aktif) return GIRIS_PASIF_ABONE;
  if (abone[i].icerde) return GIRIS_ZATEN_ICERDE;     // Anti-passback: kart başkasına verilip tekrar okutulamaz
  if (dolu() >= kapasite) return GIRIS_DOLU;
  abone[i].icerde = true;
  gunlukGiris++;
  return GIRIS_ABONE_OK;
}

GirisSonuc Otopark::biletAl(unsigned long simdiMs, uint16_t& biletNo)
{
  if (ziyaretciyeBos() == 0) return GIRIS_DOLU;
  for (uint8_t i = 0; i < 40; i++) {
    if (!bilet[i].acik) {
      sonBiletNo = (sonBiletNo % 9999) + 1;               // 1..9999 döner
      bilet[i].no = sonBiletNo; bilet[i].girisMs = simdiMs; bilet[i].acik = true;
      biletNo = sonBiletNo;
      gunlukGiris++;
      return GIRIS_ZIYARETCI_OK;
    }
  }
  return GIRIS_DOLU;
}

CikisSonuc Otopark::kartlaCikis(uint32_t uid)
{
  int i = aboneBul(uid);
  if (i < 0) return CIKIS_TANIMSIZ;
  if (!abone[i].icerde) return CIKIS_ZATEN_DISARIDA;
  abone[i].icerde = false;
  gunlukCikis++;
  return CIKIS_ABONE_OK;
}

int Otopark::biletBul(uint16_t no) const
{
  for (uint8_t i = 0; i < 40; i++) if (bilet[i].acik && bilet[i].no == no) return i;
  return -1;
}

bool Otopark::biletUcreti(uint16_t no, unsigned long simdiMs, uint16_t& ucret, unsigned long& dakika) const
{
  int i = biletBul(no);
  if (i < 0) return false;
  dakika = (simdiMs - bilet[i].girisMs) / 60000UL;
  ucret = ucretHesapla(dakika, tarife);
  return true;
}

bool Otopark::biletOde(uint16_t no, uint16_t ucret)
{
  int i = biletBul(no);
  if (i < 0) return false;
  bilet[i].acik = false;
  gunlukGelir += ucret;
  gunlukCikis++;
  return true;
}

void Otopark::aboneGirisIptal(uint32_t uid)
{
  int i = aboneBul(uid);
  if (i >= 0 && abone[i].icerde) { abone[i].icerde = false; if (gunlukGiris) gunlukGiris--; }
}

void Otopark::aboneCikisIptal(uint32_t uid)
{
  int i = aboneBul(uid);
  if (i >= 0 && !abone[i].icerde) { abone[i].icerde = true; if (gunlukCikis) gunlukCikis--; }
}

bool Otopark::biletIptal(uint16_t no)
{
  int i = biletBul(no);
  if (i < 0) return false;
  bilet[i].acik = false;
  if (gunlukGiris) gunlukGiris--;
  return true;
}
