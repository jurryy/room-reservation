#ifndef VIEW_HANDLING_H
#define VIEW_HANDLING_H

#include "Room.h"

typedef enum {
  DEFAULT,
  CREATE_ROOM,
  UPDATE_ROOM,
  DELETE_ROOM,
} Action;

typedef struct {
  Room **rooms;
  int _running;
  int floors;
  int *slots;
  int currentFloor;
  int currentSlot;
  int sortMode;
  Action action;
  int formStep;
  int inputRate;
  char inputGuest[50];
  char inputContact[20];
  char inputStay[32];
  char statusMsg[80];
} ViewState;

void handleView(int ch, ViewState *state);

#endif