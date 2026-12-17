#include "Sort.h"

/*
Explaination nicer

floorRooms[] (NEVER moves):
  [0] Room 1: Empty
  [1] Room 2: 2h left   (rem =  7200)
  [2] Room 3: Overdue   (rem =  -600)
  [3] Room 4: 1h left   (rem =  3600)

Step 0 — Fill order[] with default positions (filtered by viewMode):
  order = [ 0, 1, 2, 3 ]

Pass 1 (i = 0) — Find what belongs in display slot 0:
  Starts at best = 0 (Room 1: Empty)
- j = 1 (Room 2: Occupied) -> beats Empty! best = 1
- j = 2 (Room 3: -600s)    -> -600 < 7200!  best = 2
- j = 3 (Room 4: 3600s)    -> 3600 > -600   (no change)
  Swap order[0] and order[2]:
  order = [ 2, 1, 0, 3 ]   <-- Room 3 is now 1st!

Pass 2 (i = 1) — Find what belongs in display slot 1:
  Starts at best = 1 (Room 2: 7200s)
- j = 2 (Room 1: Empty)    -> skip empty
- j = 3 (Room 4: 3600s)    -> 3600 < 7200!  best = 3
  Swap order[1] and order[3]:
  order = [ 2, 3, 0, 1 ]   <-- Room 4 is now 2nd!

Pass 3 (i = 2) — Find what belongs in display slot 2:
  Starts at best = 2 (Room 1: Empty)
- j = 3 (Room 2: Occupied) -> beats Empty! best = 3
  Swap order[2] and order[3]:
  order = [ 2, 3, 1, 0 ]   <-- Room 2 is 3rd, Empty Room 1 sinks to 4th!

*/

int sortFloor(const Room *floorRooms, int count, int sortMode, int viewMode, time_t now, int *order) {
  // Step 1: Start with default room order (0, 1, 2, ...), filtered by viewMode
  int _vis = 0;
  for (int i = 0; i < count; i++) {
    if (viewMode == 1 && floorRooms[i].occupied)
      continue;
    if (viewMode == 2 && !floorRooms[i].occupied)
      continue;
    order[_vis++] = i;
  }

  // Mode 0 = normal room number order, no sorting needed
  if (sortMode == 0 || viewMode == 1 || _vis <= 1)
    return _vis;

  // Step 2: Selection Sort - pick the best room for each display slot i
  for (int i = 0; i < _vis - 1; i++) {
    int best = i; // Assume slot i currently holds the winner

    // Step 3: Compare slot i's winner against all remaining slots j
    for (int j = i + 1; j < _vis; j++) {
      Room a = floorRooms[order[best]]; // Current winner
      Room b = floorRooms[order[j]];    // Challenger room

      // Rule 1: Empty rooms never move up
      if (!b.occupied)
        continue;

      // Rule 2: Any occupied room automatically beats an empty room
      if (!a.occupied) {
        best = j;
        continue;
      }

      // Rule 3: Both are occupied -> compare remaining seconds
      int remA = (int)difftime(a.checkOutTime, now);
      int remB = (int)difftime(b.checkOutTime, now);

      // Mode 1 = ASC (smallest/overdue first), Mode 2 = DESC (largest first)
      if ((sortMode == 1 && remB < remA) || (sortMode == 2 && remB > remA))
        best = j;
    }

    // Step 4: Swap the winning room index into display slot i
    if (best != i) {
      int tmp = order[i];
      order[i] = order[best];
      order[best] = tmp;
    }
  }

  return _vis;
}
