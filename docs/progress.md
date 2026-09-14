# Resume bullet progress

This document maps each desired resume claim to implemented behavior and
remaining evidence.

## Bullet one

Desired claim: built a C++ exchange matching engine with price-time priority
and order-book processing for 1M or more orders, improving throughput 2.3x over
a single-threaded baseline with a multithreaded thread pool.

Current status:

- C++ matching engine: implemented.
- Price-time priority: implemented with price and monotonic order ID ordering.
- Order-book processing: implemented per symbol.
- 1M-order run: verified in the benchmark harness.
- Single-threaded baseline: recorded at about 677K orders per second for 1M
  generated orders.
- Multithreaded thread pool: not implemented yet.
- Multithreaded matching-only prototype: implemented with bounded queues and
  symbol-owned books.
- 2.3x improvement: not achieved. The current 4-worker result is about 1.03x
  at 1M orders and must not be claimed as the final result.
- Native typed matching comparison: eight workers reached about 2.34x over the
  native single-threaded reference with matching fill digests.

Completion estimate: the functional foundation is complete. The remaining work
is integrating risk, P&L, and cancellation into the workers, then running
concurrent latency and measured comparison.

## Bullet two

Desired claim: implemented per-symbol position limits and aggregate notional
circuit breakers that reject orders when thresholds are breached.

Current status:

- Per-client per-symbol position limit: implemented and tested.
- Aggregate executed-notional limit: implemented and tested.
- Stable rejection reasons: implemented.
- Risk report: implemented.
- Resting-order risk reservation: not complete. Current checks are conservative
  full-order admission checks.

Completion estimate: close for the scoped resume claim. Reservation-aware risk
is a follow-up hardening item, not a prerequisite for the first version of the
bullet if the limitation is documented.

## Bullet three

Desired claim: measured p50, p99, and p999 per-order latency under concurrent
stress and tracked live mark-to-market P&L after every fill.

Current status:

- Native per-order latency: implemented.
- p50, p99, and p999 reporting: implemented.
- Single-threaded latency samples: verified.
- Concurrent stress latency: not implemented yet.
- Fill-level mark-to-market P&L: implemented and tested through CSV output.
- Fee-aware P&L: not complete. The current ledger uses cash plus position times
  latest trade mark.

Completion estimate: P&L is close for the scoped version. The concurrent
latency claim depends on the threaded engine and stress protocol.

## Honest current resume position

Today the strongest accurate description is:

"Built and benchmarked a C++ single-threaded exchange simulator with
price-time matching, deterministic 1M-order replay, pre-trade risk checks,
fill-level mark-to-market P&L, and native p50, p99, and p999 latency reporting."

The 2.3x and concurrent-stress wording should wait until the threaded engine
passes output equivalence and the measured comparison is complete.

## Rework status

The project is now entering the major rework path. The next implementation
milestone is integrating risk, P&L, and cancellation into the threaded path,
then measuring concurrent latency.
