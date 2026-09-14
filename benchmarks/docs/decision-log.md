# Benchmark decision log

This is the durable record of benchmark-related design choices. Add an entry
for every material change, including reversals.

## 2026-09-13 - Start with a black-box CLI baseline

**Decision:** The first harness runs the existing executable as a subprocess and
measures end-to-end throughput.

**Why:** The current engine exposes only a line-oriented CLI. This gives us a
usable baseline without changing matching behavior before correctness tests are
in place.

**Trade-off:** It cannot provide true per-order latency or internal stage
timings. Those metrics are explicitly recorded as unavailable until a native
benchmark adapter is added.

## 2026-09-13 - Deterministic generated workloads

**Decision:** Generate workloads from a recorded seed and write the exact input
to disk before execution.

**Why:** Every engine version must consume byte-identical input. This prevents
random workload drift from being mistaken for a performance improvement.

## 2026-09-13 - JSON as the raw result format

**Decision:** Store one structured JSON result per benchmark invocation.

**Why:** JSON preserves run metadata and can feed later tables, charts, and CI
checks without parsing human-oriented console output.

## 2026-09-13 - Separate throughput from latency claims

**Decision:** Do not infer p50/p99/p999 latency from total process time.

**Why:** Process time divided by order count hides queueing, batching, and tail
behavior. Latency requires timestamps at order boundaries in the engine or a
native adapter.

## 2026-09-13 - Move the build standard from C++11 to C++17

**Decision:** Use C++17 for the repository build flags.

**Why:** The available Windows LLVM toolchain uses the installed MSVC standard
library headers, which require at least C++14-era language features. C++17 is a
supported, conservative target for the existing code and for the benchmark
work we will add.

**Impact:** This is a build-compatibility change, not a performance claim. The
compiler and optimization flags remain recorded with future benchmark runs.

## 2026-09-13 - Replace `getopt` with standard-library CLI parsing

**Decision:** Replace the POSIX `getopt_long` dependency with a small explicit
parser in `main.cpp`.

**Why:** The Windows build had no `getopt.h`, and the existing option string
also contained spaces, making the original parser fragile. The supported
short/long options remain unchanged.

**Trade-off:** The parser is intentionally minimal; richer CLI validation can
be added when benchmark configuration moves into the native adapter.

## 2026-09-13 - Record both 100K and 1M baseline runs

**Decision:** Use the 100K run for fast development comparisons and retain a
1M run as the scale confirmation.

**Why:** 100K keeps iteration quick, while the 1M run directly tests the scale
needed for the eventual performance statement.

**Result:** The legacy single-threaded engine measured 685,098 orders/sec at
100K and 676,856 orders/sec at 1M under the recorded environment.

## 2026-09-13 - Use checked-in fixtures for correctness gates

**Decision:** Keep deterministic input and expected output fixtures in `tests`.

**Why:** Performance refactors must preserve observable exchange behavior. A
fixture makes accidental changes to fills, expiry, or accounting immediately
visible.

**Trade-off:** Exact output fixtures are intentionally strict. When behavior
changes by design, the fixture must be reviewed and updated with the reason.

## 2026-09-13 - Measure latency inside process_order

**Decision:** Record monotonic nanosecond samples around
`Market::process_order` and export them as CSV only when requested.

**Why:** Process-level timing cannot produce meaningful tail latency. The
engine boundary captures matching and accounting without including stdin or
process startup noise.

**Trade-off:** CSV recording adds overhead, so instrumented throughput is not
comparable to the uninstrumented baseline. Both modes must be run separately.

## 2026-09-13 - Keep the architecture single-process and symbol-owned

**Decision:** Limit the project to a single-process engine with stable symbol
ownership across a fixed worker pool.

**Why:** This is enough to demonstrate real exchange-engine concerns such as
ordering, risk, accounting, queueing, and tail latency without pretending to
build a complete networked exchange.

**Trade-off:** A single hot symbol cannot scale across workers. That limitation
will be measured and reported rather than hidden.

## 2026-09-13 - Require semantic equivalence before concurrency claims

**Decision:** The threaded engine must match the single-threaded reference on
fills, risk outcomes, positions, cash, and P&L before throughput is compared.

**Why:** A faster engine that drops orders, changes event ordering, or skips risk
checks is not an improvement.

**Trade-off:** This delays the speedup claim until the comparison is trustworthy.

## 2026-09-13 - Keep matching-only threaded results separate

**Decision:** Record the first worker-pool numbers as prototype results, not as
the final engine comparison.

**Why:** The worker pool currently owns matching books and emits equivalent
fills, but it does not yet share risk reservations, P&L, cancellation routing,
or concurrent latency samples with the reference engine.

**Result:** Four workers measured about 695K orders per second at 1M orders,
which is about 1.03x the 677K single-threaded baseline. The 2.3x claim remains
unproven.

## 2026-09-13 - Tune queue batch size empirically

**Decision:** Keep batch size configurable and use 32 as the current prototype
default.

**Why:** A 100K four-worker tuning run measured about 654K orders per second at
batch size 1, 670K at 32, and 664K at 512. The workload and machine matter,
so the value must remain a benchmark parameter.

**Trade-off:** Batching reduces queue synchronization but adds vector movement
and allocation. The benchmark, not intuition, chooses the tested setting.

## 2026-09-13 - Use SPSC queues for the current worker topology

**Decision:** Replace the mutex and condition-variable queue with a preallocated
single-producer single-consumer ring buffer for each worker.

**Why:** The current topology has one ingress producer and one worker consumer
per queue. A general multi-producer queue would add synchronization that the
architecture does not require. The supporting references are recorded in
`docs/design-research.md`.

**Result:** Fill equivalence still passes. The best current 1M result is about
729K orders per second with 16 workers and 64 symbols, about 1.07x baseline.

## 2026-09-13 - Separate CLI and native engine measurements

**Decision:** Use the native adapter for engine optimization and retain the CLI
runner for end-to-end evidence.

**Why:** The CLI path includes text parsing, string handling, and process
startup. Those costs are real for an end-to-end system but obscure matching and
worker overhead during engine optimization.

**Result:** The native reference measured 1,368,943 orders per second and the
eight-worker native engine measured 3,208,193, or about 2.34x, with identical
fill digests on 1M orders.

## 2026-09-13 - Use 64 bit accounting and opt-in invariants

**Decision:** Use 64 bit counters for money, quantity aggregates, positions,
and P&L, with an opt-in `--verify` mode that checks cash and position
conservation after each order.

**Why:** A million-order workload can exceed 32 bit monetary ranges even when
individual prices and quantities are small. Invariants provide a cheap
correctness oracle while refactoring the reference engine.

**Trade-off:** Verification adds map traversal after each order, so benchmark
runs keep it disabled and correctness runs enable it explicitly.

## 2026-09-13 - Use lazy cancellation for priority queues

**Decision:** Represent cancellation with an active ID set and a cancelled ID
set. Remove cancelled entries when they reach the top of a book.

**Why:** The standard priority queue does not support arbitrary deletion. Lazy
removal preserves the existing queue structure and keeps cancellation behavior
deterministic.

**Trade-off:** Cancelled entries remain in memory until they reach the top. A
future order store can reclaim them earlier if memory pressure becomes a
measured problem.

## 2026-09-13 - Use conservative admission checks for the first risk phase

**Decision:** Check the full incoming order quantity against the position and
aggregate notional limits before matching.

**Why:** This gives deterministic rejection behavior with the current order
book API and prevents the engine from accepting an order that could breach the
limit if it filled completely.

**Trade-off:** It can reject more conservatively than a reservation-aware risk
engine, especially for partial fills. Resting-order reservation will be added
after cancellation and order ownership are refactored.
