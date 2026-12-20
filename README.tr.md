# Akıllı Otopark Sistemi

*[English](README.md)*

Giriş ve çıkış bariyeri olan, Arduino Mega ile çalışan bir otopark. Aboneler RFID kartla girip çıkıyor;
ziyaretçiler butona basıp numaralı bilet alıyor ve çıkarken saat başı ödüyor. Bu projeyi seçtim çünkü tek projede
birçok modülü bir araya getiriyor (RFID, tuş takımı, iki LCD, servolar, sensörler) ve arkasında "sensör bir şey
görürse kapıyı aç"tan daha fazlası, gerçek kurallar var.

## Ne yapıyor?

- **İki tür sürücü.** Aboneler RFID kart okutuyor. Ziyaretçiler girişte bilet alıyor, çıkışta numarasını tuş
  takımına giriyor; LCD süreyi ve ücreti gösteriyor, görevli de ödemeyi `#` ile onaylıyor.
- **Abonelere yer ayırıyor.** Belirli sayıda yer saklanıyor, böylece ziyaretçiler otoparkın tamamını dolduramıyor.
- **Anti-passback.** İçerideki bir kartla ikinci bir araç sokulamıyor.
- **Güvenli bariyerler.** Altında araç varken bariyer asla inmiyor; kapanırken araç gelirse tekrar açılıyor.
- **Vazgeçilen girişi geri alıyor.** Bariyer açılıp 15 saniye içinde araç geçmezse kart ya da bilet işlemi geri
  alınıyor, sayım doğru kalıyor.
- **Saatlik tarife.** İlk 15 dakika ücretsiz, sonra ilk saat ücreti, her ek saat için ücret ve günlük tavan
  (fiyatlar TL cinsinden ve değiştirilebiliyor).
- **Seri porttan yönetim.** Abone ekleme, silme, pasif yapma; kapasiteyi ve tarifeyi değiştirme; açık biletleri
  listeleme ve günlük raporu yazdırma. Aboneler ve ayarlar EEPROM'a kaydediliyor.

## Malzemeler

Arduino Mega 2560, iki RC522 RFID okuyucu, 4x3 tuş takımı, iki 16x2 I2C LCD, bariyer olarak iki SG90 servo, dört
kızılötesi engel sensörü, bir buton, bir buzzer ve iki LED. Uno'nun pinleri bunların hepsine yetmiyor.
Pin tablosu [docs/wiring.md](docs/wiring.md) dosyasında.

## Çalıştırma

1. Kütüphane Yöneticisi'nden **MFRC522**, **LiquidCrystal I2C** ve **Keypad** kütüphanelerini kur.
2. `smart_parking/smart_parking.ino` dosyasını aç, **Arduino Mega 2560** seç ve yükle.
3. Seri Monitör'ü 9600 baud ile aç. Bir kartı kaydetmek için `sub add` yaz ve kartı giriş okuyucusuna okut.

Seri komutlar:

| Komut | Anlamı |
|---|---|
| `report` | Doluluk, bugünkü giriş, çıkış ve gelir |
| `sub add` / `sub add UID` | Kart kaydet (okutarak ya da UID'yi hex olarak yazarak) |
| `sub remove UID` / `sub disable UID` | Aboneyi sil ya da pasif yap |
| `sub list` | Bütün aboneler ve içeride olup olmadıkları |
| `capacity 30` | Kapasiteyi değiştir |
| `tariff 15 40 20 200` | Ücretsiz dakika, ilk saat, ek saat, günlük tavan |
| `tickets` | Açık biletler ve ne kadar süredir içeride oldukları |
| `reset day` | Raporu yazdır ve günlük sayaçları sıfırla |

## Zorlandığım kısımlar

- **Bariyer mantığı.** Üstüne iki güvenlik kuralı eklenmiş küçük bir durum makinesi (kapalı, açılıyor, açık,
  geçiyor, kapanıyor); diyagramıyla birlikte [docs/how-it-works.md](docs/how-it-works.md) dosyasında anlatılıyor.
  Zamanı ve sensörleri içeride `millis()` okumak yerine dışarıdan girdi olarak vermek, onu test edilebilir yaptı.
- **Fikrini değiştiren sürücü.** Bir abone kartını okutup sonra geri geri giderse sistem onu sonsuza kadar
  içeride sanırdı. Bariyer "araç gelmedi" diye bildiriyor ve işlem geri alınıyor.
- **Ayrılmış yerlerle boş yer saymak.** Ziyaretçiler abonelerden daha az boş yer görüyor. Formülü doğru kurmak
  birkaç örnek çözmemi gerektirdi; o örnekler artık test.

## Testler

Ücret hesabı, kapasite ve ayrılmış yerler, anti-passback, biletler, geri almalar ve bariyer durum makinesi için
bilgisayarda çalışan 31 test var. Bütün sketch ayrıca sahte Arduino, RFID, LCD ve tuş takımı kütüphaneleriyle
derlenip çalıştırılıyor:

```bash
cd test && ./run_tests.sh
```

Şimdiye kadar bu şekilde test edildi, kurulmuş bir donanımda henüz denenmedi.

## Sırada ne var?

Boş yer sayısını gösteren ESP32 üzerinde bir web sayfası, girişleri SD karta kaydetmek ve görevlinin `#` tuşu
yerine bozuk para ya da kartlı ödeme modülü.

---
*Bu bir öğrenme projesi. Claude adlı yapay zekâ asistanıyla birlikte yazdım ve her parçanın nasıl çalıştığını
öğrenmek için kullanıyorum.*
