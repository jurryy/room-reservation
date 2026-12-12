#ifndef SALES_H
#define SALES_H

#include "Database.h"
#include <stddef.h>

// appends a completed checkout payment to the dynamic sales array and increments *saleCount
void addSale(SaleRecord **sales, int *saleCount, double amount);

// formats a double currency value with commas and 2 decimals like "1,250.00"
void formatMoney(double amount, char *buf, size_t size);

// builds the two-line sales summary banner (Today | Month on topLine, All-Time Total on botLine) and sets *outBoxWidth
void formatSalesBox(const SaleRecord *sales, int saleCount, char *topLine, size_t topSize, char *botLine, size_t botSize, int *outBoxWidth);

#endif