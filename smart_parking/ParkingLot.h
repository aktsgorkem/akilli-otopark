// =============================================================================
//  ParkingLot.h – Business rules (no hardware, tested on a PC)
//    * Capacity and subscriber reserve
//    * Subscriber list (RFID UID), inside/outside status (anti-passback)
//    * Visitor tickets and time-based fees
//    * Daily report
// =============================================================================
#pragma once
#include <stdint.h>

struct Tariff {
  uint16_t freeMinutes = 15;     // First 15 min free
  uint16_t firstHour   = 40;     // TL
  uint16_t extraHour   = 20;     // Each started hour after that
  uint16_t dailyMax    = 200;    // At most this per 24 hours
};

// Fee for a duration (TL). A started hour counts as a full hour.
uint16_t calculateFee(unsigned long minutes, const Tariff& t);

struct Subscriber {
  uint32_t uid = 0;    // First 4 bytes of the card
  bool inside = false;
  bool active = false;
};

struct Ticket {
  uint16_t no = 0;
  unsigned long entryMs = 0;
  bool open = false;
};

enum EntryResult { ENTRY_SUBSCRIBER_OK, ENTRY_VISITOR_OK, ENTRY_FULL, ENTRY_UNKNOWN_CARD,
                   ENTRY_ALREADY_INSIDE, ENTRY_INACTIVE_SUBSCRIBER };
enum ExitResult { EXIT_SUBSCRIBER_OK, EXIT_AWAIT_PAYMENT, EXIT_UNKNOWN, EXIT_ALREADY_OUTSIDE };

class ParkingLot {
public:
  uint8_t capacity;
  uint8_t subscriberReserve;
  Tariff tariff;

  Subscriber subscriber[30];
  uint8_t subscriberCount = 0;
  Ticket ticket[40];
  uint16_t lastTicketNo = 0;

  // End-of-day report
  uint32_t dailyRevenue = 0;
  uint16_t dailyEntries = 0;
  uint16_t dailyExits = 0;

  ParkingLot(uint8_t cap = 20, uint8_t reserve = 5) : capacity(cap), subscriberReserve(reserve) {}

  uint8_t subscribersInside() const;
  uint8_t visitorsInside() const;
  uint8_t occupied() const { return subscribersInside() + visitorsInside(); }
  uint8_t freeSpaces() const { return occupied() >= capacity ? 0 : capacity - occupied(); }
  // Free spaces for visitors: the subscriber reserve (minus subscribers already inside) is held back
  uint8_t freeForVisitors() const;

  // Subscribers
  int  findSubscriber(uint32_t uid) const;
  bool addSubscriber(uint32_t uid);
  bool removeSubscriber(uint32_t uid);

  // Entry
  EntryResult enterWithCard(uint32_t uid);
  EntryResult takeTicket(unsigned long nowMs, uint16_t& ticketNo);

  // Exit
  ExitResult exitWithCard(uint32_t uid);
  // Calculates the fee for a ticket (false if there's no such ticket)
  bool ticketFee(uint16_t no, unsigned long nowMs, uint16_t& fee, unsigned long& minutes) const;
  // Payment received: close the ticket, add the revenue
  bool payTicket(uint16_t no, uint16_t fee);

  // Barrier opened but the car didn't pass: undo what was done
  void cancelSubscriberEntry(uint32_t uid);
  void cancelSubscriberExit(uint32_t uid);
  bool cancelTicket(uint16_t no);

  void resetDay() { dailyRevenue = 0; dailyEntries = 0; dailyExits = 0; }

private:
  int findTicket(uint16_t no) const;
};
