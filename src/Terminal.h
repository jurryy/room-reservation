#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdio.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

#define KEY_ESC 27
#define KEY_ARROW_UP 1001
#define KEY_ARROW_DOWN 1002
#define KEY_ARROW_LEFT 1003
#define KEY_ARROW_RIGHT 1004
#define KEY_F10 1010
#define KEY_ENTER 13
#define KEY_ENTER_LF 10

#define HOME_CURSOR() printf("\033[H")
#define MOVE_CURSOR(r, c) printf("\033[%d;%dH", (r), (c))
#define CLEAR_TO_EOL() printf("\033[K")
#define CLEAR_TO_END() printf("\033[J")
#define HIDE_CURSOR() printf("\033[?25l")
#define SHOW_CURSOR() printf("\033[?25h")
#define CLEAR_SCREEN() printf("\033[2J\033[H")

static inline void SLEEP_MS(int ms) {
#ifdef _WIN32
  Sleep(ms);
#else
  usleep(ms * 1000);
#endif
}

static inline int rawByte(int wait) {
#ifdef _WIN32
  if (wait || _kbhit())
    return _getch();
  return -1;
#else
  struct termios old, tmp;
  tcgetattr(0, &old);
  tmp = old;
  tmp.c_lflag &= ~(ICANON | ECHO);
  tmp.c_cc[VMIN] = 0;
  tmp.c_cc[VTIME] = 0;
  if (wait)
    tmp.c_cc[VTIME] = 1;
  tcsetattr(0, TCSANOW, &tmp);
  unsigned char ch = 0;
  int ok = read(0, &ch, 1);
  tcsetattr(0, TCSANOW, &old);
  return ok == 1 ? ch : -1;
#endif
}

static inline int readKey(void) {
  int c = rawByte(0);
  if (c < 0)
    return 0;
  if (c == 0 || c == 224) {
    int k = rawByte(1);
    return k == 72 ? KEY_ARROW_UP : k == 80 ? KEY_ARROW_DOWN : k == 75 ? KEY_ARROW_LEFT : k == 77 ? KEY_ARROW_RIGHT : k == 68 ? KEY_F10 : 0;
  }
  if (c == KEY_ESC) {
    int s0 = rawByte(1);
    if (s0 != '[' && s0 != 'O')
      return KEY_ESC;
    int s1 = rawByte(1);
    if (s1 == '2' && rawByte(1) == '1' && rawByte(1) == '~')
      return KEY_F10;
    return s1 == 'A' ? KEY_ARROW_UP : s1 == 'B' ? KEY_ARROW_DOWN : s1 == 'D' ? KEY_ARROW_LEFT : s1 == 'C' ? KEY_ARROW_RIGHT : KEY_ESC;
  }
  return c;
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

#ifdef _WIN32
static HWND gTermHwnd = NULL;
#endif
static int gWasMaximized = 0;
static inline void maximizeTerm(const int *floorSlots, int floors) {
  int maxRooms = 0;
  for (int i = 0; i < floors; i++)
    if (floorSlots[i] > maxRooms)
      maxRooms = floorSlots[i];
  int neededRows = maxRooms + 14;
  int neededCols = floors * 20 + 6;
  if (neededCols < 100)
    neededCols = 100;
  int rows = 0, cols = 0;
  getTerminalSize(&rows, &cols);
  if (rows >= neededRows && cols >= neededCols)
    return;
  gWasMaximized = 1;
#ifdef _WIN32
  gTermHwnd = GetForegroundWindow();
  if (gTermHwnd)
    ShowWindow(gTermHwnd, SW_MAXIMIZE);
#else
  printf("\033[9;1t");
  fflush(stdout);
#endif
}

static inline void restoreTerm(void) {
  if (!gWasMaximized)
    return;
#ifdef _WIN32
  if (gTermHwnd)
    ShowWindow(gTermHwnd, SW_RESTORE);
#else
  printf("\033[9;0t");
  fflush(stdout);
#endif
}

#endif