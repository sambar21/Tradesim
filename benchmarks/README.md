# Exchange benchmark suite

This directory owns the performance evidence for TradeSim. It is intentionally
separate from the matching-engine implementation so that the workload,
measurement method, and results remain stable while the engine changes.

The project scope, architecture, roadmap, and resume wording are maintained in
the repository root and `docs/` directory.

## Contents

- `docs/benchmark-plan.md` - scope, metrics, workload model, and acceptance rules.
- `docs/decision-log.md` - dated design decisions and their rationale.
- `docs/issues-log.md` - problems found during the series and their disposition.
- `configs/baseline.json` - reproducible default workload configuration.
- `scripts/run_benchmark.py` - workload generator and engine runner.
- `results/` - generated JSON results; keep raw evidence from benchmark runs.

## First baseline run

From the repository root:

```powershell
python benchmarks/scripts/run_benchmark.py --executable .\main.exe --engine-label baseline --build-label clang22-c++17-O2 --orders 100000 --repeats 3
```

The current legacy executable may not run on Windows because the repository
contains prebuilt artifacts but no Windows compiler. The harness will report
that failure as a structured result instead of silently treating it as a
benchmark.

The first version measures end-to-end CLI throughput. Per-order latency and
concurrent throughput are deliberately marked unavailable until the engine has
an instrumentable benchmark API.
