#ifndef SORT_H
#define SORT_H

#include "Room.h"
#include <time.h>

// filters and sorts a floor's rooms into order[] without touching the original array; returns visible room count
// sortMode: 0 = Room #, 1 = Time Left ASC, 2 = Time Left DESC | viewMode: 0 = All, 1 = Available, 2 = Occupied
int sortFloor(const Room *floorRooms, int count, int sortMode, int viewMode, time_t now, int *order);

#endif
