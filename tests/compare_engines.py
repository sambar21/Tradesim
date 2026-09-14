#!/usr/bin/env python3
"""Compare reference and threaded fill streams on a deterministic replay."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def run_fill_export(executable: Path, input_text: str, output: Path, args: list[str]) -> None:
    completed = subprocess.run(
        [str(executable), *args, "--fills-csv", str(output)],
        input=input_text,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    if completed.returncode != 0:
        raise AssertionError(f"engine failed: {completed.stderr}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--threaded", type=Path, required=True)
    parser.add_argument("--workers", type=int, default=2)
    args = parser.parse_args()
    input_text = (ROOT / "tests/fixtures/sample.input").read_text()
    output_dir = ROOT / "tests/artifacts/equivalence"
    output_dir.mkdir(parents=True, exist_ok=True)
    reference_output = output_dir / "reference.csv"
    threaded_output = output_dir / "threaded.csv"
    run_fill_export(args.reference.resolve(), input_text, reference_output, ["--verify"])
    run_fill_export(args.threaded.resolve(), input_text, threaded_output,
                    ["--workers", str(args.workers)])
    if reference_output.read_bytes() != threaded_output.read_bytes():
        raise AssertionError("reference and threaded fill streams differ")
    print("PASS reference versus threaded fill equivalence")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except AssertionError as error:
        print(f"FAIL {error}", file=sys.stderr)
        sys.exit(1)
