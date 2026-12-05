#ifndef ROOM_H
#define ROOM_H

#include <time.h>

typedef struct {
  int occupied;
  int roomNumber;
  int floorNumber;
  int rate;
  int stayHours;
  time_t checkInTime;
  time_t checkOutTime;
  char guestName[50];
  char contactNumber[20];
} Room;

Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, int stayHours, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber);
#endif