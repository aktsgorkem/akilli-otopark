# Bağlantılar (Arduino Mega 2560)

| Eleman | Pin |
|---|---|
| Giriş: bariyer öncesi sensör / sonrası sensör | D2 / D3 |
| Giriş: bilet butonu (GND'ye) | D4 |
| Giriş servosu | D5 |
| Çıkış servosu | D6 |
| Çıkış: bariyer öncesi / sonrası sensör | D7 / D8 |
| Buzzer | D9 |
| Yeşil / kırmızı LED (220 Ω ile) | D10 / D11 |
| Tuş takımı satırlar R1–R4 | D22, D24, D26, D28 |
| Tuş takımı sütunlar C1–C3 | D30, D32, D34 |
| I2C LCD'ler SDA / SCL | D20 / D21 (iki LCD aynı hatta) |
| RC522 ortak: SCK / MISO / MOSI | D52 / D50 / D51 |
| RC522 ortak RST | D49 |
| RC522 giriş SDA (SS) | D53 |
| RC522 çıkış SDA (SS) | D48 |
| RC522 VCC | **3.3 V** (5 V'a bağlama!) |

## Notlar

- **Sensörler:** Kızılötesi engel sensörleri araç görünce LOW verir. Sensörü bariyer kolunun 30–50 cm
  önüne ve arkasına, araç tamponu yüksekliğine koy.
- **İki LCD:** I2C modülünün arkasındaki A0/A1/A2 lehim köprülerinden birini kısa devre ederek ikincinin adresini
  0x26 yap. Adresi bulmak için "I2C Scanner" örneğini çalıştır.
- **İki RC522:** SPI hattını paylaşır, sadece SDA (SS) pinleri ayrıdır.
- **Servolar:** Ayrı 5 V kaynaktan besle, GND'leri birleştir.
