# 💰 Expense Tracker v2.0

A **production-grade, terminal-based expense tracking application** built with Python 3 and clean OOP architecture.

---

## Features

| Area | Capabilities |
|---|---|
| **CRUD** | Add, view, edit, delete expenses |
| **Search & Filter** | Full-text search, filter by category / date range / month / amount |
| **Reports** | Monthly summary, category breakdown, overall analytics |
| **Charts** | ASCII horizontal bar charts + sparkline trends |
| **Budget** | Monthly budget limit with real-time warnings |
| **Savings** | Savings goal configuration |
| **Export** | Text summary exports, timestamped CSV backups |
| **Pagination** | Configurable page size for large datasets |
| **Sorting** | Sort by date, amount, title, or category (asc/desc) |
| **Colour UI** | Full ANSI colour support with graceful fallback |

---

## Project Structure

```
expense_tracker/
├── main.py          Entry point
├── expense.py       Expense data model
├── manager.py       Business logic layer
├── csv_handler.py   CSV persistence
├── menu.py          Terminal UI / menu system
├── utils.py         Colours, input helpers, ASCII charts
├── config.py        JSON config (auto-created)
├── expenses.csv     Data file (auto-created)
├── backups/         Timestamped backups
└── README.md
```

---

## Quick Start

```bash
cd expense_tracker
python main.py
```

**Requirements:** Python 3.8+, no third-party libraries.

---

## Configuration

Edit `config.json` (auto-generated on first run):

```json
{
  "csv_file": "expenses.csv",
  "backup_dir": "backups",
  "currency_symbol": "৳",
  "monthly_budget": 10000.0,
  "savings_goal": 5000.0,
  "page_size": 15,
  "default_sort": "date"
}
```

---

## Categories

`Food · Transport · Shopping · Bills · Entertainment · Health · Education · Other`

---

## Architecture

```
main.py
  └── Menu (menu.py)
        ├── ExpenseManager (manager.py)
        │     ├── Expense (expense.py)
        │     └── CSVHandler (csv_handler.py)
        ├── Config (config.py)
        └── utils.py  (colours, helpers, charts)
```

Each layer is independently testable. The architecture is ready for a future REST API or GUI wrapper — just replace `Menu` with a FastAPI router or Tkinter window, keeping `ExpenseManager` and below unchanged.

---

## Future Enhancements

- Web interface (FastAPI + HTMX)
- SQLite backend (swap `CSVHandler`)
- Multi-currency support
- Email/PDF report delivery
- Recurring expense automation
