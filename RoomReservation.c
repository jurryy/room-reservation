#include "src/Database.h"
#include "src/Room.h"
#include "src/Screen.h"
#include "src/Terminal.h"
#include "src/viewHandling.h"
#include <stdlib.h>
#include <time.h>

int main() {
  int prevTermSize[2] = {0};
  getTerminalSize(&prevTermSize[0], &prevTermSize[1]);

  // Initialize
  int floors = 0;
  int *floorSlots = NULL;
  Room **rooms = NULL;
  SaleRecord *sales = NULL;
  int saleCount = 0;
  if (!initDb(&floors, &floorSlots, &rooms, &sales, &saleCount)) {
    setup(&floors, &floorSlots, &rooms);
    updateDb(rooms, floorSlots, floors, sales, saleCount);
  }
  maximizeTerm(floorSlots, floors);

  ViewState state = {rooms, 1, floors, floorSlots, 0, 0, 0, DEFAULT};
  state.sales = sales;
  state.saleCount = saleCount;
  time_t lastTick = time(NULL);
  int render = 1;

  CLEAR_SCREEN();
  HIDE_CURSOR();
  while (state._running) {
    int ch = readKey();
    if (ch != 0) {
      int prevFloor = state.currentFloor;
      handleView(ch, &state);
      if (state.currentFloor != prevFloor)
        CLEAR_SCREEN();
      render = 1;
    }

    time_t now = time(NULL);
    if (now != lastTick) {
      lastTick = now;
      render = 1;
    }

    if (!render) {
      SLEEP_MS(30);
      continue;
    }

    render = 0;
    display(&state);
  }

  SHOW_CURSOR();
  CLEAR_SCREEN();

  for (int i = 0; i < floors; i++)
    free(rooms[i]);
  free(rooms);
  free(floorSlots);

  // Ibalik ang terminal size kay masuko si batman :(
  CLEAR_SCREEN();
  SHOW_CURSOR();
  fflush(stdout);
  printf("\033[8;%d;%dt", prevTermSize[0], prevTermSize[1]);
  restoreTerm();
  return 0;
}