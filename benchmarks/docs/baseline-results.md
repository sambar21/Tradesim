# Baseline results

Recorded: 2026-09-13

## Environment

- OS: Windows 10 10.0.19045
- CPU reported by Python: AMD64 Family 25 Model 33 Stepping 0, AuthenticAMD
- Compiler: Clang 22.1.8
- Language and build flags: C++17, `-O2 -Wall -Wextra -pedantic`
- Engine: legacy single-threaded CLI for the reference rows
- Git revision: `db477d11b4f5b1d4419e2367f366c4f67e638825`
- Warmups: 1
- Measured repetitions: 3

## Throughput

| Workload | Median throughput | Valid runs | Evidence |
|---|---:|---:|---|
| 100K orders, 16 symbols, 256 clients | 685,098 orders/sec | 3/3 | [`run-20260913-171830.json`](../results/baseline-100k/run-20260913-171830.json) |
| 1M orders, 16 symbols, 256 clients | 676,856 orders/sec | 3/3 | [`run-20260913-171845.json`](../results/baseline-1m/run-20260913-171845.json) |
| threaded SPSC direct match, 8 workers, 64 symbols, 1M orders | 721,997 orders/sec | 3/3 | [`run-20260913-182335.json`](../results/threaded-direct-8w-1m-64s/run-20260913-182335.json) |
| threaded SPSC direct match, 16 workers, 64 symbols, 1M orders | 729,179 orders/sec | 3/3 | [`run-20260913-182349.json`](../results/threaded-direct-16w-1m-64s/run-20260913-182349.json) |
| native reference, typed in-memory path, 1M orders | 1,368,943 orders/sec | 3/3 | [`native-reference.json`](../results/native-1m/native-reference.json) |
| native threaded, SPSC direct match, 8 workers, 1M orders | 3,208,193 orders/sec | 3/3 | [`native-threaded-8w.json`](../results/native-1m/native-threaded-8w.json) |

These are end-to-end CLI throughput measurements. The reference rows establish
the baseline that future implementations must beat on the same workload.

The threaded rows are matching-only prototypes. They currently omit shared risk
reservations, P&L aggregation, cancellation routing, and concurrent latency
measurement. The latest SPSC direct-match result is about 1.07x the
single-threaded baseline, not 2.3x.

The native in-memory matching comparison is different from the CLI comparison.
It loads typed orders before timing and excludes text parsing and process
startup. On that engine-level path, eight workers reached 3,208,193 orders per
second versus 1,368,943 for the reference, or about 2.34x. Both runs produced
the same fill digest.

## Interpretation

The current implementation can process a 1M-order generated workload in the
CLI harness. That supports a "tested at 1M orders" statement. It does not yet
support the target claims about 2.3x multithreaded improvement, concurrent
p50/p99/p999 latency, shared threaded risk rejection, or threaded live
mark-to-market P&L.
