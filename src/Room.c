#include "Room.h"
#include <string.h>

Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, long staySeconds, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber) {
  Room r = {0};
  r.occupied = occupied;
  r.roomNumber = roomNumber;
  r.floorNumber = floorNumber;
  r.rate = rate;
  r.staySeconds = staySeconds;
  r.checkInTime = checkInTime;
  r.checkOutTime = checkOutTime;

  if (guestName)
    strncpy(r.guestName, guestName, sizeof(r.guestName) - 1);
  if (contactNumber)
    strncpy(r.contactNumber, contactNumber, sizeof(r.contactNumber) - 1);

  return r;
}

void updateRoom(Room *rm, const char *contactNumber, int rate, long staySeconds) {
  if (!rm || !rm->occupied)
    return;
  if (contactNumber && contactNumber[0] != '\0') {
    memset(rm->contactNumber, 0, sizeof(rm->contactNumber));
    strncpy(rm->contactNumber, contactNumber, sizeof(rm->contactNumber) - 1);
  }
  if (rate >= 0)
    rm->rate = rate;
  if (staySeconds > 0) {
    time_t now = time(NULL);
    rm->checkOutTime = now + staySeconds;
    rm->staySeconds = (long)difftime(rm->checkOutTime, rm->checkInTime);
  }
}

void checkOutRoom(Room *rm) {
  if (!rm)
    return;
  *rm = createSessionRoom(0, rm->roomNumber, rm->floorNumber, 0, 0, 0, 0, NULL, NULL);
}

void sortFloorIndices(const Room *floorRooms, int count, int sortMode, time_t now, int *order) {
  for (int i = 0; i < count; i++)
    order[i] = i;

  if (sortMode == 0)
    return;

  for (int i = 0; i < count - 1; i++) {
    int best = i;
    for (int j = i + 1; j < count; j++) {
      Room a = floorRooms[order[best]];
      Room b = floorRooms[order[j]];

      if (!a.occupied && b.occupied) {
        best = j;
        continue;
      }
      if (!a.occupied || !b.occupied)
        continue;

      double remA = difftime(a.checkOutTime, now);
      double remB = difftime(b.checkOutTime, now);

      if ((sortMode == 1 && remB < remA) || (sortMode == 2 && remB > remA))
        best = j;
    }
    if (best != i) {
      int tmp = order[i];
      order[i] = order[best];
      order[best] = tmp;
    }
  }
}

void seedSampleRooms(int floors, const int *floorSlots, Room **rooms) {
  time_t now = time(NULL);

  if (floors > 0 && floorSlots[0] > 0)
    rooms[0][0] = createSessionRoom(1, 1, 1, 150, 48 * 3600, now - 3600, now + 169200, "Juan Dela Cruz", "09171234567");

  if (floors > 0 && floorSlots[0] > 2)
    rooms[0][2] = createSessionRoom(1, 3, 1, 250, 6 * 3600, now - 1800, now + 19800, "Maria Santos", "09189876543");

  if (floors > 1 && floorSlots[1] > 1)
    rooms[1][1] = createSessionRoom(1, 2, 2, 400, 2 * 3600, now - 7155, now + 45, "Carlo Reyes", "09205551234");

  if (floors > 2 && floorSlots[2] > 0)
    rooms[2][0] = createSessionRoom(1, 1, 3, 250, 4 * 3600, now - 15300, now - 900, "Ana Mendoza", "09394445678");
}