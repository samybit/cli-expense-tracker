// Connects the page (index.html) to the calculations (calc.js).

const STORAGE_KEY = "expense-tracker-entries";
const $ = (id) => document.getElementById(id);

let entries = load();
let month = latestMonth();
let undoEntries = null; // The list and month as they were before the last change
let undoMonth = "";

// ---------- Saving in this browser ----------

function load() {
  try {
    const saved = JSON.parse(localStorage.getItem(STORAGE_KEY));
    if (Array.isArray(saved) && saved.every(isValidEntry)) return saved;
  } catch {
    // Storage is blocked or unreadable: show the sample data
  }
  return [...SAMPLE_ENTRIES];
}

function save() {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(entries));
    return true;
  } catch {
    return false;
  }
}

// Every change goes through here: remember the old list, save, redraw
function change(newEntries, message, newMonth = month) {
  undoEntries = entries;
  undoMonth = month;
  month = newMonth;
  entries = newEntries;
  const saved = save();
  if (month !== "" && entriesOfMonth(entries, month).length === 0) month = latestMonth();
  draw();
  showMessage(saved ? message : message + " This browser does not allow saving, so it will be lost when you close the page.", true);
}

// ---------- Drawing the page ----------

function latestMonth() {
  return entries.reduce((latest, e) => (e.date > latest ? e.date : latest), "").slice(0, 7);
}

function monthName(value) {
  const [year, number] = value.split("-").map(Number);
  return new Date(Date.UTC(year, number - 1, 1))
    .toLocaleDateString("en-GB", { month: "long", year: "numeric", timeZone: "UTC" });
}

// Makes one element. Text is always added as plain text, never as HTML.
function make(tag, className, text) {
  const element = document.createElement(tag);
  if (className) element.className = className;
  if (text !== undefined) element.textContent = text;
  return element;
}

function drawMonths() {
  const months = [...new Set(entries.map((e) => e.date.slice(0, 7)))].sort().reverse();
  $("month").replaceChildren(
    ...months.map((m) => new Option(monthName(m), m)),
    new Option("All months", ""));
  $("month").value = month;
}

function drawCategories(listId, items) {
  $(listId).replaceChildren(...items.map((item) => {
    const row = make("li");
    const name = make("span", "", item.name);
    name.dir = "auto";
    row.append(name, make("span", "number", formatMoney(item.cents)));
    return row;
  }));
  $(listId).previousElementSibling.hidden = items.length === 0;
}

function drawTable(shown) {
  $("rows").replaceChildren(...sortEntries(shown, $("sort").value).map((e) => {
    const row = make("tr");
    const description = make("td", "description", e.description || "-");
    const category = make("td", "category", e.category || "(no category)");
    description.dir = category.dir = "auto";

    const button = make("button", "delete", "Delete");
    button.type = "button";
    button.setAttribute("aria-label", "Delete " + (e.description || e.category || "entry") + ", " + e.date);
    button.addEventListener("click", () => {
      change(entries.filter((other) => other.id !== e.id), "Entry deleted.");
    });
    const action = make("td", "action");
    action.append(button);

    const money = formatMoney(e.cents);
    row.append(
      make("td", "date", e.date), description, category,
      make("td", "number income", e.type === "INCOME" ? money : ""),
      make("td", "number expense", e.type === "EXPENSE" ? money : ""),
      action);
    return row;
  }));
}

function draw() {
  drawMonths();
  const shown = entriesOfMonth(entries, month);
  const sum = totals(shown);

  $("income").textContent = $("foot-income").textContent = formatMoney(sum.income);
  $("expense").textContent = $("foot-expense").textContent = formatMoney(sum.expense);
  $("net").textContent = formatMoney(sum.net);
  $("net").classList.toggle("negative", sum.net < 0);

  drawTable(shown);
  drawCategories("expense-categories", categoryTotals(shown, "EXPENSE"));
  drawCategories("income-categories", categoryTotals(shown, "INCOME"));

  $("table").hidden = $("categories").hidden = shown.length === 0;
  $("empty").hidden = shown.length > 0;
  $("export").disabled = entries.length === 0;
  $("category-names").replaceChildren(
    ...[...new Set(entries.map((e) => e.category))].filter(Boolean).sort().map((name) => new Option("", name)));
}

function showMessage(text, canUndo) {
  $("message").hidden = false;
  $("message-text").textContent = text;
  $("undo").hidden = !canUndo;
}

// ---------- Buttons and form ----------

$("month").addEventListener("change", () => { month = $("month").value; draw(); });
$("sort").addEventListener("change", draw);

$("undo").addEventListener("click", () => {
  entries = undoEntries;
  month = undoMonth;
  save();
  draw();
  showMessage("Change undone.", false);
});

$("form").addEventListener("submit", (event) => {
  event.preventDefault();
  const date = $("date").value;
  const cents = parseAmount($("amount").value);
  const dateOk = isValidDate(date);

  $("date-error").hidden = dateOk;
  $("amount-error").hidden = cents !== null;
  $("date").setAttribute("aria-invalid", !dateOk);
  $("amount").setAttribute("aria-invalid", cents === null);
  if (!dateOk) return $("date").focus();
  if (cents === null) return $("amount").focus();

  const newMonth = date.slice(0, 7); // Show the month of the new entry
  change([...entries, {
    id: nextId(entries),
    date,
    cents,
    type: document.querySelector("input[name=type]:checked").value,
    category: $("category").value.trim(),
    description: $("description").value.trim(),
  }], "Entry added to " + monthName(newMonth) + ".", newMonth);
  $("amount").value = $("category").value = $("description").value = "";
});

$("export").addEventListener("click", () => {
  // The first character tells Excel to read Arabic text correctly
  const file = new Blob(["\ufeff" + toCsv(sortEntries(entries, $("sort").value))], { type: "text/csv" });
  const link = make("a");
  link.href = URL.createObjectURL(file);
  link.download = "expense_report.csv";
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 10000);
});

$("clear").addEventListener("click", () => change([], "All entries removed."));
$("sample").addEventListener("click", () => {
  change([...SAMPLE_ENTRIES], "Sample data loaded.", SAMPLE_ENTRIES.at(-1).date.slice(0, 7));
});

// Start with today's date in the form
const today = new Date();
$("date").value = [today.getFullYear(), today.getMonth() + 1, today.getDate()]
  .map((n) => String(n).padStart(2, "0")).join("-");
draw();
