#include "Sales.h"
#include <stdio.h>
#include <stdlib.h>

void addSale(SaleRecord **sales, int *saleCount, double amount) {
  if (!sales || !saleCount || amount <= 0)
    return;

  SaleRecord *bigger = realloc(*sales, (size_t)(*saleCount + 1) * sizeof(SaleRecord));
  if (!bigger)
    return;

  bigger[*saleCount].timestamp = time(NULL);
  bigger[*saleCount].amount = amount;
  *sales = bigger;
  (*saleCount)++;
}

void formatMoney(double amount, char *buf, size_t size) {
  long val = (long)(amount + 0.5);
  char raw[32];
  int len = snprintf(raw, sizeof(raw), "%ld", val);
  if (len <= 0 || size == 0)
    return;

  int commas = (len - 1) / 3;
  int totalLen = len + commas;
  if ((size_t)totalLen >= size) {
    snprintf(buf, size, "%ld", val);
    return;
  }

  buf[totalLen] = '\0';
  int src = len - 1, dst = totalLen - 1, digits = 0;
  while (src >= 0) {
    if (digits == 3) {
      buf[dst--] = ',';
      digits = 0;
    }
    buf[dst--] = raw[src--];
    digits++;
  }
}

void formatSalesBox(const SaleRecord *sales, int saleCount, char *topLine, size_t topSize, char *botLine, size_t botSize, int *outBoxWidth) {
  double daily = 0, weekly = 0, monthly = 0, total = 0;
  int dCount = 0, wCount = 0, mCount = 0;

  if (sales && saleCount > 0) {
    time_t now = time(NULL);
    struct tm cur = *localtime(&now);

    struct tm weekTm = cur;
    weekTm.tm_mday -= cur.tm_wday;
    weekTm.tm_hour = 0;
    weekTm.tm_min = 0;
    weekTm.tm_sec = 0;
    time_t weekStart = mktime(&weekTm);

    for (int i = 0; i < saleCount; i++) {
      struct tm st = *localtime(&sales[i].timestamp);
      total += sales[i].amount;
      if (st.tm_year == cur.tm_year && st.tm_yday == cur.tm_yday) {
        daily += sales[i].amount;
        dCount++;
      }
      if (sales[i].timestamp >= weekStart) {
        weekly += sales[i].amount;
        wCount++;
      }
      if (st.tm_year == cur.tm_year && st.tm_mon == cur.tm_mon) {
        monthly += sales[i].amount;
        mCount++;
      }
    }
  }

  char dStr[24], wStr[24], mStr[24], tStr[24];
  formatMoney(daily, dStr, sizeof(dStr));
  formatMoney(weekly, wStr, sizeof(wStr));
  formatMoney(monthly, mStr, sizeof(mStr));
  formatMoney(total, tStr, sizeof(tStr));
  snprintf(topLine, topSize, "| Day: %-10s | Week: %-10s | Month: %-10s | Total: %-11s |", dStr, wStr, mStr, tStr);
  int inner = snprintf(botLine, botSize, "| Count: %-8d | Count: %-9d | Count: %-10d | Count: %-11d |", dCount, wCount, mCount, saleCount);
  if (outBoxWidth)
    *outBoxWidth = inner;
}