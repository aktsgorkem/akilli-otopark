// =============================================================================
//  Bariyer.h – Bariyer durum makinesi (güvenlik kuralları dahil)
//    KAPALI → ACILIYOR → ACIK → (araç geçti) → KAPANIYOR → KAPALI
//  Kural: Bariyer altında (SONRA sensöründe) araç varken asla kapanmaz.
//  Kapanırken araç gelirse tekrar açılır.
//  Zaman ve sensörler dışarıdan verilir; bu sayede bilgisayarda test edilir.
// =============================================================================
#pragma once
#include <stdint.h>

enum BariyerDurum { B_KAPALI, B_ACILIYOR, B_ACIK, B_GECIYOR, B_KAPANIYOR };

class BariyerMantik {
public:
  BariyerDurum durum = B_KAPALI;
  bool aracGecti = false;          // Bir araç tam geçtiğinde bir döngü true
  bool aracGelmedi = false;        // Bariyer açıldı ama araç geçmeden zaman aşımıyla kapandı (bir döngü true)

  void ac(unsigned long simdi) {
    if (durum == B_KAPALI || durum == B_KAPANIYOR) { durum = B_ACILIYOR; _t = simdi; }
  }

  // Her döngüde çağrılır. altinda: bariyer sonrası sensör aracı görüyor mu
  void guncelle(unsigned long simdi, bool altinda, unsigned long hareketMs,
                unsigned long gelmediMs, unsigned long gecikmeMs)
  {
    aracGecti = false;
    aracGelmedi = false;
    switch (durum) {
      case B_KAPALI: break;
      case B_ACILIYOR:
        if (simdi - _t >= hareketMs) { durum = B_ACIK; _t = simdi; }
        break;
      case B_ACIK:
        if (altinda) { durum = B_GECIYOR; _t = simdi; }
        else if (simdi - _t >= gelmediMs) { aracGelmedi = true; durum = B_KAPANIYOR; _t = simdi; }   // Araç vazgeçti
        break;
      case B_GECIYOR:
        if (altinda) _t = simdi;                                   // Hâlâ altında: süreyi yenile
        else if (simdi - _t >= gecikmeMs) { aracGecti = true; durum = B_KAPANIYOR; _t = simdi; }
        break;
      case B_KAPANIYOR:
        if (altinda) { durum = B_ACILIYOR; _t = simdi; }          // Emniyet: geri aç
        else if (simdi - _t >= hareketMs) durum = B_KAPALI;
        break;
    }
  }

  // Servo için hedef açık mı?
  bool acikOlmali() const { return durum == B_ACILIYOR || durum == B_ACIK || durum == B_GECIYOR; }

private:
  unsigned long _t = 0;
};
