#include "Screen.h"
#include "Rooms.h"
#include "Terminal.h"
#include <stdio.h>
#include <stdlib.h>

void setup(int *floors, int **floorSlots, Room ***rooms) {
  *floors = 1;
  printf("\n\n=============== SETUP ===============\n\t(Press Ctrl+C to close)\n\n");
  while (1) {
    printf("  Floors (%d default): ", *floors);
    scanf("%d", floors);
    if (*floors > 10 || *floors <= 0) {
      printf("\n  Floors must be 1-10.\n");
      *floors = 1;
    } else
      break;
  }

  *rooms = (Room **)malloc(*floors * sizeof(Room *));
  *floorSlots = (int *)malloc(*floors * sizeof(int));
  for (int i = 0, tmp = 20; i < *floors; i++) {
    while (1) {
      printf("\tFloor %d rooms: ", i + 1);
      scanf("%d", &tmp);
      if (tmp > 20 || tmp <= 0) {
        printf("\n\tRooms must be 1-20.\n");
        tmp = 20;
      } else
        break;
    }
    (*floorSlots)[i] = tmp;
    (*rooms)[i] = (Room *)calloc(tmp, sizeof(Room));
  }
  seedSampleRooms(*floors, *floorSlots, *rooms);

  int basura;
  while ((basura = getchar()) != '\n' && basura != EOF)
    ;
}

void display(const ViewState *state) {
  int rows, cols, maxSlots = 0, order[10][20];
  getTerminalSize(&rows, &cols);
  int visCols = cols / 20 < 1 ? 1 : (cols / 20 > state->floors ? state->floors : cols / 20);
  int endF = state->currentFloor + 1 > visCols ? state->currentFloor + 1 : visCols;
  if (endF > state->floors)
    endF = state->floors;
  int startF = endF - visCols;

  time_t now = time(NULL);
  for (int f = startF; f < endF; f++) {
    if (state->slots[f] > maxSlots)
      maxSlots = state->slots[f];
    sortFloorIndices(state->rooms[f], state->slots[f], state->sortMode, now, order[f]);
  }

  const char *sortLabels[] = {"Default", "Time Left (ASC)", "Time Left (DESC)"};
  int actIdx = order[state->currentFloor][state->currentSlot];
  Room act = state->rooms[state->currentFloor][actIdx];

  HOME_CURSOR();
  printf("=== ROOM RESERVATION SYSTEM ===\033[K\nFloor: %d/%d | Room: %d/%d | Sort: %s\033[K\n\n", state->currentFloor + 1, state->floors, actIdx + 1, state->slots[state->currentFloor], sortLabels[state->sortMode]);
  if (state->floors > visCols)
    printf("%c%*s%c\033[K\n", startF > 0 ? '<' : ' ', visCols * 20 - 4, "", endF < state->floors ? '>' : ' ');

  for (int f = startF; f < endF; f++)
    printf("Floor %-14d", f + 1);
  printf("\033[K\n");

  for (int r = 0; r < maxSlots; r++, printf("\033[K\n"))
    for (int f = startF; f < endF; f++) {
      if (r >= state->slots[f]) {
        printf("%20s", "");
        continue;
      }
      int idx = order[f][r], sel = (f == state->currentFloor && r == state->currentSlot);
      Room rm = state->rooms[f][idx];
      long rem = rm.occupied ? (long)difftime(rm.checkOutTime, now) : 0, t = rem < 0 ? -rem : rem;
      int over = rm.occupied && rem <= 0;

      printf("%s[%2d] ", sel ? (over ? "\033[41;97m" : "\033[7m") : (over ? "\033[91m" : ""), idx + 1);
      if (!rm.occupied)
        printf("%-13s", "  --  ");
      else if (rem > 0)
        printf("%02ld:%02ld:%02ld     ", t / 3600, (t % 3600) / 60, t % 60);
      else
        printf("+%02ld:%02ld:%02ld!   ", t / 3600, (t % 3600) / 60, t % 60);
      printf("%s  ", (sel || over) ? "\033[0m" : "");
    }

  printf("\n------------------------------------\033[K\nView: [Q] Quit   [1-9/Left-Right] Floor   [Up-Down] Room   [S] Sort\033[K\nOptions: %s   [Enter] Select Room\033[K\n> Floor [%d] Room [%d]: ",
         act.occupied ? "[D] Check Out" : "[A] Check In ", state->currentFloor + 1, actIdx + 1);
  if (!act.occupied)
    printf("Available\033[K\n\033[J");
  else {
    printf("\n%s (%s) | %dhr @ %d | In: %.16s", act.guestName, act.contactNumber, act.stayHours, act.rate, ctime(&act.checkInTime));
    printf(" | Out: %.16s\033[K\n\033[J", ctime(&act.checkOutTime));
  }
  fflush(stdout);
}