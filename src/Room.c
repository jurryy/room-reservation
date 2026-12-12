#include "Room.h"
#include <string.h>

// CRUDS Area -_-
Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, long stayTime, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber) {
  Room r = {0};
  r.occupied = occupied;
  r.roomNumber = roomNumber;
  r.floorNumber = floorNumber;
  r.rate = rate;
  r.stayTime = stayTime;
  r.checkInTime = checkInTime;
  r.checkOutTime = checkOutTime;

  if (guestName)
    strncpy(r.guestName, guestName, sizeof(r.guestName) - 1);
  if (contactNumber)
    strncpy(r.contactNumber, contactNumber, sizeof(r.contactNumber) - 1);

  return r;
}

void updateRoom(Room *rm, const char *contactNumber, int rate, long stayTime) {
  if (!rm || !rm->occupied)
    return;
  if (contactNumber && contactNumber[0] != '\0') {
    memset(rm->contactNumber, 0, sizeof(rm->contactNumber));
    strncpy(rm->contactNumber, contactNumber, sizeof(rm->contactNumber) - 1);
  }
  if (rate >= 0)
    rm->rate = rate;
  if (stayTime > 0) {
    time_t now = time(NULL);
    rm->checkOutTime = now + stayTime;
    rm->stayTime = (long)difftime(rm->checkOutTime, rm->checkInTime);
  }
}

void checkOutRoom(Room *rm) {
  if (!rm)
    return;
  *rm = createSessionRoom(0, rm->roomNumber, rm->floorNumber, 0, 0, 0, 0, NULL, NULL);
}
// -------------------------

// Helpers or utils
// Booked stay + overdue (for live room preview & check-in/update logs)
long getBilledStaySeconds(const Room *r, time_t now, int *overHrs) {
  if (overHrs)
    *overHrs = 0;
  if (!r || !r->occupied)
    return 0;
  long reservedSec = (long)difftime(r->checkOutTime, r->checkInTime);
  if (reservedSec < 3600L)
    reservedSec = 3600L;
  if (now <= r->checkOutTime)
    return reservedSec;
  long overSec = (long)difftime(now, r->checkOutTime);
  int oh = (int)((overSec + 3599L) / 3600L);
  if (overHrs)
    *overHrs = oh;
  return reservedSec + (long)oh * 3600L;
}

int getBilledTotal(const Room *r, time_t now) {
  if (!r || !r->occupied || r->rate <= 0)
    return 0;
  int overHrs = 0;
  long billedSec = getBilledStaySeconds(r, now, &overHrs);
  long billedHrs = (billedSec + 3599L) / 3600L;
  if (billedHrs < 1)
    billedHrs = 1;
  return (int)(billedHrs * r->rate);
}

// Actual elapsed stay on early checkout, or booked + overdue if late
long getCheckoutStaySeconds(const Room *r, time_t now, int *overHrs) {
  if (overHrs)
    *overHrs = 0;
  if (!r || !r->occupied)
    return 0;
  if (now > r->checkOutTime)
    return getBilledStaySeconds(r, now, overHrs);
  long elapsedSec = (long)difftime(now, r->checkInTime);
  if (elapsedSec < 3600L)
    elapsedSec = 3600L;
  return elapsedSec;
}

int getCheckoutTotal(const Room *r, time_t now) {
  if (!r || !r->occupied || r->rate <= 0)
    return 0;
  int overHrs = 0;
  long sec = getCheckoutStaySeconds(r, now, &overHrs);
  long hrs = (sec + 3599L) / 3600L;
  if (hrs < 1)
    hrs = 1;
  return (int)(hrs * r->rate);
}
// -------------------------------------------