#ifndef SALES_H
#define SALES_H

#include "Database.h"
#include <stddef.h>

void addSale(SaleRecord **sales, int *saleCount, double amount);
void formatMoney(double amount, char *buf, size_t size);
void formatSalesBox(const SaleRecord *sales, int saleCount, char *topLine, size_t topSize, char *botLine, size_t botSize, int *outBoxWidth);

#endif