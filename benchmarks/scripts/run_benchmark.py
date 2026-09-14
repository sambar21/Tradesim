#!/usr/bin/env python3
"""Generate a deterministic workload and measure a TradeSim CLI executable."""

from __future__ import annotations

import argparse
import hashlib
import json
import platform
import random
import csv
import math
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path


def make_order(rng: random.Random, index: int, symbols: int, clients: int,
               ioc_rate: float, expiring_rate: float) -> str:
    symbol_index = rng.randrange(symbols)
    symbol = f"SYM{symbol_index:03d}"
    client = f"CLIENT{rng.randrange(clients):04d}"
    side = "BUY" if rng.random() < 0.5 else "SELL"
    # Do not use Python's hash(): it is intentionally randomized between
    # processes. A stable workload identity is required for comparisons.
    center = 100 + (symbol_index % 17)
    price = max(1, center + rng.randint(-8, 8))
    quantity = rng.randint(1, 500)
    if rng.random() < ioc_rate:
        duration = 0
    elif rng.random() < expiring_rate:
        duration = rng.randint(1, 10)
    else:
        duration = -1
    timestamp = index // 100
    return f"{timestamp} {client} {side} {symbol} ${price} #{quantity} {duration}\n"


def generate_workload(path: Path, seed: int, orders: int, symbols: int,
                      clients: int, ioc_rate: float,
                      expiring_rate: float) -> tuple[int, str]:
    rng = random.Random(seed)
    digest = hashlib.sha256()
    with path.open("wb") as output:
        for index in range(orders):
            line = make_order(rng, index, symbols, clients, ioc_rate,
                              expiring_rate).encode("ascii")
            output.write(line)
            digest.update(line)
    return path.stat().st_size, digest.hexdigest()


def run_once(executable: Path, workload: Path, engine_args: list[str],
             latency_csv: Path | None = None) -> dict:
    started = time.perf_counter_ns()
    try:
        with workload.open("rb") as input_file:
            command = [str(executable), *engine_args]
            if latency_csv is not None:
                command.extend(["--latency-csv", str(latency_csv)])
            process = subprocess.run(
                command, stdin=input_file,
                stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                check=False,
            )
        error = None
        return_code = process.returncode
        stdout_bytes = len(process.stdout)
        stderr_bytes = len(process.stderr)
    except OSError as exc:
        error = f"{type(exc).__name__}: {exc}"
        return_code = None
        stdout_bytes = 0
        stderr_bytes = 0
    elapsed_ns = time.perf_counter_ns() - started
    return {
        "elapsed_ns": elapsed_ns,
        "elapsed_seconds": elapsed_ns / 1_000_000_000,
        "return_code": return_code,
        "valid": error is None and return_code == 0,
        "error": error,
        "stdout_bytes": stdout_bytes,
        "stderr_bytes": stderr_bytes,
        "latency_csv": str(latency_csv) if latency_csv else None,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--engine-label", default="unspecified")
    parser.add_argument("--build-label", default="unspecified")
    parser.add_argument("--engine-arg", action="append", default=[])
    parser.add_argument("--latency-csv-dir", type=Path)
    parser.add_argument("--orders", type=int, default=100_000)
    parser.add_argument("--symbols", type=int, default=16)
    parser.add_argument("--clients", type=int, default=256)
    parser.add_argument("--seed", type=int, default=20260913)
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--warmups", type=int, default=1)
    parser.add_argument("--ioc-rate", type=float, default=0.05)
    parser.add_argument("--expiring-rate", type=float, default=0.05)
    parser.add_argument("--output-dir", type=Path,
                        default=Path("benchmarks/results"))
    args = parser.parse_args()

    if args.orders <= 0 or args.repeats <= 0 or args.warmups < 0:
        parser.error("orders and repeats must be positive; warmups cannot be negative")
    if not 0 <= args.ioc_rate <= 1 or not 0 <= args.expiring_rate <= 1:
        parser.error("rates must be between 0 and 1")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    # Keep the exact input beside the JSON result. This is intentional: the
    # workload is evidence and may be replayed against a later engine build.
    workload = args.output_dir / (
        f"workload-{args.seed}-{args.orders}-{args.symbols}-{args.clients}.txt")
    input_bytes, workload_sha256 = generate_workload(
        workload, args.seed, args.orders, args.symbols, args.clients,
        args.ioc_rate, args.expiring_rate)
    runs = []
    for _ in range(args.warmups):
        run_once(args.executable, workload, args.engine_arg)
    if args.latency_csv_dir is not None:
        args.latency_csv_dir.mkdir(parents=True, exist_ok=True)
    for run_index in range(args.repeats):
        latency_csv = None
        if args.latency_csv_dir is not None:
            latency_csv = args.latency_csv_dir / f"latency-{run_index + 1}.csv"
        runs.append(run_once(args.executable, workload, args.engine_arg, latency_csv))

    valid_runs = [run for run in runs if run["valid"]]
    for run in valid_runs:
        run["orders_per_second"] = args.orders / run["elapsed_seconds"]
        if run["latency_csv"] is not None:
            samples = read_latency_csv(Path(run["latency_csv"]))
            run["latency_samples"] = len(samples)
            run["latency_percentiles_ns"] = {
                "p50": percentile(samples, 0.50),
                "p99": percentile(samples, 0.99),
                "p999": percentile(samples, 0.999),
            }

    result = {
        "schema": "tradesim-benchmark/v1",
        "created_at": datetime.now(timezone.utc).isoformat(),
        "engine": str(args.executable),
        "engine_label": args.engine_label,
        "build_label": args.build_label,
        "git_revision": git_revision(),
        "environment": {
            "platform": platform.platform(),
            "python": platform.python_version(),
            "machine": platform.machine(),
            "processor": platform.processor(),
        },
        "workload": {
            "orders": args.orders,
            "symbols": args.symbols,
            "clients": args.clients,
            "seed": args.seed,
            "input_bytes": input_bytes,
            "sha256": workload_sha256,
            "ioc_rate": args.ioc_rate,
            "expiring_rate": args.expiring_rate,
        },
        "protocol": {
            "warmups": args.warmups,
            "repeats": args.repeats,
            "latency_percentiles": None,
            "concurrency": None,
            "engine_args": args.engine_arg,
        },
        "runs": runs,
        "summary": {
            "valid_runs": len(valid_runs),
            "median_orders_per_second": median(
                [run["orders_per_second"] for run in valid_runs]),
        },
    }
    output = args.output_dir / f"run-{datetime.now().strftime('%Y%m%d-%H%M%S')}.json"
    output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"result": str(output), "summary": result["summary"]}, indent=2))
    return 0 if len(valid_runs) == args.repeats else 2


def median(values: list[float]) -> float | None:
    if not values:
        return None
    ordered = sorted(values)
    middle = len(ordered) // 2
    if len(ordered) % 2:
        return ordered[middle]
    return (ordered[middle - 1] + ordered[middle]) / 2


def read_latency_csv(path: Path) -> list[int]:
    with path.open(newline="", encoding="utf-8") as input_file:
        reader = csv.DictReader(input_file)
        return [int(row["latency_ns"]) for row in reader]


def percentile(values: list[int], fraction: float) -> int | None:
    if not values:
        return None
    ordered = sorted(values)
    rank = max(1, math.ceil(fraction * len(ordered)))
    return ordered[rank - 1]


def git_revision() -> str | None:
    try:
        completed = subprocess.run(
            ["git", "rev-parse", "HEAD"],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
            text=True, check=False)
        return completed.stdout.strip() if completed.returncode == 0 else None
    except OSError:
        return None


if __name__ == "__main__":
    sys.exit(main())
