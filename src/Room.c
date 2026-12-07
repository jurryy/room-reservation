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
long getBilledStaySeconds(const Room *rm, time_t now, int *overdueHours) {
  int extra = 0;
  long totalSec = rm->stayTime > 0 ? rm->stayTime : 0;

  long overSec = (long)difftime(now, rm->checkOutTime);
  if (overSec > 0) {
    extra = (int)((overSec + 3599) / 3600);
    totalSec += (long)extra * 3600;
  }

  if (overdueHours)
    *overdueHours = extra;
  return totalSec;
}

int getBilledTotal(const Room *rm, time_t now) {
  long billedSec = getBilledStaySeconds(rm, now, NULL);
  return (int)((billedSec * rm->rate) / 3600);
}
// -------------------------------------------