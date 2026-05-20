"""
router.py — FastAPI router replacing menu.py.
Serves full pages AND HTMX partials for every feature.
"""

from __future__ import annotations

import calendar
from datetime import date, datetime
from typing import Annotated, Optional

from fastapi import APIRouter, Form, Query, Request, Response
from fastapi.responses import HTMLResponse
from fastapi.templating import Jinja2Templates

from expense import Expense, CATEGORIES
from manager import ExpenseManager

templates = Jinja2Templates(directory="templates")

router = APIRouter()


# ─────────────────────────────────────────────────────────────────────────────
#  Dependency accessor (injected by app.py)
# ─────────────────────────────────────────────────────────────────────────────

_mgr: Optional[ExpenseManager] = None


def set_manager(m: ExpenseManager) -> None:
    global _mgr
    _mgr = m


def get_manager() -> ExpenseManager:
    assert _mgr is not None, "ExpenseManager not initialised"
    return _mgr


# ─────────────────────────────────────────────────────────────────────────────
#  Helper
# ─────────────────────────────────────────────────────────────────────────────

def _ctx(request: Request, **extra) -> dict:
    mgr  = get_manager()
    today = date.today()
    return {
        "request":    request,
        "categories": CATEGORIES,
        "today":      today.strftime("%Y-%m-%d"),
        "total":      mgr.total(),
        "count":      mgr.count,
        **extra,
    }


# ─────────────────────────────────────────────────────────────────────────────
#  Pages
# ─────────────────────────────────────────────────────────────────────────────

@router.get("/", response_class=HTMLResponse)
async def dashboard(request: Request):
    mgr   = get_manager()
    today = date.today()

    monthly    = mgr.monthly_totals()
    cat_totals = mgr.category_totals()
    recent     = mgr.sorted()[:8]
    stats      = mgr.monthly_stats(today.year, today.month)

    # sparkline data for last 6 months
    labels  = list(monthly.keys())[-6:]
    amounts = [monthly[k] for k in labels]

    return templates.TemplateResponse("dashboard.html", _ctx(
        request,
        recent      = recent,
        monthly     = monthly,
        cat_totals  = cat_totals,
        labels      = labels,
        amounts     = amounts,
        month_stats = stats,
        highest     = mgr.highest(),
        lowest      = mgr.lowest(),
        avg         = mgr.average(),
        top_cat     = mgr.most_used_category(),
    ))


@router.get("/expenses", response_class=HTMLResponse)
async def expenses_page(
    request: Request,
    page:    int    = Query(1, ge=1),
    sort:    str    = Query("date"),
    order:   str    = Query("desc"),
    search:  str    = Query(""),
    cat:     str    = Query(""),
):
    mgr      = get_manager()
    page_size = 15
    all_exp   = mgr.search(search) if search else mgr.get_all()
    if cat:
        all_exp = [e for e in all_exp if e.category == cat]
    all_exp    = mgr.sorted(all_exp, key=sort, reverse=(order == "desc"))
    total_pages = max(1, (len(all_exp) + page_size - 1) // page_size)
    page        = max(1, min(page, total_pages))
    start       = (page - 1) * page_size
    paged       = all_exp[start : start + page_size]

    return templates.TemplateResponse("expenses.html", _ctx(
        request,
        expenses    = paged,
        all_count   = len(all_exp),
        page        = page,
        total_pages = total_pages,
        sort        = sort,
        order       = order,
        search      = search,
        cat         = cat,
        subtotal    = mgr.total(all_exp),
    ))


@router.get("/reports", response_class=HTMLResponse)
async def reports_page(
    request: Request,
    year:  int = Query(date.today().year),
    month: int = Query(date.today().month),
):
    mgr   = get_manager()
    stats = mgr.monthly_stats(year, month)
    all_months = sorted(mgr.monthly_totals().keys(), reverse=True)

    return templates.TemplateResponse("reports.html", _ctx(
        request,
        stats      = stats,
        year       = year,
        month      = month,
        month_name = calendar.month_name[month],
        all_months = all_months,
        cat_totals = mgr.category_totals(),
    ))


# ─────────────────────────────────────────────────────────────────────────────
#  HTMX partials
# ─────────────────────────────────────────────────────────────────────────────

@router.post("/expenses/add", response_class=HTMLResponse)
async def add_expense(
    request:  Request,
    title:    Annotated[str,   Form()],
    category: Annotated[str,   Form()],
    amount:   Annotated[float, Form()],
    exp_date: Annotated[str,   Form(alias="date")],
    note:     Annotated[str,   Form()] = "",
):
    mgr = get_manager()
    try:
        parsed_date = datetime.strptime(exp_date, "%Y-%m-%d").date()
        exp = Expense(title=title, category=category, amount=amount,
                      date=parsed_date, note=note)
        mgr.add(exp)
        # return updated expense list partial
        expenses = mgr.sorted()[:15]
        return templates.TemplateResponse(
            "partials/expense_rows.html",
            _ctx(request, expenses=expenses, success=f"Added '{exp.title}' — ৳{exp.amount:,.2f}"),
        )
    except (ValueError, KeyError) as exc:
        return templates.TemplateResponse(
            "partials/error_toast.html",
            _ctx(request, error=str(exc)),
        )


@router.delete("/expenses/{expense_id}", response_class=HTMLResponse)
async def delete_expense(expense_id: str, request: Request):
    mgr = get_manager()
    try:
        removed = mgr.delete(expense_id)
        expenses = mgr.sorted()[:15]
        return templates.TemplateResponse(
            "partials/expense_rows.html",
            _ctx(request, expenses=expenses,
                 success=f"Deleted '{removed.title}'"),
        )
    except KeyError as exc:
        return templates.TemplateResponse(
            "partials/error_toast.html",
            _ctx(request, error=str(exc)),
        )


@router.get("/expenses/{expense_id}/edit", response_class=HTMLResponse)
async def edit_form(expense_id: str, request: Request):
    mgr = get_manager()
    try:
        exp = mgr.get_by_id(expense_id)
        return templates.TemplateResponse(
            "partials/edit_form.html",
            _ctx(request, exp=exp),
        )
    except KeyError as exc:
        return templates.TemplateResponse(
            "partials/error_toast.html",
            _ctx(request, error=str(exc)),
        )


@router.put("/expenses/{expense_id}", response_class=HTMLResponse)
async def update_expense(
    expense_id: str,
    request:    Request,
    title:    Annotated[str,   Form()],
    category: Annotated[str,   Form()],
    amount:   Annotated[float, Form()],
    exp_date: Annotated[str,   Form(alias="date")],
    note:     Annotated[str,   Form()] = "",
):
    mgr = get_manager()
    try:
        updated = mgr.update(
            expense_id, title=title, category=category,
            amount=amount, date=exp_date, note=note,
        )
        expenses = mgr.sorted()[:15]
        return templates.TemplateResponse(
            "partials/expense_rows.html",
            _ctx(request, expenses=expenses,
                 success=f"Updated '{updated.title}'"),
        )
    except (KeyError, ValueError) as exc:
        return templates.TemplateResponse(
            "partials/error_toast.html",
            _ctx(request, error=str(exc)),
        )


@router.get("/expenses/search/results", response_class=HTMLResponse)
async def search_results(request: Request, q: str = Query("")):
    mgr = get_manager()
    results = mgr.sorted(mgr.search(q)) if q else mgr.sorted()[:15]
    return templates.TemplateResponse(
        "partials/expense_rows.html",
        _ctx(request, expenses=results),
    )


@router.post("/backup", response_class=HTMLResponse)
async def backup(request: Request):
    mgr  = get_manager()
    dest = mgr.backup()
    return templates.TemplateResponse(
        "partials/error_toast.html",
        _ctx(request, success=f"Backup saved: {dest}", error=""),
    )
