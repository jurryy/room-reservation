#include "Rooms.h"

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

  // Floor 1, Slot 1 — Active stay (1 hr elapsed of 3 hrs)
  if (floors > 0 && floorSlots[0] > 0)
    rooms[0][0] = createSessionRoom(1, 1, 1, 150, 3, now - 3600, now + 7200, "Juan Dela Cruz", "09171234567");

  // Floor 1, Slot 3 — Active stay (30 mins elapsed of 6 hrs)
  if (floors > 0 && floorSlots[0] > 2)
    rooms[0][2] = createSessionRoom(1, 3, 1, 250, 6, now - 1800, now + 19800, "Maria Santos", "09189876543");

  // Floor 2, Slot 2 — Expiring soon (45 seconds left)
  if (floors > 1 && floorSlots[1] > 1)
    rooms[1][1] = createSessionRoom(1, 2, 2, 400, 2, now - 7155, now + 45, "Carlo Reyes", "09205551234");

  // Floor 3, Slot 1 — Overtime (expired 15 mins ago)
  if (floors > 2 && floorSlots[2] > 0)
    rooms[2][0] = createSessionRoom(1, 1, 3, 250, 4, now - 15300, now - 900, "Ana Mendoza", "09394445678");
}