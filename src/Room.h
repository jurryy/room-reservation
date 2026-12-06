#ifndef ROOM_H
#define ROOM_H

#include <time.h>

typedef struct {
  int occupied;
  int roomNumber;
  int floorNumber;
  int rate;
  long staySeconds;
  time_t checkInTime;
  time_t checkOutTime;
  char guestName[50];
  char contactNumber[20];
} Room;

Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, long staySeconds, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber);
void updateRoom(Room *rm, const char *contactNumber, int rate, long staySeconds);
void checkOutRoom(Room *rm);

void sortFloorIndices(const Room *floorRooms, int count, int sortMode, time_t now, int *order);
void seedSampleRooms(int floors, const int *floorSlots, Room **rooms);
#endif