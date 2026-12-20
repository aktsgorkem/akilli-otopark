// Car park business rules and barrier tests. Run with: ./run_tests.sh
#include <cstdio>
#include "ParkingLot.h"
#include "Barrier.h"

int failures = 0;
#define CHECK(x, m) do { if(!(x)) { printf("FAIL: %s\n", m); failures++; } else printf("  ok: %s\n", m); } while(0)
const unsigned long MIN = 60000UL;

int main()
{
  printf("Tariff (15 min free, first hour 40, extra hour 20, daily 200)\n");
  Tariff t;
  CHECK(calculateFee(10, t) == 0, "10 min: free");
  CHECK(calculateFee(16, t) == 40, "16 min: first hour, 40 TL");
  CHECK(calculateFee(60, t) == 40, "60 min: 40 TL");
  CHECK(calculateFee(61, t) == 60, "61 min: second hour started, 60 TL");
  CHECK(calculateFee(5 * 60, t) == 120, "5 hours: 40 + 4x20 = 120 TL");
  CHECK(calculateFee(20 * 60, t) == 200, "20 hours: daily cap, 200 TL");
  CHECK(calculateFee(26 * 60, t) == 260, "26 hours: 200 + (40 + 20) = 260 TL");

  printf("Capacity and subscriber reserve (capacity 6, reserve 2)\n");
  ParkingLot o(6, 2);
  o.addSubscriber(0xA1); o.addSubscriber(0xA2); o.addSubscriber(0xA3);
  uint16_t no;
  for (int i = 0; i < 4; i++) o.takeTicket(0, no);
  CHECK(o.visitorsInside() == 4 && o.freeForVisitors() == 0, "4 visitors: the last 2 spaces are held for subscribers");
  CHECK(o.takeTicket(0, no) == ENTRY_FULL, "A 5th visitor is turned away");
  CHECK(o.enterWithCard(0xA1) == ENTRY_SUBSCRIBER_OK && o.enterWithCard(0xA2) == ENTRY_SUBSCRIBER_OK, "Two subscribers get in");
  CHECK(o.freeSpaces() == 0 && o.enterWithCard(0xA3) == ENTRY_FULL, "Completely full: a 3rd subscriber can't get in either");

  printf("Anti-passback and unknown cards\n");
  CHECK(o.enterWithCard(0xA1) == ENTRY_ALREADY_INSIDE, "A card that's inside can't be used to enter again");
  CHECK(o.enterWithCard(0xFF) == ENTRY_UNKNOWN_CARD, "An unknown card is rejected");
  CHECK(o.exitWithCard(0xA3) == EXIT_ALREADY_OUTSIDE, "A subscriber who's outside can't exit");
  CHECK(o.exitWithCard(0xA1) == EXIT_SUBSCRIBER_OK && o.freeSpaces() == 1, "A space frees up when a subscriber leaves");
  o.subscriber[o.findSubscriber(0xA3)].active = false;
  CHECK(o.enterWithCard(0xA3) == ENTRY_INACTIVE_SUBSCRIBER, "An inactive subscriber can't get in");

  printf("Visitor ticket and payment\n");
  ParkingLot p(10, 2);
  p.takeTicket(0, no);
  uint16_t fee; unsigned long mins;
  CHECK(p.ticketFee(no, 95 * MIN, fee, mins) && mins == 95 && fee == 60, "60 TL after 95 min");
  CHECK(p.payTicket(no, fee) && p.dailyRevenue == 60 && p.visitorsInside() == 0, "Payment recorded, space freed");
  CHECK(!p.ticketFee(no, 100 * MIN, fee, mins), "A paid ticket can't be used again");
  CHECK(!p.ticketFee(9999, 0, fee, mins), "A ticket that doesn't exist isn't found");

  printf("If no car passes, the transaction is undone\n");
  ParkingLot r(10, 2);
  r.addSubscriber(0xB1);
  r.enterWithCard(0xB1);
  r.cancelSubscriberEntry(0xB1);
  CHECK(r.subscribersInside() == 0 && r.dailyEntries == 0, "Subscriber entry cancelled");
  r.takeTicket(0, no);
  CHECK(r.cancelTicket(no) && r.visitorsInside() == 0, "Ticket cancelled");

  printf("Barrier state machine\n");
  BarrierLogic b;
  const unsigned long MV = 800, NC = 15000, DL = 1500;
  b.open(0);
  b.update(500, false, MV, NC, DL);
  CHECK(b.state == B_OPENING && b.shouldBeOpen(), "Opening");
  b.update(800, false, MV, NC, DL);
  CHECK(b.state == B_OPEN, "Open after 800 ms");
  b.update(2000, true, MV, NC, DL);
  CHECK(b.state == B_PASSING, "Car under the barrier");
  b.update(9000, true, MV, NC, DL);
  CHECK(b.state == B_PASSING, "Doesn't close even if the car waits underneath for a long time");
  b.update(9500, false, MV, NC, DL);          // The car left the sensor between 9000 and 9500
  b.update(10400, false, MV, NC, DL);
  CHECK(b.state == B_PASSING, "Doesn't close before 1.5 s after the car has left");
  b.update(10600, false, MV, NC, DL);
  CHECK(b.state == B_CLOSING && b.carPassed, "Car passed, closing");
  b.update(10900, true, MV, NC, DL);
  CHECK(b.state == B_OPENING, "Opens again if a car arrives while closing (safety)");

  BarrierLogic c;
  c.open(0); c.update(800, false, MV, NC, DL);
  c.update(15800, false, MV, NC, DL);
  CHECK(c.state == B_CLOSING && c.carNeverCame, "Closes and reports it if no car comes within 15 s");
  c.update(16600, false, MV, NC, DL);
  CHECK(c.state == B_CLOSED && !c.shouldBeOpen(), "Closed");

  printf(failures ? "\n%d TEST(S) FAILED\n" : "\nALL TESTS PASSED\n", failures);
  return failures != 0;
}
