#ifndef SCREEN_H
#define SCREEN_H

#include "viewHandling.h"

void setup(int *floors, int **floorSlots, Room ***rooms);
void display(const ViewState *state);

#endif