#ifndef VIEW_HANDLING_H
#define VIEW_HANDLING_H

#include "Auth.h"
#include "Room.h"
#include "Sales.h"

// draws a 1-char scrollbar gutter cell when scr != 0
#define GUTTER(line, scr, s, e) ((scr) ? printf((line) >= (s) && (line) < (e) ? "\033[90m[\033[0m\033[7m \033[0m\033[90m]\033[0m " : "\033[90m[ ]\033[0m ") : 0)

#define MIN_STAY_SEC 3600L          // minimum allowed booking (1 hour)
#define MAX_STAY_SEC (90L * 86400L) // maximum allowed booking (90 days, di ni boarding house -_-)

// active UI screen or multi-step prompt state
typedef enum {
  EXIT,            // quit confirmation prompt
  LOGIN,           // login screen
  DEFAULT,         // staff main room grid
  OCCUPY_ROOM,     // staff check-in form (Guest -> Contact -> Stay)
  UPDATE_ROOM,     // staff update contact / extend stay form
  UNOCCUPY_ROOM,   // staff check-out confirmation prompt
  STAFF_LOGS,      // staff action log viewer
  ADMIN_MENU,      // admin dashboard
  ADMIN_RATE,      // admin room rate editor
  ADMIN_ADD_FLOOR, // admin add floor wizard (room count -> rate)
  ADMIN_DEL_FLOOR, // admin delete floor confirmation
  ADMIN_ADD_ROOM,  // admin add room rate prompt
  ADMIN_DEL_ROOM,  // admin delete room confirmation
  ADMIN_ADD_STAFF, // admin add staff wizard (name -> user -> pass)
  ADMIN_DEL_STAFF, // admin delete staff confirmation
  RESET_SYSTEM     // admin wipe database confirmation. use this incase mag libog si maam HAHAHAHA
} Action;

// central app state shared between handleView() and display()
typedef struct {
  Room **rooms;             // 2D dynamic array of rooms [floor][slot]
  int _running;             // main loop flag (1 = active, 0 = exit)
  int floors;               // total number of floors
  int *slots;               // room count per floor
  int currentFloor;         // selected 0-based floor index
  int currentSlot;          // selected 0-based visible room slot index
  int sortMode;             // 0 = Room #, 1 = Time Left ASC, 2 = Time Left DESC
  int viewMode;             // 0 = All, 1 = Available, 2 = Occupied
  Action action;            // current active screen or form prompt
  int adminTab;             // active admin tab (0 = Rooms, 1 = Floors, 2 = Staff, 3 = Logs)
  int staffSel;             // selected index in admin staff list
  int logScroll;            // scroll offset for action logs
  int formStep;             // current step in multi-step forms
  int inputRate;            // numeric buffer for rates & room counts
  char inputGuest[50];      // buffer for guest name (or staff name in admin)
  char inputContact[20];    // buffer for guest phone number
  char inputStay[32];       // buffer for stay duration input
  char statusMsg[80];       // inline error or status message
  SaleRecord *sales;        // dynamic array of completed checkout sales
  int saleCount;            // number of records in sales
  UserRole role;            // current logged-in role
  char staffName[30];       // logged-in user's full display name
  char loggedUser[15];      // logged-in user's username
  char inputUser[15];       // login or new staff username buffer
  char inputPass[PASS_LEN]; // login or new staff password buffer
} ViewState;

// handles a single keypress ch and updates ViewState & database accordingly
void handleView(int ch, ViewState *st);

#endif