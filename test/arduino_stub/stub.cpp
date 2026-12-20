#include "Arduino.h"
#include "EEPROM.h"
unsigned long _fake_millis = 0;
int _fake_pin[32] = {0};
HardwareSerial Serial;
EEPROMClass EEPROM;
