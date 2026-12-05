#include "Room.h"
#include <string.h>

Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, int stayHours, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber) {
  Room r = {0};
  r.occupied = occupied;
  r.roomNumber = roomNumber;
  r.floorNumber = floorNumber;
  r.rate = rate;
  r.stayHours = stayHours;
  r.checkInTime = checkInTime;
  r.checkOutTime = checkOutTime;

  if (guestName)
    strncpy(r.guestName, guestName, sizeof(r.guestName) - 1);
  if (contactNumber)
    strncpy(r.contactNumber, contactNumber, sizeof(r.contactNumber) - 1);

  return r;
}