# TradeSim

TradeSim is a C++ exchange engine built around one practical question:

Can a matching engine process a large, repeatable order stream while keeping
matching behavior, risk decisions, and account state correct?

The project started as a small single-threaded simulator. It is now being
reworked into a measured exchange core with deterministic replay, pre-trade
risk, fill-level P&L, and symbol-owned concurrency.

## What works today

- Limit order matching with price-time priority
- Partial fills, IOC orders, expiration, and cancellation
- Per-client per-symbol position limits
- Aggregate executed-notional circuit breaker
- Explicit risk rejection reasons
- Cash and position accounting
- Fill-level mark-to-market P&L output
- Native p50, p99, and p999 latency sampling
- Deterministic reference versus threaded fill equivalence tests
- Reproducible 1M-order workloads
- Bounded worker queues with symbol ownership

## Measured results

There are two measurement boundaries, and they should not be confused.

The CLI path includes text parsing and process behavior. Its 1M-order
single-threaded baseline is about 677K orders per second.

The native typed path loads orders before timing. On the same preserved 1M
order stream, the reference engine measured about 1.37M orders per second and
the eight-worker matching engine measured about 3.21M orders per second. Both
produced the same fill digest, which is about a 2.34x engine-level matching
speedup.

The 2.34x result is deliberately qualified. Threaded risk reservations, P&L
aggregation, cancellation routing, and concurrent latency reporting are still
being integrated.

Full evidence is in [baseline-results.md](benchmarks/docs/baseline-results.md).

## Architecture

The single-threaded engine is the correctness reference. The threaded engine
assigns each symbol to one worker and gives each worker ownership of its books.
The current queue is a preallocated single-producer single-consumer ring
buffer. Worker fills are kept local and compared after the run.

The planned final architecture adds sharded risk and accounting ownership,
resting-order reservations, native stage timings, and concurrent latency
reporting. The design is intentionally limited to a single-process exchange
core. Network protocols, persistence, market data distribution, and a full
brokerage account system are outside the project.

## Build

The repository targets C++17. With LLVM or another compatible compiler:

```powershell
clang++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp Market.cpp OrderBook.cpp -o main-clang.exe
clang++ -std=c++17 -O2 -Wall -Wextra -pedantic threaded_main.cpp threaded/ThreadedEngine.cpp OrderBook.cpp -o threaded-clang.exe
clang++ -std=c++17 -O2 -Wall -Wextra -pedantic native_benchmark.cpp Market.cpp OrderBook.cpp threaded/ThreadedEngine.cpp -o native-bench.exe
```

## Tests

```powershell
python tests/run_tests.py --executable .\main-clang.exe
python tests/compare_engines.py --reference .\main-clang.exe --threaded .\threaded-clang.exe --workers 8
```

The tests cover replay behavior, price-time priority, IOC orders, expiration,
risk rejection, P&L, cancellation, malformed input, accounting invariants, and
reference versus threaded fill equivalence.

## Native benchmark

The preserved 1M workload can be replayed without timing text parsing:

```powershell
Get-Content benchmarks/results/baseline-1m/workload-20260913-1000000-16-256.txt | .\native-bench.exe --mode reference --warmups 1 --repeats 3
Get-Content benchmarks/results/baseline-1m/workload-20260913-1000000-16-256.txt | .\native-bench.exe --mode threaded --workers 8 --warmups 1 --repeats 3
```

## Project guide

- [Project scope](PROJECT_SCOPE.md)
- [Architecture](docs/architecture.md)
- [Major rework plan](docs/major-rework-plan.md)
- [Progress against resume bullets](docs/progress.md)
- [Threaded design](docs/threaded-design.md)
- [Resume draft](docs/resume-draft.md)
- [Benchmark plan](benchmarks/docs/benchmark-plan.md)
- [Design research](docs/design-research.md)
- [Chronological work log](docs/work-log.md)
