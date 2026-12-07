#include "Database.h"
#include <stdio.h>
#include <stdlib.h>

int initDb(int *floors, int **floorSlots, Room ***rooms, SaleRecord **sales, int *saleCount) { return loadDb(floors, floorSlots, rooms, sales, saleCount); }

int loadDb(int *floors, int **floorSlots, Room ***rooms, SaleRecord **sales, int *saleCount) {
  if (!floors || !floorSlots || !rooms || !sales || !saleCount)
    return 0;

  FILE *fp = fopen(DB_FILE, "rb");
  if (!fp)
    return 0;

  int magic = 0, floorCount = 0;
  if (fread(&magic, sizeof(int), 1, fp) != 1 || magic != DB_MAGIC) {
    fclose(fp);
    return 0;
  }
  if (fread(&floorCount, sizeof(int), 1, fp) != 1 || floorCount <= 0 || floorCount > 100) {
    fclose(fp);
    return 0;
  }

  int *loadedSlots = malloc((size_t)floorCount * sizeof(int));
  Room **loadedRooms = calloc((size_t)floorCount, sizeof(Room *));
  if (!loadedSlots || !loadedRooms) {
    free(loadedSlots);
    free(loadedRooms);
    fclose(fp);
    return 0;
  }

  for (int f = 0; f < floorCount; f++) {
    int count = 0;
    if (fread(&count, sizeof(int), 1, fp) != 1 || count < 0 || count > 500) {
      for (int i = 0; i < f; i++)
        free(loadedRooms[i]);
      free(loadedRooms);
      free(loadedSlots);
      fclose(fp);
      return 0;
    }

    loadedSlots[f] = count;
    if (count > 0) {
      loadedRooms[f] = malloc((size_t)count * sizeof(Room));
      if (!loadedRooms[f] || fread(loadedRooms[f], sizeof(Room), (size_t)count, fp) != (size_t)count) {
        for (int i = 0; i <= f; i++)
          free(loadedRooms[i]);
        free(loadedRooms);
        free(loadedSlots);
        fclose(fp);
        return 0;
      }
    }
  }

  int loadedSaleCount = 0;
  SaleRecord *loadedSales = NULL;
  if (fread(&loadedSaleCount, sizeof(int), 1, fp) != 1 || loadedSaleCount < 0) {
    for (int i = 0; i < floorCount; i++)
      free(loadedRooms[i]);
    free(loadedRooms);
    free(loadedSlots);
    fclose(fp);
    return 0;
  }

  if (loadedSaleCount > 0) {
    loadedSales = malloc((size_t)loadedSaleCount * sizeof(SaleRecord));
    if (!loadedSales || fread(loadedSales, sizeof(SaleRecord), (size_t)loadedSaleCount, fp) != (size_t)loadedSaleCount) {
      free(loadedSales);
      for (int i = 0; i < floorCount; i++)
        free(loadedRooms[i]);
      free(loadedRooms);
      free(loadedSlots);
      fclose(fp);
      return 0;
    }
  }

  fclose(fp);

  if (*rooms) {
    for (int f = 0; f < *floors; f++)
      free((*rooms)[f]);
    free(*rooms);
  }
  free(*floorSlots);
  free(*sales);

  *floors = floorCount;
  *floorSlots = loadedSlots;
  *rooms = loadedRooms;
  *sales = loadedSales;
  *saleCount = loadedSaleCount;
  return 1;
}

int updateDb(Room **rooms, const int *floorSlots, int floors, const SaleRecord *sales, int saleCount) {
  if (!rooms || !floorSlots || floors <= 0 || saleCount < 0)
    return 0;

  FILE *fp = fopen(DB_TEMP_FILE, "wb");
  if (!fp)
    return 0;

  int magic = DB_MAGIC;
  int ok = 1;

  ok &= fwrite(&magic, sizeof(int), 1, fp) == 1;
  ok &= fwrite(&floors, sizeof(int), 1, fp) == 1;

  for (int f = 0; f < floors && ok; f++) {
    int count = floorSlots[f];
    ok &= fwrite(&count, sizeof(int), 1, fp) == 1;
    if (count > 0)
      ok &= fwrite(rooms[f], sizeof(Room), (size_t)count, fp) == (size_t)count;
  }

  ok &= fwrite(&saleCount, sizeof(int), 1, fp) == 1;
  if (saleCount > 0 && sales)
    ok &= fwrite(sales, sizeof(SaleRecord), (size_t)saleCount, fp) == (size_t)saleCount;

  if (fclose(fp) != 0)
    ok = 0;

  if (!ok) {
    remove(DB_TEMP_FILE);
    return 0;
  }

  remove(DB_FILE);
  return rename(DB_TEMP_FILE, DB_FILE) == 0;
}

int deleteDb(void) {
  remove(DB_TEMP_FILE);
  return remove(DB_FILE) == 0;
}