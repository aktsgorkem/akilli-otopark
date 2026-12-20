# Smart Parking System

*[Türkçe](README.tr.md)*

A car park with an entry and an exit barrier, run by an Arduino Mega. Subscribers get in and out with an RFID
card; visitors press a button for a numbered ticket and pay by the hour when they leave. I picked this because
it mixes a lot of modules in one project (RFID, keypad, two LCDs, servos, sensors) and has real rules behind it,
not just "if the sensor sees something, open the gate".

## What it does

- **Two kinds of drivers.** Subscribers scan an RFID card. Visitors take a ticket at the entry and type its
  number on a keypad at the exit; the LCD shows the time and the fee, and the attendant confirms payment with `#`.
- **Keeps spaces for subscribers.** A number of spaces is held back so visitors can't fill the whole car park.
- **Anti-passback.** A card that's already inside can't be used to let a second car in.
- **Safe barriers.** The barrier never comes down while a car is under it, and it opens again if a car shows up
  while it's closing.
- **Undoes a cancelled entry.** If the barrier opens but no car passes within 15 seconds, the card or ticket
  transaction is rolled back so the count stays right.
- **Hourly tariff.** The first 15 minutes are free, then a first-hour price, a price per extra hour and a daily
  cap (prices are in TL and can be changed).
- **Admin over serial.** Add, remove or disable subscribers, change the capacity and tariff, list open tickets and
  print the daily report. Subscribers and settings are saved to EEPROM.

## Parts

Arduino Mega 2560, two RC522 RFID readers, a 4x3 keypad, two 16x2 I2C LCDs, two SG90 servos as barriers, four IR
obstacle sensors, a button, a buzzer and two LEDs. The Uno doesn't have enough pins for all of this.
The pin table is in [docs/wiring.md](docs/wiring.md).

## Running it

1. Install **MFRC522**, **LiquidCrystal I2C** and **Keypad** from the Library Manager.
2. Open `smart_parking/smart_parking.ino`, select **Arduino Mega 2560** and upload.
3. Open the Serial Monitor at 9600 baud. Type `sub add` and scan a card on the entry reader to register it.

Serial commands:

| Command | Meaning |
|---|---|
| `report` | Occupancy, today's entries, exits and revenue |
| `sub add` / `sub add UID` | Register a card (scan it, or type its UID in hex) |
| `sub remove UID` / `sub disable UID` | Remove or disable a subscriber |
| `sub list` | All subscribers and whether they're inside |
| `capacity 30` | Change the capacity |
| `tariff 15 40 20 200` | Free minutes, first hour, extra hour, daily cap |
| `tickets` | Open tickets and how long they've been inside |
| `reset day` | Print the report and reset the daily counters |

## The tricky parts

- **The barrier logic.** It's a small state machine (closed, opening, open, passing, closing) with two safety
  rules on top, explained with a diagram in [docs/how-it-works.md](docs/how-it-works.md). Keeping time and sensors
  as inputs, instead of reading `millis()` inside it, is what made it testable.
- **A car that changes its mind.** If a subscriber scans their card and then reverses away, the system would think
  they're inside forever. The barrier reports "no car came" and the transaction is undone.
- **Counting free spaces with a reserve.** Visitors see fewer free spaces than subscribers do. Getting the formula
  right took a few worked examples, which are now tests.

## Tests

The fee calculation, capacity and reserve, anti-passback, tickets, rollbacks and the barrier state machine have
31 tests that run on a PC. The whole sketch is also compiled and run against fake Arduino, RFID, LCD and keypad
libraries:

```bash
cd test && ./run_tests.sh
```

So far it has been tested this way, not on assembled hardware.

## What's next

A web page on an ESP32 showing free spaces, logging entries to an SD card, and a coin or card payment module
instead of the attendant's `#`.

---
*This is a study project. I wrote it together with Claude, an AI assistant, and I'm using it to learn how
each part works.*
