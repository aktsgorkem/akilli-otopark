#pragma once
class Servo {
public:
  int aci = 90; int pin = -1;
  void attach(int p){ pin=p; }
  void attach(int p,int,int){ pin=p; }
  void detach(){ pin=-1; }
  void write(int a){ aci=a; }
  void writeMicroseconds(int){}
  int read(){ return aci; }
  bool attached(){ return pin>=0; }
};
