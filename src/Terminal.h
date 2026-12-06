#ifndef TERMINAL_H
#define TERMINAL_H

#include <stdio.h>

#define KEY_ESC 27
#define KEY_ARROW_UP 1001
#define KEY_ARROW_DOWN 1002
#define KEY_ARROW_LEFT 1003
#define KEY_ARROW_RIGHT 1004
#define KEY_F10 1010
#define KEY_ENTER 13
#define KEY_ENTER_LF 10

#define HOME_CURSOR() printf("\033[H")
#define MOVE_CURSOR(row, col) printf("\033[%d;%dH", (row), (col))
#define CLEAR_TO_EOL() printf("\033[K")
#define CLEAR_TO_END() printf("\033[J")
#define HIDE_CURSOR() printf("\033[?25l")
#define SHOW_CURSOR() printf("\033[?25h")
#define CLEAR_SCREEN() printf("\033[2J\033[H")
#define PREFSIZE() printf("\033[8;35;100t")

#ifdef _WIN32
#include <conio.h>

typedef struct {
  short X;
  short Y;
} COORD_WIN;
typedef struct {
  short Left;
  short Top;
  short Right;
  short Bottom;
} SMALL_RECT_WIN;
typedef struct {
  COORD_WIN dwSize;
  COORD_WIN dwCursorPosition;
  unsigned short wAttributes;
  SMALL_RECT_WIN srWindow;
  COORD_WIN dwMaximumWindowSize;
} CSBI_WIN;

__declspec(dllimport) void __stdcall Sleep(unsigned long dwMilliseconds);
__declspec(dllimport) void *__stdcall GetStdHandle(unsigned long nStdHandle);
__declspec(dllimport) int __stdcall GetConsoleScreenBufferInfo(void *hConsoleOutput, CSBI_WIN *lpConsoleScreenBufferInfo);

#define SLEEP_MS(ms) Sleep(ms)

static inline void getTerminalSize(int *rows, int *cols) {
  CSBI_WIN csbi;
  if (GetConsoleScreenBufferInfo(GetStdHandle((unsigned long)-11), &csbi)) {
    *cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    *rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
  } else {
    *rows = 24;
    *cols = 80;
  }
}

static inline int readKey() {
  if (!_kbhit())
    return 0;

  int ch = _getch();
  if (ch == 0 || ch == 224) {
    switch (_getch()) {
    case 72:
      return KEY_ARROW_UP;
    case 80:
      return KEY_ARROW_DOWN;
    case 75:
      return KEY_ARROW_LEFT;
    case 77:
      return KEY_ARROW_RIGHT;
    case 68:
      return KEY_F10;
    }
  }
  return ch;
}

#else
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

#define SLEEP_MS(ms) usleep((ms) * 1000)

static inline void getTerminalSize(int *rows, int *cols) {
  struct winsize w;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0 && w.ws_col > 0) {
    *rows = w.ws_row;
    *cols = w.ws_col;
  } else {
    *rows = 24;
    *cols = 80;
  }
}

static inline int readKey() {
  struct termios oldt, newt;
  tcgetattr(STDIN_FILENO, &oldt);
  newt = oldt;
  newt.c_lflag &= ~(ICANON | ECHO);
  tcsetattr(STDIN_FILENO, TCSANOW, &newt);

  fd_set fds;
  struct timeval tv = {0, 0};
  FD_ZERO(&fds);
  FD_SET(STDIN_FILENO, &fds);

  int ch = 0;
  if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0) {
    ch = getchar();
    if (ch == KEY_ESC) {
      FD_ZERO(&fds);
      FD_SET(STDIN_FILENO, &fds);
      struct timeval escTv = {0, 10000};
      if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &escTv) > 0 && getchar() == '[') {
        switch (getchar()) {
        case 'A':
          ch = KEY_ARROW_UP;
          break;
        case 'B':
          ch = KEY_ARROW_DOWN;
          break;
        case 'D':
          ch = KEY_ARROW_LEFT;
          break;
        case 'C':
          ch = KEY_ARROW_RIGHT;
          break;
        case '2':
          if (getchar() == '1' && getchar() == '~')
            ch = KEY_F10;
          break;
        }
      }
    }
  }

  tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
  return ch;
}
#endif

#endif