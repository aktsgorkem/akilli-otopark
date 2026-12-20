// =============================================================================
//  Barrier.h – Barrier state machine (with the safety rules)
//    CLOSED → OPENING → OPEN → (car passed) → CLOSING → CLOSED
//  Rule: the barrier never closes while a car is under it (on the AFTER sensor).
//  If a car arrives while it's closing, it opens again.
//  Time and sensors are passed in from outside, so it can be tested on a PC.
// =============================================================================
#pragma once
#include <stdint.h>

enum BarrierState { B_CLOSED, B_OPENING, B_OPEN, B_PASSING, B_CLOSING };

class BarrierLogic {
public:
  BarrierState state = B_CLOSED;
  bool carPassed = false;          // True for one loop when a car has fully passed
  bool carNeverCame = false;       // Barrier opened but closed on timeout with no car (true for one loop)

  void open(unsigned long now) {
    if (state == B_CLOSED || state == B_CLOSING) { state = B_OPENING; _t = now; }
  }

  // Called every loop. underneath: does the after-barrier sensor see a car?
  void update(unsigned long now, bool underneath, unsigned long moveMs,
              unsigned long noCarMs, unsigned long delayMs)
  {
    carPassed = false;
    carNeverCame = false;
    switch (state) {
      case B_CLOSED: break;
      case B_OPENING:
        if (now - _t >= moveMs) { state = B_OPEN; _t = now; }
        break;
      case B_OPEN:
        if (underneath) { state = B_PASSING; _t = now; }
        else if (now - _t >= noCarMs) { carNeverCame = true; state = B_CLOSING; _t = now; }   // The driver changed their mind
        break;
      case B_PASSING:
        if (underneath) _t = now;                                  // Still underneath: restart the timer
        else if (now - _t >= delayMs) { carPassed = true; state = B_CLOSING; _t = now; }
        break;
      case B_CLOSING:
        if (underneath) { state = B_OPENING; _t = now; }           // Safety: open again
        else if (now - _t >= moveMs) state = B_CLOSED;
        break;
    }
  }

  // Should the servo be open?
  bool shouldBeOpen() const { return state == B_OPENING || state == B_OPEN || state == B_PASSING; }

private:
  unsigned long _t = 0;
};
