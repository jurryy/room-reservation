#include "Sample.h"
#include "Sales.h"
#include <stdlib.h>

void seedSamples(int *floors, int **floorSlots, Room ***rooms, SaleRecord **sales, int *saleCount) {
  if (!floors || !floorSlots || !rooms || !sales || !saleCount)
    return;

  if (*rooms) {
    for (int f = 0; f < *floors; f++)
      free((*rooms)[f]);
    free(*rooms);
  }
  free(*floorSlots);
  free(*sales);

  *floors = 7;
  *floorSlots = malloc((size_t)(*floors) * sizeof(int));
  *rooms = calloc((size_t)(*floors), sizeof(Room *));
  *sales = NULL;
  *saleCount = 0;

  int counts[7] = {8, 10, 7, 12, 9, 14, 11};
  for (int f = 0; f < *floors; f++) {
    (*floorSlots)[f] = counts[f];
    (*rooms)[f] = calloc((size_t)counts[f], sizeof(Room));
  }

  time_t now = time(NULL);

  // Sample occupied rooms across all 7 floors (mix of active, expiring soon, and overdue)
  (*rooms)[0][0] = createSessionRoom(1, 1, 1, 250, 4 * 3600, now - 2 * 3600, now + 2 * 3600, "Juan Dela Cruz", "09171234567");
  (*rooms)[0][2] = createSessionRoom(1, 3, 1, 150, 24 * 3600, now - 6 * 3600, now + 18 * 3600, "Maria Santos", "09182345678");
  (*rooms)[0][5] = createSessionRoom(1, 6, 1, 300, 3 * 3600, now - 3 * 3600 - 1500, now - 1500, "Carlo Mendoza", "+639193456789");

  (*rooms)[1][1] = createSessionRoom(1, 2, 2, 200, 6 * 3600, now - 5 * 3600 - 1200, now + 2400, "Ana Reyes", "09204567890");
  (*rooms)[1][4] = createSessionRoom(1, 5, 2, 350, 12 * 3600, now - 4 * 3600, now + 8 * 3600, "Mark Villanueva", "09215678901");
  (*rooms)[1][8] = createSessionRoom(1, 9, 2, 180, 2 * 3600, now - 2 * 3600 - 3900, now - 3900, "Sofia Bautista", "09226789012");

  (*rooms)[2][0] = createSessionRoom(1, 1, 3, 400, 48 * 3600, now - 12 * 3600, now + 36 * 3600, "Rafael Garcia", "+639237890123");
  (*rooms)[2][3] = createSessionRoom(1, 4, 3, 220, 5 * 3600, now - 1 * 3600, now + 4 * 3600, "Camille Torres", "09248901234");

  (*rooms)[3][2] = createSessionRoom(1, 3, 4, 280, 8 * 3600, now - 7 * 3600, now + 1 * 3600, "Miguel Ramos", "09259012345");
  (*rooms)[3][6] = createSessionRoom(1, 7, 4, 150, 3 * 3600, now - 3 * 3600 - 600, now - 600, "Bianca Flores", "09260123456");
  (*rooms)[3][10] = createSessionRoom(1, 11, 4, 500, 24 * 3600, now - 2 * 3600, now + 22 * 3600, "Daniel Aquino", "+639271234567");

  (*rooms)[4][1] = createSessionRoom(1, 2, 5, 250, 4 * 3600, now - 30 * 60, now + 3 * 3600 + 30 * 60, "Patricia Cruz", "09282345678");
  (*rooms)[4][7] = createSessionRoom(1, 8, 5, 320, 10 * 3600, now - 9 * 3600 - 2700, now + 900, "Joshua Navarro", "09293456789");

  (*rooms)[5][0] = createSessionRoom(1, 1, 6, 450, 36 * 3600, now - 10 * 3600, now + 26 * 3600, "Andrea Castillo", "09304567890");
  (*rooms)[5][5] = createSessionRoom(1, 6, 6, 200, 2 * 3600, now - 2 * 3600 - 5400, now - 5400, "Kevin Morales", "+639315678901");
  (*rooms)[5][12] = createSessionRoom(1, 13, 6, 300, 6 * 3600, now - 2 * 3600, now + 4 * 3600, "Nicole Lim", "09326789012");

  (*rooms)[6][3] = createSessionRoom(1, 4, 7, 600, 72 * 3600, now - 24 * 3600, now + 48 * 3600, "Gabriel Tan", "09337890123");
  (*rooms)[6][9] = createSessionRoom(1, 10, 7, 250, 3 * 3600, now - 2 * 3600 - 1800, now + 1800, "Trisha Ong", "09348901234");

  // Sample sales across Today, This Week, This Month, and Earlier Months
  double amounts[] = {1000, 1500, 750, 2400, 3600, 1800, 4500, 5200, 3200, 6800};
  long offsets[] = {
      1800,       // Today (30 mins ago)
      7200,       // Today (2 hours ago)
      14400,      // Today (4 hours ago)
      86400 * 1,  // 1 day ago (This week)
      86400 * 2,  // 2 days ago (This week)
      86400 * 5,  // 5 days ago (This month)
      86400 * 7,  // 7 days ago (This month)
      86400 * 15, // 15 days ago
      86400 * 35, // Last month (Total only)
      86400 * 60  // 2 months ago (Total only)
  };

  for (int i = 0; i < 10; i++) {
    addSale(sales, saleCount, amounts[i]);
    if (*saleCount > 0)
      (*sales)[*saleCount - 1].timestamp = now - offsets[i];
  }

  updateDb(*rooms, *floorSlots, *floors, *sales, *saleCount);
}