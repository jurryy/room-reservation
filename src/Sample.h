#ifndef SAMPLE_H
#define SAMPLE_H

#include "Database.h"
#include "Room.h"

// populates floors, rooms, and sales with sample demo data (pang testing lang kung kapoy mag type manually :>)
void seedSamples(int *floors, int **floorSlots, Room ***rooms, SaleRecord **sales, int *saleCount);

#endif