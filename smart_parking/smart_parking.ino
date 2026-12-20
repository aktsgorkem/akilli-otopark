// =============================================================================
//  SMART PARKING – Arduino Mega 2560
//    Entry: a subscriber scans their RFID card, or a visitor presses "take a ticket"
//    Exit:  a subscriber scans their card; a visitor types the ticket number, the fee is shown,
//           and the attendant confirms payment with '#'
//    The LCDs show free spaces and messages. Settings are changed over serial.
//  Libraries (Library Manager): MFRC522, LiquidCrystal I2C, Keypad
// =============================================================================
#include <SPI.h>
#include <Wire.h>
#include <EEPROM.h>
#include <Servo.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include "Config.h"
#include "ParkingLot.h"
#include "Barrier.h"

// ---------------- Hardware ----------------
MFRC522 rfidEntry(PIN_RFID_ENTRY_SS, PIN_RFID_RST);
MFRC522 rfidExit(PIN_RFID_EXIT_SS, PIN_RFID_RST);
LiquidCrystal_I2C lcdEntry(LCD_ENTRY_ADDR, 16, 2);
LiquidCrystal_I2C lcdExit(LCD_EXIT_ADDR, 16, 2);
Servo servoEntry, servoExit;

char keys[4][3] = { {'1','2','3'}, {'4','5','6'}, {'7','8','9'}, {'*','0','#'} };
Keypad keypad = Keypad(makeKeymap(keys), (byte*)KEY_ROW_PINS, (byte*)KEY_COL_PINS, 4, 3);

// ---------------- Logic ----------------
ParkingLot lot(DEFAULT_CAPACITY, SUBSCRIBER_RESERVE);
BarrierLogic barrierEntry, barrierExit;

// Transaction waiting to be undone if the barrier opens but no car passes
struct Pending { uint8_t type; uint32_t uid; uint16_t ticket; };   // type: 0 none, 1 subscriber, 2 ticket
Pending pendingEntry = {0, 0, 0}, pendingExit = {0, 0, 0};

// Exit keypad state
char ticketInput[5];
uint8_t ticketLength = 0;
uint16_t paymentTicketNo = 0;
uint16_t paymentFee = 0;

bool addCardMode = false;
unsigned long entryMessageEnd = 0, exitMessageEnd = 0;
bool ticketButtonPrev = HIGH;
unsigned long ticketButtonTime = 0;

char line[40];
uint8_t lineLength = 0;

// =============================================================================
//  Helpers
// =============================================================================
void beep(int count, int ms = 80)
{
  for (int i = 0; i < count; i++) { tone(PIN_BUZZER, 2200, ms); delay(ms + 60); }
}

void lcdShow(LiquidCrystal_I2C& lcd, const char* s1, const char* s2)
{
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(s1);
  lcd.setCursor(0, 1); lcd.print(s2);
}

void entryMessage(const char* s1, const char* s2, unsigned long duration = 3000)
{
  lcdShow(lcdEntry, s1, s2);
  entryMessageEnd = millis() + duration;
}

void exitMessage(const char* s1, const char* s2, unsigned long duration = 3000)
{
  lcdShow(lcdExit, s1, s2);
  exitMessageEnd = millis() + duration;
}

void entryIdleScreen()
{
  char s1[17], s2[17];
  uint8_t vfree = lot.freeForVisitors();
  snprintf(s1, sizeof(s1), "FREE:  %3u/%3u", lot.freeSpaces(), lot.capacity);
  if (vfree == 0) snprintf(s2, sizeof(s2), "FULL: subs only");
  else snprintf(s2, sizeof(s2), "Card or ticket");
  lcdShow(lcdEntry, s1, s2);
  digitalWrite(PIN_LED_GREEN, vfree > 0);
  digitalWrite(PIN_LED_RED, vfree == 0);
}

void exitIdleScreen()
{
  char s2[17];
  if (ticketLength > 0) snprintf(s2, sizeof(s2), "Ticket: %s_", ticketInput);
  else snprintf(s2, sizeof(s2), "Ticket no + #");
  lcdShow(lcdExit, "Scan card or", s2);
}

// Packs the first 4 bytes of the RFID UID into one number
uint32_t readUid(MFRC522& r)
{
  uint32_t u = 0;
  for (uint8_t i = 0; i < 4 && i < r.uid.size; i++) u = (u << 8) | r.uid.uidByte[i];
  r.PICC_HaltA();
  return u;
}

void printUid(uint32_t u)
{
  char b[9];
  snprintf(b, sizeof(b), "%08lX", (unsigned long)u);
  Serial.print(b);
}

// =============================================================================
//  EEPROM: subscriber list and tariff
//  [0] signature 0xB7, [1] subscriber count, [2..] uids (4 bytes) + active (1 byte), then tariff, capacity
// =============================================================================
const int EE_TARIFF = 2 + 30 * 5;

void save()
{
  EEPROM.update(0, 0xB7);
  EEPROM.update(1, lot.subscriberCount);
  for (uint8_t i = 0; i < lot.subscriberCount; i++) {
    EEPROM.put(2 + i * 5, lot.subscriber[i].uid);
    EEPROM.update(2 + i * 5 + 4, lot.subscriber[i].active);
  }
  EEPROM.put(EE_TARIFF, lot.tariff);
  EEPROM.update(EE_TARIFF + sizeof(Tariff), lot.capacity);
}

void load()
{
  if (EEPROM.read(0) != 0xB7) return;
  uint8_t n = EEPROM.read(1);
  if (n > MAX_SUBSCRIBERS) return;
  lot.subscriberCount = n;
  for (uint8_t i = 0; i < n; i++) {
    EEPROM.get(2 + i * 5, lot.subscriber[i].uid);
    lot.subscriber[i].active = EEPROM.read(2 + i * 5 + 4);
    lot.subscriber[i].inside = false;          // After a power cut everyone is assumed to be outside
  }
  EEPROM.get(EE_TARIFF, lot.tariff);
  uint8_t k = EEPROM.read(EE_TARIFF + sizeof(Tariff));
  if (k > 0 && k < 250) lot.capacity = k;
}

// =============================================================================
//  Entry lane
// =============================================================================
void entryCardRead(uint32_t uid)
{
  if (addCardMode) {
    addCardMode = false;
    if (lot.addSubscriber(uid)) { save(); Serial.print(F("Subscriber added: ")); printUid(uid); Serial.println(); entryMessage("CARD ADDED", ""); beep(2); }
    else entryMessage("SUBSCRIBER LIST", "FULL");
    return;
  }
  if (barrierEntry.state != B_CLOSED) return;      // No new transaction until the previous car has passed
  switch (lot.enterWithCard(uid)) {
    case ENTRY_SUBSCRIBER_OK:
      pendingEntry = { 1, uid, 0 };
      barrierEntry.open(millis());
      entryMessage("WELCOME", "Subscriber");
      beep(1);
      break;
    case ENTRY_UNKNOWN_CARD:        entryMessage("UNKNOWN CARD", "Take a ticket"); beep(3, 60); break;
    case ENTRY_ALREADY_INSIDE:      entryMessage("CARD ALREADY", "INSIDE"); beep(3, 60); break;
    case ENTRY_INACTIVE_SUBSCRIBER: entryMessage("SUBSCRIPTION", "INACTIVE"); beep(3, 60); break;
    default:                        entryMessage("CAR PARK FULL", ""); beep(3, 60); break;
  }
}

void ticketButton()
{
  bool b = digitalRead(PIN_TICKET_BUTTON);
  if (b == LOW && ticketButtonPrev == HIGH && millis() - ticketButtonTime > 300) {
    ticketButtonTime = millis();
    // Only issue a ticket if a car is actually waiting (so nobody prints tickets for fun)
    if (digitalRead(PIN_ENTRY_BEFORE) == LOW && barrierEntry.state == B_CLOSED) {
      uint16_t no;
      if (lot.takeTicket(millis(), no) == ENTRY_VISITOR_OK) {
        char s2[17];
        snprintf(s2, sizeof(s2), "TICKET NO: %u", no);
        entryMessage("TAKE YOUR TICKET", s2, 5000);
        Serial.print(F("Ticket issued: ")); Serial.println(no);
        pendingEntry = { 2, 0, no };
        barrierEntry.open(millis());
        beep(1);
      } else {
        entryMessage("CAR PARK FULL", "Sorry");
        beep(3, 60);
      }
    }
  }
  ticketButtonPrev = b;
}

// =============================================================================
//  Exit lane
// =============================================================================
void exitCardRead(uint32_t uid)
{
  if (barrierExit.state != B_CLOSED) return;
  switch (lot.exitWithCard(uid)) {
    case EXIT_SUBSCRIBER_OK:
      pendingExit = { 1, uid, 0 };
      barrierExit.open(millis());
      exitMessage("HAVE A GOOD TRIP", "");
      beep(1);
      break;
    case EXIT_ALREADY_OUTSIDE: exitMessage("NO ENTRY", "RECORD"); beep(3, 60); break;
    default:                   exitMessage("UNKNOWN CARD", ""); beep(3, 60); break;
  }
}

void handleKey(char k)
{
  if (barrierExit.state != B_CLOSED) return;
  if (k == '*') {                                     // Cancel
    ticketLength = 0; ticketInput[0] = 0; paymentTicketNo = 0;
    exitIdleScreen();
    return;
  }
  if (k == '#') {
    if (paymentTicketNo != 0) {                       // Second '#': the attendant confirmed payment
      lot.payTicket(paymentTicketNo, paymentFee);
      Serial.print(F("Payment received: ticket ")); Serial.print(paymentTicketNo);
      Serial.print(F(", ")); Serial.print(paymentFee); Serial.println(F(" TL"));
      pendingExit = { 0, 0, 0 };                      // A paid ticket is never undone
      barrierExit.open(millis());
      exitMessage("PAID", "Have a good trip");
      paymentTicketNo = 0; ticketLength = 0; ticketInput[0] = 0;
      beep(1);
      return;
    }
    uint16_t no = (uint16_t)atoi(ticketInput);
    uint16_t fee; unsigned long min;
    ticketLength = 0; ticketInput[0] = 0;
    if (!lot.ticketFee(no, millis(), fee, min)) { exitMessage("TICKET", "NOT FOUND"); beep(3, 60); return; }
    char s1[17], s2[17];
    snprintf(s1, sizeof(s1), "Time: %lu min", min);
    if (fee == 0) {                                   // Within the free period
      lot.payTicket(no, 0);
      barrierExit.open(millis());
      exitMessage(s1, "FREE EXIT");
      beep(1);
      return;
    }
    snprintf(s2, sizeof(s2), "%u TL  OK: #", fee);
    paymentTicketNo = no; paymentFee = fee;
    lcdShow(lcdExit, s1, s2);
    exitMessageEnd = millis() + 60000UL;              // Wait up to 1 min for confirmation
    return;
  }
  if (k >= '0' && k <= '9' && ticketLength < 4 && paymentTicketNo == 0) {
    ticketInput[ticketLength++] = k;
    ticketInput[ticketLength] = 0;
    exitIdleScreen();
  }
}

// =============================================================================
//  Barriers
// =============================================================================
void updateBarriers()
{
  unsigned long now = millis();
  barrierEntry.update(now, digitalRead(PIN_ENTRY_AFTER) == LOW, BARRIER_MOVE_MS, NO_CAR_TIMEOUT_MS, CLOSE_DELAY_MS);
  barrierExit.update(now, digitalRead(PIN_EXIT_AFTER) == LOW, BARRIER_MOVE_MS, NO_CAR_TIMEOUT_MS, CLOSE_DELAY_MS);
  servoEntry.write(barrierEntry.shouldBeOpen() ? SERVO_OPEN : SERVO_CLOSED);
  servoExit.write(barrierExit.shouldBeOpen() ? SERVO_OPEN : SERVO_CLOSED);

  if (barrierEntry.carPassed) pendingEntry = { 0, 0, 0 };
  if (barrierEntry.carNeverCame) {                    // The car didn't come in: undo the transaction
    if (pendingEntry.type == 1) lot.cancelSubscriberEntry(pendingEntry.uid);
    if (pendingEntry.type == 2) lot.cancelTicket(pendingEntry.ticket);
    Serial.println(F("Entry: no car passed, transaction cancelled"));
    pendingEntry = { 0, 0, 0 };
  }
  if (barrierExit.carPassed) pendingExit = { 0, 0, 0 };
  if (barrierExit.carNeverCame) {
    if (pendingExit.type == 1) lot.cancelSubscriberExit(pendingExit.uid);
    Serial.println(F("Exit: no car passed"));
    pendingExit = { 0, 0, 0 };
  }
}

// =============================================================================
//  Serial admin commands
// =============================================================================
void report()
{
  Serial.print(F("Capacity ")); Serial.print(lot.capacity);
  Serial.print(F(" | Occupied ")); Serial.print(lot.occupied());
  Serial.print(F(" (subscribers ")); Serial.print(lot.subscribersInside());
  Serial.print(F(", visitors ")); Serial.print(lot.visitorsInside());
  Serial.print(F(") | Today in ")); Serial.print(lot.dailyEntries);
  Serial.print(F(", out ")); Serial.print(lot.dailyExits);
  Serial.print(F(", revenue ")); Serial.print(lot.dailyRevenue); Serial.println(F(" TL"));
}

void handleCommand(char* s)
{
  if (strcmp(s, "report") == 0) report();
  else if (strcmp(s, "sub add") == 0) {
    addCardMode = true;
    Serial.println(F("Scan the new card on the entry reader"));
    entryMessage("SCAN THE", "NEW CARD", 10000);
  } else if (strncmp(s, "sub add ", 8) == 0) {
    uint32_t uid = strtoul(s + 8, NULL, 16);
    if (lot.addSubscriber(uid)) { save(); Serial.println(F("Added")); }
  } else if (strncmp(s, "sub remove ", 11) == 0) {
    uint32_t uid = strtoul(s + 11, NULL, 16);
    Serial.println(lot.removeSubscriber(uid) ? F("Removed") : F("Not found"));
    save();
  } else if (strncmp(s, "sub disable ", 12) == 0) {
    int i = lot.findSubscriber(strtoul(s + 12, NULL, 16));
    if (i >= 0) { lot.subscriber[i].active = false; save(); Serial.println(F("Disabled")); }
  } else if (strcmp(s, "sub list") == 0) {
    for (uint8_t i = 0; i < lot.subscriberCount; i++) {
      printUid(lot.subscriber[i].uid);
      Serial.print(lot.subscriber[i].active ? F(" active") : F(" INACTIVE"));
      Serial.println(lot.subscriber[i].inside ? F(" inside") : F(" outside"));
    }
  } else if (strncmp(s, "capacity ", 9) == 0) {
    lot.capacity = (uint8_t)constrain(atoi(s + 9), 1, 249); save(); report();
  } else if (strncmp(s, "tariff ", 7) == 0) {
    int a, b, c, d;
    if (sscanf(s + 7, "%d %d %d %d", &a, &b, &c, &d) == 4) {
      lot.tariff.freeMinutes = a; lot.tariff.firstHour = b; lot.tariff.extraHour = c; lot.tariff.dailyMax = d;
      save(); Serial.println(F("Tariff updated"));
    } else Serial.println(F("Usage: tariff <free_min> <first_hour> <extra_hour> <daily_max>"));
  } else if (strcmp(s, "tickets") == 0) {
    for (uint8_t i = 0; i < 40; i++) if (lot.ticket[i].open) {
      Serial.print(lot.ticket[i].no); Serial.print(F(": "));
      Serial.print((millis() - lot.ticket[i].entryMs) / 60000UL); Serial.println(F(" min"));
    }
  } else if (strcmp(s, "reset day") == 0) {
    report(); lot.resetDay(); Serial.println(F("Daily counters reset"));
  } else {
    Serial.println(F("Commands: report | sub add [UID] | sub remove UID | sub disable UID | sub list"));
    Serial.println(F("          capacity N | tariff min first extra max | tickets | reset day"));
  }
}

void readSerial()
{
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineLength) { line[lineLength] = 0; handleCommand(line); lineLength = 0; }
    } else if (lineLength < sizeof(line) - 1) line[lineLength++] = c;
  }
}

// =============================================================================
void setup()
{
  Serial.begin(SERIAL_BAUD);
  uint8_t inputs[] = { PIN_ENTRY_BEFORE, PIN_ENTRY_AFTER, PIN_EXIT_BEFORE, PIN_EXIT_AFTER, PIN_TICKET_BUTTON };
  for (uint8_t p : inputs) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT); pinMode(PIN_LED_GREEN, OUTPUT); pinMode(PIN_LED_RED, OUTPUT);

  SPI.begin();
  rfidEntry.PCD_Init();
  rfidExit.PCD_Init();
  lcdEntry.init(); lcdEntry.backlight();
  lcdExit.init(); lcdExit.backlight();
  servoEntry.attach(PIN_ENTRY_SERVO); servoEntry.write(SERVO_CLOSED);
  servoExit.attach(PIN_EXIT_SERVO); servoExit.write(SERVO_CLOSED);

  load();
  Serial.print(F("Smart parking ready. Subscribers: ")); Serial.println(lot.subscriberCount);
  handleCommand((char*)"help");
  entryIdleScreen();
  exitIdleScreen();
}

void loop()
{
  readSerial();

  if (rfidEntry.PICC_IsNewCardPresent() && rfidEntry.PICC_ReadCardSerial()) entryCardRead(readUid(rfidEntry));
  if (rfidExit.PICC_IsNewCardPresent() && rfidExit.PICC_ReadCardSerial()) exitCardRead(readUid(rfidExit));
  ticketButton();
  char k = keypad.getKey();
  if (k) handleKey(k);

  updateBarriers();

  // When a message times out, go back to the idle screen
  if (entryMessageEnd && (long)(millis() - entryMessageEnd) >= 0) { entryMessageEnd = 0; entryIdleScreen(); }
  if (exitMessageEnd && (long)(millis() - exitMessageEnd) >= 0) {
    exitMessageEnd = 0; paymentTicketNo = 0; exitIdleScreen();
  }
}
