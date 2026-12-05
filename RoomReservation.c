#include "src/Room.h"
#include "src/Screen.h"
#include "src/Terminal.h"
#include "src/viewHandling.h"
#include <stdlib.h>
#include <time.h>

int main() {
  int floors = 0;
  int *floorSlots = NULL;
  Room **rooms = NULL;

  setup(&floors, &floorSlots, &rooms);

  ViewState state = {rooms, 1, floors, floorSlots, 0, 0, 0};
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
  return 0;
}