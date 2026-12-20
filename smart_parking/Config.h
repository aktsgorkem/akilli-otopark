// =============================================================================
//  SMART PARKING – Config.h   (Arduino Mega 2560)
//  Why a Mega: RFID + keypad + LCDs + 4 sensors + 2 servos don't fit on an Uno's pins.
// =============================================================================
#pragma once
#include <Arduino.h>

// ---------------- Entry lane ----------------
const uint8_t PIN_ENTRY_BEFORE = 2;   // IR sensor before the barrier (a car is waiting), active LOW
const uint8_t PIN_ENTRY_AFTER  = 3;   // Sensor after the barrier (car under the barrier / passed)
const uint8_t PIN_ENTRY_SERVO  = 5;
const uint8_t PIN_TICKET_BUTTON = 4;  // Visitor "take a ticket" button (to GND)

// ---------------- Exit lane ----------------
const uint8_t PIN_EXIT_BEFORE = 7;
const uint8_t PIN_EXIT_AFTER  = 8;
const uint8_t PIN_EXIT_SERVO  = 6;

// ---------------- RFID RC522 (Mega SPI: SCK 52, MISO 50, MOSI 51) ----------------
const uint8_t PIN_RFID_ENTRY_SS = 53;   // Entry reader
const uint8_t PIN_RFID_EXIT_SS  = 48;   // Exit reader
const uint8_t PIN_RFID_RST      = 49;   // Shared reset for both readers

// ---------------- 4x3 keypad (ticket number at the exit) ----------------
const uint8_t KEY_ROW_PINS[4] = { 22, 24, 26, 28 };
const uint8_t KEY_COL_PINS[3] = { 30, 32, 34 };

// ---------------- Indicators ----------------
const uint8_t PIN_BUZZER    = 9;
const uint8_t PIN_LED_GREEN = 10;    // "Spaces available"
const uint8_t PIN_LED_RED   = 11;    // "Full"
const uint8_t LCD_ENTRY_ADDR = 0x27;  // Entry LCD (I2C: SDA 20, SCL 21)
const uint8_t LCD_EXIT_ADDR  = 0x26;  // Exit LCD (address set with the A0-A2 solder jumpers on the module)

// ---------------- Car park ----------------
const uint8_t DEFAULT_CAPACITY      = 20;
const uint8_t SUBSCRIBER_RESERVE    = 5;     // Spaces held for subscribers: visitors can't fill these
const uint8_t MAX_SUBSCRIBERS       = 30;
const uint8_t MAX_VISITORS          = 40;    // Open tickets at the same time

// ---------------- Barrier timing ----------------
const uint8_t SERVO_CLOSED = 0, SERVO_OPEN = 90;
const unsigned long BARRIER_MOVE_MS   = 800;    // Time for the servo to open / close
const unsigned long NO_CAR_TIMEOUT_MS = 15000;  // Barrier opened but no car within 15 s -> close
const unsigned long CLOSE_DELAY_MS    = 1500;   // Wait after the car leaves the sensor

const long SERIAL_BAUD = 9600;
