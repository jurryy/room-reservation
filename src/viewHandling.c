#include "viewHandling.h"
#include "Database.h"
#include "Format.h"
#include "Room.h"
#include "Sales.h"
#include "Screen.h"
#include "Sort.h"
#include "Terminal.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void resetForm(ViewState *state) {
  state->action = DEFAULT;
  state->formStep = 0;
  state->inputRate = 0;
  state->inputGuest[0] = '\0';
  state->inputContact[0] = '\0';
  state->inputStay[0] = '\0';
  state->statusMsg[0] = '\0';
  HIDE_CURSOR();
}

void handleView(int ch, ViewState *state) {
  if (!state || ch == 0)
    return;

  int rows = 24, cols = 80;
  getTerminalSize(&rows, &cols);
  int perRow = cols / 19;
  if (perRow < 1)
    perRow = 1;
  if (perRow > 20)
    perRow = 20;

  int order[20];
  sortFloor(state->rooms[state->currentFloor], state->slots[state->currentFloor], state->sortMode, time(NULL), order);
  int actIdx = order[state->currentSlot];
  Room *act = &state->rooms[state->currentFloor][actIdx];

  if (ch == KEY_ESC && state->action != DEFAULT) {
    resetForm(state);
    return;
  }

  // CREATE_ROOM steps: 0 = Guest, 1 = Contact, 2 = Rate, 3 = Stay Time
  if (state->action == CREATE_ROOM) {
    if (state->formStep == 0) {
      if (ch == 8 || ch == 127)
        popChar(state->inputGuest);
      else if (ch == KEY_ENTER || ch == '\n') {
        if (state->inputGuest[0] == '\0')
          strcpy(state->statusMsg, "Guest name cannot be empty.");
        else {
          state->statusMsg[0] = '\0';
          state->formStep = 1;
        }
      } else
        appendChar(state->inputGuest, sizeof(state->inputGuest), ch);
    } else if (state->formStep == 1) {
      if (ch == 8 || ch == 127)
        popChar(state->inputContact);
      else if (ch == KEY_ENTER || ch == '\n') {
        if (!isValidContact(state->inputContact))
          strcpy(state->statusMsg, "Invalid contact! Use 09XXXXXXXXX or +639XXXXXXXXX.");
        else {
          state->statusMsg[0] = '\0';
          state->formStep = 2;
        }
      } else if (isdigit((unsigned char)ch) || ch == '+')
        appendChar(state->inputContact, sizeof(state->inputContact), ch);
    } else if (state->formStep == 2) {
      if (ch >= '0' && ch <= '9') {
        int next = state->inputRate * 10 + (ch - '0');
        if (next <= 10000)
          state->inputRate = next;
      } else if (ch == 8 || ch == 127)
        state->inputRate /= 10;
      else if (ch == KEY_ENTER || ch == '\n')
        state->formStep = 3;
    } else if (state->formStep == 3) {
      if (ch == 8 || ch == 127)
        popChar(state->inputStay);
      else if (ch == KEY_ENTER || ch == '\n') {
        long sec = parseStayDuration(state->inputStay);
        if (sec < 0)
          strcpy(state->statusMsg, "Invalid duration! Use e.g. 3h 55m, 1d 2h, or 45m.");
        else {
          time_t now = time(NULL);
          *act = createSessionRoom(1, actIdx + 1, state->currentFloor + 1, state->inputRate, sec, now, now + sec, state->inputGuest, state->inputContact);
          updateDb(state->rooms, state->slots, state->floors, state->sales, state->saleCount);
          resetForm(state);
        }
      } else
        appendStayChar(state->inputStay, sizeof(state->inputStay), ch);
    }
    return;
  }

  // UPDATE_ROOM steps: 0 = Contact, 1 = Rate, 2 = Stay Time
  if (state->action == UPDATE_ROOM) {
    if (state->formStep == 0) {
      if (ch == 8 || ch == 127)
        popChar(state->inputContact);
      else if (ch == KEY_ENTER || ch == '\n') {
        if (!isValidContact(state->inputContact))
          strcpy(state->statusMsg, "Invalid contact! Use 09XXXXXXXXX or +639XXXXXXXXX.");
        else {
          state->statusMsg[0] = '\0';
          state->formStep = 1;
        }
      } else if (isdigit((unsigned char)ch) || ch == '+')
        appendChar(state->inputContact, sizeof(state->inputContact), ch);
    } else if (state->formStep == 1) {
      if (ch >= '0' && ch <= '9') {
        int next = state->inputRate * 10 + (ch - '0');
        if (next <= 10000)
          state->inputRate = next;
      } else if (ch == 8 || ch == 127)
        state->inputRate /= 10;
      else if (ch == KEY_ENTER || ch == '\n')
        state->formStep = 2;
    } else if (state->formStep == 2) {
      if (ch == 8 || ch == 127)
        popChar(state->inputStay);
      else if (ch == KEY_ENTER || ch == '\n') {
        long sec = parseStayDuration(state->inputStay);
        if (sec < 0)
          strcpy(state->statusMsg, "Invalid duration! Use e.g. 3h 55m, 1d 2h, or 45m.");
        else {
          updateRoom(act, state->inputContact, state->inputRate, sec);
          updateDb(state->rooms, state->slots, state->floors, state->sales, state->saleCount);
          resetForm(state);
        }
      } else
        appendStayChar(state->inputStay, sizeof(state->inputStay), ch);
    }
    return;
  }

  // DELETE_ROOM confirmation
  if (state->action == DELETE_ROOM) {
    if (ch == 'y' || ch == 'Y') {
      double total = (double)getBilledTotal(act, time(NULL));
      addSale(&state->sales, &state->saleCount, total);
      checkOutRoom(act);
      updateDb(state->rooms, state->slots, state->floors, state->sales, state->saleCount);
      resetForm(state);
    } else if (ch == 'n' || ch == 'N' || ch == KEY_ESC)
      resetForm(state);
    return;
  }

  // Close confirm
  if (state->action == EXIT) {
    if (ch == 'y' || ch == 'Y' || ch == KEY_ENTER) {
      state->_running = 0;
      CLEAR_SCREEN();
      SHOW_CURSOR();
      fflush(stdout);
    } else if (ch == 'n' || ch == 'N' || ch == KEY_ESC)
      state->action = DEFAULT;
    return;
  }

  // Reset Program
  if (state->action == RESET_SYSTEM) {
    if (ch == 'Y' || ch == 'y') {
      if (deleteDb()) {
        for (int i = 0; i < state->floors; i++)
          free(state->rooms[i]);
        free(state->rooms);
        free(state->slots);
        free(state->sales);

        state->rooms = NULL;
        state->slots = NULL;
        state->floors = 0;
        state->sales = NULL;
        state->saleCount = 0;

        SHOW_CURSOR();
        setup(&state->floors, &state->slots, &state->rooms);
        updateDb(state->rooms, state->slots, state->floors, state->sales, state->saleCount);
        maximizeTerm(state->slots, state->floors);
        HIDE_CURSOR();

        state->currentFloor = 0;
        state->currentSlot = 0;
        state->action = DEFAULT;
        CLEAR_SCREEN();
      }
    } else if (ch == 'n' || ch == 'N' || ch == KEY_ESC) {
      state->action = DEFAULT;
      CLEAR_SCREEN();
    }
    return;
  }

  if ((ch >= '1' && ch <= '9') || ch == '0') {
    int t = (ch == '0') ? 9 : (ch - '1');
    if (t < state->floors && t != state->currentFloor) {
      state->currentFloor = t;
      state->currentSlot = 0;
    }
    return;
  }

  switch (ch) {
  case 'p':
  case 'P':
    if (state->action == DEFAULT)
      state->action = RESET_SYSTEM;
    break;
  case 'c':
  case 'C':
    if (!act->occupied) {
      resetForm(state);
      state->action = CREATE_ROOM;
      SHOW_CURSOR();
    }
    break;
  case 'u':
  case 'U':
    if (act->occupied) {
      resetForm(state);
      state->action = UPDATE_ROOM;
      strncpy(state->inputContact, act->contactNumber, sizeof(state->inputContact) - 1);
      state->inputRate = act->rate;
      long rem = (long)difftime(act->checkOutTime, time(NULL));
      formatStayDuration(rem > 0 ? rem : 3600, state->inputStay, sizeof(state->inputStay));
      SHOW_CURSOR();
    }
    break;
  case 'd':
  case 'D':
    if (act->occupied) {
      resetForm(state);
      state->action = DELETE_ROOM;
    }
    break;
  case 's':
  case 'S':
    state->sortMode = (state->sortMode + 1) % 3;
    break;
  case 'q':
  case 'Q':
    state->action = EXIT;
    break;
  case KEY_ARROW_LEFT:
    if (state->currentSlot > 0)
      state->currentSlot--;
    else if (state->currentFloor > 0) {
      state->currentFloor--;
      state->currentSlot = state->slots[state->currentFloor] - 1;
    }
    break;
  case KEY_ARROW_RIGHT:
    if (state->currentSlot < state->slots[state->currentFloor] - 1)
      state->currentSlot++;
    else if (state->currentFloor < state->floors - 1) {
      state->currentFloor++;
      state->currentSlot = 0;
    }
    break;
  case KEY_ARROW_UP:
    if (state->currentSlot >= perRow)
      state->currentSlot -= perRow;
    else if (state->currentFloor > 0) {
      int col = state->currentSlot % perRow;
      state->currentFloor--;
      int prevTotal = state->slots[state->currentFloor];
      int lastRowStart = ((prevTotal - 1) / perRow) * perRow;
      int target = lastRowStart + col;
      state->currentSlot = target < prevTotal ? target : prevTotal - 1;
    }
    break;
  case KEY_ARROW_DOWN:
    if (state->currentSlot + perRow < state->slots[state->currentFloor])
      state->currentSlot += perRow;
    else if (state->currentFloor < state->floors - 1) {
      int col = state->currentSlot % perRow;
      state->currentFloor++;
      int nextTotal = state->slots[state->currentFloor];
      state->currentSlot = col < nextTotal ? col : nextTotal - 1;
    }
    break;
  }
}