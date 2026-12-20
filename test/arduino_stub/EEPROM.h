#pragma once
#include <stdint.h>
struct EEPROMClass {
  uint8_t mem[1024] = {0xFF};
  EEPROMClass(){ for(int i=0;i<1024;i++) mem[i]=0xFF; }
  uint8_t read(int a){ return mem[a]; }
  void write(int a, uint8_t v){ mem[a]=v; }
  void update(int a, uint8_t v){ mem[a]=v; }
  template<class T> T& get(int a, T& t){ uint8_t* p=(uint8_t*)&t; for(unsigned i=0;i<sizeof(T);i++) p[i]=mem[a+i]; return t; }
  template<class T> const T& put(int a, const T& t){ const uint8_t* p=(const uint8_t*)&t; for(unsigned i=0;i<sizeof(T);i++) mem[a+i]=p[i]; return t; }
  int length(){ return 1024; }
};
extern EEPROMClass EEPROM;
