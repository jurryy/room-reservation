#include "src/Auth.h"
#include "src/Database.h"
#include "src/Room.h"
#include "src/Sales.h"
#include "src/Screen.h"
#include "src/Terminal.h"
#include "src/viewHandling.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void) {
  maximizeTerm();

  ViewState st = {0};
  st._running = 1;
  st.action = LOGIN;
  st.role = ROLE_NONE;

  time_t lastTick = time(NULL);
  int render = 1;

  CLEAR_SCREEN();
  SHOW_CURSOR();
  while (st._running) {
    int ch = readKey();
    if (ch != 0) {
      handleView(ch, &st);
      render = 1;
    }

    time_t _now = time(NULL);
    if (_now != lastTick) {
      lastTick = _now;
      if (st.action != LOGIN)
        render = 1;
    }

    if (!render) {
      SLEEP_MS(30);
      continue;
    }

    render = 0;
    display(&st);
  }

  if (st.rooms) {
    for (int f = 0; f < st.floors; f++)
      free(st.rooms[f]);
    free(st.rooms);
  }
  free(st.slots);
  free(st.sales);

  // Ibalik ang terminal size kay masuko si batman :(
  CLEAR_SCREEN();
  SHOW_CURSOR();
  fflush(stdout);
  restoreTerm();
  return 0;
}