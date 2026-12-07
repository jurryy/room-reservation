#ifndef ROOM_H
#define ROOM_H

#include <time.h>

typedef struct {
  int occupied;
  int roomNumber;
  int floorNumber;
  int rate;
  long stayTime;
  time_t checkInTime;
  time_t checkOutTime;
  char guestName[50];
  char contactNumber[20];
} Room;

Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, long stayTime, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber);
void updateRoom(Room *rm, const char *contactNumber, int rate, long stayTime);
void checkOutRoom(Room *rm);

long getBilledStaySeconds(const Room *rm, time_t now, int *overdueHours);
int getBilledTotal(const Room *rm, time_t now);

#endif