# Financial Expense Tracker 📊
[![C/C++ CI with Make](https://github.com/samybit/cli-expense-tracker/actions/workflows/make.yml/badge.svg)](https://github.com/samybit/cli-expense-tracker/actions/workflows/make.yml)

Record income and expenses, see each month's totals and net balance, and export everything to Excel.

## 👉 Try it now

**[Open the web page](https://samybit.github.io/cli-expense-tracker/)**. There is nothing to install and no account is needed. It opens with made-up sample data, and anything you type stays in your own browser.

![The web page showing one month of sample entries, with income, expenses, net balance and totals by category](docs/screenshot.png)

What you can do:
* Add and delete income and expense entries
* See total income, total expenses and net balance for each month
* See totals by category
* Sort entries by date or amount
* Export all entries to a file that opens in Excel (CSV)

## 💡 Two versions

* **The original program** is written in C and runs in a terminal. The rest of this page is about it.
* **The web page** is a separate JavaScript version of the same tool, made so anyone can try it. An automatic test gives both versions the same entries and checks that the results match.

The C program was built to demonstrate core computer science principles, including manual dynamic memory management, defensive programming, and binary file I/O operations.

## ✨ Features of the C program

* **Dynamic Memory Allocation:** Uses `malloc` and `realloc` to grow the transaction list as needed, and shrinks it after deletions to save memory.
* **Defensive Programming:** Strict input validation utilizing `strtol` and `strtod` to reject invalid numbers, plus checks for real calendar dates. If the save file is damaged, the program keeps a copy of it and recovers the entries it can still read.
* **Binary File Persistence:** Saves after every added or deleted transaction, writing structs directly to disk using `fwrite` and `fread`.
* **Custom QuickSort:** Manually implemented recursive QuickSort algorithm to order transactions by date or amount.
* **Data Analysis:** Monthly summary with total income, total expenses, net balance and totals per category.

## 🛠️ Project Structure

```text
cli-expense-tracker/
├── .github/
│   └── workflows/
│       └── make.yml         # "C/C++ CI with Make" workflow
├── src/
│   ├── main.c               # Application loop and interactive menu
│   ├── transaction.c        # Data models, QuickSort, and array management
│   ├── storage.c            # Binary File I/O operations
│   └── utils.c              # Safe string parsing and validation wrappers
├── docs/                    # The web page (HTML, CSS and JavaScript)
├── tests/
│   ├── run_tests.sh         # Automatic tests for the C program
│   └── test_web.js          # Automatic tests for the web page
├── data/
│   └── transactions.dat     # Auto-generated binary storage file
└── Makefile                 # Compilation instructions
```

## 🚀 Compilation & Installation (C program)

**Prerequisites:** You must have a C compiler (like `gcc`) and `make` installed on your system.

1. Clone the repository:
   ```bash
   git clone https://github.com/samybit/cli-expense-tracker.git
   cd cli-expense-tracker
   ```

2. Compile the project using the provided Makefile:
   ```bash
   make
   ```

3. Run the executable:
   ```bash
   ./expense_tracker
   ```

You can also open the C program on Replit (you need to log in):

[![Run on Replit](https://replit.com/badge/github/samybit/cli-expense-tracker)](https://replit.com/new/github/samybit/cli-expense-tracker)

## 💻 Usage Examples

Upon running `./expense_tracker`, you will be greeted with an interactive terminal menu.

**Adding a Transaction:**
```text
Choose an option: 1
Enter date (YYYY-MM-DD): 2026-02-24
Enter amount: 150.50
Enter type (0 for INCOME, 1 for EXPENSE): 1
Enter category: Groceries
Enter description: Weekly food shopping
Transaction added successfully!
```

**Viewing the Monthly Summary:**
```text
Choose an option: 4
Enter Year (e.g., 2023): 2026
Enter Month (1-12): 2

--- Summary for 2026-02 ---
Date         | Amount     | Type      | Category       
----------------------------------------------------
2026-02-24   | 150.50     | EXPENSE   | Groceries      
----------------------------------------------------
Total Income:  +0.00
Total Expense: -150.50
Net Balance:    -150.50
----------------------------------------------------
Expenses by category:
  Groceries       150.50
----------------------------------------------------
```

## ✅ Tests
To build the program and run the automatic tests:
```bash
make test
```
To test the web page's calculations (needs Node.js):
```bash
make test-web
```

## 🧹 Cleanup
To remove the compiled object files and the executable, run:
```bash
make clean
```
*(Note: This will not delete your saved `transactions.dat` data file).*
