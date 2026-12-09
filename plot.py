#!/usr/bin/env python3
import csv
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


PROJECT_DIR = Path(r"e:\C repos\SmartPointers")
TIME_CSV = PROJECT_DIR / "time_benchmark.csv"
OUTPUT_DIR = PROJECT_DIR

LINE_STYLES = [
    {"linestyle": "-",  "linewidth": 2.5, "alpha": 1.0},
    {"linestyle": "--", "linewidth": 2.0, "alpha": 1.0},
    {"linestyle": ":",  "linewidth": 3.0, "alpha": 1.0},
    {"linestyle": "-.", "linewidth": 2.0, "alpha": 1.0},
    {"linestyle": "-",  "linewidth": 1.5, "alpha": 0.7},
]

def read_csv(path):
    if not path.exists():
        print(f"[plot.py] Файл не найден: {path}", file=sys.stderr)
        return []
    with path.open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))

def group_by(rows, key_fields, value_field, cast):
    """rows -> {(key1, key2, ...): [(count, value), ...]}"""
    grouped = defaultdict(list)
    for row in rows:
        key = tuple(row[k] for k in key_fields)
        grouped[key].append((int(row["count"]), cast(row[value_field])))
    for key in grouped:
        grouped[key].sort()
    return grouped

def plot_series(series, title, xlabel, ylabel, out_path,
                log_x=True, log_y=True):
    if not series:
        print(f"[plot.py] Нет данных для {out_path}", file=sys.stderr)
        return

    fig, ax = plt.subplots(figsize=(11, 7))
    for i, (label, points) in enumerate(series.items()):
        xs = [p[0] for p in points]
        ys = [p[1] for p in points]
        style = LINE_STYLES[i % len(LINE_STYLES)]
        ax.plot(xs, ys, marker="o", markersize=5, label=label, **style)

    if log_x:
        ax.set_xscale("log")
    if log_y:
        ax.set_yscale("log")
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize=8, loc="best", ncol=2)
    fig.tight_layout()
    out_file = OUTPUT_DIR / out_path
    try:
        fig.savefig(str(out_file), dpi=150)
        print(f"[plot.py] Сохранено: {out_file}")
    except Exception as e:
        print(f"[plot.py] Ошибка сохранения {out_file}: {e}", file=sys.stderr)
        fallback = Path(out_path)
        fig.savefig(str(fallback), dpi=150)
        print(f"[plot.py] Сохранено (fallback): {fallback.resolve()}")

    plt.close(fig)

def plot_time():
    rows = read_csv(TIME_CSV)
    if not rows:
        return

    grouped = group_by(rows, ("test", "implementation"), "time_ms", float)

    by_test = defaultdict(dict)
    for (test, impl), points in grouped.items():
        by_test[test][impl] = points

    for test, series in by_test.items():
        title = f"Время: {test}"
        out = f"plot_time_{test}.png"
        plot_series(series, title, "count", "time_ms (мс)", out,
                    log_x=True, log_y=True)


def main():
    plot_time()


if __name__ == "__main__":
    main()