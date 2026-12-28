// All the checks and calculations of the web page.
// They follow the same rules as the C program in the src folder.
// Amounts are kept in whole cents (piasters), so totals are always exact.

const MAX_CENTS = 99999999999; // 999,999,999.99, same limit as the C program

// Made-up entries, so visitors have something to look at
const SAMPLE_ENTRIES = [
  ["2026-10-01", 1400000, "INCOME", "Salary", "October salary"],
  ["2026-10-02", 450000, "EXPENSE", "Rent", "Apartment rent"],
  ["2026-10-05", 132050, "EXPENSE", "Groceries", "Supermarket"],
  ["2026-10-11", 42000, "EXPENSE", "Internet", "Monthly package"],
  ["2026-10-14", 38575, "EXPENSE", "Electricity", "September bill"],
  ["2026-10-19", 61000, "EXPENSE", "Transport", "Metro and taxis"],
  ["2026-10-24", 96525, "EXPENSE", "Groceries", "Supermarket"],
  ["2026-11-01", 1400000, "INCOME", "Salary", "November salary"],
  ["2026-11-02", 450000, "EXPENSE", "Rent", "Apartment rent"],
  ["2026-11-07", 118000, "EXPENSE", "Groceries", "Supermarket"],
  ["2026-11-11", 42000, "EXPENSE", "Internet", "Monthly package"],
  ["2026-11-15", 210000, "EXPENSE", "Health", "Dentist"],
  ["2026-11-20", 54050, "EXPENSE", "Transport", "Metro and taxis"],
  ["2026-11-26", 87525, "EXPENSE", "Groceries", "Supermarket"],
  ["2026-12-01", 1400000, "INCOME", "Salary", "December salary"],
  ["2026-12-02", 450000, "EXPENSE", "Rent", "Apartment rent"],
  ["2026-12-06", 124575, "EXPENSE", "Groceries", "Supermarket"],
  ["2026-12-10", 250000, "INCOME", "Freelance", "Data entry job"],
  ["2026-12-11", 42000, "EXPENSE", "Internet", "Monthly package"],
  ["2026-12-14", 36050, "EXPENSE", "Electricity", "November bill"],
  ["2026-12-18", 58000, "EXPENSE", "Transport", "Metro and taxis"],
  ["2026-12-22", 74525, "EXPENSE", "Eating out", "Dinner with family"],
  ["2026-12-26", 90550, "EXPENSE", "Groceries", "Supermarket"],
].map(([date, cents, type, category, description], i) => (
  { id: i + 1, date, cents, type, category, description }
));

// Accepts only real calendar dates written as YYYY-MM-DD
function isValidDate(text) {
  if (!/^\d{4}-\d{2}-\d{2}$/.test(text)) return false;
  const [year, month, day] = text.split("-").map(Number);
  if (year < 1900 || year > 2100 || month < 1 || month > 12) return false;
  const daysInMonth = new Date(Date.UTC(year, month, 0)).getUTCDate();
  return day >= 1 && day <= daysInMonth;
}

// "150.50" becomes 15050. Returns null if the text is not a valid amount.
function parseAmount(text) {
  const clean = text.trim()
    .replace(/[٠-٩]/g, (d) => "٠١٢٣٤٥٦٧٨٩".indexOf(d)) // Arabic digits
    .replace("٫", ".");
  if (!/^(\d+|\d{1,3}(,\d{3})+)(\.\d{1,2})?$/.test(clean)) return null;
  const [whole, decimals = ""] = clean.replace(/,/g, "").split(".");
  const cents = Number(whole) * 100 + Number(decimals.padEnd(2, "0"));
  return cents > 0 && cents <= MAX_CENTS ? cents : null;
}

// Is this a complete entry? Used when reading saved entries back.
function isValidEntry(e) {
  return e !== null && typeof e === "object" &&
    Number.isInteger(e.id) && e.id > 0 &&
    typeof e.date === "string" && isValidDate(e.date) &&
    Number.isInteger(e.cents) && e.cents >= 0 && e.cents <= MAX_CENTS &&
    (e.type === "INCOME" || e.type === "EXPENSE") &&
    typeof e.category === "string" && typeof e.description === "string";
}

function nextId(entries) {
  return entries.reduce((highest, e) => Math.max(highest, e.id), 0) + 1;
}

// month is "2026-12", or "" for every month
function entriesOfMonth(entries, month) {
  return entries.filter((e) => e.date.startsWith(month));
}

function totals(entries) {
  let income = 0;
  let expense = 0;
  for (const e of entries) {
    if (e.type === "INCOME") income += e.cents;
    else expense += e.cents;
  }
  return { income, expense, net: income - expense };
}

// "Food" and "food" count as the same category. Biggest total first.
function categoryTotals(entries, type) {
  const groups = new Map();
  for (const e of entries) {
    if (e.type !== type) continue;
    const key = e.category.toLowerCase();
    if (!groups.has(key)) groups.set(key, { name: e.category || "(no category)", cents: 0 });
    groups.get(key).cents += e.cents;
  }
  return [...groups.values()].sort((a, b) => b.cents - a.cents);
}

// order is "date" or "amount", smallest first
function sortEntries(entries, order) {
  return [...entries].sort((a, b) =>
    order === "amount" ? a.cents - b.cents : a.date < b.date ? -1 : a.date > b.date ? 1 : 0);
}

// 1234567 becomes "12,345.67"
function formatMoney(cents) {
  const text = (Math.abs(cents) / 100).toLocaleString("en-US",
    { minimumFractionDigits: 2, maximumFractionDigits: 2 });
  return (cents < 0 ? "-" : "") + text;
}

// The same columns as the C program's export
function toCsv(entries) {
  const quote = (text) => '"' + text.replace(/"/g, '""') + '"';
  const lines = entries.map((e) =>
    [e.id, e.date, (e.cents / 100).toFixed(2), e.type, quote(e.category), quote(e.description)].join(","));
  return ["ID,Date,Amount,Type,Category,Description", ...lines].join("\n") + "\n";
}

// Lets the automatic tests (Node.js) use these functions. Browsers skip this.
if (typeof module !== "undefined") {
  module.exports = {
    SAMPLE_ENTRIES, isValidDate, parseAmount, isValidEntry, nextId, entriesOfMonth,
    totals, categoryTotals, sortEntries, formatMoney, toCsv,
  };
}
