#ifndef LOG_H
#define LOG_H

#include <time.h>

#define MAX_LOGS 200 // Max Logs

typedef enum {
  LOG_ROOM_OP = 0,  // Check In, Update Stay, Check Out (visible to Staff & Admin)
  LOG_FACILITY = 1, // Change Rate, Add/Remove Room & Floor (visible to Staff & Admin)
  LOG_ADMIN = 2     // Add/Delete Staff, System Reset (Admin eyes only -_-)
} LogCategory;

typedef struct {
  time_t timestamp;
  LogCategory category; // visibility tag
  char actor[48];       // kinsa nag buhat "<Full Name:@username>"
  char title[64];       // short summary like "Check Out F2 R5"
  int hasDetails;       // 1 if stay metadata below is filled, 0 for simple logs
  char guest[50];
  char contact[20];
  time_t checkIn;
  time_t checkOut;
  int rate;
  long staySec;
  int totalCost;
} LogRecord;

// --- Audit Logging Functions ---

// adds a simple single-line log entry (drops oldest if already at MAX_LOGS; returns 1 on success)
int addLog(LogCategory category, const char *actor, const char *title);

// adds a detailed LOG_ROOM_OP entry with full guest & billing info (returns 1 on success)
int addStayLog(const char *actor, const char *title, const char *guest, const char *contact, time_t checkIn, time_t checkOut, int rate, long staySec, int totalCost);

// loads all saved log records into *list (caller must free *list; returns 1 on success)
int getLogs(LogRecord **list, int *count);

#endif