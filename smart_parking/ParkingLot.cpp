#include "ParkingLot.h"

uint16_t calculateFee(unsigned long minutes, const Tariff& t)
{
  if (minutes <= t.freeMinutes) return 0;
  unsigned long days = minutes / 1440;
  unsigned long rest = minutes % 1440;
  uint32_t fee = days * t.dailyMax;
  if (rest > 0) {
    unsigned long hours = (rest + 59) / 60;               // A started hour counts as a full hour
    uint32_t sameDay = t.firstHour + (hours > 1 ? (hours - 1) * t.extraHour : 0);
    if (sameDay > t.dailyMax) sameDay = t.dailyMax;
    fee += sameDay;
  }
  return fee > 65535UL ? 65535 : (uint16_t)fee;
}

uint8_t ParkingLot::subscribersInside() const
{
  uint8_t n = 0;
  for (uint8_t i = 0; i < subscriberCount; i++) if (subscriber[i].inside) n++;
  return n;
}

uint8_t ParkingLot::visitorsInside() const
{
  uint8_t n = 0;
  for (uint8_t i = 0; i < 40; i++) if (ticket[i].open) n++;
  return n;
}

uint8_t ParkingLot::freeForVisitors() const
{
  // Subscriber spaces to hold back = reserve − subscribers inside (at least 0)
  uint8_t in = subscribersInside();
  uint8_t held = in >= subscriberReserve ? 0 : subscriberReserve - in;
  int left = (int)capacity - occupied() - held;
  return left > 0 ? (uint8_t)left : 0;
}

int ParkingLot::findSubscriber(uint32_t uid) const
{
  for (uint8_t i = 0; i < subscriberCount; i++) if (subscriber[i].uid == uid) return i;
  return -1;
}

bool ParkingLot::addSubscriber(uint32_t uid)
{
  int i = findSubscriber(uid);
  if (i >= 0) { subscriber[i].active = true; return true; }
  if (subscriberCount >= 30) return false;
  Subscriber s; s.uid = uid; s.inside = false; s.active = true;
  subscriber[subscriberCount++] = s;
  return true;
}

bool ParkingLot::removeSubscriber(uint32_t uid)
{
  int i = findSubscriber(uid);
  if (i < 0) return false;
  for (uint8_t j = i; j + 1 < subscriberCount; j++) subscriber[j] = subscriber[j + 1];
  subscriberCount--;
  return true;
}

EntryResult ParkingLot::enterWithCard(uint32_t uid)
{
  int i = findSubscriber(uid);
  if (i < 0) return ENTRY_UNKNOWN_CARD;
  if (!subscriber[i].active) return ENTRY_INACTIVE_SUBSCRIBER;
  if (subscriber[i].inside) return ENTRY_ALREADY_INSIDE;   // Anti-passback: the card can't be handed back out and reused
  if (occupied() >= capacity) return ENTRY_FULL;
  subscriber[i].inside = true;
  dailyEntries++;
  return ENTRY_SUBSCRIBER_OK;
}

EntryResult ParkingLot::takeTicket(unsigned long nowMs, uint16_t& ticketNo)
{
  if (freeForVisitors() == 0) return ENTRY_FULL;
  for (uint8_t i = 0; i < 40; i++) {
    if (!ticket[i].open) {
      lastTicketNo = (lastTicketNo % 9999) + 1;           // Wraps around 1..9999
      ticket[i].no = lastTicketNo; ticket[i].entryMs = nowMs; ticket[i].open = true;
      ticketNo = lastTicketNo;
      dailyEntries++;
      return ENTRY_VISITOR_OK;
    }
  }
  return ENTRY_FULL;
}

ExitResult ParkingLot::exitWithCard(uint32_t uid)
{
  int i = findSubscriber(uid);
  if (i < 0) return EXIT_UNKNOWN;
  if (!subscriber[i].inside) return EXIT_ALREADY_OUTSIDE;
  subscriber[i].inside = false;
  dailyExits++;
  return EXIT_SUBSCRIBER_OK;
}

int ParkingLot::findTicket(uint16_t no) const
{
  for (uint8_t i = 0; i < 40; i++) if (ticket[i].open && ticket[i].no == no) return i;
  return -1;
}

bool ParkingLot::ticketFee(uint16_t no, unsigned long nowMs, uint16_t& fee, unsigned long& minutes) const
{
  int i = findTicket(no);
  if (i < 0) return false;
  minutes = (nowMs - ticket[i].entryMs) / 60000UL;
  fee = calculateFee(minutes, tariff);
  return true;
}

bool ParkingLot::payTicket(uint16_t no, uint16_t fee)
{
  int i = findTicket(no);
  if (i < 0) return false;
  ticket[i].open = false;
  dailyRevenue += fee;
  dailyExits++;
  return true;
}

void ParkingLot::cancelSubscriberEntry(uint32_t uid)
{
  int i = findSubscriber(uid);
  if (i >= 0 && subscriber[i].inside) { subscriber[i].inside = false; if (dailyEntries) dailyEntries--; }
}

void ParkingLot::cancelSubscriberExit(uint32_t uid)
{
  int i = findSubscriber(uid);
  if (i >= 0 && !subscriber[i].inside) { subscriber[i].inside = true; if (dailyExits) dailyExits--; }
}

bool ParkingLot::cancelTicket(uint16_t no)
{
  int i = findTicket(no);
  if (i < 0) return false;
  ticket[i].open = false;
  if (dailyEntries) dailyEntries--;
  return true;
}
