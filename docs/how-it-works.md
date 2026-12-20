# How It Works

## Occupancy and the subscriber reserve

```
occupied = subscribers inside + open tickets
free     = capacity − occupied
held     = max(0, subscriber_reserve − subscribers inside)
free for visitors = capacity − occupied − held
```
Example: capacity 20, reserve 5, 1 subscriber and 15 visitors inside →
held 4, free for visitors = 20 − 16 − 4 = **0**. No new visitors, but 4 more subscribers can still get in.

## Barrier state machine

```
           open()              800 ms
 CLOSED ─────────► OPENING ──────────► OPEN
   ▲                  ▲                  │ car underneath       no car for 15 s
   │                  │ car arrived      ▼                      (carNeverCame → transaction undone)
   │   800 ms         │              PASSING ──────────────────────────────┐
   └──────────── CLOSING ◄───────────────┘ car left 1.5 s ago               │
                      ▲                    (carPassed)                       │
                      └──────────────────────────────────────────────────────┘
```

**Safety rules:**
1. In PASSING, the timer keeps restarting while the car is on the sensor: the barrier won't come down even if
   the car sits there for minutes.
2. If the sensor sees a car during CLOSING, the barrier opens again straight away.

## Fee

```
minutes ≤ 15                 → 0
days = minutes / 1440
hours left = ⌈(minutes mod 1440) / 60⌉
same day = min(first_hour + (hours left − 1) × extra_hour, daily_max)
fee = days × daily_max + same day
```
Example: 95 min → 2 hours → 40 + 20 = **60 TL**. 26 hours → 200 + 60 = **260 TL**.

## Why are the business rules in a separate file?

`ParkingLot.cpp` and `Barrier.h` don't read pins or drive servos; they only make decisions. That means:
- They can be tested on a PC (31 tests).
- The same rules can be reused on other hardware (an ESP32, or translated to a PLC).
- When something goes wrong, it's easier to tell whether it's the hardware or the logic.
