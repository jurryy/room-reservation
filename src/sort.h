#ifndef SORT_H
#define SORT_H

#include "Room.h"
#include <time.h>

void sortFloor(const Room *floorRooms, int count, int sortMode, time_t now, int *order);

#endif