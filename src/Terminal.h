#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdio.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

#define KEY_ESC 27
#define KEY_ENTER 13
#define KEY_ARROW_UP 1001
#define KEY_ARROW_DOWN 1002
#define KEY_ARROW_LEFT 1003
#define KEY_ARROW_RIGHT 1004

#define HOME_CURSOR() printf("\033[H")
#define HIDE_CURSOR() printf("\033[?25l")
#define SHOW_CURSOR() printf("\033[?25h")
#define CLEAR_SCREEN() printf("\033[2J\033[H")

static int gMaximized = 0;
#ifdef _WIN32
static HWND gTermHwnd = NULL;
static WINDOWPLACEMENT gPrevPos = {sizeof(WINDOWPLACEMENT)};
#else
static struct termios gOrigTerm;
static int gRawMode = 0;

static inline void resetRawMode(void) {
  if (gRawMode) {
    tcsetattr(0, TCSANOW, &gOrigTerm);
    gRawMode = 0;
  }
}

static inline void ensureRawMode(void) {
  if (gRawMode)
    return;
  tcgetattr(0, &gOrigTerm);
  struct termios raw = gOrigTerm;
  raw.c_lflag &= ~(ICANON | ECHO);
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 0;
  tcsetattr(0, TCSANOW, &raw);
  atexit(resetRawMode);
  gRawMode = 1;
}
#endif

static inline void SLEEP_MS(int ms) {
#ifdef _WIN32
  Sleep(ms);
#else
  usleep(ms * 1000);
#endif
}

static inline int rawByte(int wait) {
#ifdef _WIN32
  for (int i = 0; i <= (wait ? 10 : 0); i++) {
    if (_kbhit())
      return _getch();
    if (wait)
      Sleep(2);
  }
  return -1;
#else
  ensureRawMode();
  for (int i = 0; i <= (wait ? 10 : 0); i++) {
    unsigned char ch = 0;
    if (read(0, &ch, 1) == 1)
      return ch;
    if (wait)
      usleep(2000);
  }
  return -1;
#endif
}

// Translate single keys and multi byte arrow sequences into unified key codes. Cross platform yo!
static inline int readKey(void) {
  int c = rawByte(0);
  if (c < 0)
    return 0;

#ifdef _WIN32
  if (c == 0 || c == 224) {
    switch (rawByte(1)) {
    case 72:
      return KEY_ARROW_UP;
    case 80:
      return KEY_ARROW_DOWN;
    case 75:
      return KEY_ARROW_LEFT;
    case 77:
      return KEY_ARROW_RIGHT;
    default:
      return 0;
    }
  }
  return c;
#else
  if (c == KEY_ESC) {
    int next = rawByte(1);
    if (next != '[' && next != 'O')
      return KEY_ESC;
    switch (rawByte(1)) {
    case 'A':
      return KEY_ARROW_UP;
    case 'B':
      return KEY_ARROW_DOWN;
    case 'C':
      return KEY_ARROW_RIGHT;
    case 'D':
      return KEY_ARROW_LEFT;
    default:
      return KEY_ESC;
    }
  }
  return c;
#endif
}

static inline void getTerminalSize(int *rows, int *cols) {
  *rows = 24;
  *cols = 80;
#ifdef _WIN32
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
    *cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    *rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
  }
#else
  struct winsize w;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0 && w.ws_col > 0) {
    *rows = w.ws_row;
    *cols = w.ws_col;
  }
#endif
}

static inline void maximizeTerm(const int *floorSlots, int floors) {
  (void)floorSlots;
  (void)floors;
#ifdef _WIN32
  HWND hwnd = GetForegroundWindow();
  if (!hwnd)
    hwnd = GetConsoleWindow();
  if (hwnd) {
    if (!gMaximized) {
      gTermHwnd = hwnd;
      gPrevPos.length = sizeof(WINDOWPLACEMENT);
      GetWindowPlacement(hwnd, &gPrevPos);
    }
    ShowWindow(hwnd, SW_MAXIMIZE);
    gMaximized = 1;
  }
#else
  int maxR = 0;
  for (int i = 0; i < floors; i++)
    if (floorSlots[i] > maxR)
      maxR = floorSlots[i];
  int cols = floors * 20 + 2;
  int rows = maxR + 17;
  printf("\033[8;%d;%dt", rows < 28 ? 28 : rows, cols < 70 ? 70 : cols);
  fflush(stdout);
  gMaximized = 1;
#endif
}

static inline void restoreTerm(void) {
#ifndef _WIN32
  resetRawMode();
#endif
  if (!gMaximized)
    return;
#ifdef _WIN32
  if (gTermHwnd)
    SetWindowPlacement(gTermHwnd, &gPrevPos);
#else
  printf("\033[9;0t");
  fflush(stdout);
#endif
  gMaximized = 0;
}

#endif