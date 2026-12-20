# Akıllı Otopark – Arduino Mega

Giriş ve çıkış bariyerli, **RFID abone kartlı**, ziyaretçiye **numaralı bilet** veren ve çıkışta
**süreye göre ücret** hesaplayan bir otopark kontrol sistemi.

| Özellik | Açıklama |
|---|---|
| **Abone girişi** | RC522 okuyucuya kart okutulur, kart listedeyse bariyer açılır |
| **Ziyaretçi bileti** | Önde araç varken butona basınca bilet numarası LCD'de görünür, bariyer açılır |
| **Abone kontenjanı** | Belirli sayıda yer abonelere saklanır: otopark ziyaretçiyle dolsa da aboneler girebilir |
| **Anti-passback** | İçerideki bir kart girişte tekrar okutulamaz (kartı arkadaki araca vermek engellenir) |
| **Ücret** | İlk 15 dk ücretsiz, ilk saat / ek saat / günlük tavan tarifesi, seri porttan değiştirilebilir |
| **Çıkışta ödeme** | Ziyaretçi bilet numarasını tuşlar, ücret LCD'de görünür, görevli `#` ile onaylar |
| **Bariyer emniyeti** | Araç bariyerin altındayken asla kapanmaz, kapanırken araç gelirse geri açılır |
| **Geri alma** | Bariyer açıldı ama araç 15 sn içinde geçmediyse giriş/çıkış işlemi iptal edilir, sayaç bozulmaz |
| **LCD ve LED** | Girişte boş yer sayısı, "DOLU" uyarısı; yeşil / kırmızı lamba |
| **Yönetim** | Seri porttan abone ekleme (kart okutarak), silme, pasif yapma, kapasite, tarife, günlük rapor |
| **Kalıcı kayıt** | Abone listesi, tarife ve kapasite EEPROM'da |

## Malzemeler

| Parça | Adet |
|---|---|
| Arduino Mega 2560 | 1 |
| RC522 RFID okuyucu + kart/anahtarlık | 2 okuyucu |
| 16×2 I2C LCD | 2 (adresleri farklı: 0x27 ve 0x26) |
| 4×3 membran tuş takımı | 1 |
| SG90 / MG90S servo (bariyer kolu) | 2 |
| Kızılötesi engel sensörü (FC-51 / E18-D80NK) | 4 |
| Buton, buzzer, yeşil ve kırmızı LED | |

Bağlantılar: [`docs/baglanti.md`](docs/baglanti.md) · Akış: [`docs/calisma-mantigi.md`](docs/calisma-mantigi.md)

## Kurulum

1. Arduino IDE → **Kütüphane Yöneticisi**: `MFRC522` (GithubCommunity), `LiquidCrystal I2C` (Frank de Brabander), `Keypad` (Mark Stanley).
2. `akilli_otopark/akilli_otopark.ino`'yu aç, kart: **Arduino Mega 2560**, yükle.
3. Seri Monitör (9600 baud) → `abone ekle` yaz → giriş okuyucusuna kartı okut. Kart abone oldu.

## Seri yönetim komutları

| Komut | Anlamı |
|---|---|
| `rapor` | Doluluk, bugünkü giriş/çıkış ve gelir |
| `abone ekle` | Sonraki okutulan kartı abone yapar |
| `abone ekle A1B2C3D4` | UID ile abone ekler |
| `abone sil A1B2C3D4` / `abone pasif A1B2C3D4` | Siler / askıya alır |
| `abone liste` | Aboneler ve içeride mi |
| `kapasite 30` | Toplam yer sayısı |
| `tarife 15 40 20 200` | Ücretsiz dk, ilk saat, ek saat, günlük tavan (TL) |
| `biletler` | Açık biletler ve süreleri |
| `gun sifirla` | Günü kapatır (önce raporu yazar) |

## Çıkışta ziyaretçi

1. Bilet numarasını tuşla, `#` → LCD: `Sure: 95 dk` / `60 TL  Onay: #`
2. Görevli ücreti alır, `#`'e basar → bariyer açılır. `*` iptal eder.
3. Ücretsiz süredeyse (15 dk) bariyer doğrudan açılır.

## Testler

```bash
cd test && ./testleri_calistir.sh
```
31 test: tarife hesapları, kapasite ve abone kontenjanı, anti-passback, pasif abone, bilet ödemesi,
geri alma ve bariyer durum makinesinin bütün geçişleri. Kütüphaneler için sahte (stub) dosyalar
`test/arduino_stub/` içinde; kod bilgisayarda derlenip 200 döngü çalıştırılır.

## Geliştirme fikirleri

- **DS3231 gerçek zaman saati:** Elektrik kesilince bilet süreleri kaybolmasın, gece tarifesi uygulansın
- **Plaka tanıma:** Raspberry Pi + kamera ile abone plakası (Python, OpenCV)
- **Park yeri sensörleri:** Her yere bir sensör, LCD'de hangi katta kaç boş yer olduğu
- **ESP32 + web panel:** Doluluğu ve geliri telefondan görme
