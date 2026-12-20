// Minimal stand-in for the Arduino API, used to compile and run sketches on a PC (g++).
// Use the Arduino IDE for the real board; this file is only for testing.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <string>
typedef uint8_t byte;
typedef bool boolean;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define A0 14
#define A1 15
#define A2 16
#define A3 17
#define A4 18
#define A5 19
#define A6 20
#define A7 21
#define DEC 10
#define HEX 16
#define PI 3.14159265358979323846
#define DEG_TO_RAD 0.017453292519943295
#define RAD_TO_DEG 57.29577951308232
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
#define F(s) (s)
extern unsigned long _fake_millis;
extern int _fake_pin[32];
inline unsigned long millis(){ return _fake_millis; }
inline unsigned long micros(){ return _fake_millis*1000UL; }
inline void delay(unsigned long ms){ _fake_millis += ms; }
inline void delayMicroseconds(unsigned int){}
inline void pinMode(int,int){}
inline void digitalWrite(int p,int v){ if(p>=0&&p<32)_fake_pin[p]=v; }
inline int  digitalRead(int p){ return (p>=0&&p<32)?_fake_pin[p]:0; }
inline void analogWrite(int p,int v){ if(p>=0&&p<32)_fake_pin[p]=v; }
inline int  analogRead(int p){ return (p>=0&&p<32)?_fake_pin[p]:0; }
inline unsigned long pulseIn(int,int,unsigned long=1000000UL){ return 0; }
inline void tone(int,unsigned int,unsigned long=0){}
inline void noTone(int){}
inline long map(long x,long a,long b,long c,long d){ return (x-a)*(d-c)/(b-a)+c; }
inline long random(long a,long b){ return a + rand()%(b-a); }
inline long random(long b){ return rand()%b; }
inline void randomSeed(unsigned long s){ srand(s); }

class String {
public:
  std::string s;
  String(): s() {}
  String(const char* c): s(c) {}
  String(const std::string& x): s(x) {}
  String(int v){ s = std::to_string(v); }
  String(long v){ s = std::to_string(v); }
  String(unsigned long v){ s = std::to_string(v); }
  String(unsigned int v){ s = std::to_string(v); }
  String(uint8_t v){ s = std::to_string(v); }
  String(uint16_t v){ s = std::to_string(v); }
  String(uint32_t v, int){ s = std::to_string(v); }
  String(float v, int d=2){ char b[32]; snprintf(b,32,"%.*f",d,v); s=b; }
  String(double v, int d=2){ char b[32]; snprintf(b,32,"%.*f",d,v); s=b; }
  unsigned int length() const { return s.size(); }
  char charAt(unsigned int i) const { return i<s.size()?s[i]:0; }
  char operator[](unsigned int i) const { return charAt(i); }
  void trim(){ size_t a=s.find_first_not_of(" \r\n\t"); size_t b=s.find_last_not_of(" \r\n\t"); s = (a==std::string::npos)?"":s.substr(a,b-a+1); }
  void toUpperCase(){ for(auto&c:s) c=toupper(c); }
  bool startsWith(const String& p) const { return s.rfind(p.s,0)==0; }
  String substring(unsigned int a) const { return a<s.size()?String(s.substr(a)):String(); }
  String substring(unsigned int a,unsigned int b) const { return a<s.size()?String(s.substr(a,b-a)):String(); }
  int indexOf(char c) const { size_t i=s.find(c); return i==std::string::npos?-1:(int)i; }
  int indexOf(char c, unsigned int from) const { size_t i=s.find(c,from); return i==std::string::npos?-1:(int)i; }
  long toInt() const { return atol(s.c_str()); }
  float toFloat() const { return atof(s.c_str()); }
  const char* c_str() const { return s.c_str(); }
  bool operator==(const char* o) const { return s==o; }
  bool operator==(const String& o) const { return s==o.s; }
  bool operator!=(const char* o) const { return s!=o; }
  String operator+(const String& o) const { return String(s+o.s); }
  String& operator+=(const String& o){ s+=o.s; return *this; }
  String& operator+=(char c){ s+=c; return *this; }
};
inline String operator+(const char* a, const String& b){ return String(std::string(a)+b.s); }

class HardwareSerial {
public:
  std::string input;   // can be filled by a test
  std::string output;
  void begin(long){}
  int available(){ return (int)input.size(); }
  int read(){ if(input.empty()) return -1; int c=(unsigned char)input[0]; input.erase(0,1); return c; }
  int peek(){ return input.empty()?-1:(unsigned char)input[0]; }
  String readStringUntil(char t){ size_t i=input.find(t); std::string r=input.substr(0,i); input.erase(0, i==std::string::npos?input.size():i+1); return String(r); }
  template<class T> void print(T v){ output += String(v).s; }
  void print(const char* v){ output += v; }
  void print(char v){ output += v; }
  void print(const String& v){ output += v.s; }
  void print(float v,int d){ output += String(v,d).s; }
  void print(double v,int d){ output += String(v,d).s; }
  void print(int v,int base){ char b[34]; snprintf(b,34, base==16?"%X":"%d", v); output+=b; }
  template<class T> void println(T v){ print(v); output += "\n"; }
  void println(float v,int d){ print(v,d); output += "\n"; }
  void println(double v,int d){ print(v,d); output += "\n"; }
  void println(){ output += "\n"; }
  void write(uint8_t c){ output += (char)c; }
  operator bool() const { return true; }
};
extern HardwareSerial Serial;
