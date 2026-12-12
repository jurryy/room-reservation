#ifndef FORMAT_H
#define FORMAT_H

#include <stddef.h>
#include <time.h>

// --- Display Formatters ---

// formats remaining seconds as HH:MM:SS or "OVERDUE Xh" if time is up
void formatCountdown(long remSeconds, char *buf, size_t size);

// formats duration seconds into readable units like "1d 3h 30m"
void formatStayDuration(long totalSeconds, char *buf, size_t size);

// formats unix timestamp into "MMM DD, YYYY HH:MM AM/PM"
void formatTimestamp(time_t timestamp, char *buf, size_t size);

// formats whole peso amount with commas like "1,500"
void formatCurrency(int amount, char *buf, size_t size);

// --- Input Parsers & Text Buffer Helpers ---

// validates PH mobile number format ("09XXXXXXXXX" or "+639XXXXXXXXX"); returns 1 if valid, 0 if di mao -_-
int isValidContact(const char *s);

// parses shorthand stay strings like "1d 2h 30m" or "45m" into seconds (returns -1 if invalid syntax)
long parseStayDuration(const char *str);

// appends a character to buf if length < maxLen - 1
void appendChar(char *buf, size_t maxLen, int ch);

// deletes the last character in buf (backspace helper)
void popChar(char *buf);

// appends only valid duration characters (digits, space, d, h, m) to buf
void appendStayChar(char *buf, size_t maxLen, int ch);

#endif