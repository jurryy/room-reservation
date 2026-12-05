#ifndef VIEW_HANDLING_H
#define VIEW_HANDLING_H

#include "Room.h"

typedef struct {
  Room **rooms;
  int _running;
  int floors;
  int *slots;
  int currentFloor;
  int currentSlot;
  int sortMode;
} ViewState;

void handleView(int ch, ViewState *state);

#endif