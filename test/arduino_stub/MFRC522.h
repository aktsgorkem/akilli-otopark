#pragma once
#include <stdint.h>
class MFRC522 {
public:
  struct Uid { uint8_t size = 4; uint8_t uidByte[10] = {0}; } uid;
  MFRC522(uint8_t, uint8_t) {}
  void PCD_Init() {}
  bool PICC_IsNewCardPresent() { return false; }
  bool PICC_ReadCardSerial() { return false; }
  void PICC_HaltA() {}
};
