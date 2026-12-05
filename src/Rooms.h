#ifndef ROOMS_H
#define ROOMS_H

#include "Room.h"

void sortFloorIndices(const Room *floorRooms, int count, int sortMode, time_t now, int *order);
void seedSampleRooms(int floors, const int *floorSlots, Room **rooms);

#endif