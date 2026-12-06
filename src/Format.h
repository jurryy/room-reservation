#ifndef FORMAT_H
#define FORMAT_H

#include <stddef.h>
#include <time.h>

void formatCountdown(long remSeconds, char *buf, size_t size);
void formatStayDuration(long totalSeconds, char *buf, size_t size);
void formatTimestamp(time_t timestamp, char *buf, size_t size);
void formatCurrency(int amount, char *buf, size_t size);

int isValidContact(const char *s);
long parseStayDuration(const char *str);
void appendChar(char *buf, size_t maxLen, int ch);
void popChar(char *buf);
void appendStayChar(char *buf, size_t maxLen, int ch);

#endif