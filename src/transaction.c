#include <stdio.h>
#include <string.h>
#include <strings.h> // strcasecmp
#include <stdlib.h>
#include "transaction.h"
#include "utils.h"

Transaction create_transaction(int id,
                               char *date,
                               double amount,
                               TransactionType type,
                               char *category,
                               char *description)
{
    Transaction t;

    t.id = id;
    t.amount = amount;
    t.type = type;

    // Safe string copying
    // We copy up to sizeof(buffer) - 1 to leave room for the null terminator
    strncpy(t.date, date, sizeof(t.date) - 1);
    t.date[sizeof(t.date) - 1] = '\0'; // Ensure it is null-terminated

    strncpy(t.category, category, sizeof(t.category) - 1);
    t.category[sizeof(t.category) - 1] = '\0';

    strncpy(t.description, description, sizeof(t.description) - 1);
    t.description[sizeof(t.description) - 1] = '\0';

    return t;
}

void print_transaction(const Transaction *t)
{
    printf("ID: %d | Date: %s | Amount: %.2f | Type: %s | Cat: %s | Desc: %s\n",
           t->id,
           t->date,
           round_money(t->amount),
           (t->type == INCOME) ? "INCOME" : "EXPENSE",
           t->category,
           t->description);
}

// Initialize the dynamic array
void init_transaction_list(TransactionList *list, int initial_capacity)
{
    list->capacity = initial_capacity;
    list->count = 0;
    // Allocate memory for 'initial_capacity' number of Transactions
    list->items = (Transaction *)malloc(list->capacity * sizeof(Transaction));

    if (list->items == NULL)
    {
        printf("Memory allocation failed!\n");
        exit(1); // Exit program if we can't get memory
    }
}

// Add an item, growing the array if needed
void add_transaction(TransactionList *list, Transaction t)
{
    // Check if we need more room
    if (list->count >= list->capacity)
    {
        list->capacity *= 2; // Double the capacity

        // SAFE REALLOC: Use a temp pointer first
        Transaction *temp = (Transaction *)realloc(list->items, list->capacity * sizeof(Transaction));

        if (temp == NULL)
        {
            // If it fails, our old data in list->items is still perfectly safe!
            fprintf(stderr, "Critical Error: Memory reallocation failed! Cannot add transaction.\n");
            list->capacity /= 2; // Revert the capacity change since we didn't actually grow
            return;              // Exit the function cleanly instead of crashing
        }

        list->items = temp; // Now it's safe to assign
    }

    // Add the new transaction at the current count index, then increment count
    list->items[list->count] = t;
    list->count++;
}

// Print formatted table
void print_all_transactions(const TransactionList *list)
{
    printf("\n" COLOR_CYAN "%-5s | %-12s | %-10s | %-9s | %-15s | %-20s" COLOR_RESET "\n",
           "ID", "Date", "Amount", "Type", "Category", "Description");
    printf("----------------------------------------------------------------------------------\n");

    for (int i = 0; i < list->count; i++)
    {
        Transaction *t = &list->items[i];

        // Determine color based on type
        const char *type_str = (t->type == INCOME) ? "INCOME" : "EXPENSE";
        const char *color = (t->type == INCOME) ? COLOR_GREEN : COLOR_RED;

        printf("%-5d | %-12s | "
               "%s"
               "%-10.2f" COLOR_RESET " | %s%-9s" COLOR_RESET " | %-15s | %-20s\n",
               t->id,
               t->date,
               color, round_money(t->amount), // Colorize amount
               color, type_str,  // Colorize type
               t->category,
               t->description);
    }
    printf("----------------------------------------------------------------------------------\n");
}

// Clean up memory when done
void free_transaction_list(TransactionList *list)
{
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void delete_transaction(TransactionList *list, int id)
{
    int found_index = -1;

    // 1. Search array: Find the index of the transaction with the matching ID
    for (int i = 0; i < list->count; i++)
    {
        if (list->items[i].id == id)
        {
            found_index = i;
            break;
        }
    }

    // If we finished the loop and found_index is still -1, the ID doesn't exist
    if (found_index == -1)
    {
        printf("Transaction with ID %d not found.\n", id);
        return;
    }

    // 2. Shift elements: Move everything after the found index one step to the left
    for (int i = found_index; i < list->count - 1; i++)
    {
        list->items[i] = list->items[i + 1];
    }

    // Decrease the total count since we removed an item
    list->count--;
    printf("Transaction ID %d deleted successfully.\n", id);

    // 3. Resize memory: Give memory back if we have way too much empty space.
    // We only shrink if capacity is larger than our starting size (2),
    // and we are using less than 1/4th of the allocated space.
    if (list->capacity > 2 && list->count <= list->capacity / 4)
    {
        list->capacity /= 2;

        // SAFE REALLOC: Use a temp pointer first
        Transaction *temp = (Transaction *)realloc(list->items, list->capacity * sizeof(Transaction));

        if (temp == NULL && list->capacity > 0)
        {
            // If shrinking fails, it's not an error. We just keep the larger memory block.
            fprintf(stderr, "Warning: Memory reallocation failed during shrink! Keeping old memory size.\n");
            list->capacity *= 2; // Revert the capacity change
            return;
        }

        list->items = temp; // Safe to assign
    }
}

// The next free ID is the highest one + 1.
// (The last item is not always the highest, because the list can be sorted.)
int next_transaction_id(const TransactionList *list)
{
    int highest = 0;
    for (int i = 0; i < list->count; i++)
    {
        if (list->items[i].id > highest)
        {
            highest = list->items[i].id;
        }
    }
    return highest + 1;
}

// Finds the year and month of a transaction. Returns 0 if the date makes no sense.
static int get_year_month(const Transaction *t, int *year, int *month)
{
    int day;
    if (sscanf(t->date, "%d-%d-%d", year, month, &day) != 3)
    {
        return 0;
    }
    return *year >= 1900 && *year <= 2100 && *month >= 1 && *month <= 12;
}

// Should this transaction be counted in this month?
static int is_in_month(const Transaction *t, int target_year, int target_month)
{
    int year, month;
    return is_valid_amount(t->amount) &&
           get_year_month(t, &year, &month) &&
           year == target_year && month == target_month;
}

// Adds up one month per category. "Food" and "food" count as the same category.
static void print_category_totals(const TransactionList *list, int year, int month, TransactionType type)
{
    printf("%s by category:\n", (type == INCOME) ? "Income" : "Expenses");

    for (int i = 0; i < list->count; i++)
    {
        const Transaction *t = &list->items[i];
        if (t->type != type || !is_in_month(t, year, month))
        {
            continue;
        }

        // Add up every entry of this category. If an earlier entry has the
        // same category, it was already printed, so skip it.
        long long total = 0;
        int already_printed = 0;
        for (int j = 0; j < list->count; j++)
        {
            const Transaction *other = &list->items[j];
            if (other->type == type && is_in_month(other, year, month) &&
                strcasecmp(other->category, t->category) == 0)
            {
                if (j < i)
                {
                    already_printed = 1;
                    break;
                }
                total += to_cents(other->amount);
            }
        }

        if (!already_printed)
        {
            printf("  %-15s %.2f\n", (t->category[0] == '\0') ? "(no category)" : t->category, total / 100.0);
        }
    }
}

void monthly_summary(const TransactionList *list, int target_year, int target_month)
{
    long long total_income = 0;  // In cents
    long long total_expense = 0; // In cents
    int income_count = 0;
    int expense_count = 0;

    printf("\n--- Summary for %04d-%02d ---\n", target_year, target_month);
    printf("%-12s | %-10s | %-9s | %-15s\n", "Date", "Amount", "Type", "Category");
    printf("----------------------------------------------------\n");

    for (int i = 0; i < list->count; i++)
    {
        const Transaction *t = &list->items[i];

        // Filter by the requested month and year
        if (is_in_month(t, target_year, target_month))
        {
            printf("%-12s | %-10.2f | %-9s | %-15s\n",
                   t->date,
                   round_money(t->amount),
                   (t->type == INCOME) ? "INCOME" : "EXPENSE",
                   t->category);

            // Calculate totals
            if (t->type == INCOME)
            {
                total_income += to_cents(t->amount);
                income_count++;
            }
            else
            {
                total_expense += to_cents(t->amount);
                expense_count++;
            }
        }
    }

    if (income_count + expense_count == 0)
    {
        printf("No transactions found for this month.\n");
    }
    else
    {
        printf("----------------------------------------------------\n");
        printf("Total Income:  +%.2f\n", total_income / 100.0);
        printf("Total Expense: -%.2f\n", total_expense / 100.0);
        printf("Net Balance:    %.2f\n", (total_income - total_expense) / 100.0);
        printf("----------------------------------------------------\n");
        if (income_count > 0)
        {
            print_category_totals(list, target_year, target_month, INCOME);
        }
        if (expense_count > 0)
        {
            print_category_totals(list, target_year, target_month, EXPENSE);
        }
    }
    printf("----------------------------------------------------\n");

    // Older versions accepted wrong dates and amounts. Never leave them out silently.
    for (int i = 0; i < list->count; i++)
    {
        const Transaction *t = &list->items[i];
        int year, month;
        if (!is_valid_amount(t->amount) || !get_year_month(t, &year, &month))
        {
            printf("Warning: ID %d is not counted in any month (date \"%s\", amount %.2f). Delete it and add it again.\n",
                   t->id, t->date, t->amount);
        }
    }
}

// === Sorting logic ===
// Helper function to swap two transactions in memory
void swap_transactions(Transaction *a, Transaction *b)
{
    Transaction temp = *a;
    *a = *b;
    *b = temp;
}

// The core of QuickSort: placing the pivot in its final sorted position
int partition(Transaction *arr, int low, int high, SortType sort_type)
{
    Transaction pivot = arr[high]; // Choose the last element as pivot
    int i = (low - 1);             // Index of the smaller element

    for (int j = low; j <= high - 1; j++)
    {
        int should_swap = 0;

        // Determine if current element is smaller than the pivot based on user choice
        if (sort_type == SORT_BY_AMOUNT)
        {
            if (arr[j].amount < pivot.amount)
            {
                should_swap = 1;
            }
        }
        else if (sort_type == SORT_BY_DATE)
        {
            if (strcmp(arr[j].date, pivot.date) < 0)
            {
                should_swap = 1;
            }
        }

        // If it belongs before the pivot, move the boundary and swap
        if (should_swap)
        {
            i++;
            swap_transactions(&arr[i], &arr[j]);
        }
    }
    // Place the pivot in its correct position
    swap_transactions(&arr[i + 1], &arr[high]);
    return (i + 1);
}

// The recursive sorting engine
void quicksort(Transaction *arr, int low, int high, SortType sort_type)
{
    if (low < high)
    {
        // pi is the partitioning index, arr[pi] is now in the right place
        int pi = partition(arr, low, high, sort_type);

        // Recursively sort elements before and after partition
        quicksort(arr, low, pi - 1, sort_type);
        quicksort(arr, pi + 1, high, sort_type);
    }
}

// The public wrapper function we call from main.c
void sort_transactions(TransactionList *list, SortType sort_type)
{
    if (list->count > 1)
    {
        quicksort(list->items, 0, list->count - 1, sort_type);
        printf("Transactions sorted successfully.\n");
    }
    else
    {
        printf("Not enough transactions to sort.\n");
    }
}