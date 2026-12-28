#!/bin/bash
# Automatic tests. Run them with: make test
# Each test types answers into the real program, then checks what it prints.
# Everything happens in a temporary folder, so your own data is never touched.

APP="${1:-$(cd "$(dirname "$0")/.." && pwd)/expense_tracker}"
WORK=$(mktemp -d) || exit 1
trap 'rm -rf "$WORK"' EXIT
FAILED=0
N=0

# Start a test in a new empty folder
new_test() {
    TEST="$1"
    N=$((N + 1))
    mkdir "$WORK/$N"
    cd "$WORK/$N" || exit 1
}

# Type the given lines into the program (colors removed from the output).
# "timeout" stops it if it ever gets stuck.
run() {
    OUT=$(printf '%s\n' "$@" | timeout 10 "$APP" 2>&1 | head -c 100000 | sed 's/\x1b\[[0-9;]*m//g')
}

pass() { echo "PASS: $TEST - $1"; }
fail() { echo "FAIL: $TEST - $1"; FAILED=1; }

# has TEXT / has_not TEXT: is this text in the output?
has() { if grep -qF -- "$1" <<< "$OUT"; then pass "shows '$1'"; else fail "should show '$1'"; echo "$OUT"; fi; }
has_not() { if grep -qF -- "$1" <<< "$OUT"; then fail "should not show '$1'"; else pass "does not show '$1'"; fi; }

# Answers for option 1: date, amount, type (0 income, 1 expense), category, description
SALARY=(1 2026-02-01 12000 0 Salary "February pay")
RENT=(1 2026-02-03 3500.55 1 Rent Flat)
FOOD1=(1 2026-02-24 150.50 1 Food Shopping)
FOOD2=(1 2026-02-25 49.50 1 food Lunch)
MARCH=(1 2026-03-01 99.99 1 Phone Bill)

new_test "Monthly totals"
run "${SALARY[@]}" "${RENT[@]}" "${FOOD1[@]}" "${FOOD2[@]}" "${MARCH[@]}" 4 2026 2 7
has "Total Income:  +12000.00"
has "Total Expense: -3700.55"
has "Net Balance:    8299.45"
has "  Salary          12000.00"
has "  Rent            3500.55"
has "  Food            200.00"
has_not "Phone"

new_test "Saved without choosing Exit"
run "${SALARY[@]}"
has "Input ended"
run 2 7
has "Loaded 1 transactions"
has "February pay"

new_test "Delete is saved without choosing Exit"
run "${SALARY[@]}" "${RENT[@]}" 3 1
run 2 7
has "Loaded 1 transactions"
has_not "February pay"

new_test "Wrong dates are refused"
run 1 hello 2026-13-45 24/02/2026 2026-02-30 2025-02-29 2026-2-5 2026-02-20-and-more 2024-02-29 10 1 Food Lunch 2 7
if [ "$(grep -o 'Invalid date' <<< "$OUT" | wc -l)" = 7 ]; then pass "refused 7 wrong dates"; else fail "should refuse 7 wrong dates"; fi
has "1     | 2024-02-29   | 10.00"

new_test "Wrong amounts are refused"
run 1 2026-02-20 nan inf -5 1,500 0.335 99999999999 0.10 1 Food Lunch 4 2026 2 7
if [ "$(grep -o 'Invalid amount' <<< "$OUT" | wc -l)" = 6 ]; then pass "refused 6 wrong amounts"; else fail "should refuse 6 wrong amounts"; fi
has "Total Expense: -0.10"

new_test "IDs stay unique after sorting and reopening"
run "${SALARY[@]}" "${RENT[@]}" "${FOOD1[@]}" 5 2 7
run "${MARCH[@]}" 2 7
has "4     | 2026-03-01"

new_test "Sorting"
run "${MARCH[@]}" "${SALARY[@]}" "${FOOD1[@]}" 5 1 7
if [ "$(grep -oE '\| 2026-0[23]-[0-9]{2}' <<< "$OUT" | tr -d '| \n')" = "2026-02-012026-02-242026-03-01" ]; then pass "by date"; else fail "by date"; fi
run 5 2 7
if [ "$(grep -oE '\| [0-9]+\.[0-9]{2} ' <<< "$OUT" | tr -d '|\n')" = " 99.99  150.50  12000.00 " ]; then pass "by amount"; else fail "by amount"; fi

new_test "Damaged count: file kept, entries recovered"
run "${SALARY[@]}" "${RENT[@]}" 7
printf '\xff\xff\xff\x7f' | dd of=data/transactions.dat bs=1 conv=notrunc 2> /dev/null
cp data/transactions.dat before.dat
run 2 7
has "Recovered 2 transactions"
has "February pay"
if cmp -s before.dat data/transactions.dat.damaged-1; then pass "damaged file is kept unchanged"; else fail "damaged file should be kept unchanged"; fi
run 2 7
has "Loaded 2 transactions"

new_test "Cut-off file: file kept, entries recovered"
run "${SALARY[@]}" "${RENT[@]}" 7
truncate -s 250 data/transactions.dat
run 2 7
has "Recovered 1 transactions"
if [ -f data/transactions.dat.damaged-1 ]; then pass "damaged file is kept"; else fail "damaged file should be kept"; fi

new_test "Export to CSV"
run 1 2026-02-20 10 1 'Food, "fast"' 'He said "hi"' 6 7
if [ "$(tail -1 expense_report.csv)" = '1,2026-02-20,10.00,EXPENSE,"Food, ""fast""","He said ""hi"""' ]; then pass "quotes and commas"; else fail "quotes and commas"; cat expense_report.csv; fi

echo
if [ "$FAILED" = 0 ]; then echo "All tests passed."; else echo "Some tests FAILED."; fi
exit $FAILED
