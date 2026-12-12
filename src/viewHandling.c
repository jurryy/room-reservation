#include "viewHandling.h"
#include "Auth.h"
#include "Database.h"
#include "Format.h"
#include "Log.h"
#include "Room.h"
#include "Sales.h"
#include "Sort.h"
#include "Terminal.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void resetForm(ViewState *st) {
  st->action = (st->role == ROLE_ADMIN) ? ADMIN_MENU : DEFAULT;
  st->formStep = st->inputRate = 0;
  st->inputGuest[0] = st->inputContact[0] = st->inputStay[0] = st->inputUser[0] = st->inputPass[0] = st->statusMsg[0] = '\0';
  HIDE_CURSOR();
}

void handleView(int ch, ViewState *st) {
  if (!st || ch == 0)
    return;

  // LOGIN steps: 0 = Username, 1 = Password
  if (st->action == LOGIN) {
    if (ch == KEY_ESC) {
      if (st->formStep == 1) {
        st->formStep = 0;
        st->inputPass[0] = st->statusMsg[0] = '\0';
      } else {
        st->_running = 0;
        CLEAR_SCREEN();
        SHOW_CURSOR();
        fflush(stdout);
      }
      return;
    }

    if (st->formStep == 0) {
      if (ch == 8 || ch == 127)
        popChar(st->inputUser);
      else if (ch == KEY_ENTER || ch == '\n') {
        st->inputUser[0] ? (st->statusMsg[0] = '\0', st->formStep = 1) : (void)strcpy(st->statusMsg, "Username cannot be empty.");
      } else if (ch >= 33 && ch <= 126)
        appendChar(st->inputUser, sizeof(st->inputUser), ch);
    } else if (st->formStep == 1) {
      if (ch == 8 || ch == 127)
        popChar(st->inputPass);
      else if (ch == KEY_ENTER || ch == '\n') {
        UserRole role = authUser(st->inputUser, st->inputPass, st->staffName);
        if (role != ROLE_NONE) {
          setRole(role);
          st->role = role;
          snprintf(st->loggedUser, sizeof(st->loggedUser), "%s", st->inputUser);
          st->inputPass[0] = '\0';

          int hasDb = loadDb(&st->floors, &st->slots, &st->rooms, &st->sales, &st->saleCount);
          if (!hasDb || !st->rooms || !st->slots || st->floors <= 0) {
            if (role == ROLE_ADMIN) {
              st->floors = st->saleCount = 0;
              st->slots = NULL;
              st->rooms = NULL;
              st->sales = NULL;
            } else {
              setRole(ROLE_NONE);
              st->role = ROLE_NONE;
              st->staffName[0] = st->loggedUser[0] = st->inputUser[0] = '\0';
              st->formStep = 0;
              strcpy(st->statusMsg, "System not initialized. Ask an Admin to set up rooms first.");
              return;
            }
          }

          st->currentFloor = st->currentSlot = st->viewMode = st->staffSel = st->logScroll = 0;
          st->adminTab = (role == ROLE_ADMIN && st->floors == 0) ? 1 : 0;
          resetForm(st);
          CLEAR_SCREEN();
        } else {
          st->formStep = 0;
          st->inputUser[0] = st->inputPass[0] = '\0';
          strcpy(st->statusMsg, "Invalid username or password.");
        }
      } else if (ch >= 32 && ch <= 126)
        appendChar(st->inputPass, sizeof(st->inputPass), ch);
    }
    return;
  }

  if (st->action == EXIT) {
    if (ch == 'y' || ch == 'Y' || ch == KEY_ENTER) {
      st->_running = 0;
      CLEAR_SCREEN();
      SHOW_CURSOR();
      fflush(stdout);
    } else if (ch == 'n' || ch == 'N' || ch == KEY_ESC) {
      resetForm(st);
      CLEAR_SCREEN();
    }
    return;
  }

  int rows = 24, cols = 80;
  getTerminalSize(&rows, &cols);
  int perRow = cols / 19;
  perRow = perRow < 1 ? 1 : (perRow > 20 ? 20 : perRow);

  char actor[48], logTitle[64];
  snprintf(actor, sizeof(actor), "%s:@%s", st->staffName, st->loggedUser);

  // ADMIN MODE =============================================================================
  if (st->role == ROLE_ADMIN) {
    if (ch == KEY_ESC && st->action != ADMIN_MENU) {
      resetForm(st);
      return;
    }

    if ((st->action == ADMIN_RATE && st->floors > 0) || (st->action == ADMIN_ADD_ROOM && st->floors > 0) || st->action == ADMIN_ADD_FLOOR) {
      int maxVal = (st->action == ADMIN_ADD_FLOOR && st->formStep == 0) ? 20 : 10000;
      if (ch >= '0' && ch <= '9') {
        int next = st->inputRate * 10 + (ch - '0');
        st->inputRate = next <= maxVal ? next : st->inputRate;
        return;
      }
      if (ch == 8 || ch == 127) {
        st->inputRate /= 10;
        return;
      }
      if (ch != KEY_ENTER && ch != '\n')
        return;

      if (st->action == ADMIN_RATE) {
        st->rooms[st->currentFloor][st->currentSlot].rate = st->inputRate;
        updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
        snprintf(logTitle, sizeof(logTitle), "Change Rate F%d R%d to %d/hr", st->currentFloor + 1, st->currentSlot + 1, st->inputRate);
        addLog(LOG_FACILITY, actor, logTitle);
        resetForm(st);
      } else if (st->action == ADMIN_ADD_ROOM) {
        int cnt = st->slots[st->currentFloor];
        Room *r = cnt < 20 ? realloc(st->rooms[st->currentFloor], (size_t)(cnt + 1) * sizeof(Room)) : NULL;
        if (r) {
          st->rooms[st->currentFloor] = r;
          memset(&r[cnt], 0, sizeof(Room));
          r[cnt].roomNumber = cnt + 1;
          r[cnt].floorNumber = st->currentFloor + 1;
          r[cnt].rate = st->inputRate;
          st->slots[st->currentFloor] = cnt + 1;
          st->currentSlot = cnt;
          updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
          snprintf(logTitle, sizeof(logTitle), "Add Room F%d R%d (%d/hr)", st->currentFloor + 1, cnt + 1, st->inputRate);
          addLog(LOG_FACILITY, actor, logTitle);
        }
        resetForm(st);
      } else if (st->formStep == 0) {
        (st->inputRate < 1 || st->inputRate > 20) ? (void)strcpy(st->statusMsg, "Rooms must be 1-20.") : (st->statusMsg[0] = '\0', st->formStep = st->inputRate, st->inputRate = 0);
      } else {
        int cnt = st->formStep, fIdx = st->floors;
        Room **rooms = realloc(st->rooms, (size_t)(fIdx + 1) * sizeof(Room *));
        int *slots = realloc(st->slots, (size_t)(fIdx + 1) * sizeof(int));
        Room *newR = calloc((size_t)cnt, sizeof(Room));
        if (rooms && slots && newR) {
          st->rooms = rooms;
          st->slots = slots;
          for (int i = 0; i < cnt; i++) {
            newR[i].roomNumber = i + 1;
            newR[i].floorNumber = fIdx + 1;
            newR[i].rate = st->inputRate;
          }
          st->rooms[fIdx] = newR;
          st->slots[fIdx] = cnt;
          st->floors = fIdx + 1;
          st->currentFloor = fIdx;
          st->currentSlot = 0;
          updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
          snprintf(logTitle, sizeof(logTitle), "Add Floor %d (%d rooms @ %d/hr)", fIdx + 1, cnt, st->inputRate);
          addLog(LOG_FACILITY, actor, logTitle);
        } else
          free(newR);
        resetForm(st);
      }
      return;
    }

    if (st->action == ADMIN_DEL_ROOM && st->floors > 0) {
      int cnt = st->slots[st->currentFloor];
      if (ch == 'y' || ch == 'Y') {
        if (st->formStep == 0 && st->rooms[st->currentFloor][st->currentSlot].occupied) {
          st->formStep = 1;
          return;
        }
        if (cnt > 1) {
          int delNum = st->currentSlot + 1;
          for (int i = st->currentSlot; i < cnt - 1; i++) {
            st->rooms[st->currentFloor][i] = st->rooms[st->currentFloor][i + 1];
            st->rooms[st->currentFloor][i].roomNumber = i + 1;
          }
          Room *r = realloc(st->rooms[st->currentFloor], (size_t)(cnt - 1) * sizeof(Room));
          st->rooms[st->currentFloor] = r ? r : st->rooms[st->currentFloor];
          st->slots[st->currentFloor] = cnt - 1;
          st->currentSlot = st->currentSlot >= cnt - 1 ? cnt - 2 : st->currentSlot;
          updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
          snprintf(logTitle, sizeof(logTitle), "Remove Room F%d R%d", st->currentFloor + 1, delNum);
          addLog(LOG_FACILITY, actor, logTitle);
        }
        resetForm(st);
      } else if (ch == 'n' || ch == 'N')
        resetForm(st);
      return;
    }

    if (st->action == ADMIN_DEL_FLOOR && st->floors > 0) {
      if (ch == 'y' || ch == 'Y') {
        int f = st->currentFloor, freeFloor = 1;
        for (int i = 0; i < st->slots[f]; i++)
          freeFloor = st->rooms[f][i].occupied ? 0 : freeFloor;

        if (st->floors > 1 && freeFloor) {
          free(st->rooms[f]);
          for (int i = f; i < st->floors - 1; i++) {
            st->rooms[i] = st->rooms[i + 1];
            st->slots[i] = st->slots[i + 1];
            for (int r = 0; r < st->slots[i]; r++)
              st->rooms[i][r].floorNumber = i + 1;
          }
          st->floors--;
          st->currentFloor = st->currentFloor >= st->floors ? st->floors - 1 : st->currentFloor;
          st->currentSlot = 0;
          updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
          snprintf(logTitle, sizeof(logTitle), "Remove Floor %d", f + 1);
          addLog(LOG_FACILITY, actor, logTitle);
        }
        resetForm(st);
      } else if (ch == 'n' || ch == 'N')
        resetForm(st);
      return;
    }

    if (st->action == ADMIN_ADD_STAFF) {
      if (st->formStep == 0) {
        if (ch == 8 || ch == 127)
          popChar(st->inputGuest);
        else if (ch == KEY_ENTER || ch == '\n') {
          !st->inputGuest[0] ? (void)strcpy(st->statusMsg, "Name cannot be empty.") : (strlen(st->inputGuest) >= 30 ? (void)strcpy(st->statusMsg, "Max 29 characters.") : (st->statusMsg[0] = '\0', st->formStep = 1));
        } else if (ch >= 32 && ch <= 126 && strlen(st->inputGuest) < 29)
          appendChar(st->inputGuest, 30, ch);
      } else if (st->formStep == 1) {
        if (ch == 8 || ch == 127)
          popChar(st->inputUser);
        else if (ch == KEY_ENTER || ch == '\n') {
          !st->inputUser[0] ? (void)strcpy(st->statusMsg, "Username cannot be empty.") : (st->statusMsg[0] = '\0', st->formStep = 2);
        } else if (ch >= 33 && ch <= 126)
          appendChar(st->inputUser, sizeof(st->inputUser), ch);
      } else if (st->formStep == 2) {
        if (ch == 8 || ch == 127)
          popChar(st->inputPass);
        else if (ch == KEY_ENTER || ch == '\n') {
          if (!st->inputPass[0])
            strcpy(st->statusMsg, "Password cannot be empty.");
          else if (addStaff(st->inputGuest, st->inputUser, st->inputPass)) {
            snprintf(logTitle, sizeof(logTitle), "Added Staff %s (@%s)", st->inputGuest, st->inputUser);
            addLog(LOG_ADMIN, actor, logTitle);
            resetForm(st);
            CLEAR_SCREEN();
          } else
            strcpy(st->statusMsg, "Username exists or reserved.");
        } else if (ch >= 32 && ch <= 126)
          appendChar(st->inputPass, sizeof(st->inputPass), ch);
      }
      return;
    }

    if (st->action == ADMIN_DEL_STAFF) {
      if (ch == 'y' || ch == 'Y') {
        Staff *list = NULL;
        int cnt = 0;
        char delName[30] = "", delUser[15] = "";
        loadStaff(&list, &cnt);
        if (st->staffSel < cnt) {
          snprintf(delName, sizeof(delName), "%s", list[st->staffSel].name);
          snprintf(delUser, sizeof(delUser), "%s", list[st->staffSel].user);
        }
        free(list);

        if (delStaff(st->staffSel)) {
          if (delUser[0]) {
            snprintf(logTitle, sizeof(logTitle), "Deleted Staff %s (@%s)", delName, delUser);
            addLog(LOG_ADMIN, actor, logTitle);
          }
          st->staffSel -= st->staffSel > 0 ? 1 : 0;
        }
        resetForm(st);
        CLEAR_SCREEN();
      } else if (ch == 'n' || ch == 'N')
        resetForm(st);
      return;
    }

    if (st->action == RESET_SYSTEM) {
      if (ch == 'Y' || ch == 'y') {
        deleteDb();
        for (int i = 0; i < st->floors; i++)
          free(st->rooms[i]);
        free(st->rooms);
        free(st->slots);
        free(st->sales);

        st->rooms = NULL;
        st->slots = NULL;
        st->sales = NULL;
        st->floors = st->saleCount = st->currentFloor = st->currentSlot = st->logScroll = 0;
        st->adminTab = 1;
        addLog(LOG_ADMIN, actor, "Reset Entire System");
        resetForm(st);
        CLEAR_SCREEN();
      } else if (ch == 'n' || ch == 'N') {
        resetForm(st);
        CLEAR_SCREEN();
      }
      return;
    }

    if (ch == KEY_ARROW_LEFT || ch == KEY_ARROW_RIGHT || ch == KEY_ARROW_UP || ch == KEY_ARROW_DOWN) {
      if (st->adminTab == 0 && st->floors > 0) {
        int curTot = st->slots[st->currentFloor];
        if (ch == KEY_ARROW_LEFT) {
          st->currentSlot > 0 ? st->currentSlot-- : (st->currentFloor > 0 ? (st->currentSlot = st->slots[--st->currentFloor] - 1) : 0);
        } else if (ch == KEY_ARROW_RIGHT) {
          st->currentSlot < curTot - 1 ? st->currentSlot++ : (st->currentFloor + 1 < st->floors ? (st->currentFloor++, st->currentSlot = 0) : 0);
        } else if (ch == KEY_ARROW_UP) {
          if (st->currentSlot >= perRow)
            st->currentSlot -= perRow;
          else if (st->currentFloor > 0) {
            int col = st->currentSlot % perRow, prevTot = st->slots[--st->currentFloor], lastStart = ((prevTot - 1) / perRow) * perRow;
            st->currentSlot = (lastStart + col < prevTot) ? lastStart + col : prevTot - 1;
          }
        } else if (ch == KEY_ARROW_DOWN) {
          if (st->currentSlot + perRow < curTot)
            st->currentSlot += perRow;
          else if (st->currentFloor + 1 < st->floors) {
            int col = st->currentSlot % perRow, nextTot = st->slots[++st->currentFloor];
            st->currentSlot = (col < nextTot) ? col : nextTot - 1;
          }
        }
      } else if (st->adminTab == 1 && st->floors > 0) {
        if (ch == KEY_ARROW_UP && st->currentFloor > 0)
          st->currentFloor--, st->currentSlot = 0;
        else if (ch == KEY_ARROW_DOWN && st->currentFloor < st->floors - 1)
          st->currentFloor++, st->currentSlot = 0;
      } else if (st->adminTab == 2) {
        if (ch == KEY_ARROW_UP && st->staffSel > 0)
          st->staffSel--;
        else if (ch == KEY_ARROW_DOWN) {
          Staff *list = NULL;
          int cnt = 0;
          loadStaff(&list, &cnt);
          st->staffSel += st->staffSel < cnt - 1 ? 1 : 0;
          free(list);
        }
      } else if (st->adminTab == 3)
        st->logScroll += (ch == KEY_ARROW_DOWN) ? 1 : (ch == KEY_ARROW_UP && st->logScroll > 0 ? -1 : 0);
      return;
    }

    switch (ch) {
    case '1':
    case '2':
    case '3':
    case '4':
      st->adminTab = ch - '1';
      st->staffSel = st->adminTab == 2 ? 0 : st->staffSel;
      st->logScroll = st->adminTab == 3 ? 0 : st->logScroll;
      CLEAR_SCREEN();
      break;
    case 'p':
    case 'P':
      st->action = RESET_SYSTEM;
      break;
    case 'q':
    case 'Q':
      st->action = EXIT;
      break;
    case KEY_ENTER:
    case '\n':
      if (st->adminTab == 0 && st->floors > 0) {
        int r = st->rooms[st->currentFloor][st->currentSlot].rate;
        resetForm(st);
        st->inputRate = r > 0 ? r : 0;
        st->action = ADMIN_RATE;
        SHOW_CURSOR();
      }
      break;
    case 'a':
    case 'A':
      if ((st->adminTab == 0 && st->floors > 0 && st->slots[st->currentFloor] < 20) || (st->adminTab == 1 && st->floors < 10) || st->adminTab == 2) {
        resetForm(st);
        st->inputRate = st->adminTab == 1 ? 1 : 0;
        st->action = st->adminTab == 0 ? ADMIN_ADD_ROOM : (st->adminTab == 1 ? ADMIN_ADD_FLOOR : ADMIN_ADD_STAFF);
        SHOW_CURSOR();
      }
      break;
    case 'd':
    case 'D':
      if (st->adminTab == 0 && st->floors > 0 && st->slots[st->currentFloor] > 1) {
        resetForm(st);
        st->action = ADMIN_DEL_ROOM;
      } else if (st->adminTab == 1 && st->floors > 1) {
        int freeFloor = 1;
        for (int i = 0; i < st->slots[st->currentFloor]; i++)
          freeFloor = st->rooms[st->currentFloor][i].occupied ? 0 : freeFloor;
        if (freeFloor) {
          resetForm(st);
          st->action = ADMIN_DEL_FLOOR;
        }
      } else if (st->adminTab == 2) {
        Staff *list = NULL;
        int cnt = 0;
        loadStaff(&list, &cnt);
        if (cnt > 0 && st->staffSel < cnt) {
          resetForm(st);
          st->action = ADMIN_DEL_STAFF;
        }
        free(list);
      }
      break;
    }
    return;
  }

  if (!st->rooms || !st->slots || st->floors <= 0)
    return;

  // STAFF MODE =============================================================================
  if (st->action == STAFF_LOGS) {
    if (ch == KEY_ESC || ch == 'l' || ch == 'L') {
      resetForm(st);
      CLEAR_SCREEN();
    } else if (ch == KEY_ARROW_UP || ch == KEY_ARROW_DOWN)
      st->logScroll += (ch == KEY_ARROW_DOWN) ? 1 : (st->logScroll > 0 ? -1 : 0);
    else if (ch == 'q' || ch == 'Q')
      st->action = EXIT;
    return;
  }

  time_t now = time(NULL);
  int order[10][20], visSlots[10] = {0};
  for (int f = 0; f < st->floors; f++)
    visSlots[f] = sortFloor(st->rooms[f], st->slots[f], st->sortMode, st->viewMode, now, order[f]);

  st->currentFloor = st->currentFloor >= st->floors ? 0 : st->currentFloor;
  if (visSlots[st->currentFloor] <= 0) {
    st->currentSlot = 0;
    for (int f = 0; f < st->floors; f++)
      if (visSlots[f] > 0) {
        st->currentFloor = f;
        break;
      }
  } else
    st->currentSlot = st->currentSlot >= visSlots[st->currentFloor] ? visSlots[st->currentFloor] - 1 : (st->currentSlot < 0 ? 0 : st->currentSlot);

  int idx = visSlots[st->currentFloor] > 0 ? order[st->currentFloor][st->currentSlot] : -1;
  Room *act = idx >= 0 ? &st->rooms[st->currentFloor][idx] : NULL;

  if (ch == KEY_ESC && st->action != DEFAULT) {
    resetForm(st);
    return;
  }

  // Shared contact number step (OCCUPY_ROOM step 1 / UPDATE_ROOM step 0)
  if (act && ((st->action == OCCUPY_ROOM && st->formStep == 1) || (st->action == UPDATE_ROOM && st->formStep == 0))) {
    if (ch == 8 || ch == 127)
      popChar(st->inputContact);
    else if (ch == KEY_ENTER || ch == '\n')
      !isValidContact(st->inputContact) ? (void)strcpy(st->statusMsg, "Invalid contact! Use 09XXXXXXXXX or +639XXXXXXXXX.") : (st->statusMsg[0] = '\0', st->formStep++);
    else if (isdigit((unsigned char)ch) || ch == '+')
      appendChar(st->inputContact, sizeof(st->inputContact), ch);
    return;
  }

  if (st->action == OCCUPY_ROOM && act) {
    if (st->formStep == 0) {
      if (ch == 8 || ch == 127)
        popChar(st->inputGuest);
      else if (ch == KEY_ENTER || ch == '\n')
        !st->inputGuest[0] ? (void)strcpy(st->statusMsg, "Guest name cannot be empty.") : (st->statusMsg[0] = '\0', st->formStep = 1);
      else
        appendChar(st->inputGuest, sizeof(st->inputGuest), ch);
    } else if (st->formStep == 2) {
      if (ch == 8 || ch == 127)
        popChar(st->inputStay);
      else if (ch == KEY_ENTER || ch == '\n') {
        long sec = parseStayDuration(st->inputStay);
        if (sec < 0)
          strcpy(st->statusMsg, "Invalid duration! Use e.g. 3h 55m, 1d 2h, or 45m.");
        else if (sec < MIN_STAY_SEC || sec > MAX_STAY_SEC)
          strcpy(st->statusMsg, "Stay duration must be between 1 hour and 90 days.");
        else {
          time_t t = time(NULL);
          int rate = act->rate > 0 ? act->rate : 0;
          *act = createSessionRoom(1, idx + 1, st->currentFloor + 1, rate, sec, t, t + sec, st->inputGuest, st->inputContact);
          updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
          snprintf(logTitle, sizeof(logTitle), "Check In F%d R%d", st->currentFloor + 1, idx + 1);
          addStayLog(actor, logTitle, act->guestName, act->contactNumber, act->checkInTime, act->checkOutTime, rate, sec, getBilledTotal(act, t));
          resetForm(st);
        }
      } else
        appendStayChar(st->inputStay, sizeof(st->inputStay), ch);
    }
    return;
  }

  if (st->action == UPDATE_ROOM && act && st->formStep == 1) {
    if (ch == 8 || ch == 127)
      popChar(st->inputStay);
    else if (ch == KEY_ENTER || ch == '\n') {
      int blank = !st->inputStay[0];
      long addSec = blank ? 0 : parseStayDuration(st->inputStay);
      if (addSec < 0)
        strcpy(st->statusMsg, "Invalid duration! Use e.g. 2h, 30m, or leave blank.");
      else if (!blank && addSec < MIN_STAY_SEC)
        strcpy(st->statusMsg, "Added stay must be at least 1 hour (or leave blank).");
      else {
        time_t t = time(NULL);
        int rate = act->rate > 0 ? act->rate : 0;
        long rem = (long)difftime(act->checkOutTime, t), newTotalSec = (rem > 0 ? rem : 0) + addSec;
        if (newTotalSec > MAX_STAY_SEC)
          strcpy(st->statusMsg, "Total stay cannot exceed 90 days.");
        else {
          int overHrs = 0;
          updateRoom(act, st->inputContact, rate, newTotalSec);
          updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
          snprintf(logTitle, sizeof(logTitle), "Update Room F%d R%d", st->currentFloor + 1, idx + 1);
          addStayLog(actor, logTitle, act->guestName, act->contactNumber, act->checkInTime, act->checkOutTime, rate, getBilledStaySeconds(act, t, &overHrs), getBilledTotal(act, t));
          resetForm(st);
        }
      }
    } else
      appendStayChar(st->inputStay, sizeof(st->inputStay), ch);
    return;
  }

  if (st->action == UNOCCUPY_ROOM && act) {
    if (ch == 'y' || ch == 'Y') {
      time_t t = time(NULL), inTime = act->checkInTime;
      int rate = act->rate > 0 ? act->rate : 0, overHrs = 0;
      long billedSec = getCheckoutStaySeconds(act, t, &overHrs);
      int totCost = getCheckoutTotal(act, t);
      char guest[50], contact[20];
      snprintf(guest, sizeof(guest), "%s", act->guestName);
      snprintf(contact, sizeof(contact), "%s", act->contactNumber);

      addSale(&st->sales, &st->saleCount, (double)totCost);
      checkOutRoom(act);
      updateDb(st->rooms, st->slots, st->floors, st->sales, st->saleCount);
      snprintf(logTitle, sizeof(logTitle), "Check Out F%d R%d", st->currentFloor + 1, idx + 1);
      addStayLog(actor, logTitle, guest, contact, inTime, t, rate, billedSec, totCost);
      resetForm(st);
    } else if (ch == 'n' || ch == 'N')
      resetForm(st);
    return;
  }

  if ((ch >= '1' && ch <= '9') || ch == '0') {
    int f = (ch == '0') ? 9 : (ch - '1');
    if (f < st->floors && visSlots[f] > 0 && f != st->currentFloor)
      st->currentFloor = f, st->currentSlot = 0;
    return;
  }

  if (ch == KEY_ARROW_LEFT || ch == KEY_ARROW_RIGHT || ch == KEY_ARROW_UP || ch == KEY_ARROW_DOWN) {
    int curTot = visSlots[st->currentFloor];
    if (curTot <= 0)
      return;
    if (ch == KEY_ARROW_LEFT) {
      if (st->currentSlot > 0)
        st->currentSlot--;
      else
        for (int f = st->currentFloor - 1; f >= 0; f--)
          if (visSlots[f] > 0) {
            st->currentFloor = f;
            st->currentSlot = visSlots[f] - 1;
            break;
          }
    } else if (ch == KEY_ARROW_RIGHT) {
      if (st->currentSlot < curTot - 1)
        st->currentSlot++;
      else
        for (int f = st->currentFloor + 1; f < st->floors; f++)
          if (visSlots[f] > 0) {
            st->currentFloor = f;
            st->currentSlot = 0;
            break;
          }
    } else if (ch == KEY_ARROW_UP) {
      if (st->currentSlot >= perRow)
        st->currentSlot -= perRow;
      else
        for (int f = st->currentFloor - 1; f >= 0; f--)
          if (visSlots[f] > 0) {
            int col = st->currentSlot % perRow, lastStart = ((visSlots[f] - 1) / perRow) * perRow;
            st->currentFloor = f;
            st->currentSlot = (lastStart + col < visSlots[f]) ? lastStart + col : visSlots[f] - 1;
            break;
          }
    } else if (ch == KEY_ARROW_DOWN) {
      if (st->currentSlot + perRow < curTot)
        st->currentSlot += perRow;
      else
        for (int f = st->currentFloor + 1; f < st->floors; f++)
          if (visSlots[f] > 0) {
            int col = st->currentSlot % perRow;
            st->currentFloor = f;
            st->currentSlot = (col < visSlots[f]) ? col : visSlots[f] - 1;
            break;
          }
    }
    return;
  }

  switch (ch) {
  case KEY_ENTER:
  case '\n':
    if (act) {
      int r = act->rate > 0 ? act->rate : 0, occ = act->occupied;
      char contact[20];
      snprintf(contact, sizeof(contact), "%s", act->contactNumber);
      resetForm(st);
      if (occ)
        snprintf(st->inputContact, sizeof(st->inputContact), "%s", contact);
      st->inputRate = r;
      st->action = occ ? UPDATE_ROOM : OCCUPY_ROOM;
      SHOW_CURSOR();
    }
    break;
  case 'd':
  case 'D':
    if (act && act->occupied) {
      resetForm(st);
      st->action = UNOCCUPY_ROOM;
    }
    break;
  case 'l':
  case 'L':
    resetForm(st);
    st->logScroll = 0;
    st->action = STAFF_LOGS;
    CLEAR_SCREEN();
    break;
  case 's':
  case 'S':
    st->sortMode = st->viewMode != 1 ? (st->sortMode + 1) % 3 : st->sortMode;
    break;
  case 'v':
  case 'V':
    st->viewMode = (st->viewMode + 1) % 3;
    st->sortMode = st->viewMode == 1 ? 0 : st->sortMode;
    st->currentFloor = st->currentSlot = 0;
    for (int f = 0; f < st->floors; f++)
      visSlots[f] = sortFloor(st->rooms[f], st->slots[f], st->sortMode, st->viewMode, now, order[f]);
    for (int f = 0; f < st->floors; f++)
      if (visSlots[f] > 0) {
        st->currentFloor = f;
        break;
      }
    break;
  case 'q':
  case 'Q':
    st->action = EXIT;
    break;
  }
}