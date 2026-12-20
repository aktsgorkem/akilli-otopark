#include "Arduino.h"
#include "EEPROM.h"
unsigned long _sahte_millis = 0;
int _sahte_pin[32] = {0};
HardwareSerial Serial;
EEPROMClass EEPROM;
