"""
db_handler.py — SQLite persistence layer.
Drop-in replacement for CSVHandler; ExpenseManager works with either.
"""

from __future__ import annotations

import sqlite3
import shutil
from datetime import datetime
from pathlib import Path
from typing import List

from expense import Expense


_DDL = """
CREATE TABLE IF NOT EXISTS expenses (
    id       TEXT PRIMARY KEY,
    title    TEXT NOT NULL,
    category TEXT NOT NULL,
    amount   REAL NOT NULL,
    date     TEXT NOT NULL,
    note     TEXT DEFAULT ''
);
"""


class DBHandler:
    """SQLite persistence with the same public interface as CSVHandler."""

    def __init__(
        self,
        db_path: str = "expenses.db",
        backup_dir: str = "backups",
    ) -> None:
        self._db_path   = Path(db_path)
        self._backup_dir = Path(backup_dir)
        self._conn      = sqlite3.connect(str(self._db_path), check_same_thread=False)
        self._conn.row_factory = sqlite3.Row
        self._conn.execute("PRAGMA journal_mode=WAL;")
        self._conn.execute(_DDL)
        self._conn.commit()

    # ------------------------------------------------------------------ #

    def load(self) -> List[Expense]:
        cur = self._conn.execute(
            "SELECT id, title, category, amount, date, note FROM expenses ORDER BY date DESC"
        )
        rows = cur.fetchall()
        expenses: List[Expense] = []
        for row in rows:
            try:
                expenses.append(Expense.from_dict(dict(row)))
            except ValueError:
                pass
        return expenses

    def save(self, expenses: List[Expense]) -> None:
        """Full replace — mirrors CSVHandler.save() semantics."""
        with self._conn:
            self._conn.execute("DELETE FROM expenses")
            self._conn.executemany(
                "INSERT INTO expenses (id, title, category, amount, date, note) "
                "VALUES (:id, :title, :category, :amount, :date, :note)",
                [e.to_dict() for e in expenses],
            )

    def upsert(self, expense: Expense) -> None:
        """Insert or replace a single record (faster than full save)."""
        with self._conn:
            self._conn.execute(
                "INSERT OR REPLACE INTO expenses (id, title, category, amount, date, note) "
                "VALUES (:id, :title, :category, :amount, :date, :note)",
                expense.to_dict(),
            )

    def delete_one(self, expense_id: str) -> None:
        with self._conn:
            self._conn.execute("DELETE FROM expenses WHERE id = ?", (expense_id,))

    def backup(self) -> Path:
        self._backup_dir.mkdir(parents=True, exist_ok=True)
        ts   = datetime.now().strftime("%Y%m%d_%H%M%S")
        dest = self._backup_dir / f"expenses_backup_{ts}.db"
        shutil.copy2(self._db_path, dest)
        return dest

    def export_summary(self, content: str, filename: str = "") -> Path:
        if not filename:
            ts       = datetime.now().strftime("%Y%m%d_%H%M%S")
            filename = f"summary_{ts}.txt"
        dest = Path(filename)
        dest.write_text(content, encoding="utf-8")
        return dest

    @property
    def filepath(self) -> Path:          # keeps CSVHandler compat
        return self._db_path

    def close(self) -> None:
        self._conn.close()
