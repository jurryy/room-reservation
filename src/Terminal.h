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

// normalized key codes so Windows and Linux act the same :)
#define KEY_ESC 27
#define KEY_ENTER 13
#define KEY_ARROW_UP 1001
#define KEY_ARROW_DOWN 1002
#define KEY_ARROW_LEFT 1003
#define KEY_ARROW_RIGHT 1004

// ANSI escape shortcuts for cursor & screen control
#define HOME_CURSOR() printf("\033[H")
#define HIDE_CURSOR() printf("\033[?25l")
#define SHOW_CURSOR() printf("\033[?25h")
#define CLEAR_SCREEN() printf("\033[2J\033[H")

static int gMax = 0;
#ifdef _WIN32
static HWND gHwnd = NULL;
static WINDOWPLACEMENT gPrevPos = {sizeof(WINDOWPLACEMENT)};
#else
static struct termios gOrigTerm;
static int gRawMode = 0;

// restores original POSIX terminal echo/line settings on exit
static inline void resetRawMode(void) {
  if (gRawMode) {
    tcsetattr(0, TCSANOW, &gOrigTerm);
    gRawMode = 0;
  }
}

// switches POSIX terminal into non-blocking raw mode (no need to press Enter on every key)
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

// pauses execution for ms milliseconds
static inline void SLEEP_MS(int ms) {
#ifdef _WIN32
  Sleep(ms);
#else
  usleep(ms * 1000);
#endif
}

// reads a single raw byte from stdin (wait = 1 polls briefly for multi-byte arrow escape codes)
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

// reads one keypress and converts arrow sequences into KEY_ARROW_* constants (returns 0 if no key pressed)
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

// gets current terminal viewport size into *rows and *cols (defaults to 24x80)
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

// maximizes the terminal window on startup para nindot tan-awon :)
static inline void maximizeTerm(void) {
#ifdef _WIN32
  HWND _hwnd = GetConsoleWindow();
  if (_hwnd)
    ShowWindow(_hwnd, SW_MAXIMIZE);
  HWND _fg = GetForegroundWindow();
  if (_fg) {
    RECT _rc;
    GetWindowRect(_fg, &_rc);
    int _scrW = GetSystemMetrics(SM_CXSCREEN);
    int _scrH = GetSystemMetrics(SM_CYSCREEN);
    if ((_rc.right - _rc.left) < (_scrW - 40) || (_rc.bottom - _rc.top) < (_scrH - 80)) {
      ShowWindow(_fg, SW_MAXIMIZE);
      Sleep(30);
      GetWindowRect(_fg, &_rc);
      if ((_rc.right - _rc.left) < (_scrW - 40)) {
        keybd_event(VK_MENU, 0x38, 0, 0);
        keybd_event(VK_RETURN, 0x1C, 0, 0);
        keybd_event(VK_RETURN, 0x1C, KEYEVENTF_KEYUP, 0);
        keybd_event(VK_MENU, 0x38, KEYEVENTF_KEYUP, 0);
        Sleep(50);
      }
    }
  }
#else
  printf("\033[9;1t");
  fflush(stdout);
#endif
}

// restores terminal state and window placement before closing
static inline void restoreTerm(void) {
#ifndef _WIN32
  resetRawMode();
#endif
  if (!gMax)
    return;
#ifdef _WIN32
  if (gHwnd)
    SetWindowPlacement(gHwnd, &gPrevPos);
#else
  printf("\033[9;0t");
  fflush(stdout);
#endif
  gMax = 0;
}

#endif