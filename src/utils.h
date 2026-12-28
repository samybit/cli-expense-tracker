#ifndef UTILS_H
#define UTILS_H

// ANSI Color Codes
#define COLOR_RESET   "\x1b[0m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_RED     "\x1b[31m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_YELLOW  "\x1b[33m"

void read_string(char *buffer, int max_length);

// return 1 on success, 0 on failure, 
// and pass the actual value via a pointer.
int read_int(int *result);
int read_double(double *result);

// Largest amount we accept for one transaction
#define MAX_AMOUNT 999999999.99

int is_valid_date(const char *date);
int is_valid_amount(double amount);
int has_two_decimals(double amount);

// Money is added up in whole cents (piasters), so totals always match the lines shown
long long to_cents(double amount);
double round_money(double amount);

#endif