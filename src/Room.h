#ifndef ROOM_H
#define ROOM_H

#include <time.h>

// single hotel room and its active booking state
typedef struct {
  int occupied;           // 1 for occupied | 0 if vacant
  int roomNumber;         // 1-based room number
  int floorNumber;        // 1-based floor number
  int rate;               // hourly rate in PHP
  long stayTime;          // booked duration in seconds
  time_t checkInTime;     // unix timestamp of check-in
  time_t checkOutTime;    // scheduled unix timestamp of check-out
  char guestName[50];     // guest full name
  char contactNumber[20]; // guest contact number
} Room;

// --- Room State Helpers ---

// builds and returns an initialized Room struct for a new check-in
Room createSessionRoom(int occupied, int roomNumber, int floorNumber, int rate, long stayTime, time_t checkInTime, time_t checkOutTime, const char *guestName, const char *contactNumber);

// updates an occupied room's contact number, rate, and remaining stay duration from now
void updateRoom(Room *rm, const char *contactNumber, int rate, long stayTime);

// clears guest info and marks room available (keeps floor, room number, and rate)
void checkOutRoom(Room *rm);

// --- Billing & Proration Calculations ---

// returns running billable seconds (booked stay + any overdue seconds; sets *overdueHours if provided)
long getBilledStaySeconds(const Room *rm, time_t now, int *overdueHours);

// returns running total cost in PHP based on booked + overdue hours
int getBilledTotal(const Room *rm, time_t now);

// returns final stay seconds at checkout: prorates actual elapsed time on early checkout (min 1h), or includes overdue if late :)
long getCheckoutStaySeconds(const Room *rm, time_t now, int *overdueHours);

// returns final checkout bill in PHP
int getCheckoutTotal(const Room *rm, time_t now);

#endif