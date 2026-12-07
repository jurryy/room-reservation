#ifndef DATABASE_H
#define DATABASE_H

#include "Room.h"
#include <time.h>

#define DB_FILE "RoomReservation.dat"
#define DB_TEMP_FILE "RoomReservation.dat.tmp"
#define DB_MAGIC 0x524F4F4D // "ROOM"

typedef struct {
  time_t timestamp;
  double amount;
} SaleRecord;

int initDb(int *floors, int **floorSlots, Room ***rooms, SaleRecord **sales, int *saleCount);
int loadDb(int *floors, int **floorSlots, Room ***rooms, SaleRecord **sales, int *saleCount);
int updateDb(Room **rooms, const int *floorSlots, int floors, const SaleRecord *sales, int saleCount);
int deleteDb(void);

#endif