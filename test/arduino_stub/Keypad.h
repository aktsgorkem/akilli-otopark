#pragma once
#include <stdint.h>
typedef char KeypadEvent;
#define makeKeymap(x) ((char*)x)
class Keypad {
public:
  Keypad(char*, uint8_t*, uint8_t*, uint8_t, uint8_t) {}
  char getKey() { return 0; }
};
