#include <stdio.h>
#include <stdlib.h>
#include "transaction.h"
#include "utils.h"
#include "storage.h"

#ifdef _WIN32
#include <direct.h>
#define make_folder(name) _mkdir(name)
#else
#include <sys/stat.h>
#define make_folder(name) mkdir(name, 0755)
#endif

int main()
{
    TransactionList my_list;
    init_transaction_list(&my_list, 2); // Start with a small capacity to test realloc quickly

    const char *DATA_FILE = "data/transactions.dat";

    // --- LOAD ON STARTUP ---
    make_folder("data"); // Does nothing if the folder is already there
    if (!load_transactions(&my_list, DATA_FILE))
    {
        // Stop here, so we never save over a file we could not read
        free_transaction_list(&my_list);
        return 1;
    }

    // Calculate the next ID to use based on loaded data
    int current_id = next_transaction_id(&my_list);

    int choice = 0;

    while (choice != 7)
    {
        printf("\n" COLOR_CYAN "=== Expense Tracker ===" COLOR_RESET "\n");
        printf(COLOR_CYAN "1." COLOR_RESET " Add Transaction\n");
        printf(COLOR_CYAN "2." COLOR_RESET " List Transactions\n");
        printf(COLOR_CYAN "3." COLOR_RESET " Delete Transaction\n");
        printf(COLOR_CYAN "4." COLOR_RESET " Monthly Summary\n");
        printf(COLOR_CYAN "5." COLOR_RESET " Sort Transactions\n");
        printf(COLOR_CYAN "6." COLOR_RESET " Export to CSV\n");
        printf(COLOR_CYAN "7." COLOR_RESET " Exit (and Save)\n");

        printf(COLOR_CYAN "Choose an option: " COLOR_RESET);

        // Ensure the user enters a number
        if (!read_int(&choice))
        {
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        if (choice == 1)
        {
            // --- ADD TRANSACTION ---
            char date[15], category[50], desc[100];
            double amount;
            int type_choice;

            printf("Enter date (YYYY-MM-DD): ");
            read_string(date, sizeof(date));
            while (!is_valid_date(date))
            {
                printf("Invalid date. Please use YYYY-MM-DD, for example 2026-02-24: ");
                read_string(date, sizeof(date));
            }

            printf("Enter amount: ");
            // Ensure the user enters a valid positive number with no more than 2 decimals
            while (!read_double(&amount) || !is_valid_amount(amount) || !has_two_decimals(amount))
            {
                printf("Invalid amount. Please enter a valid positive number like 1500 or 150.50: ");
            }
            amount = round_money(amount);

            printf("Enter type (0 for INCOME, 1 for EXPENSE): ");
            // Ensure the user enters 0 or 1
            while (!read_int(&type_choice) || (type_choice != 0 && type_choice != 1))
            {
                printf("Invalid input. Enter 0 for INCOME or 1 for EXPENSE: ");
            }
            TransactionType type = (type_choice == 0) ? INCOME : EXPENSE;

            printf("Enter category (e.g., Food, Salary): ");
            read_string(category, sizeof(category));

            printf("Enter description: ");
            read_string(desc, sizeof(desc));

            Transaction new_t = create_transaction(current_id++, date, amount, type, category, desc);
            add_transaction(&my_list, new_t);
            printf("Transaction added successfully!\n");
            save_transactions(&my_list, DATA_FILE); // Save now, so closing the window loses nothing
        }
        else if (choice == 2)
        {
            // --- LIST TRANSACTIONS ---
            print_all_transactions(&my_list);
        }
        else if (choice == 3)
        {
            // --- DELETE TRANSACTION ---
            int id_to_delete;
            printf("Enter the ID of the transaction to delete: ");
            while (!read_int(&id_to_delete))
            {
                printf("Invalid input. Please enter a valid numerical ID: ");
            }

            delete_transaction(&my_list, id_to_delete);
            save_transactions(&my_list, DATA_FILE);
        }
        else if (choice == 4)
        {
            // --- MONTHLY SUMMARY ---
            int target_year, target_month;

            printf("Enter Year (e.g., 2023): ");
            while (!read_int(&target_year) || target_year < 1900 || target_year > 2100)
            {
                printf("Invalid input. Please enter a valid 4-digit year: ");
            }

            printf("Enter Month (1-12): ");
            while (!read_int(&target_month) || target_month < 1 || target_month > 12)
            {
                printf("Invalid input. Please enter a month between 1 and 12: ");
            }

            monthly_summary(&my_list, target_year, target_month);
        }
        else if (choice == 5)
        {
            // --- SORTING ---
            printf("Sort by:\n");
            printf("1. Date\n");
            printf("2. Amount\n");
            printf("Choose an option: ");

            int sort_choice;
            while (!read_int(&sort_choice) || (sort_choice != 1 && sort_choice != 2))
            {
                printf("Invalid input. Please enter 1 or 2: ");
            }

            if (sort_choice == 1)
            {
                sort_transactions(&my_list, SORT_BY_DATE);
                print_all_transactions(&my_list);
            }
            else if (sort_choice == 2)
            {
                sort_transactions(&my_list, SORT_BY_AMOUNT);
                print_all_transactions(&my_list);
            }
        }
        else if (choice == 6)
        {
            // --- CSV LOGIC ---
            export_to_csv(&my_list, "expense_report.csv");
        }
        else if (choice != 7)
        {
            // --- INVALID CHOICE ---
            printf("Invalid choice. Please try again.\n");
        }
    }

    // --- SAVE BEFORE EXIT ---
    if (save_transactions(&my_list, DATA_FILE))
    {
        printf("Successfully saved %d transactions.\n", my_list.count);
    }

    // Memory cleanup
    free_transaction_list(&my_list);

    printf("Goodbye!\n");

    return 0;
}