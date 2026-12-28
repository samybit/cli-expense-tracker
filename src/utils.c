#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <math.h>
#include "utils.h"

// Safely reads a string and strips the trailing newline character
void read_string(char *buffer, int max_length)
{
    if (fgets(buffer, max_length, stdin) != NULL)
    {
        // Find the newline character and replace it with null terminator
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n')
        {
            buffer[len - 1] = '\0';
        }
        else
        {
            // The line was too long: throw away the rest of it,
            // so it is not used as the answer to the next question
            int c;
            while ((c = getchar()) != '\n' && c != EOF)
            {
            }
        }
    }
    else
    {
        // No more input (for example Ctrl+D). Every change is already saved,
        // so stop here instead of repeating the menu forever.
        printf("\nInput ended. Goodbye!\n");
        exit(EXIT_SUCCESS);
    }
}

int read_int(int *result)
{
    char buffer[50];
    read_string(buffer, sizeof(buffer));

    char *endptr;
    // strtol converts string to long, base 10
    long val = strtol(buffer, &endptr, 10);

    // If endptr points to the start, no digits were found.
    // If *endptr is not '\0', they typed mixed garbage like "12abc".
    if (endptr == buffer || *endptr != '\0')
    {
        return 0; // Failure
    }

    // The number is too big to fit in an int
    if (val < INT_MIN || val > INT_MAX)
    {
        return 0;
    }

    *result = (int)val;
    return 1; // Success
}

// Safely reads a double by first reading a string, then converting it
int read_double(double *result)
{
    char buffer[50];
    read_string(buffer, sizeof(buffer));

    char *endptr;
    double val = strtod(buffer, &endptr);

    if (endptr == buffer || *endptr != '\0')
    {
        return 0; // Failure
    }

    *result = val;
    return 1; // Success
}

// Accepts only real calendar dates written as YYYY-MM-DD
int is_valid_date(const char *date)
{
    // 1. Check the shape: 4 digits, dash, 2 digits, dash, 2 digits
    if (strlen(date) != 10)
    {
        return 0;
    }
    for (int i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7)
        {
            if (date[i] != '-')
                return 0;
        }
        else if (date[i] < '0' || date[i] > '9')
        {
            return 0;
        }
    }

    // 2. Check that the day really exists
    int year = atoi(date);
    int month = atoi(date + 5);
    int day = atoi(date + 8);
    int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
    {
        days_in_month[1] = 29; // Leap year
    }

    // Same year range as the monthly summary
    if (year < 1900 || year > 2100 || month < 1 || month > 12)
    {
        return 0;
    }
    return day >= 1 && day <= days_in_month[month - 1];
}

// "nan" (not a number) fails every comparison, so it is rejected here too
int is_valid_amount(double amount)
{
    return amount >= 0 && amount <= MAX_AMOUNT;
}

int has_two_decimals(double amount)
{
    // The tiny allowance is for how computers store decimals (0.10 is not stored exactly)
    return fabs(amount * 100 - round(amount * 100)) < 0.0001;
}

long long to_cents(double amount)
{
    return llround(amount * 100);
}

double round_money(double amount)
{
    if (!is_valid_amount(amount))
    {
        return amount; // Bad value from an old file: show it as it is
    }
    return to_cents(amount) / 100.0;
}
