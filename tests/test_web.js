// Automatic tests for the web page's calculations. Run them with: make test-web
// The last test gives the same entries to the C program and compares the results.
const assert = require("node:assert");
const { test } = require("node:test");
const { execFileSync } = require("node:child_process");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const calc = require("../docs/calc.js");

test("only real dates are accepted", () => {
  for (const good of ["2026-02-24", "2024-02-29", "2000-02-29"]) assert(calc.isValidDate(good), good);
  for (const bad of ["", "hello", "2026-13-45", "24/02/2026", "2026-02-30", "2025-02-29", "1900-02-29", "2026-2-5", "2101-01-01"]) {
    assert(!calc.isValidDate(bad), bad);
  }
});

test("only real amounts are accepted", () => {
  assert.equal(calc.parseAmount("150.50"), 15050);
  assert.equal(calc.parseAmount(" 1500 "), 150000);
  assert.equal(calc.parseAmount("1,500.5"), 150050);
  assert.equal(calc.parseAmount("1.15"), 115);
  assert.equal(calc.parseAmount("١٥٠٫٥"), 15050);
  assert.equal(calc.parseAmount("999999999.99"), 99999999999);
  for (const bad of ["", "nan", "-5", "0", "0.335", "1,50", "1e5", "1000000000", "abc", "."]) {
    assert.equal(calc.parseAmount(bad), null, bad);
  }
});

test("quotes in the export are written the way Excel expects", () => {
  const entry = { id: 1, date: "2026-02-20", cents: 1000, type: "EXPENSE", category: 'Food, "fast"', description: 'He said "hi"' };
  assert.equal(calc.toCsv([entry]).split("\n")[1], '1,2026-02-20,10.00,EXPENSE,"Food, ""fast""","He said ""hi"""');
});

test("new IDs are never repeated", () => {
  assert.equal(calc.nextId([]), 1);
  assert.equal(calc.nextId([{ id: 5 }, { id: 2 }]), 6);
});

test("the web page and the C program give the same results", () => {
  const folder = fs.mkdtempSync(path.join(os.tmpdir(), "expense-test-"));
  try {
    const months = ["2026-10", "2026-11", "2026-12"];
    const answers = [];
    for (const e of calc.SAMPLE_ENTRIES) {
      answers.push(1, e.date, (e.cents / 100).toFixed(2), e.type === "INCOME" ? 0 : 1, e.category, e.description);
    }
    for (const m of months) answers.push(4, ...m.split("-"));
    answers.push(6, 7);
    const output = execFileSync(path.join(__dirname, "..", "expense_tracker"),
      { cwd: folder, input: answers.join("\n") + "\n", encoding: "utf8", timeout: 10000 });

    for (const m of months) {
      const block = output.split("--- Summary for " + m)[1].split("=== Expense Tracker")[0];
      const shown = calc.entriesOfMonth(calc.SAMPLE_ENTRIES, m);
      const sum = calc.totals(shown);
      const money = (cents) => (cents / 100).toFixed(2);
      assert(block.includes("Total Income:  +" + money(sum.income) + "\n"), m);
      assert(block.includes("Total Expense: -" + money(sum.expense) + "\n"), m);
      assert(block.includes("Net Balance:    " + money(sum.net) + "\n"), m);
      for (const type of ["INCOME", "EXPENSE"]) {
        for (const c of calc.categoryTotals(shown, type)) {
          assert(block.includes("  " + c.name.padEnd(15) + " " + money(c.cents) + "\n"), m + " " + c.name);
        }
      }
    }
    assert.equal(fs.readFileSync(path.join(folder, "expense_report.csv"), "utf8"), calc.toCsv(calc.SAMPLE_ENTRIES));
  } finally {
    fs.rmSync(folder, { recursive: true });
  }
});
