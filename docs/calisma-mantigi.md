# Çalışma Mantığı

## Doluluk ve kontenjan

```
dolu = içerideki abone + açık bilet sayısı
boş  = kapasite − dolu
saklı yer = max(0, abone_kontenjanı − içerideki abone)
ziyaretçiye boş = kapasite − dolu − saklı yer
```
Örnek: kapasite 20, kontenjan 5, içeride 1 abone ve 15 ziyaretçi →
saklı yer 4, ziyaretçiye boş = 20 − 16 − 4 = **0**. Yeni ziyaretçi alınmaz ama 4 abone daha girebilir.

## Bariyer durum makinesi

```
           ac()                800 ms
 KAPALI ─────────► AÇILIYOR ──────────► AÇIK
   ▲                  ▲                  │ araç altında        15 sn araç yok
   │                  │ araç geldi       ▼                     (aracGelmedi → işlem geri alınır)
   │   800 ms         │              GEÇİYOR ──────────────────────────────┐
   └──────────── KAPANIYOR ◄─────────────┘ araç 1.5 sn önce çıktı           │
                      ▲                    (aracGecti)                       │
                      └──────────────────────────────────────────────────────┘
```

**Emniyet kuralları:**
1. GEÇİYOR durumunda araç sensördeyken süre sürekli yenilenir: araç dakikalarca beklese de bariyer inmez.
2. KAPANIYOR sırasında sensör aracı görürse bariyer hemen tekrar açılır.

## Ücret

```
dakika ≤ 15                → 0
gün = dakika / 1440
kalan saat = ⌈(dakika mod 1440) / 60⌉
gün içi = min(ilk_saat + (kalan saat − 1) × ek_saat, günlük_tavan)
ücret = gün × günlük_tavan + gün içi
```
Örnek: 95 dk → 2 saat → 40 + 20 = **60 TL**. 26 saat → 200 + 60 = **260 TL**.

## Neden iş kuralları ayrı dosyada?

`Otopark.cpp` ve `Bariyer.h` pin okumaz, servo sürmez; sadece karar verir. Bu sayede:
- Bilgisayarda test edilir (31 test).
- Aynı kurallar başka bir donanımda (ESP32, PLC'ye çevirme) aynen kullanılır.
- Bir hata çıktığında donanım mı, mantık mı ayırt etmek kolaylaşır.
