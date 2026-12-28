#ifndef STORAGE_H
#define STORAGE_H

#include "transaction.h"

// Pass the filename so the functions are reusable
// Both return 1 on success, 0 on failure
int save_transactions(const TransactionList *list, const char *filename);
int load_transactions(TransactionList *list, const char *filename);

void export_to_csv(const TransactionList *list, const char *filename);

#endif