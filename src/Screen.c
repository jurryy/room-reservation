#include "Screen.h"
#include "Format.h"
#include "Room.h"
#include "Sales.h"
#include "Sort.h"
#include "Terminal.h"
#include "viewHandling.h"
#include <stdio.h>
#include <stdlib.h>

void setup(int *floors, int **floorSlots, Room ***rooms) {
  *floors = 1;
  CLEAR_SCREEN();
  printf("\n\n=============== SETUP ===============\n\t(Press Ctrl+C to close)\n\n");
  while (1) {
    printf("  Floors (%d default): ", *floors);
    int ok = scanf("%d", floors);
    while (getchar() != '\n')
      ;
    if (ok == 1 && *floors >= 1 && *floors <= 10)
      break;
    printf("\n  Floors must be 1-10.\n");
    *floors = 1;
  }

  *rooms = (Room **)malloc(*floors * sizeof(Room *));
  *floorSlots = (int *)malloc(*floors * sizeof(int));
  for (int i = 0; i < *floors; i++) {
    int tmp = 20;
    while (1) {
      printf("\tFloor %d/%d rooms: ", i + 1, *floors);
      int okie = scanf("%d", &tmp);
      while (getchar() != '\n')
        ;
      if (okie == 1 && tmp >= 1 && tmp <= 20)
        break;
      printf("\n\tRooms must be 1-20.\n");
      tmp = 20;
    }
    (*floorSlots)[i] = tmp;
    (*rooms)[i] = (Room *)calloc(tmp, sizeof(Room));
  }
}

void display(ViewState *state) {
  static int lastRows = 0, lastCols = 0;
  int rows, cols, maxSlots = 0, order[10][20];
  getTerminalSize(&rows, &cols);
  if (rows != lastRows || cols != lastCols) {
    lastRows = rows;
    lastCols = cols;
    CLEAR_SCREEN();
  }

  int visCols = cols / 20 < 1 ? 1 : (cols / 20 > state->floors ? state->floors : cols / 20);
  int endF = state->currentFloor + 1 > visCols ? state->currentFloor + 1 : visCols;
  if (endF > state->floors)
    endF = state->floors;
  int startF = endF - visCols;

  time_t now = time(NULL);
  for (int f = startF; f < endF; f++) {
    if (state->slots[f] > maxSlots)
      maxSlots = state->slots[f];
    sortFloor(state->rooms[f], state->slots[f], state->sortMode, now, order[f]);
  }

  const char *sortLabels[] = {"Room", "Time Left (ASC)", "Time Left (DESC)"};
  int actIdx = order[state->currentFloor][state->currentSlot];
  Room act = state->rooms[state->currentFloor][actIdx];

  char topLine[128], botLine[128], nowStr[32];
  int boxWidth = 0;
  formatSalesBox(state->sales, state->saleCount, topLine, sizeof(topLine), botLine, sizeof(botLine), &boxWidth);

  time_t t = time(NULL);
  strftime(nowStr, sizeof(nowStr), "%b %d, %Y %I:%M:%S %p", localtime(&t));
  HOME_CURSOR();
  printf("=== %s === | Sort: %s\033[K\n", nowStr, sortLabels[state->sortMode]);

  printf("+%.*s+\033[K\n", boxWidth - 2, "----------------------------------------------------------------------------------------");
  printf("%s\033[K\n", topLine);
  printf("%s\033[K\n", botLine);
  printf("+%.*s+\033[K\n\n", boxWidth - 2, "----------------------------------------------------------------------------------------");
  if (state->floors > visCols)
    printf("%c%*s%c\033[K\n", startF > 0 ? '<' : ' ', visCols * 20 - 4, "", endF < state->floors ? '>' : ' ');

  for (int f = startF; f < endF; f++)
    printf("Room Floor %-9d", f + 1);
  printf("\033[K\n");

  for (int r = 0; r < maxSlots; r++, printf("\033[K\n"))
    for (int f = startF; f < endF; f++) {
      if (r >= state->slots[f]) {
        printf("%20s", "");
        continue;
      }
      int idx = order[f][r], sel = (f == state->currentFloor && r == state->currentSlot);
      Room rm = state->rooms[f][idx];
      long rem = rm.occupied ? (long)difftime(rm.checkOutTime, now) : 0;
      int over = rm.occupied && rem <= 0;

      char lbl[20];
      if (!rm.occupied)
        snprintf(lbl, sizeof(lbl), "  --  ");
      else
        formatCountdown(rem, lbl, sizeof(lbl));

      const char *style = sel ? (over ? "\033[41;97m" : "\033[7m") : (over ? "\033[91m" : "");
      const char *reset = (sel || over) ? "\033[0m" : "";
      printf("%s[%2d] %-13.13s%s  ", style, idx + 1, lbl, reset);
    }

  printf("\n[Q] Quit    [1-9/Left-Right] Floor    [Up-Down] Room    [S] Sort\033[K");
  if (state->action != DEFAULT)
    printf("\n[ESC] Cancel    [Enter] Next/Confirm\033[K");
  else if (!act.occupied)
    printf("\n[C] Check In\033[K");
  else
    printf("\n[U] Update    [D] Check Out\033[K");
  printf("\n------------------------------------\033[K\n");

  printf("> Floor [%d] Room [%d]: \033[K", state->currentFloor + 1, actIdx + 1);
  if (state->action == CREATE_ROOM) {
    char rateBuf[16];
    formatCurrency(state->inputRate, rateBuf, sizeof(rateBuf));
    printf("Check In\033[K\n");
    printf("\tGuest Name%s: %s\033[K", state->formStep == 0 ? " *" : "", state->inputGuest);
    if (state->formStep >= 1)
      printf("\n\tContact No%s: %s\033[K", state->formStep == 1 ? " *" : "", state->inputContact);
    if (state->formStep >= 2)
      printf("\n\tHourly Rate (0-10,000)%s: %s\033[K", state->formStep == 2 ? " *" : "", rateBuf);
    if (state->formStep >= 3)
      printf("\n\tStay Time (e.g. 3h 55m)%s: %s\033[K", state->formStep == 3 ? " *" : "", state->inputStay);
    if (state->statusMsg[0] != '\0')
      printf("\n\t\033[91m!! %s\033[0m\033[K", state->statusMsg);
    printf("\033[J");
  } else if (state->action == UPDATE_ROOM) {
    char rateBuf[16];
    formatCurrency(state->inputRate, rateBuf, sizeof(rateBuf));
    printf("Update Stay (%s)\033[K\n", act.guestName);
    printf("\tContact No%s: %s\033[K", state->formStep == 0 ? " *" : "", state->inputContact);
    if (state->formStep >= 1)
      printf("\n\tHourly Rate (0-10,000)%s: %s\033[K", state->formStep == 1 ? " *" : "", rateBuf);
    if (state->formStep >= 2)
      printf("\n\tStay Time (e.g. 3h 55m)%s: %s\033[K", state->formStep == 2 ? " *" : "", state->inputStay);
    if (state->statusMsg[0] != '\0')
      printf("\n\t\033[91m!! %s\033[0m\033[K", state->statusMsg);
    printf("\033[J");
  } else if (state->action == DELETE_ROOM) {
    printf("Check Out\033[K\n\tConfirm Check Out for %s? [Y/N]\033[K\n\033[J", act.guestName);
  } else if (state->action == RESET_SYSTEM) {
    CLEAR_SCREEN();
    printf("\033[K\n\tConfirm Reset System? [Y/N]\033[K\n\033[J");
  } else if (state->action == EXIT) {
    CLEAR_SCREEN();
    printf("\033[K\n\tClose Program? [Y/N]\033[K\n\033[J");
  } else if (!act.occupied) {
    printf("Available\033[K\n\033[J");
  } else {
    char dur[24], rate[16], total[16], inTime[24], outTime[24];
    int overdueHrs = 0;
    long billedSec = getBilledStaySeconds(&act, now, &overdueHrs);
    int totalCost = getBilledTotal(&act, now);

    formatStayDuration(billedSec, dur, sizeof(dur));
    formatCurrency(act.rate, rate, sizeof(rate));
    formatCurrency(totalCost, total, sizeof(total));
    formatTimestamp(act.checkInTime, inTime, sizeof(inTime));
    formatTimestamp(act.checkOutTime, outTime, sizeof(outTime));

    printf("%s (%s)\033[K\n", act.guestName, act.contactNumber);
    if (overdueHrs > 0)
      printf("\tRate: %s @ %s = %s (+%dh overdue)\033[K\n", dur, rate, total, overdueHrs);
    else
      printf("\tRate: %s @ %s = %s\033[K\n", dur, rate, total);
    printf("\tIn: %s\033[K\n\tOut: %s\033[K\n\033[J", inTime, outTime);
  }
  fflush(stdout);
}