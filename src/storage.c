#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include "storage.h"
#include "utils.h"

int save_transactions(const TransactionList *list, const char *filename)
{
    // Write to a temporary file first. The real file is replaced only when
    // everything was written, so a crash in the middle cannot destroy it.
    char temp_name[300];
    snprintf(temp_name, sizeof(temp_name), "%s.tmp", filename);

    FILE *file = fopen(temp_name, "wb");
    if (file == NULL)
    {
        printf(COLOR_RED "Error: NOT saved. Could not open %s for saving." COLOR_RESET "\n", temp_name);
        return 0;
    }

    // 1. Write the number of transactions first
    int ok = fwrite(&list->count, sizeof(int), 1, file) == 1;

    // 2. Write the entire array of structs in one single command
    if (ok && list->count > 0)
    {
        ok = fwrite(list->items, sizeof(Transaction), list->count, file) == (size_t)list->count;
    }

    // fclose can also fail, for example when the disk is full
    if (fclose(file) != 0)
    {
        ok = 0;
    }

#ifdef _WIN32
    if (ok)
    {
        remove(filename); // On Windows, rename does not replace an existing file
    }
#endif

    if (!ok || rename(temp_name, filename) != 0)
    {
        printf(COLOR_RED "Error: NOT saved. Could not write %s." COLOR_RESET "\n", filename);
        return 0;
    }
    return 1;
}

// Checks that a record read from the file is a real transaction and not random bytes
static int is_readable_record(const Transaction *t)
{
    return t->id > 0 && t->id < INT_MAX &&
           (t->type == INCOME || t->type == EXPENSE) &&
           memchr(t->date, '\0', sizeof(t->date)) != NULL &&
           memchr(t->category, '\0', sizeof(t->category)) != NULL &&
           memchr(t->description, '\0', sizeof(t->description)) != NULL;
}

// Renames a damaged file so it is never overwritten. Returns 1 on success.
static int keep_damaged_file(const char *filename)
{
    char backup_name[300];

    // Find a name that is not used yet
    for (int n = 1; n < 1000; n++)
    {
        snprintf(backup_name, sizeof(backup_name), "%s.damaged-%d", filename, n);
        FILE *existing = fopen(backup_name, "rb");
        if (existing != NULL)
        {
            fclose(existing);
            continue;
        }
        if (rename(filename, backup_name) != 0)
        {
            return 0;
        }
        printf("The damaged file was kept as %s\n", backup_name);
        return 1;
    }
    return 0;
}

int load_transactions(TransactionList *list, const char *filename)
{
    FILE *file = fopen(filename, "rb");
    if (file == NULL)
    {
        if (errno == ENOENT)
        {
            return 1; // No file yet: this is the first run
        }
        printf(COLOR_RED "Error: %s exists but could not be opened." COLOR_RESET "\n", filename);
        return 0;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);

    if (file_size == 0)
    {
        fclose(file);
        return 1; // Empty file: nothing to load and nothing to lose
    }

    // 1. Read how many transactions the file says it has
    int file_count = 0;
    int damaged = fread(&file_count, sizeof(int), 1, file) != 1;

    // 2. Read the transactions one by one and keep every good one
    Transaction t;
    while (fread(&t, sizeof(Transaction), 1, file) == 1)
    {
        if (is_readable_record(&t))
        {
            add_transaction(list, t);
        }
    }
    fclose(file);

    // 3. The count and the file size must both match what we really read
    long expected_size = (long)(sizeof(int) + list->count * sizeof(Transaction));
    if (file_count != list->count || file_size != expected_size)
    {
        damaged = 1;
    }

    if (damaged)
    {
        printf(COLOR_RED "Warning: your save file is damaged." COLOR_RESET "\n");
        if (!keep_damaged_file(filename))
        {
            printf(COLOR_RED "Error: could not keep a copy of it, so nothing was changed." COLOR_RESET "\n");
            return 0;
        }
        printf("Recovered %d transactions. Please check them.\n", list->count);
        return save_transactions(list, filename);
    }

    printf("Loaded %d transactions from file.\n", list->count);
    return 1;
}

// Writes text in quotes. A quote inside the text is written twice,
// which is how Excel expects it.
static void write_csv_text(FILE *file, const char *text)
{
    fputc('"', file);
    for (int i = 0; text[i] != '\0'; i++)
    {
        if (text[i] == '"')
        {
            fputc('"', file);
        }
        fputc(text[i], file);
    }
    fputc('"', file);
}

void export_to_csv(const TransactionList *list, const char *filename)
{
    FILE *file = fopen(filename, "w");
    if (file == NULL)
    {
        fprintf(stderr, COLOR_RED "Error: Could not open %s for exporting." COLOR_RESET "\n", filename);
        return;
    }

    // 1. Write the standard CSV header
    fprintf(file, "ID,Date,Amount,Type,Category,Description\n");

    // 2. Iterate through the array and write each row
    for (int i = 0; i < list->count; i++)
    {
        Transaction *t = &list->items[i];

        fprintf(file, "%d,%s,%.2f,%s,",
                t->id,
                t->date,
                round_money(t->amount),
                (t->type == INCOME) ? "INCOME" : "EXPENSE");

        // We wrap category and description in quotes to prevent user-entered
        // commas from breaking the CSV columns.
        write_csv_text(file, t->category);
        fputc(',', file);
        write_csv_text(file, t->description);
        fputc('\n', file);
    }

    fclose(file);
    printf(COLOR_GREEN "Successfully exported %d transactions to %s" COLOR_RESET "\n", list->count, filename);
}