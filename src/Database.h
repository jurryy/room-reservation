#ifndef DATABASE_H
#define DATABASE_H

#include "Auth.h"
#include "Log.h"
#include "Room.h"
#include <time.h>

#define DB_FILE "RoomReservation.dat" // binary save file. ayaw ni i-delete kung di ka gusto mag reset -_-
#define DB_MAGIC 0x524F4F4D           // "ROOM" header signature para sure nga atoa ni nga file

// single completed room checkout transaction
typedef struct {
  time_t timestamp; // when the guest checked out
  double amount;    // total money collected in PHP :-O
} SaleRecord;

// --- Core Database Operations ---

// returns 1 if initialized, 0 if empty/corrupt
int loadDb(int *floors, int **slots, Room ***rooms, SaleRecord **sales, int *saleCount);

// keeping staff and logs intact (returns 1 on success)
int updateDb(Room **rooms, const int *slots, int floors, const SaleRecord *sales, int saleCount);

// wipes all floors, rooms, sales, and logs while keeping staff accounts (admin only, basin masuko si batman bisag wa mi na under niya :( )
int deleteDb(void);

// --- Staff Persistence ---

// loads saved custom staff accounts into *list (executor must free *list; returns 1 on success)
int loadStaff(Staff **list, int *count);

// overwrites saved staff accounts with list[0..count-1] (admin only; returns 1 on success)
int saveStaff(const Staff *list, int count);

// --- Audit Log Persistence ---

// loads saved action logs into *list (caller must free *list; returns 1 on success)
int loadLogs(LogRecord **list, int *count);

// overwrites saved action logs with list[0..count-1] up to MAX_LOGS (returns 1 on success)
int saveLogs(const LogRecord *list, int count);

#endif