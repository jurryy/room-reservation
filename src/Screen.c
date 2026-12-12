#include "Screen.h"
#include "Auth.h"
#include "Database.h"
#include "Format.h"
#include "Log.h"
#include "Room.h"
#include "Sales.h"
#include "Sort.h"
#include "Terminal.h"
#include "viewHandling.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int safeRate(const Room *r) {
  if (!r || r->rate < 0)
    return 0;
  return r->rate;
}

static void printScrollGutter(int line, int bodyH, int scrollable, int thumbStart, int thumbEnd) {
  (void)bodyH;
  if (!scrollable)
    return;
  if (line >= thumbStart && line < thumbEnd)
    printf("\033[90m[\033[0m\033[7m \033[0m\033[90m]\033[0m ");
  else
    printf("\033[90m[ ]\033[0m ");
}

static void renderLogList(ViewState *st, int bodyH, int isAdminView) {
  if (bodyH < 5)
    bodyH = 5;

  LogRecord *raw = NULL;
  int rawCount = 0;
  getLogs(&raw, &rawCount);

  LogRecord *logs = NULL;
  int count = 0;
  if (rawCount > 0) {
    logs = malloc((size_t)rawCount * sizeof(LogRecord));
    if (logs) {
      for (int i = 0; i < rawCount; i++) {
        if (!isAdminView && raw[i].category == LOG_ADMIN)
          continue;
        logs[count++] = raw[i];
      }
    }
  }
  free(raw);

  if (count == 0) {
    printf("  (No action logs recorded yet)\033[K\n");
    for (int line = 1; line < bodyH; line++)
      printf("\033[K\n");
    free(logs);
    return;
  }

  int maxLines = count * 8;
  char (*lines)[128] = calloc((size_t)maxLines, sizeof(*lines));
  if (!lines) {
    free(logs);
    return;
  }

  int totalLines = 0;
  for (int i = count - 1; i >= 0; i--) {
    LogRecord *r = &logs[i];
    char ts[32] = "";
    strftime(ts, sizeof(ts), "%b %d, %Y %I:%M:%S %p", localtime(&r->timestamp));
    snprintf(lines[totalLines++], 128, "[%s] %s by <%s>", ts, r->title, r->actor);
    if (r->hasDetails) {
      char durStr[24], rateStr[16], totStr[16], inStr[24], outStr[24];
      formatStayDuration(r->staySec, durStr, sizeof(durStr));
      formatCurrency(r->rate, rateStr, sizeof(rateStr));
      formatCurrency(r->totalCost, totStr, sizeof(totStr));
      formatTimestamp(r->checkIn, inStr, sizeof(inStr));
      formatTimestamp(r->checkOut, outStr, sizeof(outStr));
      snprintf(lines[totalLines++], 128, "    Guest Name: %s", r->guest);
      snprintf(lines[totalLines++], 128, "    Contact No: %s", r->contact);
      snprintf(lines[totalLines++], 128, "    Total Hours: %s", durStr);
      snprintf(lines[totalLines++], 128, "    Rate: %s/hr (Total: %s)", rateStr, totStr);
      snprintf(lines[totalLines++], 128, "    Checked In: %s", inStr);
      snprintf(lines[totalLines++], 128, "    Checked Out: %s", outStr);
    }
    if (i > 0)
      lines[totalLines++][0] = '\0';
  }
  free(logs);

  int maxScroll = totalLines > bodyH ? totalLines - bodyH : 0;
  if (st->logScroll > maxScroll)
    st->logScroll = maxScroll;
  if (st->logScroll < 0)
    st->logScroll = 0;
  int scrollable = (totalLines > bodyH);
  int thumbH = bodyH, thumbStart = 0;
  if (scrollable) {
    thumbH = (bodyH * bodyH) / totalLines;
    if (thumbH < 1)
      thumbH = 1;
    if (thumbH > bodyH)
      thumbH = bodyH;
    if (maxScroll > 0)
      thumbStart = (st->logScroll * (bodyH - thumbH)) / maxScroll;
  }
  int thumbEnd = thumbStart + thumbH;

  int vis = totalLines - st->logScroll < bodyH ? totalLines - st->logScroll : bodyH;
  int line = 0;
  for (int i = 0; i < vis; i++) {
    printScrollGutter(line++, bodyH, scrollable, thumbStart, thumbEnd);
    printf("%s\033[K\n", lines[st->logScroll + i]);
  }

  while (line < bodyH) {
    printScrollGutter(line++, bodyH, scrollable, thumbStart, thumbEnd);
    printf("\033[K\n");
  }

  free(lines);
}

static void renderFloorGrid(ViewState *st, int rows, int cols, int reservedLines, const int *visSlots, int order[10][20], time_t now, int rateMode) {
  static int topFloor = 0;
  int bodyH = rows - reservedLines;
  if (bodyH < 5)
    bodyH = 5;
  int visFloors[10];
  int visFloorCnt = 0;
  int selVisIdx = 0;
  for (int f = 0; f < st->floors; f++) {
    if (visSlots[f] > 0) {
      if (f == st->currentFloor)
        selVisIdx = visFloorCnt;
      visFloors[visFloorCnt++] = f;
    }
  }

  if (visFloorCnt == 0) {
    printf("  No rooms match the current view filter.\033[K\n");
    for (int line = 1; line < bodyH; line++)
      printf("\033[K\n");
    return;
  }

  int perRow = cols / 19;
  if (perRow < 1)
    perRow = 1;
  if (perRow > 20)
    perRow = 20;
  int totNeed = 0;
  for (int i = 0; i < visFloorCnt; i++) {
    int _f = visFloors[i];
    int _rRows = (visSlots[_f] + perRow - 1) / perRow;
    totNeed += (_rRows < 1 ? 1 : _rRows) + 2;
  }

  int scrollable = (totNeed > bodyH);
  if (scrollable) {
    perRow = (cols - 4) / 19;
    if (perRow < 1)
      perRow = 1;
    if (perRow > 20)
      perRow = 20;
  }

  if (topFloor >= visFloorCnt)
    topFloor = 0;
  if (selVisIdx < topFloor)
    topFloor = selVisIdx;

  while (topFloor < selVisIdx) {
    int _used = 0, _i = topFloor;
    while (_i < visFloorCnt) {
      int _f = visFloors[_i];
      int _rRows = (visSlots[_f] + perRow - 1) / perRow;
      int _sec = (_rRows < 1 ? 1 : _rRows) + 2;
      if (_i > topFloor && _used + _sec > bodyH)
        break;
      _used += _sec;
      _i++;
    }
    if (selVisIdx < _i)
      break;
    topFloor++;
  }

  while (topFloor > 0) {
    int _pf = visFloors[topFloor - 1];
    int _pRows = (visSlots[_pf] + perRow - 1) / perRow;
    int _used = (_pRows < 1 ? 1 : _pRows) + 2;
    int _i = topFloor;
    while (_i < visFloorCnt) {
      int _f = visFloors[_i];
      int _rRows = (visSlots[_f] + perRow - 1) / perRow;
      int _sec = (_rRows < 1 ? 1 : _rRows) + 2;
      if (_used + _sec > bodyH)
        break;
      _used += _sec;
      _i++;
    }
    if (_i == visFloorCnt && _used <= bodyH)
      topFloor--;
    else
      break;
  }

  int usedLines = 0, botFloor = topFloor;
  while (botFloor < visFloorCnt) {
    int _f = visFloors[botFloor];
    int _rRows = (visSlots[_f] + perRow - 1) / perRow;
    int _sec = (_rRows < 1 ? 1 : _rRows) + 2;
    if (botFloor > topFloor && usedLines + _sec > bodyH)
      break;
    usedLines += _sec;
    botFloor++;
  }

  scrollable = (topFloor > 0 || botFloor < visFloorCnt);
  int thumbH = bodyH, thumbStart = 0;
  if (scrollable && visFloorCnt > 0) {
    int _vis = botFloor - topFloor;
    if (_vis < 1)
      _vis = 1;
    thumbH = (bodyH * _vis) / visFloorCnt;
    if (thumbH < 1)
      thumbH = 1;
    if (thumbH > bodyH)
      thumbH = bodyH;
    int _maxTop = visFloorCnt - _vis;
    if (_maxTop > 0)
      thumbStart = (topFloor * (bodyH - thumbH)) / _maxTop;
  }
  int thumbEnd = thumbStart + thumbH;
  int line = 0;

  for (int i = topFloor; i < botFloor; i++) {
    int f = visFloors[i];
    printScrollGutter(line++, bodyH, scrollable, thumbStart, thumbEnd);
    printf("--- Floor %d ---\033[K\n", f + 1);

    int tot = visSlots[f];
    for (int rStart = 0; rStart < tot; rStart += perRow) {
      printScrollGutter(line++, bodyH, scrollable, thumbStart, thumbEnd);
      int rCnt = tot - rStart < perRow ? tot - rStart : perRow;
      for (int c = 0; c < rCnt; c++) {
        int slot = rStart + c;
        int rIdx = order ? order[f][slot] : slot;
        int isSel = (f == st->currentFloor && slot == st->currentSlot);
        Room r = st->rooms[f][rIdx];

        char cell[20];
        const char *col = "";
        const char *rst = "";
        if (rateMode) {
          snprintf(cell, sizeof(cell), "%d/hr", safeRate(&r));
          col = isSel ? (r.occupied ? "\033[48;5;208;30m" : "\033[7m") : (r.occupied ? "\033[38;5;208m" : "");
          rst = (isSel || r.occupied) ? "\033[0m" : "";
        } else {
          long rem = r.occupied ? (long)difftime(r.checkOutTime, now) : 0;
          int isOver = r.occupied && rem <= 0;
          if (!r.occupied)
            snprintf(cell, sizeof(cell), "%d/hr", safeRate(&r));
          else
            formatCountdown(rem, cell, sizeof(cell));
          col = isSel ? (isOver ? "\033[48;5;214;30m" : "\033[7m") : (isOver ? "\033[38;5;214m" : "");
          rst = (isSel || isOver) ? "\033[0m" : "";
        }

        printf("%s[%2d] %-12.12s%s", col, rIdx + 1, cell, rst);
        if (c < rCnt - 1)
          printf("  ");
      }
      printf("\033[K\n");
    }

    printScrollGutter(line++, bodyH, scrollable, thumbStart, thumbEnd);
    printf("\033[K\n");
  }

  while (line < bodyH) {
    printScrollGutter(line++, bodyH, scrollable, thumbStart, thumbEnd);
    printf("\033[K\n");
  }
}

static void showAdmin(ViewState *st, int rows, int cols) {
  HOME_CURSOR();
  printf("=== SYSTEM SETTINGS (%s - Admin) ===\033[K\n", st->staffName);
  printf("Tabs: %s[1] Rooms & Rates%s   %s[2] Floors%s   %s[3] Staff Accounts%s   %s[4] Logs%s\033[K\n", st->adminTab == 0 ? "\033[7m" : "", st->adminTab == 0 ? "\033[0m" : "", st->adminTab == 1 ? "\033[7m" : "",
         st->adminTab == 1 ? "\033[0m" : "", st->adminTab == 2 ? "\033[7m" : "", st->adminTab == 2 ? "\033[0m" : "", st->adminTab == 3 ? "\033[7m" : "", st->adminTab == 3 ? "\033[0m" : "");
  printf("--------------------------------------------------------------------------------\033[K\n");

  if (st->adminTab == 0) {
    if (st->floors <= 0 || !st->rooms || !st->slots) {
      printf("\033[K\n  No floors configured yet. Switch to [2] Floors and press [A] to add a floor.\033[K\n\033[K\n");
      printf("[Q] Quit   [P] Reset System\033[K\n");
      printf("--------------------------------------------------------------------------------\033[K\n");
    } else {
      printf("Legend: \033[48;5;208;30m   \033[0m Occupied   [  ] Available\033[K\n");
      renderFloorGrid(st, rows, cols, 13, st->slots, NULL, 0, 1);

      Room _sel = st->rooms[st->currentFloor][st->currentSlot];
      char _rateStr[16];
      formatCurrency(safeRate(&_sel), _rateStr, sizeof(_rateStr));
      if (st->action != ADMIN_MENU)
        printf("[ESC] Cancel   [Enter] Confirm\033[K\n");
      else
        printf("[Q] Quit   [P] Reset System   [Enter] Set Rate   [A] Add Room   [D] Remove Room\033[K\n");
      printf("--------------------------------------------------------------------------------\033[K\n");
      printf("> Floor [%d] Room [%d]: %s/hr (%s)\033[K\n", st->currentFloor + 1, st->currentSlot + 1, _rateStr, _sel.occupied ? "Occupied" : "Available");

      if (st->action == ADMIN_RATE) {
        char _inRate[16];
        formatCurrency(st->inputRate, _inRate, sizeof(_inRate));
        printf("\tNew Hourly Rate (0-10,000) *: %s\033[K\n", _inRate);
      } else if (st->action == ADMIN_ADD_ROOM) {
        char _inRate[16];
        formatCurrency(st->inputRate, _inRate, sizeof(_inRate));
        printf("\tNew Room [%d] Hourly Rate (0-10,000) *: %s\033[K\n", st->slots[st->currentFloor] + 1, _inRate);
      } else if (st->action == ADMIN_DEL_ROOM) {
        if (st->formStep == 0)
          printf("\tConfirm Delete Room [%d] on Floor [%d]? [Y/N]\033[K\n", st->currentSlot + 1, st->currentFloor + 1);
        else
          printf("\t\033[91m!! Room is OCCUPIED by %s! Do you still want to remove? [Y/N]\033[0m\033[K\n", _sel.guestName);
      }
    }
  } else if (st->adminTab == 1) {
    printf("\033[K\nBuilding Floors (%d/10)\033[K\n\033[K\n", st->floors);
    if (st->floors == 0)
      printf("  (No floors yet)\033[K\n");
    for (int f = 0; f < st->floors; f++) {
      int _occ = 0;
      for (int r = 0; r < st->slots[f]; r++)
        if (st->rooms[f][r].occupied)
          _occ++;
      int _sel = (f == st->currentFloor);
      printf("  %sFloor %2d: %2d rooms (%d occupied)%s\033[K\n", _sel ? "\033[7m" : "", f + 1, st->slots[f], _occ, _sel ? "\033[0m" : "");
    }
    printf("\033[K\n[Q] Quit   [P] Reset System   [A] Add Floor   [D] Remove Floor\033[K\n");
    printf("--------------------------------------------------------------------------------\033[K\n");

    if (st->action == ADMIN_ADD_FLOOR) {
      if (st->formStep == 0)
        printf("> New Floor [%d] Room Count (1-20) *: %d\033[K\n", st->floors + 1, st->inputRate);
      else {
        char _rateStr[16];
        formatCurrency(st->inputRate, _rateStr, sizeof(_rateStr));
        printf("> New Floor [%d] (%d rooms) Default Rate *: %s\033[K\n", st->floors + 1, st->formStep, _rateStr);
      }
    } else if (st->action == ADMIN_DEL_FLOOR && st->floors > 0)
      printf("> Confirm Remove Floor [%d]? [Y/N]\033[K\n", st->currentFloor + 1);
  } else if (st->adminTab == 2) {
    Staff *_list = NULL;
    int _cnt = 0;
    loadStaff(&_list, &_cnt);

    printf("\033[K\nStaff Accounts (%d saved)\033[K\n\033[K\n", _cnt);
    if (_cnt == 0)
      printf("  (No custom staff accounts yet)\033[K\n");
    for (int i = 0; i < _cnt; i++) {
      int _sel = (i == st->staffSel);
      printf("  %s[%2d] %-28.28s (@%s)%s\033[K\n", _sel ? "\033[7m" : "", i + 1, _list[i].name, _list[i].user, _sel ? "\033[0m" : "");
    }
    printf("\033[K\n[Q] Quit   [P] Reset System   [A] Add Staff   [D] Delete Staff\033[K\n");
    printf("--------------------------------------------------------------------------------\033[K\n");

    if (st->action == ADMIN_ADD_STAFF) {
      char _mask[PASS_LEN];
      int _pLen = (int)strlen(st->inputPass);
      for (int i = 0; i < _pLen; i++)
        _mask[i] = '*';
      _mask[_pLen] = '\0';

      printf("> New Staff Account\033[K\n");
      printf("\tFull Name%s: %s\033[K\n", st->formStep == 0 ? " *" : "", st->inputGuest);
      if (st->formStep >= 1)
        printf("\tUsername%s: %s\033[K\n", st->formStep == 1 ? " *" : "", st->inputUser);
      if (st->formStep >= 2)
        printf("\tPassword%s: %s\033[K\n", st->formStep == 2 ? " *" : "", _mask);
    } else if (st->action == ADMIN_DEL_STAFF && _cnt > 0 && st->staffSel < _cnt)
      printf("> Confirm Delete Staff %s (@%s)? [Y/N]\033[K\n", _list[st->staffSel].name, _list[st->staffSel].user);
    free(_list);
  } else if (st->adminTab == 3) {
    printf("Action Logs (Latest First)\033[K\n");
    renderLogList(st, rows - 8, 1);
    printf("--------------------------------------------------------------------------------\033[K\n");
    printf("[Q] Quit   [P] Reset System   [Up/Down] Scroll\033[K\n");
  }

  if (st->action == RESET_SYSTEM)
    printf("\t\033[91mConfirm Reset Entire System (Floors, Rooms & Sales)? [Y/N]\033[0m\033[K\n");
  if (st->statusMsg[0] != '\0')
    printf("\t\033[91m!! %s\033[0m\033[K\n", st->statusMsg);
  printf("\033[J");
  fflush(stdout);
}

void display(ViewState *st) {
  static int lastRows = 0, lastCols = 0;
  int rows, cols;
  int order[10][20];
  int visSlots[10] = {0};

  getTerminalSize(&rows, &cols);
  if (rows != lastRows || cols != lastCols) {
    lastRows = rows;
    lastCols = cols;
    CLEAR_SCREEN();
  }

  if (st->action == LOGIN) {
    char mask[PASS_LEN];
    int pLen = (int)strlen(st->inputPass);
    for (int i = 0; i < pLen; i++)
      mask[i] = '*';
    mask[pLen] = '\0';

    HOME_CURSOR();
    printf("\n\n=============== SYSTEM LOGIN ===============\033[K\n");
    printf("  [Enter] Next/Login    [ESC] %s\033[K\n\033[K\n", st->formStep == 1 ? "Back" : "Quit");
    if (st->statusMsg[0] != '\0')
      printf("  \033[91m!! %s\033[0m\033[K\n\033[K\n", st->statusMsg);

    printf("  Username%s: %s\033[K\n", st->formStep == 0 ? " *" : "", st->inputUser);
    if (st->formStep >= 1)
      printf("  Password%s: %s\033[K\n", st->formStep == 1 ? " *" : "", mask);
    printf("\033[J");
    fflush(stdout);
    return;
  }

  if (st->action == EXIT) {
    CLEAR_SCREEN();
    printf("\033[K\n\tClose Program? [Y/N]\033[K\n\033[J");
    fflush(stdout);
    return;
  }

  if (st->role == ROLE_ADMIN) {
    showAdmin(st, rows, cols);
    return;
  }

  if (!st->rooms || !st->slots || st->floors <= 0)
    return;

  // Staff Action Logs View (Triggered via hidden [L] hotkey)
  if (st->action == STAFF_LOGS) {
    time_t now = time(NULL);
    char clockStr[32];
    strftime(clockStr, sizeof(clockStr), "%b %d, %Y %I:%M:%S %p", localtime(&now));

    HOME_CURSOR();
    printf("=== %s === | %s (Staff) | Action Logs\033[K\n", clockStr, st->staffName);
    printf("--------------------------------------------------------------------\033[K\n");
    renderLogList(st, rows - 6, 0);
    printf("--------------------------------------------------------------------\033[K\n");
    printf("[Q] Quit    [ESC / L] Back to Rooms    [Up/Down] Scroll\033[K\n");
    printf("\033[J");
    fflush(stdout);
    return;
  }

  // Staff Front-Desk Operations View
  time_t now = time(NULL);
  int _effSort = (st->viewMode == 1) ? 0 : st->sortMode;
  for (int f = 0; f < st->floors; f++)
    visSlots[f] = sortFloor(st->rooms[f], st->slots[f], _effSort, st->viewMode, now, order[f]);

  const char *sortNames[] = {"Room", "Time Left (ASC)", "Time Left (DESC)"};
  const char *viewNames[] = {"All", "Available", "Occupied"};
  int _curVis = visSlots[st->currentFloor];
  int selIdx = _curVis > 0 ? order[st->currentFloor][st->currentSlot] : -1;

  char salesTop[128], salesBot[128], clockStr[32];
  int boxW = 0;
  formatSalesBox(st->sales, st->saleCount, salesTop, sizeof(salesTop), salesBot, sizeof(salesBot), &boxW);
  strftime(clockStr, sizeof(clockStr), "%b %d, %Y %I:%M:%S %p", localtime(&now));

  HOME_CURSOR();
  printf("=== %s === | %s (Staff)\033[K\n", clockStr, st->staffName);
  printf("+%.*s+\033[K\n", boxW - 2, "----------------------------------------------------------------------------------------");
  printf("%s\033[K\n", salesTop);
  printf("%s\033[K\n", salesBot);
  printf("+%.*s+\033[K\n", boxW - 2, "----------------------------------------------------------------------------------------");
  if (st->viewMode == 1)
    printf("\tView: %s\033[K\n\033[K\n", viewNames[st->viewMode]);
  else
    printf("\tView: %s | Sort: %s\033[K\n\033[K\n", viewNames[st->viewMode], sortNames[_effSort]);
  renderFloorGrid(st, rows, cols, 18, visSlots, order, now, 0);

  if (st->viewMode == 1)
    printf("[Q] Quit    [1-9] Floor    [Arrow] Navigate    [V] View\033[K");
  else
    printf("[Q] Quit    [1-9] Floor    [Arrow] Navigate    [V] View    [S] Sort\033[K");
  if (st->action != DEFAULT)
    printf("\n[ESC] Cancel    [Enter] Next/Confirm\033[K");
  else if (selIdx < 0)
    printf("\n\033[K");
  else if (!st->rooms[st->currentFloor][selIdx].occupied)
    printf("\n[Enter] Occupy Room\033[K");
  else
    printf("\n[Enter] Update    [D] Unoccupy Room\033[K");
  printf("\n------------------------------------\033[K\n");
  if (selIdx < 0) {
    printf("> No rooms match view (%s)\033[K\n\033[J", viewNames[st->viewMode]);
    fflush(stdout);
    return;
  }

  Room selRoom = st->rooms[st->currentFloor][selIdx];
  int roomRate = safeRate(&selRoom);
  printf("> Floor [%d] Room [%d]: \033[K", st->currentFloor + 1, selIdx + 1);
  if (st->action == OCCUPY_ROOM) {
    char rateStr[16];
    formatCurrency(roomRate, rateStr, sizeof(rateStr));
    printf("Occupy Room\033[K\n");
    printf("\tGuest Name%s: %s\033[K", st->formStep == 0 ? " *" : "", st->inputGuest);
    if (st->formStep >= 1)
      printf("\n\tContact No%s: %s\033[K", st->formStep == 1 ? " *" : "", st->inputContact);
    if (st->formStep >= 2) {
      printf("\n\tHourly Rate: %s/hr\033[K", rateStr);
      printf("\n\tStay Time (e.g. 3h 55m) *: %s\033[K", st->inputStay);
    }
    if (st->statusMsg[0] != '\0')
      printf("\n\t\033[91m!! %s\033[0m\033[K", st->statusMsg);
    printf("\033[J");
  } else if (st->action == UPDATE_ROOM) {
    char rateStr[16];
    formatCurrency(roomRate, rateStr, sizeof(rateStr));
    printf("Update Stay (%s)\033[K\n", selRoom.guestName);
    printf("\tContact No%s: %s\033[K", st->formStep == 0 ? " *" : "", st->inputContact);
    if (st->formStep >= 1) {
      printf("\n\tHourly Rate: %s/hr\033[K", rateStr);
      printf("\n\tAdd Stay Time (e.g. 2h, 30m): %s\033[K", st->inputStay);
    }
    if (st->statusMsg[0] != '\0')
      printf("\n\t\033[91m!! %s\033[0m\033[K", st->statusMsg);
    printf("\033[J");
  } else if (st->action == UNOCCUPY_ROOM) {
    char durStr[24], totStr[16];
    int overHrs = 0;
    selRoom.rate = roomRate;
    long billedSec = getCheckoutStaySeconds(&selRoom, now, &overHrs);
    int totCost = getCheckoutTotal(&selRoom, now);
    formatStayDuration(billedSec, durStr, sizeof(durStr));
    formatCurrency(totCost, totStr, sizeof(totStr));
    printf("Unoccupy Room\033[K\n\tConfirm Unoccupy Room for %s (%s - Total: %s)? [Y/N]\033[K\n\033[J", selRoom.guestName, durStr, totStr);
  } else if (!selRoom.occupied) {
    char rateStr[16];
    formatCurrency(roomRate, rateStr, sizeof(rateStr));
    printf("Available (%s/hr)\033[K\n\033[J", rateStr);
  } else {
    char durStr[24], rateStr[16], totStr[16], inStr[24], outStr[24];
    int overHrs = 0;
    selRoom.rate = roomRate;
    long billedSec = getBilledStaySeconds(&selRoom, now, &overHrs);
    int totCost = getBilledTotal(&selRoom, now);
    formatStayDuration(billedSec, durStr, sizeof(durStr));
    formatCurrency(roomRate, rateStr, sizeof(rateStr));
    formatCurrency(totCost, totStr, sizeof(totStr));
    formatTimestamp(selRoom.checkInTime, inStr, sizeof(inStr));
    formatTimestamp(selRoom.checkOutTime, outStr, sizeof(outStr));
    printf("%s (%s)\033[K\n", selRoom.guestName, selRoom.contactNumber);
    if (overHrs > 0)
      printf("\t\033[91mRate: %s @ %s = %s (+%dh overdue)\033[0m\033[K\n", durStr, rateStr, totStr, overHrs);
    else
      printf("\tRate: %s @ %s = %s\033[K\n", durStr, rateStr, totStr);
    printf("\tIn: %s\033[K\n\tOut: %s\033[K\n\033[J", inStr, outStr);
  }
  fflush(stdout);
}