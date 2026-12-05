#include "Sort.h"

static double getSortKey(Room r, int sortMode, time_t now) {
  if (!r.occupied)
    return 1e18;
  double rem = difftime(r.checkOutTime, now);
  return sortMode == 1 ? rem : -rem; // ASC = smaller first, DESC = larger first
}

// 1. Selection Sort (Default for Time Left)
void selectionSort(const Room *floorRooms, int count, int sortMode, time_t now, int *order) {
  for (int i = 0; i < count - 1; i++) {
    int minIdx = i;
    for (int j = i + 1; j < count; j++)
      if (getSortKey(floorRooms[order[j]], sortMode, now) < getSortKey(floorRooms[order[minIdx]], sortMode, now))
        minIdx = j;

    if (minIdx != i) {
      int temp = order[i];
      order[i] = order[minIdx];
      order[minIdx] = temp;
    }
  }
}

// 2. Bubble Sort
void bubbleSort(const Room *floorRooms, int count, int sortMode, time_t now, int *order) {
  for (int i = 0; i < count - 1; i++) {
    int swapped = 0;
    for (int j = 0; j < count - i - 1; j++) {
      if (getSortKey(floorRooms[order[j]], sortMode, now) > getSortKey(floorRooms[order[j + 1]], sortMode, now)) {
        int temp = order[j];
        order[j] = order[j + 1];
        order[j + 1] = temp;
        swapped = 1;
      }
    }
    if (!swapped)
      break;
  }
}

// 3. Insertion Sort
void insertionSort(const Room *floorRooms, int count, int sortMode, time_t now, int *order) {
  for (int i = 1; i < count; i++) {
    int keyIdx = order[i];
    double keyVal = getSortKey(floorRooms[keyIdx], sortMode, now);
    int j = i - 1;

    while (j >= 0 && getSortKey(floorRooms[order[j]], sortMode, now) > keyVal) {
      order[j + 1] = order[j];
      j--;
    }
    order[j + 1] = keyIdx;
  }
}

void sortFloor(const Room *floorRooms, int count, int sortMode, time_t now, int *order) {
  for (int i = 0; i < count; i++)
    order[i] = i;

  if (sortMode == 0)
    return;

  selectionSort(floorRooms, count, sortMode, now, order);
}