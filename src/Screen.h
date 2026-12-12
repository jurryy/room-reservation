#ifndef SCREEN_H
#define SCREEN_H

#include "viewHandling.h"

// renders the entire terminal UI frame for the current ViewState (login, admin tabs, or staff room grid)
void display(ViewState *state);

#endif