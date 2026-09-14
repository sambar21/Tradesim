#!/usr/bin/env python3
"""Run deterministic correctness checks against a TradeSim executable."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def run_case(executable: Path, input_text: str, args: list[str] | None = None) -> str:
    completed = subprocess.run(
        [str(executable), *(args or [])],
        input=input_text,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    if completed.returncode != 0:
        raise AssertionError(
            f"process failed with code {completed.returncode}: {completed.stderr}")
    return completed.stdout


def assert_input_rejected(executable: Path, input_text: str) -> None:
    completed = subprocess.run(
        [str(executable)],
        input=input_text,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    if completed.returncode == 0:
        raise AssertionError("malformed input was accepted")


def assert_contains(output: str, *fragments: str) -> None:
    for fragment in fragments:
        if fragment not in output:
            raise AssertionError(f"missing output fragment: {fragment!r}\n{output}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", type=Path, required=True)
    args = parser.parse_args()
    executable = args.executable.resolve()
    if not executable.exists():
        parser.error(f"executable does not exist: {executable}")

    fixture_input = (ROOT / "tests/fixtures/sample.input").read_text()
    expected = (ROOT / "tests/fixtures/sample.expected").read_text().rstrip() + "\n"
    sample = run_case(executable, fixture_input, ["--verbose", "--median", "--midpoint"])
    if sample != expected:
        raise AssertionError("sample replay output differs from the checked-in expectation")

    priority = run_case(
        executable,
        "0 seller SELL XYZ $100 #10 -1\n"
        "0 first BUY XYZ $110 #5 -1\n"
        "0 second BUY XYZ $110 #5 -1\n",
        ["--verbose"],
    )
    assert_contains(
        priority,
        "first purchased 5 shares of XYZ from seller for $100/share",
        "second purchased 5 shares of XYZ from seller for $100/share",
        "Number of Completed Trades: 2",
        "Number of Shares Traded: 10",
    )

    ioc = run_case(
        executable,
        "0 seller SELL XYZ $100 #10 -1\n"
        "1 buyer BUY XYZ $100 #5 0\n",
    )
    assert_contains(ioc, "Number of Completed Trades: 1", "Number of Shares Traded: 5")

    expiry = run_case(
        executable,
        "0 seller SELL XYZ $100 #10 1\n"
        "2 buyer BUY XYZ $100 #5 -1\n",
    )
    assert_contains(expiry, "Number of Completed Trades: 0", "Number of Shares Traded: 0")

    risk = run_case(
        executable,
        "0 buyer BUY XYZ $100 #10 -1\n"
        "1 seller SELL XYZ $100 #10 -1\n",
        ["--position-limit", "5", "--risk-report"],
    )
    assert_contains(
        risk,
        "Risk Rejections: 2",
        "Risk Rejection position_limit: 2",
        "Number of Completed Trades: 0",
    )

    notional = run_case(
        executable,
        "0 seller SELL XYZ $100 #10 -1\n"
        "1 buyer BUY XYZ $100 #10 -1\n",
        ["--notional-limit", "500", "--risk-report"],
    )
    assert_contains(
        notional,
        "Risk Rejections: 2",
        "Risk Rejection aggregate_notional_limit: 2",
        "Number of Completed Trades: 0",
    )

    pnl_path = ROOT / "tests/artifacts/pnl.csv"
    pnl_path.parent.mkdir(parents=True, exist_ok=True)
    run_case(
        executable,
        "0 buyer BUY XYZ $100 #10 -1\n"
        "1 seller SELL XYZ $100 #10 -1\n",
        ["--pnl-csv", str(pnl_path)],
    )
    pnl = pnl_path.read_text()
    assert_contains(
        pnl,
        "fill_id,client,symbol,mark_price,position,cash,mark_to_market_pnl",
        "0,buyer,XYZ,100,10,-1000,0",
        "1,seller,XYZ,100,-10,1000,0",
    )

    cancellation = run_case(
        executable,
        "0 seller SELL XYZ $100 #10 -1\n"
        "1 CANCEL 0\n"
        "2 buyer BUY XYZ $100 #5 -1\n",
        ["--verify"],
    )
    assert_contains(cancellation, "Number of Completed Trades: 0", "Number of Shares Traded: 0")

    assert_input_rejected(executable, "0 buyer HOLD XYZ $100 #10 -1\n")
    assert_input_rejected(executable, "0 buyer BUY XYZ $0 #10 -1\n")

    print("PASS sample replay")
    print("PASS price-time priority")
    print("PASS IOC behavior")
    print("PASS order expiry")
    print("PASS position limit")
    print("PASS aggregate notional limit")
    print("PASS mark-to-market P&L ledger")
    print("PASS resting-order cancellation")
    print("PASS malformed input rejection")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except AssertionError as error:
        print(f"FAIL {error}", file=sys.stderr)
        sys.exit(1)
