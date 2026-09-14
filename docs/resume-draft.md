# Resume draft

These bullets are intentionally conservative until the corresponding phases
are complete and measured.

## Current truthful version

- Built a C++ limit-order exchange simulator with per-symbol priority queues,
  partial fills, IOC orders, expiration, deterministic replay, and accounting.
- Implemented symmetric per-client per-symbol position limits and an aggregate
  executed-notional circuit breaker with explicit rejection reasons.
- Added a fill-level ledger for cash, positions, latest trade marks, and
  mark-to-market P&L, with deterministic tests for risk rejection and P&L.
- Created a reproducible benchmark suite that processes 1M generated orders and
  records workload identity, environment, throughput, and native per-order
  latency samples.
- Added deterministic correctness tests for price-time priority, partial fills,
  IOC behavior, expiration, and aggregate trade accounting.

## Target version after risk and concurrency phases

- Built a C++ exchange matching engine with price-time priority and symbol-owned
  order books, processing 1M+ orders in a reproducible benchmark harness.
- Implemented per-symbol position limits and an aggregate gross-notional circuit
  breaker with explicit rejection reasons and deterministic replay tests.
- Added live mark-to-market P&L after every fill and measured p50, p99, and p999
  engine latency under single-threaded and symbol-partitioned worker-pool load.

## Add the speedup claim only when proven

If the measured result supports it, append the exact comparison:

"Improved throughput X.Xx over the single-threaded reference on the documented
hardware and workload."

The current evidence supports a qualified engine-level matching statement of
about 2.34x on the typed in-memory benchmark. It does not yet support a full
end-to-end threaded claim because risk, P&L, cancellation, and concurrent
latency are not integrated into the threaded executable.

Do not use 2.3x until the result files show that number under identical input,
build flags, and correctness checks.
