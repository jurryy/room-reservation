#include "Database.h"
#include <stdio.h>
#include <stdlib.h>

static void freeRooms(Room **rooms, int floors, int *slots, SaleRecord *sales) {
  if (rooms) {
    for (int f = 0; f < floors; f++)
      free(rooms[f]);
    free(rooms);
  }
  free(slots);
  free(sales);
}

// Opens DB_FILE, validates header, and optionally skips rooms/sales (section >= 1) and staff (section >= 2)
static FILE *openDbAtSection(int section) {
  FILE *fp = fopen(DB_FILE, "rb");
  if (!fp)
    return NULL;

  int magic = 0, floors = 0;
  if (fread(&magic, sizeof(int), 1, fp) != 1 || magic != DB_MAGIC || fread(&floors, sizeof(int), 1, fp) != 1 || floors < 0 || floors > 100) {
    fclose(fp);
    return NULL;
  }

  if (section == 0) {
    fseek(fp, sizeof(int), SEEK_SET);
    return fp;
  }

  for (int f = 0; f < floors; f++) {
    int cnt = 0;
    if (fread(&cnt, sizeof(int), 1, fp) != 1 || cnt < 0 || cnt > 500 || (cnt > 0 && fseek(fp, (long)cnt * (long)sizeof(Room), SEEK_CUR) != 0)) {
      fclose(fp);
      return NULL;
    }
  }

  int saleCount = 0;
  if (fread(&saleCount, sizeof(int), 1, fp) != 1 || saleCount < 0 || (saleCount > 0 && fseek(fp, (long)saleCount * (long)sizeof(SaleRecord), SEEK_CUR) != 0)) {
    fclose(fp);
    return NULL;
  }

  if (section >= 2) {
    int staffCount = 0;
    if (fread(&staffCount, sizeof(int), 1, fp) != 1 || staffCount < 0 || staffCount > 200 || (staffCount > 0 && fseek(fp, (long)staffCount * (long)sizeof(Staff), SEEK_CUR) != 0)) {
      fclose(fp);
      return NULL;
    }
  }

  return fp;
}

static int writeFullDb(Room **rooms, const int *slots, int floors, const SaleRecord *sales, int saleCount, const Staff *staff, int staffCount, const LogRecord *logs, int logCount) {
  FILE *fp = fopen(DB_FILE, "wb");
  if (!fp)
    return 0;

  int magic = DB_MAGIC;
  int res = fwrite(&magic, sizeof(int), 1, fp) == 1 && fwrite(&floors, sizeof(int), 1, fp) == 1;

  for (int f = 0; f < floors && res; f++) {
    int cnt = slots[f];
    res &= fwrite(&cnt, sizeof(int), 1, fp) == 1;
    if (cnt > 0)
      res &= fwrite(rooms[f], sizeof(Room), (size_t)cnt, fp) == (size_t)cnt;
  }

  res &= fwrite(&saleCount, sizeof(int), 1, fp) == 1;
  if (saleCount > 0 && sales)
    res &= fwrite(sales, sizeof(SaleRecord), (size_t)saleCount, fp) == (size_t)saleCount;

  res &= fwrite(&staffCount, sizeof(int), 1, fp) == 1;
  if (staffCount > 0 && staff)
    res &= fwrite(staff, sizeof(Staff), (size_t)staffCount, fp) == (size_t)staffCount;

  res &= fwrite(&logCount, sizeof(int), 1, fp) == 1;
  if (logCount > 0 && logs)
    res &= fwrite(logs, sizeof(LogRecord), (size_t)logCount, fp) == (size_t)logCount;

  if (fclose(fp) != 0)
    res = 0;
  return res;
}

int loadDb(int *floors, int **slots, Room ***rooms, SaleRecord **sales, int *saleCount) {
  if (!isAuthed() || !floors || !slots || !rooms || !sales || !saleCount)
    return 0;

  FILE *fp = openDbAtSection(0);
  if (!fp)
    return 0;

  int _floors = 0, _saleCount = 0;
  int *_slots = NULL;
  Room **_rooms = NULL;
  SaleRecord *_sales = NULL;

  if (fread(&_floors, sizeof(int), 1, fp) != 1) {
    fclose(fp);
    return 0;
  }

  if (_floors > 0) {
    _slots = malloc((size_t)_floors * sizeof(int));
    _rooms = calloc((size_t)_floors, sizeof(Room *));
    if (!_slots || !_rooms) {
      freeRooms(_rooms, 0, _slots, NULL);
      fclose(fp);
      return 0;
    }

    for (int f = 0; f < _floors; f++) {
      int cnt = 0;
      if (fread(&cnt, sizeof(int), 1, fp) != 1 || cnt < 0 || cnt > 500) {
        freeRooms(_rooms, f, _slots, NULL);
        fclose(fp);
        return 0;
      }
      _slots[f] = cnt;
      if (cnt > 0) {
        _rooms[f] = malloc((size_t)cnt * sizeof(Room));
        if (!_rooms[f] || fread(_rooms[f], sizeof(Room), (size_t)cnt, fp) != (size_t)cnt) {
          freeRooms(_rooms, f + 1, _slots, NULL);
          fclose(fp);
          return 0;
        }
      }
    }
  }

  if (fread(&_saleCount, sizeof(int), 1, fp) != 1 || _saleCount < 0 ||
      (_saleCount > 0 && (!(_sales = malloc((size_t)_saleCount * sizeof(SaleRecord))) || fread(_sales, sizeof(SaleRecord), (size_t)_saleCount, fp) != (size_t)_saleCount))) {
    freeRooms(_rooms, _floors, _slots, _sales);
    fclose(fp);
    return 0;
  }

  fclose(fp);
  freeRooms(*rooms, *floors, *slots, *sales);
  *floors = _floors;
  *slots = _slots;
  *rooms = _rooms;
  *sales = _sales;
  *saleCount = _saleCount;
  return _floors > 0 ? 1 : 0;
}

int loadStaff(Staff **list, int *count) {
  if (!list || !count)
    return 0;
  *list = NULL;
  *count = 0;

  FILE *fp = openDbAtSection(1);
  if (!fp)
    return 0;

  int cnt = 0;
  if (fread(&cnt, sizeof(int), 1, fp) != 1 || cnt <= 0 || cnt > 200) {
    fclose(fp);
    return cnt == 0 ? 1 : 0;
  }

  Staff *_list = malloc((size_t)cnt * sizeof(Staff));
  if (!_list || fread(_list, sizeof(Staff), (size_t)cnt, fp) != (size_t)cnt) {
    free(_list);
    fclose(fp);
    return 0;
  }

  fclose(fp);
  *list = _list;
  *count = cnt;
  return 1;
}

int loadLogs(LogRecord **list, int *count) {
  if (!list || !count)
    return 0;
  *list = NULL;
  *count = 0;

  FILE *fp = openDbAtSection(2);
  if (!fp)
    return 0;

  int cnt = 0;
  if (fread(&cnt, sizeof(int), 1, fp) != 1) {
    fclose(fp);
    return 1;
  }
  if (cnt <= 0 || cnt > MAX_LOGS) {
    fclose(fp);
    return cnt == 0 ? 1 : 0;
  }

  LogRecord *_list = malloc((size_t)cnt * sizeof(LogRecord));
  if (!_list || fread(_list, sizeof(LogRecord), (size_t)cnt, fp) != (size_t)cnt) {
    free(_list);
    fclose(fp);
    return 0;
  }

  fclose(fp);
  *list = _list;
  *count = cnt;
  return 1;
}

int updateDb(Room **rooms, const int *slots, int floors, const SaleRecord *sales, int saleCount) {
  if (!isAuthed() || floors < 0 || saleCount < 0)
    return 0;

  Staff *staff = NULL;
  LogRecord *logs = NULL;
  int staffCount = 0, logCount = 0;
  loadStaff(&staff, &staffCount);
  loadLogs(&logs, &logCount);

  int res = writeFullDb(rooms, slots, floors, sales, saleCount, staff, staffCount, logs, logCount);
  free(staff);
  free(logs);
  return res;
}

int deleteDb(void) {
  if (getRole() != ROLE_ADMIN)
    return 0;

  Staff *staff = NULL;
  int staffCount = 0;
  loadStaff(&staff, &staffCount);

  int res = writeFullDb(NULL, NULL, 0, NULL, 0, staff, staffCount, NULL, 0);
  free(staff);
  return res;
}

int saveStaff(const Staff *list, int count) {
  if (getRole() != ROLE_ADMIN)
    return 0;

  int floors = 0, saleCount = 0, logCount = 0, *slots = NULL;
  Room **rooms = NULL;
  SaleRecord *sales = NULL;
  LogRecord *logs = NULL;

  loadDb(&floors, &slots, &rooms, &sales, &saleCount);
  loadLogs(&logs, &logCount);

  int res = writeFullDb(rooms, slots, floors, sales, saleCount, list, count, logs, logCount);
  freeRooms(rooms, floors, slots, sales);
  free(logs);
  return res;
}

int saveLogs(const LogRecord *list, int count) {
  if (!isAuthed() || count < 0 || count > MAX_LOGS)
    return 0;

  int floors = 0, saleCount = 0, staffCount = 0, *slots = NULL;
  Room **rooms = NULL;
  SaleRecord *sales = NULL;
  Staff *staff = NULL;

  loadDb(&floors, &slots, &rooms, &sales, &saleCount);
  loadStaff(&staff, &staffCount);

  int res = writeFullDb(rooms, slots, floors, sales, saleCount, staff, staffCount, list, count);
  freeRooms(rooms, floors, slots, sales);
  free(staff);
  return res;
}