"""
app.py — FastAPI application factory.
Run with:  uvicorn app:app --reload --port 8000
"""

from __future__ import annotations

import os
from contextlib import asynccontextmanager
from pathlib import Path

from fastapi import FastAPI
from fastapi.staticfiles import StaticFiles
from fastapi.templating import Jinja2Templates

from config import Config
from db_handler import DBHandler
from manager import ExpenseManager
from csv_handler import CSVHandler
from router import router, set_manager

_HERE = Path(__file__).parent
os.chdir(_HERE)


@asynccontextmanager
async def lifespan(app: FastAPI):
    cfg = Config()

    # Prefer SQLite; fall back to CSV if db not wanted
    use_sqlite = cfg.get("use_sqlite", True)
    if use_sqlite:
        handler = DBHandler(
            db_path    = cfg.get("db_file", "expenses.db"),
            backup_dir = cfg.get("backup_dir", "backups"),
        )
        # One-time migration: import existing CSV into SQLite
        csv_path = Path(cfg.get("csv_file", "expenses.csv"))
        if csv_path.exists() and handler._conn.execute(
            "SELECT COUNT(*) FROM expenses"
        ).fetchone()[0] == 0:
            from csv_handler import CSVHandler as _CSV
            csv_expenses = _CSV(filepath=str(csv_path)).load()
            if csv_expenses:
                handler.save(csv_expenses)
                print(f"  ✔ Migrated {len(csv_expenses)} rows from CSV → SQLite")
    else:
        handler = CSVHandler(
            filepath   = cfg.get("csv_file", "expenses.csv"),
            backup_dir = cfg.get("backup_dir", "backups"),
        )

    mgr = ExpenseManager(handler)
    set_manager(mgr)
    print(f"  ✔ Expense Tracker ready — {mgr.count} expenses loaded")
    yield
    if use_sqlite:
        handler.close()


app = FastAPI(
    title       = "Expense Tracker",
    description = "Track · Analyse · Save · Grow",
    version     = "3.0.0",
    lifespan    = lifespan,
)

app.mount("/static", StaticFiles(directory="static"), name="static")
app.include_router(router)
