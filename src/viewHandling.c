#include "viewHandling.h"
#include "Room.h"
#include "Terminal.h"

void handleView(int ch, ViewState *state) {
  if (!state)
    return;

  if (ch >= '1' && ch <= '9') {
    int t = ch - '1';
    if (t >= state->floors)
      return;
    state->currentFloor = t;
    state->currentSlot = 0;
  }

  switch (ch) {
  case 's':
  case 'S':
    state->sortMode = (state->sortMode + 1) % 3;
    break;

  case 'a':
  case 'A':
    if (state->rooms[state->currentFloor][state->currentSlot].guestName[0] != '\0')
      break;
    break;

  case 'q':
  case 'Q':
    state->_running = 0;
    break;

  case KEY_ARROW_RIGHT:
    if (state->currentFloor >= state->floors - 1)
      break;
    state->currentFloor++;
    if (state->currentSlot >= state->slots[state->currentFloor])
      state->currentSlot = state->slots[state->currentFloor] - 1;
    break;

  case KEY_ARROW_LEFT:
    if (state->currentFloor <= 0)
      break;
    state->currentFloor--;
    if (state->currentSlot >= state->slots[state->currentFloor])
      state->currentSlot = state->slots[state->currentFloor] - 1;
    break;

  case KEY_ARROW_UP:
    if (state->currentSlot <= 0)
      break;
    state->currentSlot--;
    break;

  case KEY_ARROW_DOWN:
    if (state->currentSlot >= state->slots[state->currentFloor] - 1)
      break;
    state->currentSlot++;
    break;
  }
}