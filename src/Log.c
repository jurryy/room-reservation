#include "Log.h"
#include "Database.h"
#include <stdlib.h>
#include <string.h>

static int appendLogRecord(const LogRecord *rec) {
  LogRecord *list = NULL;
  int count = 0;
  loadLogs(&list, &count);

  if (count >= MAX_LOGS) {
    int shift = count - MAX_LOGS + 1;
    memmove(list, list + shift, (size_t)(count - shift) * sizeof(LogRecord));
    count -= shift;
  }

  LogRecord *next = realloc(list, (size_t)(count + 1) * sizeof(LogRecord));
  if (!next) {
    free(list);
    return 0;
  }

  list = next;
  list[count] = *rec;
  count++;

  int res = saveLogs(list, count);
  free(list);
  return res;
}

int addLog(LogCategory category, const char *actor, const char *title) {
  if (!actor || !title || title[0] == '\0')
    return 0;

  LogRecord rec;
  memset(&rec, 0, sizeof(LogRecord));
  rec.timestamp = time(NULL);
  rec.category = category;
  strncpy(rec.actor, actor, sizeof(rec.actor) - 1);
  strncpy(rec.title, title, sizeof(rec.title) - 1);

  return appendLogRecord(&rec);
}

int addStayLog(const char *actor, const char *title, const char *guest, const char *contact, time_t checkIn, time_t checkOut, int rate, long staySec, int totalCost) {
  if (!actor || !title || title[0] == '\0')
    return 0;

  LogRecord rec;
  memset(&rec, 0, sizeof(LogRecord));
  rec.timestamp = time(NULL);
  rec.category = LOG_ROOM_OP;
  strncpy(rec.actor, actor, sizeof(rec.actor) - 1);
  strncpy(rec.title, title, sizeof(rec.title) - 1);
  rec.hasDetails = 1;
  if (guest)
    strncpy(rec.guest, guest, sizeof(rec.guest) - 1);
  if (contact)
    strncpy(rec.contact, contact, sizeof(rec.contact) - 1);
  rec.checkIn = checkIn;
  rec.checkOut = checkOut;
  rec.rate = rate;
  rec.staySec = staySec;
  rec.totalCost = totalCost;

  return appendLogRecord(&rec);
}

int getLogs(LogRecord **list, int *count) { return loadLogs(list, count); }