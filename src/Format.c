#include "Format.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void formatCountdown(long remSeconds, char *buf, size_t size) {
  long t = remSeconds < 0 ? -remSeconds : remSeconds;
  long d = t / 86400;
  long h = (t % 86400) / 3600;
  long m = (t % 3600) / 60;
  long s = t % 60;

  if (remSeconds > 0 && d > 0)
    snprintf(buf, size, "%ldd %02ld:%02ld:%02ld", d, h, m, s);
  else if (remSeconds > 0)
    snprintf(buf, size, "%02ld:%02ld:%02ld", h, m, s);
  else if (d > 0)
    snprintf(buf, size, "+%ldd %02ld:%02ld:%02ld!", d, h, m, s);
  else
    snprintf(buf, size, "+%02ld:%02ld:%02ld!", h, m, s);
}

void formatStayDuration(long totalSeconds, char *buf, size_t size) {
  long d = totalSeconds / 86400;
  long h = (totalSeconds % 86400) / 3600;
  long m = (totalSeconds % 3600) / 60;
  if (d > 0 && h > 0 && m > 0)
    snprintf(buf, size, "%ldd %ldh %ldm", d, h, m);
  else if (d > 0 && h > 0)
    snprintf(buf, size, "%ldd %ldh", d, h);
  else if (d > 0 && m > 0)
    snprintf(buf, size, "%ldd %ldm", d, m);
  else if (d > 0)
    snprintf(buf, size, "%ldd", d);
  else if (h > 0 && m > 0)
    snprintf(buf, size, "%ldh %ldm", h, m);
  else if (h > 0)
    snprintf(buf, size, "%ldh", h);
  else
    snprintf(buf, size, "%ldm", m > 0 ? m : 1);
}

void formatTimestamp(time_t timestamp, char *buf, size_t size) {
  struct tm *tmInfo = localtime(&timestamp);
  if (!tmInfo) {
    snprintf(buf, size, "N/A");
    return;
  }
  strftime(buf, size, "%b %d, %Y %I:%M %p", tmInfo);
}

void formatCurrency(int amount, char *buf, size_t size) {
  if (amount >= 1000000)
    snprintf(buf, size, "%d,%03d,%03d", amount / 1000000, (amount / 1000) % 1000, amount % 1000);
  else if (amount >= 1000)
    snprintf(buf, size, "%d,%03d", amount / 1000, amount % 1000);
  else
    snprintf(buf, size, "%d", amount);
}

int isValidContact(const char *s) {
  int start = strncmp(s, "+639", 4) == 0 ? 4 : (strncmp(s, "09", 2) == 0 ? 2 : -1);
  if (start < 0 || strlen(s + start) != 9)
    return 0;
  for (int i = start; s[i]; i++)
    if (!isdigit((unsigned char)s[i]))
      return 0;
  return 1;
}

long parseStayDuration(const char *str) {
  long total = 0;
  int seen = 0;
  char *end;

  for (const char *p = str; *p;) {
    while (isspace((unsigned char)*p))
      p++;
    if (!*p)
      break;
    if (!isdigit((unsigned char)*p))
      return -1;
    long num = strtol(p, &end, 10);
    if (num <= 0)
      return -1;
    p = end;
    while (isspace((unsigned char)*p))
      p++;

    char u = *p ? (char)tolower((unsigned char)*p++) : 'h';
    int bit = u == 'd' ? 1 : (u == 'h' ? 2 : (u == 'm' ? 4 : 0));
    if (!bit || (seen & bit))
      return -1;
    seen |= bit;
    total += num * (u == 'd' ? 86400 : (u == 'h' ? 3600 : 60));
  }

  return (seen && total >= 60 && total <= 30L * 86400) ? total : -1;
}

void appendChar(char *buf, size_t maxLen, int ch) {
  size_t len = strlen(buf);
  if (len + 1 < maxLen && isprint((unsigned char)ch)) {
    buf[len] = (char)ch;
    buf[len + 1] = '\0';
  }
}

void popChar(char *buf) {
  size_t len = strlen(buf);
  if (len > 0)
    buf[len - 1] = '\0';
}

void appendStayChar(char *buf, size_t maxLen, int ch) {
  size_t len = strlen(buf);
  if (len + 1 >= maxLen)
    return;

  char c = (char)tolower((unsigned char)ch);
  if (isdigit((unsigned char)c)) {
    buf[len] = c;
    buf[len + 1] = '\0';
    return;
  }

  if (c == ' ' && len > 0 && buf[len - 1] != ' ') {
    buf[len] = ' ';
    buf[len + 1] = '\0';
    return;
  }

  if ((c == 'd' || c == 'h' || c == 'm') && len > 0 && isdigit((unsigned char)buf[len - 1])) {
    for (size_t i = 0; i < len; i++)
      if (tolower((unsigned char)buf[i]) == c)
        return;
    buf[len] = c;
    buf[len + 1] = '\0';
  }
}