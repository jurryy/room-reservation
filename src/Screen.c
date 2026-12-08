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
    int validInput = scanf("%d", floors);
    while (getchar() != '\n')
      ;
    if (validInput == 1 && *floors >= 1 && *floors <= 10)
      break;
    printf("\n  Floors must be 1-10.\n");
    *floors = 1;
  }

  *rooms = (Room **)malloc(*floors * sizeof(Room *));
  *floorSlots = (int *)malloc(*floors * sizeof(int));

  for (int i = 0; i < *floors; i++) {
    int roomCount = 20;
    while (1) {
      printf("\tFloor %d/%d rooms: ", i + 1, *floors);
      int validInput = scanf("%d", &roomCount);
      while (getchar() != '\n')
        ;
      if (validInput == 1 && roomCount >= 1 && roomCount <= 20)
        break;
      printf("\n\tRooms must be 1-20.\n");
      roomCount = 20;
    }
    (*floorSlots)[i] = roomCount;
    (*rooms)[i] = (Room *)calloc(roomCount, sizeof(Room));
  }
}

void display(ViewState *state) {
  static int lastRows = 0, lastCols = 0;
  static int topFloor = 0;
  int rows, cols;
  int sortedOrder[10][20];

  getTerminalSize(&rows, &cols);
  if (rows != lastRows || cols != lastCols) {
    lastRows = rows;
    lastCols = cols;
    CLEAR_SCREEN();
  }

  // Calculate how many room columns fit horizontally (19 chars per cell)
  int roomsPerRow = cols / 19;
  if (roomsPerRow < 1)
    roomsPerRow = 1;
  if (roomsPerRow > 20)
    roomsPerRow = 20;

  // Reserve 20 lines for the header, scroll indicators, shortcuts, and room details
  int bodyHeight = rows - 20;
  if (bodyHeight < 5)
    bodyHeight = 5;

  if (topFloor >= state->floors)
    topFloor = 0;
  if (state->currentFloor < topFloor)
    topFloor = state->currentFloor;

  // Scroll down if the selected floor is below the visible area
  while (topFloor < state->currentFloor) {
    int usedLines = 0, checkFloor = topFloor;
    while (checkFloor < state->floors) {
      int roomRows = (state->slots[checkFloor] + roomsPerRow - 1) / roomsPerRow;
      int sectionLines = (roomRows < 1 ? 1 : roomRows) + 3; // Header + room rows + 2 spacing lines
      if (checkFloor > topFloor && usedLines + sectionLines > bodyHeight)
        break;
      usedLines += sectionLines;
      checkFloor++;
    }
    if (state->currentFloor < checkFloor)
      break;
    topFloor++;
  }

  // Scroll back up if resizing the window freed up vertical space
  while (topFloor > 0) {
    int prevRows = (state->slots[topFloor - 1] + roomsPerRow - 1) / roomsPerRow;
    int usedLines = (prevRows < 1 ? 1 : prevRows) + 3;
    int checkFloor = topFloor;
    while (checkFloor < state->floors) {
      int roomRows = (state->slots[checkFloor] + roomsPerRow - 1) / roomsPerRow;
      int sectionLines = (roomRows < 1 ? 1 : roomRows) + 3;
      if (usedLines + sectionLines > bodyHeight)
        break;
      usedLines += sectionLines;
      checkFloor++;
    }
    if (checkFloor == state->floors && usedLines <= bodyHeight)
      topFloor--;
    else
      break;
  }

  // Find the last floor that fits within the visible body height
  int usedLines = 0, bottomFloor = topFloor;
  while (bottomFloor < state->floors) {
    int roomRows = (state->slots[bottomFloor] + roomsPerRow - 1) / roomsPerRow;
    int sectionLines = (roomRows < 1 ? 1 : roomRows) + 3;
    if (bottomFloor > topFloor && usedLines + sectionLines > bodyHeight)
      break;
    usedLines += sectionLines;
    bottomFloor++;
  }

  time_t now = time(NULL);
  for (int f = 0; f < state->floors; f++)
    sortFloor(state->rooms[f], state->slots[f], state->sortMode, now, sortedOrder[f]);

  const char *sortNames[] = {"Room", "Time Left (ASC)", "Time Left (DESC)"};
  int selectedIdx = sortedOrder[state->currentFloor][state->currentSlot];
  Room selectedRoom = state->rooms[state->currentFloor][selectedIdx];

  char salesTop[128], salesBot[128], clockStr[32];
  int boxWidth = 0;
  formatSalesBox(state->sales, state->saleCount, salesTop, sizeof(salesTop), salesBot, sizeof(salesBot), &boxWidth);
  strftime(clockStr, sizeof(clockStr), "%b %d, %Y %I:%M:%S %p", localtime(&now));

  HOME_CURSOR();
  printf("=== %s === | Sort: %s\033[K\n", clockStr, sortNames[state->sortMode]);
  printf("+%.*s+\033[K\n", boxWidth - 2, "----------------------------------------------------------------------------------------");
  printf("%s\033[K\n", salesTop);
  printf("%s\033[K\n", salesBot);
  printf("+%.*s+\033[K\n", boxWidth - 2, "----------------------------------------------------------------------------------------");

  printf("%s\033[K\n\033[K\n", topFloor > 0 ? "      ^^    ^^" : "");

  // Render visible floor sections
  for (int f = topFloor; f < bottomFloor; f++) {
    printf("--- Floor %d ---\033[K\n", f + 1);

    int totalRooms = state->slots[f];
    for (int rowStart = 0; rowStart < totalRooms; rowStart += roomsPerRow) {
      int rowCount = totalRooms - rowStart < roomsPerRow ? totalRooms - rowStart : roomsPerRow;
      for (int col = 0; col < rowCount; col++) {
        int slot = rowStart + col;
        int roomIdx = sortedOrder[f][slot];
        int isSelected = (f == state->currentFloor && slot == state->currentSlot);
        Room room = state->rooms[f][roomIdx];

        long remaining = room.occupied ? (long)difftime(room.checkOutTime, now) : 0;
        int isOverdue = room.occupied && remaining <= 0;

        char timerText[20];
        if (!room.occupied)
          snprintf(timerText, sizeof(timerText), "  --  ");
        else
          formatCountdown(remaining, timerText, sizeof(timerText));

        const char *color = isSelected ? (isOverdue ? "\033[41;97m" : "\033[7m") : (isOverdue ? "\033[91m" : "");
        const char *reset = (isSelected || isOverdue) ? "\033[0m" : "";
        printf("%s[%2d] %-12.12s%s", color, roomIdx + 1, timerText, reset);
        if (col < rowCount - 1)
          printf("  ");
      }
      printf("\033[K\n");
    }
    printf("\033[K\n\033[K\n");
  }

  // Pad unused vertical lines so the bottom panel stays anchored in place
  for (int pad = usedLines; pad < bodyHeight; pad++)
    printf("\033[K\n");

  printf("%s\033[K\n\033[K\n", bottomFloor < state->floors ? "      vv    vv" : "");

  // Action shortcuts
  printf("[Q] Quit    [1-9] Floor    [Arrow] Navigate    [S] Sort\033[K");
  if (state->action != DEFAULT)
    printf("\n[ESC] Cancel    [Enter] Next/Confirm\033[K");
  else if (!selectedRoom.occupied)
    printf("\n[C] Check In\033[K");
  else
    printf("\n[U] Update    [D] Check Out\033[K");
  printf("\n------------------------------------\033[K\n");

  // Bottom form or selected room details
  printf("> Floor [%d] Room [%d]: \033[K", state->currentFloor + 1, selectedIdx + 1);
  if (state->action == CREATE_ROOM) {
    char rateStr[16];
    formatCurrency(state->inputRate, rateStr, sizeof(rateStr));
    printf("Check In\033[K\n");
    printf("\tGuest Name%s: %s\033[K", state->formStep == 0 ? " *" : "", state->inputGuest);
    if (state->formStep >= 1)
      printf("\n\tContact No%s: %s\033[K", state->formStep == 1 ? " *" : "", state->inputContact);
    if (state->formStep >= 2)
      printf("\n\tHourly Rate (0-10,000)%s: %s\033[K", state->formStep == 2 ? " *" : "", rateStr);
    if (state->formStep >= 3)
      printf("\n\tStay Time (e.g. 3h 55m)%s: %s\033[K", state->formStep == 3 ? " *" : "", state->inputStay);
    if (state->statusMsg[0] != '\0')
      printf("\n\t\033[91m!! %s\033[0m\033[K", state->statusMsg);
    printf("\033[J");
  } else if (state->action == UPDATE_ROOM) {
    char rateStr[16];
    formatCurrency(state->inputRate, rateStr, sizeof(rateStr));
    printf("Update Stay (%s)\033[K\n", selectedRoom.guestName);
    printf("\tContact No%s: %s\033[K", state->formStep == 0 ? " *" : "", state->inputContact);
    if (state->formStep >= 1)
      printf("\n\tHourly Rate (0-10,000)%s: %s\033[K", state->formStep == 1 ? " *" : "", rateStr);
    if (state->formStep >= 2)
      printf("\n\tStay Time (e.g. 3h 55m)%s: %s\033[K", state->formStep == 2 ? " *" : "", state->inputStay);
    if (state->statusMsg[0] != '\0')
      printf("\n\t\033[91m!! %s\033[0m\033[K", state->statusMsg);
    printf("\033[J");
  } else if (state->action == DELETE_ROOM) {
    printf("Check Out\033[K\n\tConfirm Check Out for %s? [Y/N]\033[K\n\033[J", selectedRoom.guestName);
  } else if (state->action == RESET_SYSTEM) {
    CLEAR_SCREEN();
    printf("\033[K\n\tConfirm Reset System? [Y/N]\033[K\n\033[J");
  } else if (state->action == EXIT) {
    CLEAR_SCREEN();
    printf("\033[K\n\tClose Program? [Y/N]\033[K\n\033[J");
  } else if (!selectedRoom.occupied) {
    printf("Available\033[K\n\033[J");
  } else {
    char durStr[24], rateStr[16], totalStr[16], inStr[24], outStr[24];
    int overdueHours = 0;
    long billedSec = getBilledStaySeconds(&selectedRoom, now, &overdueHours);
    int totalCost = getBilledTotal(&selectedRoom, now);

    formatStayDuration(billedSec, durStr, sizeof(durStr));
    formatCurrency(selectedRoom.rate, rateStr, sizeof(rateStr));
    formatCurrency(totalCost, totalStr, sizeof(totalStr));
    formatTimestamp(selectedRoom.checkInTime, inStr, sizeof(inStr));
    formatTimestamp(selectedRoom.checkOutTime, outStr, sizeof(outStr));

    printf("%s (%s)\033[K\n", selectedRoom.guestName, selectedRoom.contactNumber);
    if (overdueHours > 0)
      printf("\t\033[91mRate: %s @ %s = %s (+%dh overdue)\033[0m\033[K\n", durStr, rateStr, totalStr, overdueHours);
    else
      printf("\tRate: %s @ %s = %s\033[K\n", durStr, rateStr, totalStr);
    printf("\tIn: %s\033[K\n\tOut: %s\033[K\n\033[J", inStr, outStr);
  }

  fflush(stdout);
}